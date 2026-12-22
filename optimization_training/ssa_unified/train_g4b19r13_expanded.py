"""Warm-start the unified SSA model with the recovered 750-ID R13 corpus.

This writes a research checkpoint only. G4B19R13 labels come from a narrower
normalized semantics contract and do not qualify compiler rewrite adapters.
"""
from __future__ import annotations

import argparse
import json
import random
from collections import Counter, defaultdict
from pathlib import Path

import torch
from torch import nn

try:
    from .model import SSALocator, SSASelector, packet_tensors
except ImportError:
    from model import SSALocator, SSASelector, packet_tensors


ROOT = Path(__file__).resolve().parents[2]
OLD_DATA = ROOT / "runs/ssa_unified_training_e6_k5/r13_e14_e6_k5_teacher.jsonl"
NEW_DATA = ROOT / "optimization_training/ssa_unified/r13_expanded/corpus.jsonl"
INITIAL = ROOT / "runs/ssa_unified_training_e6_k5/stage_4_K5/latest.pt"
OUT = ROOT / "runs/ssa_unified_g4b19r13_expanded"


def read_jsonl(path: Path) -> list[dict]:
    with path.open(encoding="utf-8") as stream:
        return [json.loads(line) for line in stream if line.strip()]


def targets_for(record: dict, id_to_index: dict[str, int]) -> dict[int, set[int]]:
    result: dict[int, set[int]] = defaultdict(set)
    for target in record["labels"].get("selector", []):
        site = int(target["site_id"])
        if "transform_ids" in target:
            ids = target["transform_ids"]
        else:
            ids = [target["transform_id"]]
        for transform_id in ids:
            result[site].add(0 if transform_id == "__ABSTAIN__" else id_to_index[transform_id])
    return result


def score(records: list[dict], locator: nn.Module, selector: nn.Module,
          id_to_index: dict[str, int], split: str | None = None,
          split_key: str = "split") -> dict:
    counts = Counter()
    loc_tp = loc_fp = loc_fn = 0
    selector_top1 = selector_top8 = label_sets = 0
    device = next(locator.parameters()).device
    locator.eval(); selector.eval()
    with torch.no_grad():
        for record in records:
            if split is not None and record["packet"]["provenance"].get(split_key) != split:
                continue
            x = packet_tensors(record["packet"], device)
            positive = set(record["labels"].get("locator_positive_sites", []))
            predicted = set(torch.nonzero(torch.sigmoid(locator(x).flatten()) >= 0.5).flatten().tolist())
            loc_tp += len(positive & predicted)
            loc_fp += len(predicted - positive)
            loc_fn += len(positive - predicted)
            grouped = targets_for(record, id_to_index)
            logits = selector(x)
            for site, allowed in grouped.items():
                if not allowed:
                    continue
                order = torch.argsort(logits[site], descending=True)
                selector_top1 += int(int(order[0]) in allowed)
                selector_top8 += int(any(int(i) in allowed for i in order[:8]))
                label_sets += 1
            bank = record["packet"]["provenance"]["teacher_bank"]
            counts[bank] += 1
    precision = loc_tp / max(loc_tp + loc_fp, 1)
    recall = loc_tp / max(loc_tp + loc_fn, 1)
    return {
        "records": sum(counts.values()), "records_by_teacher_bank": dict(counts),
        "locator": {"tp": loc_tp, "fp": loc_fp, "fn": loc_fn,
                    "precision": precision, "recall": recall,
                    "f1": 2 * precision * recall / max(precision + recall, 1e-12)},
        "selector": {"label_sets": label_sets,
                     "set_top1": selector_top1 / max(label_sets, 1),
                     "set_top8": selector_top8 / max(label_sets, 1)},
    }


def load_models(saved: dict, transform_ids: list[str], device: torch.device) -> tuple[nn.Module, nn.Module, dict[str, int]]:
    hidden = int(saved["hidden"])
    locator = SSALocator(hidden).to(device)
    selector = SSASelector(len(transform_ids), hidden).to(device)
    locator.load_state_dict(saved["locator"])
    old_ids = list(saved["transform_ids"])
    old_index = {name: i + 1 for i, name in enumerate(old_ids)}
    with torch.no_grad():
        old_state = saved["selector"]
        new_state = selector.state_dict()
        for key, value in old_state.items():
            if key not in ("head.2.weight", "head.2.bias"):
                new_state[key] = value
        selector.load_state_dict(new_state)
        selector.head[2].weight[0].copy_(old_state["head.2.weight"][0])
        selector.head[2].bias[0].copy_(old_state["head.2.bias"][0])
        new_index = {name: i + 1 for i, name in enumerate(transform_ids)}
        for name, old_i in old_index.items():
            new_i = new_index[name]
            selector.head[2].weight[new_i].copy_(old_state["head.2.weight"][old_i])
            selector.head[2].bias[new_i].copy_(old_state["head.2.bias"][old_i])
    return locator, selector, {name: i + 1 for i, name in enumerate(transform_ids)}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--epochs", type=int, default=80)
    parser.add_argument("--seed", type=int, default=43117)
    parser.add_argument("--device", default="cuda" if torch.cuda.is_available() else "cpu")
    parser.add_argument("--out", type=Path, default=OUT)
    parser.add_argument("--initial", type=Path, default=INITIAL)
    parser.add_argument("--fit-split", choices=("train", "all"), default="train")
    parser.add_argument("--synthetic-train", type=Path)
    parser.add_argument("--synthetic-heldout", type=Path)
    parser.add_argument("--coverage-train", type=Path)
    parser.add_argument("--coverage-heldout", type=Path)
    args = parser.parse_args()
    random.seed(args.seed); torch.manual_seed(args.seed)
    if torch.cuda.is_available(): torch.cuda.manual_seed_all(args.seed)
    device = torch.device(args.device)

    old_records = read_jsonl(OLD_DATA)
    new_records = read_jsonl(NEW_DATA)
    initial = torch.load(args.initial, map_location="cpu", weights_only=False)
    new_ids = [f"ssa:G4B19R13:{i:03d}" for i in range(750)]
    transform_ids = list(initial["transform_ids"])
    transform_ids.extend(name for name in new_ids if name not in set(transform_ids))
    if len(set(transform_ids)) != len(transform_ids):
        raise ValueError("expanded transformation ID map is not unique")
    id_to_index = {name: i + 1 for i, name in enumerate(transform_ids)}
    records = old_records + new_records
    synthetic_train = read_jsonl(args.synthetic_train) if args.synthetic_train else []
    synthetic_heldout = read_jsonl(args.synthetic_heldout) if args.synthetic_heldout else []
    coverage_train = read_jsonl(args.coverage_train) if args.coverage_train else []
    coverage_heldout = read_jsonl(args.coverage_heldout) if args.coverage_heldout else []

    # Validate every source/target link before training.
    for i, record in enumerate(records):
        packet, labels = record["packet"], record["labels"]
        packet_tensors(packet)
        if packet.get("schema") != initial["schema"]:
            raise ValueError(f"record {i} has the wrong unified packet schema")
        if any(site < 0 or site >= len(packet["sites"])
               for site in labels.get("locator_positive_sites", [])):
            raise ValueError(f"record {i} has an invalid locator label")
        for site, ids in targets_for(record, id_to_index).items():
            if site < 0 or site >= len(packet["sites"]) or not ids:
                raise ValueError(f"record {i} has an invalid selector label")

    base_locator = SSALocator(int(initial["hidden"])).to(device)
    base_selector = SSASelector(len(initial["transform_ids"]), int(initial["hidden"])).to(device)
    base_locator.load_state_dict(initial["locator"])
    base_selector.load_state_dict(initial["selector"])
    old_id_to_index = {name: i + 1 for i, name in enumerate(initial["transform_ids"])}
    old_baseline = score(old_records, base_locator, base_selector, old_id_to_index)
    locator, selector, id_to_index = load_models(initial, transform_ids, device)
    locator_opt = torch.optim.AdamW(locator.parameters(), lr=1.5e-4, weight_decay=1e-4)
    selector_opt = torch.optim.AdamW(selector.parameters(), lr=1.5e-4, weight_decay=1e-4)
    base_train_records = (coverage_train if args.coverage_train else
                          records if args.fit_split == "all" else
                          [r for r in records if r["packet"]["provenance"]["split"] == "train"])
    train_records = base_train_records + synthetic_train
    if not train_records:
        raise ValueError("expanded corpus has no training records")
    history = []
    for epoch in range(args.epochs):
        random.shuffle(train_records)
        loc_total = sel_total = 0.0
        for record in train_records:
            x = packet_tensors(record["packet"], device)
            sites = len(record["packet"]["sites"])
            loc_y = torch.zeros((sites, 1), dtype=torch.float32, device=device)
            positives = record["labels"].get("locator_positive_sites", [])
            if positives:
                loc_y[torch.tensor(positives, dtype=torch.long, device=device)] = 1.0
            loc_logits = locator(x)
            pos = loc_y.sum().clamp_min(1.0)
            neg = (loc_y.numel() - loc_y.sum()).clamp_min(1.0)
            loc_loss = nn.functional.binary_cross_entropy_with_logits(
                loc_logits, loc_y, pos_weight=(neg / pos).clamp(max=20.0))
            grouped = targets_for(record, id_to_index)
            if grouped:
                logits = selector(x)
                losses = []
                for site, allowed in grouped.items():
                    allowed_ids = torch.tensor(sorted(allowed), dtype=torch.long, device=device)
                    losses.append(-torch.logsumexp(
                        torch.log_softmax(logits[site], dim=0).index_select(0, allowed_ids), dim=0))
                sel_loss = torch.stack(losses).mean()
            else:
                sel_loss = loc_loss.detach() * 0.0
            locator_opt.zero_grad(set_to_none=True)
            selector_opt.zero_grad(set_to_none=True)
            (loc_loss + sel_loss).backward()
            nn.utils.clip_grad_norm_(locator.parameters(), 5.0)
            nn.utils.clip_grad_norm_(selector.parameters(), 5.0)
            locator_opt.step(); selector_opt.step()
            loc_total += float(loc_loss.detach()); sel_total += float(sel_loss.detach())
        history.append({"epoch": epoch + 1, "locator_loss": loc_total / len(train_records),
                        "selector_set_loss": sel_total / len(train_records)})

    args.out.mkdir(parents=True, exist_ok=True)
    candidate = {"schema": initial["schema"], "bank_order_index": initial["bank_order_index"],
                 "epoch": args.epochs, "seed": args.seed, "hidden": initial["hidden"],
                 "transform_ids": transform_ids, "locator": locator.state_dict(),
                 "selector": selector.state_dict(),
                 "config": {"epochs": args.epochs, "lr": 1.5e-4,
                            "loss": "multi-target logsumexp over allowed selector IDs",
                            "new_training_namespace": "G4B19R13", "production_ready": False}}
    checkpoint = args.out / "final.pt"
    torch.save(candidate, checkpoint)
    report = {
        "status": "trained_research_candidate",
        "device": str(device), "epochs": args.epochs,
        "initial_checkpoint": str(args.initial), "initial_transform_ids": len(initial["transform_ids"]),
        "new_transform_ids": len(new_ids), "total_transform_ids": len(transform_ids),
        "fit_split": args.fit_split,
        "old_records": len(old_records), "new_r13_records": len(new_records),
        "synthetic_train_records": len(synthetic_train),
        "synthetic_heldout_records": len(synthetic_heldout),
        "coverage_train_records": len(coverage_train),
        "coverage_heldout_records": len(coverage_heldout),
        "new_r13_label_pairs": sum(len(r["labels"]["selector"][0]["transform_ids"]) for r in new_records),
        "records_by_split": dict(Counter(r["packet"]["provenance"]["split"] for r in records)),
        "initial_old_corpus_replay": old_baseline,
        "expanded_train": score(records, locator, selector, id_to_index, "train"),
        "expanded_validation": score(records, locator, selector, id_to_index, "validation"),
        "expanded_heldout": score(records, locator, selector, id_to_index, "heldout"),
        "coverage_aware_real_heldout": score(coverage_heldout, locator, selector, id_to_index),
        "synthetic_parameterized_heldout": score(synthetic_heldout, locator, selector, id_to_index),
        "old_corpus_after_retrain": score(old_records, locator, selector, id_to_index),
        "checkpoint": str(checkpoint),
        "qualification_note": "Research checkpoint only. New rules use the normalized G4B19R13 contract; no native runtime adapters were qualified by this training run.",
        "loss_history": history,
    }
    (args.out / "training_report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "loss_history"}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
