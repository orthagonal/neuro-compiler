"""Incremental experimental SSA training with source-family isolation/replay.

Input JSONL record shape:
  {"packet": <ssa-packet-graph-v1>, "labels": {
    "locator_positive_sites": [site_id, ...],
    "selector": [{"site_id": site_id, "transform_id": stable_id|"__ABSTAIN__"}, ...],
    "outcome": "positive|no_change|illegal|conflict"}}

No labels are inferred from bank names or reduced graphs. Missing qualified
examples halt at the first bank in the declared active execution order.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import random
from collections import Counter, defaultdict
from pathlib import Path

import torch
from torch import nn

try:
    from .common_packet import SCHEMA
    from .model import NUMERIC_FEATURES, SSALocator, SSASelector, packet_tensors
except ImportError:
    from common_packet import SCHEMA
    from model import NUMERIC_FEATURES, SSALocator, SSASelector, packet_tensors


BANK_ORDER = ("R13", "E14", "E6", "K5")
SPLIT_CUTOFF = 80  # 80/10/10 by stable source-family hash.
SEED = 20261219
MAX_LOCATOR_F1_DROP = 0.02
MAX_SELECTOR_TOP1_DROP = 0.02


def family_split(family: str) -> str:
    bucket = int(hashlib.sha256(family.encode("utf-8")).hexdigest()[:8], 16) % 100
    return "train" if bucket < SPLIT_CUTOFF else "validation" if bucket < 90 else "heldout"


def load_records(path: Path, allowed_ids: set[str], qualified_ids: set[str]) -> tuple[list[dict], Counter, list[str]]:
    records, issues = [], []
    counts = Counter()
    with path.open(encoding="utf-8") as stream:
        for line_no, line in enumerate(stream, 1):
            if not line.strip():
                continue
            try:
                record = json.loads(line)
                packet, labels = record["packet"], record["labels"]
                prov = packet["provenance"]
                if packet.get("schema") != SCHEMA:
                    raise ValueError("unsupported packet schema")
                if not prov.get("program_id") or not prov.get("source_family") or not prov.get("teacher_bank"):
                    raise ValueError("missing program/source-family/teacher-bank provenance")
                if "locator_positive_sites" not in labels or "selector" not in labels or "outcome" not in labels:
                    raise ValueError("labels require locator_positive_sites, selector, and outcome")
                if prov.get("split") != family_split(prov["source_family"]):
                    raise ValueError("provided split does not match deterministic source-family split")
                n_sites = len(packet.get("sites", []))
                positives = set(labels["locator_positive_sites"])
                if any(not isinstance(i, int) or i < 0 or i >= n_sites for i in positives):
                    raise ValueError("locator site label outside packet site range")
                for target in labels["selector"]:
                    if not isinstance(target.get("site_id"), int) or not 0 <= target["site_id"] < n_sites:
                        raise ValueError("selector site label outside packet site range")
                    if not isinstance(target.get("transform_id"), str) or not target["transform_id"]:
                        raise ValueError("selector transformation ID must be a nonempty stable string")
                    if target["transform_id"] == "__ABSTAIN__":
                        continue
                    if target["transform_id"] not in allowed_ids:
                        raise ValueError("selector transformation ID is absent from the phase-wide lookup table")
                    if target["transform_id"] not in qualified_ids:
                        raise ValueError("selector transformation is not yet legality/adapter qualified")
                records.append(record)
                counts[(prov["teacher_bank"], prov["source_family"], labels["outcome"])] += 1
            except Exception as exc:
                issues.append(f"line {line_no}: {exc}")
    return records, counts, issues


def _supervision(record: dict, id_map: dict[str, int], device: torch.device):
    packet, labels = record["packet"], record["labels"]
    x = packet_tensors(packet, device)
    sites = x["kinds"].shape[0]
    locator = torch.zeros((sites, 1), dtype=torch.float32, device=device)
    positives = labels["locator_positive_sites"]
    if positives:
        locator[torch.tensor(positives, dtype=torch.long, device=device)] = 1.0
    selector = [(item["site_id"], id_map.get(item["transform_id"], 0)) for item in labels["selector"]]
    return x, locator, selector


@torch.no_grad()
def evaluate(records: list[dict], locator: SSALocator, selector: SSASelector,
             id_map: dict[str, int], device: torch.device, split: str) -> dict[str, dict]:
    """Report per-teacher-family site F1 and labeled selector top-1 accuracy."""
    by_bank: dict[str, dict] = defaultdict(lambda: {"tp": 0, "fp": 0, "fn": 0,
                                                    "selector_correct": 0, "selector_total": 0,
                                                    "records": 0})
    locator.eval(); selector.eval()
    for record in records:
        prov, labels = record["packet"]["provenance"], record["labels"]
        if prov["split"] != split:
            continue
        bank = prov["teacher_bank"]
        row = by_bank[bank]; row["records"] += 1
        x = packet_tensors(record["packet"], device)
        actual = set(labels["locator_positive_sites"])
        predicted = set(torch.nonzero(torch.sigmoid(locator(x).squeeze(-1)) >= 0.5).flatten().tolist())
        row["tp"] += len(actual & predicted); row["fp"] += len(predicted - actual); row["fn"] += len(actual - predicted)
        if labels["selector"]:
            scores = selector(x)
            for item in labels["selector"]:
                expected = id_map.get(item["transform_id"], 0)
                row["selector_total"] += 1
                row["selector_correct"] += int(int(scores[item["site_id"]].argmax()) == expected)
    result = {}
    for bank, row in by_bank.items():
        p = row["tp"] / max(row["tp"] + row["fp"], 1)
        r = row["tp"] / max(row["tp"] + row["fn"], 1)
        row["locator_precision"] = p; row["locator_recall"] = r
        row["locator_f1"] = 2 * p * r / max(p + r, 1e-12)
        row["selector_top1"] = row["selector_correct"] / max(row["selector_total"], 1)
        result[bank] = row
    return result


def _fit(records: list[dict], bank_order_idx: int, out_dir: Path, epochs: int, hidden: int,
         seed: int, device: torch.device, resume: bool, prior_checkpoint: Path | None) -> dict:
    torch.manual_seed(seed)
    random.seed(seed)
    transforms = []
    for bank in BANK_ORDER[:bank_order_idx + 1]:
        transforms.extend(sorted({item["transform_id"] for r in records
                                  if r["packet"]["provenance"]["teacher_bank"] == bank
                                  for item in r["labels"]["selector"]
                                  if item["transform_id"] != "__ABSTAIN__"} - set(transforms)))
    id_map = {name: i + 1 for i, name in enumerate(transforms)}  # zero abstains.
    locator, selector = SSALocator(hidden).to(device), SSASelector(len(transforms), hidden).to(device)

    def expanded_state(model: nn.Module, state: dict[str, torch.Tensor]) -> dict[str, torch.Tensor]:
        current = model.state_dict()
        result = dict(state)
        for key, target in current.items():
            source = result.get(key)
            if source is None:
                continue
            if key == "input.0.weight" and source.shape[0] == target.shape[0] and source.shape[1] < target.shape[1]:
                padded = torch.zeros_like(target)
                padded[:, :source.shape[1]] = source
                result[key] = padded
        return result

    ckpt_path = out_dir / "latest.pt"
    start_epoch = 0
    if resume and ckpt_path.exists():
        saved = torch.load(ckpt_path, map_location=device, weights_only=False)
        if saved.get("transform_ids") != transforms or saved.get("bank_order_index") != bank_order_idx:
            raise ValueError("resume checkpoint does not match this table/order stage")
        locator.load_state_dict(expanded_state(locator, saved["locator"]), strict=False)
        selector.load_state_dict(expanded_state(selector, saved["selector"]), strict=False)
        start_epoch = int(saved["epoch"])
    elif prior_checkpoint is not None and prior_checkpoint.exists():
        saved = torch.load(prior_checkpoint, map_location=device, weights_only=False)
        if saved.get("transform_ids") != transforms[:len(saved.get("transform_ids", []))]:
            raise ValueError("prior checkpoint transformation IDs are not a prefix of this stage")
        locator.load_state_dict(expanded_state(locator, saved["locator"]), strict=False)
        old_state = saved["selector"]
        old_state = expanded_state(selector, old_state)
        new_state = selector.state_dict()
        for key, value in old_state.items():
            if key != "head.2.weight" and key != "head.2.bias":
                new_state[key] = value
        selector.load_state_dict(new_state, strict=False)
        old_ids = saved["transform_ids"]
        old_index = {name: i + 1 for i, name in enumerate(old_ids)}
        with torch.no_grad():
            old_w, old_b = old_state["head.2.weight"], old_state["head.2.bias"]
            selector.head[2].weight[0].copy_(old_w[0]); selector.head[2].bias[0].copy_(old_b[0])
            for i, name in enumerate(transforms, 1):
                if name in old_index:
                    selector.head[2].weight[i].copy_(old_w[old_index[name]])
                    selector.head[2].bias[i].copy_(old_b[old_index[name]])
    loc_opt = torch.optim.AdamW(locator.parameters(), lr=2e-4, weight_decay=1e-4)
    sel_opt = torch.optim.AdamW(selector.parameters(), lr=2e-4, weight_decay=1e-4)
    losses = []
    train_records = [r for r in records if r["packet"]["provenance"]["split"] == "train"]
    if not train_records:
        raise ValueError("no training source families after held-out split")
    for epoch in range(start_epoch, epochs):
        random.shuffle(train_records)
        loc_sum = sel_sum = 0.0
        for record in train_records:
            x, loc_y, sel_y = _supervision(record, id_map, device)
            loc_opt.zero_grad(set_to_none=True); sel_opt.zero_grad(set_to_none=True)
            loc_logits = locator(x)
            # Balance sparse positive sites against the many ineligible sites.
            pos = loc_y.sum().clamp_min(1.0)
            neg = (loc_y.numel() - loc_y.sum()).clamp_min(1.0)
            loc_loss = nn.functional.binary_cross_entropy_with_logits(
                loc_logits, loc_y, pos_weight=(neg / pos).clamp(max=20.0))
            if sel_y:
                site = torch.tensor([s for s, _ in sel_y], dtype=torch.long, device=device)
                target = torch.tensor([t for _, t in sel_y], dtype=torch.long, device=device)
                sel_loss = nn.functional.cross_entropy(selector(x)[site], target)
            else:
                # No-change, illegal, and conflict examples train the selector
                # to abstain at all sites explicitly marked as candidate sites.
                marked = torch.tensor(record["labels"]["locator_positive_sites"], dtype=torch.long, device=device)
                if marked.numel():
                    sel_loss = nn.functional.cross_entropy(selector(x)[marked], torch.zeros_like(marked))
                else:
                    sel_loss = loc_loss.detach() * 0.0
            (loc_loss + sel_loss).backward()
            nn.utils.clip_grad_norm_(locator.parameters(), 5.0); nn.utils.clip_grad_norm_(selector.parameters(), 5.0)
            loc_opt.step(); sel_opt.step()
            loc_sum += float(loc_loss.detach()); sel_sum += float(sel_loss.detach())
        losses.append({"epoch": epoch + 1, "locator_loss": loc_sum / len(train_records),
                       "selector_loss": sel_sum / len(train_records)})
        torch.save({"schema": SCHEMA, "bank_order_index": bank_order_idx, "epoch": epoch + 1,
                    "seed": seed, "hidden": hidden, "transform_ids": transforms,
                    "locator": locator.state_dict(), "selector": selector.state_dict(),
                    "config": {"epochs": epochs, "lr": 2e-4, "weight_decay": 1e-4,
                               "numeric_features": NUMERIC_FEATURES,
                               "global_attention": True}}, ckpt_path)
    return ({"transform_ids": transforms, "epochs_completed": start_epoch + len(losses), "losses": losses,
             "checkpoint": str(ckpt_path), "train_records": len(train_records)}, locator, selector, id_map)


def run(data: Path, table_path: Path, out: Path, epochs: int, hidden: int, seed: int,
        resume: bool, restart_final_stage: bool = False) -> int:
    table = json.loads(table_path.read_text(encoding="utf-8"))
    if table.get("schema") != "ssa-transformation-table-v1":
        raise ValueError("unsupported transformation lookup table")
    allowed_ids = {entry["transformation_id"] for entry in table["entries"]}
    qualified_ids = {entry["transformation_id"] for entry in table["entries"]
                     if entry.get("qualification") in ("qualified", "qualified_experimental")}
    records, counts, issues = load_records(data, allowed_ids, qualified_ids)
    out.mkdir(parents=True, exist_ok=True)
    coverage = {"input": str(data), "table": str(table_path), "table_entries": len(allowed_ids),
                "qualified_table_entries": len(qualified_ids), "schema": SCHEMA, "bank_order": list(BANK_ORDER),
                "retention_thresholds": {"max_locator_f1_drop": MAX_LOCATOR_F1_DROP,
                                         "max_selector_top1_drop": MAX_SELECTOR_TOP1_DROP},
                "record_count": len(records), "issues": issues, "coverage": [
                    {"bank": bank, "records": sum(n for (b, _, _), n in counts.items() if b == bank),
                     "families": sorted({f for (b, f, _), n in counts.items() if b == bank and n})}
                    for bank in BANK_ORDER], "completed_stages": []}
    (out / "coverage.json").write_text(json.dumps(coverage, indent=2) + "\n", encoding="utf-8")
    if issues:
        print(json.dumps({"status": "invalid_dataset", "issue_count": len(issues), "first_issues": issues[:10]}, indent=2))
        return 2
    for stage, bank in enumerate(BANK_ORDER):
        current = [r for r in records if r["packet"]["provenance"]["teacher_bank"] in BANK_ORDER[:stage + 1]]
        current_ids = {item["transform_id"] for r in current for item in r["labels"]["selector"]}
        bank_records = [r for r in current if r["packet"]["provenance"]["teacher_bank"] == bank]
        qualified = [r for r in bank_records if r["labels"]["outcome"] == "positive"
                     and any(x["transform_id"] != "__ABSTAIN__" for x in r["labels"]["selector"])]
        stage_dir = out / f"stage_{stage + 1}_{bank}"
        stage_dir.mkdir(parents=True, exist_ok=True)
        if not qualified:
            report = {"status": "blocked_missing_qualified_teacher_examples", "blocked_bank": bank,
                      "bank_records": len(bank_records), "qualified_positive_records": 0,
                      "prior_completed_stages": coverage["completed_stages"],
                      "available_transform_ids": len(current_ids),
                      "coverage_path": str(out / "coverage.json")}
            (stage_dir / "stage_report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
            print(json.dumps(report, indent=2))
            return 3
        prior = None
        if stage:
            prior = out / f"stage_{stage}_{BANK_ORDER[stage - 1]}" / "latest.pt"
        device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
        stage_resume=resume and not (restart_final_stage and stage==len(BANK_ORDER)-1)
        report, locator, selector, id_map = _fit(current, stage, stage_dir, epochs, hidden, seed + stage,
                                                   device, stage_resume, prior)
        report["validation_by_bank"] = evaluate(current, locator, selector, id_map, device, "validation")
        retention = {"status": "first_stage", "families": {}}
        if stage:
            prior_saved = torch.load(prior, map_location=device, weights_only=False)
            prior_ids = prior_saved["transform_ids"]
            prior_map = {name: i + 1 for i, name in enumerate(prior_ids)}
            prior_locator, prior_selector = SSALocator(hidden).to(device), SSASelector(len(prior_ids), hidden).to(device)
            prior_locator.load_state_dict(prior_saved["locator"]); prior_selector.load_state_dict(prior_saved["selector"])
            old_metrics = evaluate(current, prior_locator, prior_selector, prior_map, device, "validation")
            old_training_metrics = evaluate(current, prior_locator, prior_selector, prior_map, device, "train")
            new_training_metrics = evaluate(current, locator, selector, id_map, device, "train")
            retention["status"] = "pass"
            retention["training_replay"] = {}
            for previous_bank in BANK_ORDER[:stage]:
                old_train, new_train = old_training_metrics.get(previous_bank), new_training_metrics.get(previous_bank)
                if old_train is None or new_train is None or old_train["selector_total"] == 0 or new_train["selector_total"] == 0:
                    retention["training_replay"][previous_bank] = {"status": "not_evaluable", "baseline": old_train, "candidate": new_train}
                else:
                    train_f1_drop = old_train["locator_f1"] - new_train["locator_f1"]
                    train_selector_drop = old_train["selector_top1"] - new_train["selector_top1"]
                    train_passed = train_f1_drop <= MAX_LOCATOR_F1_DROP and train_selector_drop <= MAX_SELECTOR_TOP1_DROP
                    retention["training_replay"][previous_bank] = {"status": "pass" if train_passed else "regression",
                        "locator_f1_drop": train_f1_drop, "selector_top1_drop": train_selector_drop,
                        "baseline": old_train, "candidate": new_train}
                    if not train_passed:
                        retention["status"] = "failed"
                old, new = old_metrics.get(previous_bank), report["validation_by_bank"].get(previous_bank)
                if old is None or new is None or old["selector_total"] == 0 or new["selector_total"] == 0:
                    retention["families"][previous_bank] = {"status": "not_evaluable", "baseline": old, "candidate": new}
                    retention["status"] = "not_evaluable"
                    continue
                f1_drop = old["locator_f1"] - new["locator_f1"]
                sel_drop = old["selector_top1"] - new["selector_top1"]
                passed = f1_drop <= MAX_LOCATOR_F1_DROP and sel_drop <= MAX_SELECTOR_TOP1_DROP
                retention["families"][previous_bank] = {"status": "pass" if passed else "regression",
                    "locator_f1_drop": f1_drop, "selector_top1_drop": sel_drop,
                    "baseline": old, "candidate": new}
                if not passed:
                    retention["status"] = "failed"
            if retention["status"] == "not_evaluable" and all(v.get("status") == "pass" for v in retention["training_replay"].values()):
                retention["status"] = "training_replay_pass_validation_not_evaluable"
        report["previous_family_retention"] = retention
        report.update({"status": "trained_stage", "bank": bank, "total_replay_records": len(current),
                       "qualified_current_bank_records": len(qualified)})
        (stage_dir / "stage_report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        coverage["completed_stages"].append({"bank": bank, "checkpoint": report["checkpoint"]})
        (out / "coverage.json").write_text(json.dumps(coverage, indent=2) + "\n", encoding="utf-8")
    final_metrics = evaluate(records, locator, selector, id_map, device, "heldout")
    (out / "final_heldout.json").write_text(json.dumps({"split": "heldout", "metrics_by_bank": final_metrics,
        "note": "Evaluated only after the final ordered training stage."}, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"status": "all_stages_trained", "coverage_path": str(out / "coverage.json"),
                      "heldout_path": str(out / "final_heldout.json")}, indent=2))
    return 0


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--data", type=Path, required=True, help="provenance-linked packet JSONL")
    p.add_argument("--table", type=Path, default=Path("optimization_training/ssa_unified/transformation_table.json"))
    p.add_argument("--out", type=Path, default=Path("runs/ssa_unified_training"))
    p.add_argument("--epochs", type=int, default=20)
    p.add_argument("--hidden", type=int, default=128)
    p.add_argument("--seed", type=int, default=SEED)
    p.add_argument("--resume", action="store_true")
    p.add_argument("--restart-final-stage", action="store_true",
                   help="resume earlier stages but retrain the last stage from its prior-bank checkpoint")
    a = p.parse_args()
    return run(a.data, a.table, a.out, a.epochs, a.hidden, a.seed, a.resume, a.restart_final_stage)


if __name__ == "__main__":
    raise SystemExit(main())
