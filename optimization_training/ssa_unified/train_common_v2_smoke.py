"""Small one-pair SSA training smoke test over common-v2 tensor views."""
from __future__ import annotations

import hashlib
import argparse
import json
import random
import time
from collections import Counter, defaultdict
from pathlib import Path

import numpy as np
import torch
from torch import nn

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "optimization_training/ssa_unified/common_v2"
OUT = ROOT / "runs/ssa_common_v2_smoke_20261219c"
SEED = 20261219
TRAIN_PER_FAMILY = 1024
VALIDATION_PER_FAMILY = 512
TRAIN_NEGATIVES = 2048
VALIDATION_NEGATIVES = 1024
EPOCHS = 3
BATCH = 64
HIDDEN = 128


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def build_pairs(ids: np.ndarray, targets_packed: np.ndarray,
                namespaces: list[str]) -> tuple[list[dict], dict[str, list[int]]]:
    id_to_namespace = {int(i): namespaces[k] for k, i in enumerate(ids)}
    examples: list[dict] = []
    by_family: dict[str, list[int]] = defaultdict(list)
    for row in range(len(targets_packed)):
        active = np.flatnonzero(np.unpackbits(targets_packed[row])[:len(ids)])
        if not len(active):
            examples.append({"row": row, "classes": []})
            continue
        classes = [int(ids[i]) for i in active]
        families = {id_to_namespace[c] for c in classes}
        examples.append({"row": row, "classes": classes, "families": sorted(families)})
        for family in families:
            by_family[family].append(row)
    return examples, by_family


def stratified_sample(rows_by_family: dict[str, list[int]], pool: set[int],
                      per_family: int, rng: random.Random) -> list[int]:
    chosen: set[int] = set()
    for family in sorted(rows_by_family):
        available = [i for i in rows_by_family[family] if i in pool and i not in chosen]
        rng.shuffle(available)
        chosen.update(available[:per_family])
    return sorted(chosen)


def make_model(outputs: int) -> nn.Module:
    return nn.Sequential(nn.Linear(1024, HIDDEN), nn.GELU(), nn.LayerNorm(HIDDEN),
                         nn.Linear(HIDDEN, outputs))


def evaluate(locator: nn.Module, selector: nn.Module, x: torch.Tensor,
             positive: np.ndarray, examples: list[dict], rows: list[int],
             class_to_slot: dict[int, int], seen_classes: set[int],
             device: torch.device) -> dict:
    locator.eval(); selector.eval()
    row_ids = torch.tensor(rows, dtype=torch.long, device=device)
    with torch.no_grad():
        p = locator(x[row_ids]).squeeze(1).sigmoid().cpu().numpy() >= 0.5
        scores = selector(x[row_ids])
        pred = scores.argmax(dim=1).cpu().numpy() - 1
        seen_slots = [class_to_slot[c] + 1 for c in sorted(seen_classes) if c in class_to_slot]
        restricted = scores[:, [0] + seen_slots].argmax(dim=1).cpu().numpy()
    y = positive[rows]
    tp = int(np.sum(p & y)); fp = int(np.sum(p & ~y)); fn = int(np.sum(~p & y))
    precision = tp / max(tp + fp, 1); recall = tp / max(tp + fn, 1)
    correct = 0; eligible = 0; joint = 0; seen_correct = 0; seen_eligible = 0
    family_stats: dict[str, dict] = defaultdict(lambda: {"positive": 0, "selector_correct": 0, "locator_hits": 0})
    for pos, row, selected, predicted, predicted_seen in zip(p, rows, y, pred, restricted):
        if not selected:
            continue
        valid = [class_to_slot[c] for c in examples[row]["classes"] if c in class_to_slot]
        if not valid:
            continue
        eligible += 1
        hit = int(int(predicted) in valid)
        correct += hit
        joint += int(bool(pos) and bool(hit))
        eligible_seen_targets = [slot for slot in valid if slot + 1 in seen_slots]
        if eligible_seen_targets:
            seen_eligible += 1
            if predicted_seen > 0 and seen_slots[predicted_seen - 1] - 1 in eligible_seen_targets:
                seen_correct += 1
        for family in examples[row].get("families", []):
            item = family_stats[family]
            item["positive"] += 1
            item["selector_correct"] += hit
            item["locator_hits"] += int(bool(pos))
    f1 = 2 * precision * recall / max(precision + recall, 1e-12)
    return {"rows": len(rows), "positive_rows": int(y.sum()), "negative_rows": int((~y).sum()),
            "locator_precision": precision, "locator_recall": recall, "locator_f1": f1,
            "selector_top1_all_classes": correct / max(eligible, 1), "selector_eligible_rows": eligible,
            "selector_top1_seen_classes": seen_correct / max(seen_eligible, 1),
            "selector_seen_eligible_rows": seen_eligible,
            "joint_hits": joint, "per_family": dict(family_stats)}


def run(out_path: Path = OUT, epochs: int = EPOCHS,
        train_per_family: int = TRAIN_PER_FAMILY,
        validation_per_family: int = VALIDATION_PER_FAMILY,
        train_negatives: int = TRAIN_NEGATIVES,
        validation_negatives: int = VALIDATION_NEGATIVES) -> dict:
    random.seed(SEED); np.random.seed(SEED); torch.manual_seed(SEED)
    if out_path.exists():
        raise FileExistsError(f"refusing to overwrite smoke output: {out_path}")
    out_path.mkdir(parents=True)
    manifest = json.loads((DATA / "manifest.json").read_text(encoding="utf-8"))
    tensors = {Path(x["path"]).name: ROOT / x["path"] for x in manifest["tensor_inventory"]}
    def load(name: str) -> np.ndarray:
        return np.load(tensors[name], allow_pickle=False)

    x_np = load("ssa_training_features__features.npy")
    positive = load("ssa_training_features__positive.npy").astype(bool)
    packed = load("ssa_training_features__selector_targets.npy")
    selector_ids = load("ssa_training_features__selector_ids.npy").astype(np.int64)
    holdout = load("ssa_training_features__holdout.npy").astype(bool)
    graph_hashes = load("ssa_training_features__graph_sha256.npy")
    catalog = json.loads((ROOT / "optimization_training/banks/ssa/bank.json").read_text(encoding="utf-8"))
    namespaces = [catalog["entries"][int(selector_id)]["origin"]["namespace"] for selector_id in selector_ids]
    examples, by_family = build_pairs(selector_ids, packed, namespaces)
    class_to_slot = {int(selector_id): slot for slot, selector_id in enumerate(selector_ids)}
    seed_rng = random.Random(SEED)
    train_pool = set(np.flatnonzero(~holdout & positive).tolist())
    validation_pool = set(np.flatnonzero(holdout & positive).tolist())
    train_positive = stratified_sample(by_family, train_pool, train_per_family, seed_rng)
    validation_positive = stratified_sample(by_family, validation_pool, validation_per_family, seed_rng)
    train_negative_pool = np.flatnonzero(~holdout & ~positive).tolist()
    validation_negative_pool = np.flatnonzero(holdout & ~positive).tolist()
    seed_rng.shuffle(train_negative_pool); seed_rng.shuffle(validation_negative_pool)
    train_rows = sorted(train_positive + train_negative_pool[:train_negatives])
    validation_rows = sorted(validation_positive + validation_negative_pool[:validation_negatives])
    if not train_positive or not validation_positive or not train_negative_pool or not validation_negative_pool:
        raise ValueError("smoke split lacks positive or negative rows")
    train_hashes = {str(graph_hashes[i]) for i in train_rows}
    validation_hashes = {str(graph_hashes[i]) for i in validation_rows}
    if train_hashes & validation_hashes:
        raise AssertionError("graph hashes cross the smoke train/validation split")
    train_classes = {c for row in train_positive for c in examples[row]["classes"]}
    validation_classes = {c for row in validation_positive for c in examples[row]["classes"]}
    validation_rows_with_seen_class = sum(bool(set(examples[row]["classes"]) & train_classes)
                                          for row in validation_positive)

    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    torch.set_num_threads(4)
    x = torch.from_numpy(np.asarray(x_np, dtype=np.float32)).to(device)
    locator, selector = make_model(1).to(device), make_model(len(selector_ids) + 1).to(device)
    loc_opt = torch.optim.AdamW(locator.parameters(), lr=1e-3, weight_decay=1e-4)
    sel_opt = torch.optim.AdamW(selector.parameters(), lr=1e-3, weight_decay=1e-4)
    train_y = torch.as_tensor(positive[train_rows].astype(np.float32), device=device)
    pos_weight = torch.tensor(float((1 - train_y).sum() / train_y.sum().clamp_min(1)), device=device)
    train_order = np.asarray(train_rows, dtype=np.int64)
    config = {"dataset_schema": manifest["schema"], "dataset_manifest_sha256": sha(DATA / "manifest.json"),
              "feature_tensor_sha256": next(t["data_sha256"] for t in manifest["tensor_inventory"] if Path(t["path"]).name == "ssa_training_features__features.npy"),
              "selector_ids_sha256": next(t["data_sha256"] for t in manifest["tensor_inventory"] if Path(t["path"]).name == "ssa_training_features__selector_ids.npy"),
              "seed": SEED, "epochs": epochs, "hidden": HIDDEN, "batch_size": BATCH,
              "train_per_family_cap": train_per_family, "validation_per_family_cap": validation_per_family,
              "train_negative_cap": train_negatives, "validation_negative_cap": validation_negatives,
              "train_selector_ids_seen": len(train_classes),
              "validation_selector_ids": len(validation_classes),
              "validation_positive_rows_with_seen_selector_id": validation_rows_with_seen_class,
              "device": str(device), "one_locator": True, "one_selector": True,
              "input_tensor_rows": int(len(x_np)), "input_features": int(x_np.shape[1]),
              "selector_classes": int(len(selector_ids)), "families": dict(Counter(namespaces))}
    (out_path / "config.json").write_text(json.dumps(config, indent=2) + "\n", encoding="utf-8")
    metrics = []
    started = time.perf_counter()
    for epoch in range(1, epochs + 1):
        locator.train(); selector.train()
        rng = np.random.default_rng(SEED + epoch)
        order = rng.permutation(train_order)
        loc_sum = sel_sum = 0.0; batches = 0
        for start in range(0, len(order), BATCH):
            batch_rows = order[start:start + BATCH]
            ix = torch.as_tensor(batch_rows, dtype=torch.long, device=device)
            yloc = torch.as_tensor(positive[batch_rows].astype(np.float32), device=device).unsqueeze(1)
            loc_opt.zero_grad(set_to_none=True); sel_opt.zero_grad(set_to_none=True)
            loc_logits = locator(x[ix])
            loc_loss = nn.functional.binary_cross_entropy_with_logits(loc_logits, yloc, pos_weight=pos_weight)
            logits = selector(x[ix])
            losses = []
            for local, row in enumerate(batch_rows):
                classes = examples[int(row)]["classes"]
                if not classes:
                    losses.append(nn.functional.cross_entropy(logits[local:local + 1], torch.zeros(1, dtype=torch.long, device=device)))
                else:
                    slots = torch.tensor([class_to_slot[c] + 1 for c in classes], dtype=torch.long, device=device)
                    logp = nn.functional.log_softmax(logits[local], dim=0)
                    losses.append(-torch.logsumexp(logp[slots], dim=0))
            sel_loss = torch.stack(losses).mean()
            (loc_loss + sel_loss).backward()
            nn.utils.clip_grad_norm_(locator.parameters(), 5.0); nn.utils.clip_grad_norm_(selector.parameters(), 5.0)
            loc_opt.step(); sel_opt.step()
            loc_sum += float(loc_loss.detach()); sel_sum += float(sel_loss.detach()); batches += 1
        val = evaluate(locator, selector, x, positive, examples, validation_rows,
                       class_to_slot, train_classes, device)
        metrics.append({"epoch": epoch, "train_locator_loss": loc_sum / max(batches, 1),
                        "train_selector_loss": sel_sum / max(batches, 1), "validation": val})
        torch.save({"schema": "ssa-common-v2-smoke-checkpoint", "epoch": epoch,
                    "config": config, "selector_ids": selector_ids,
                    "locator": locator.state_dict(), "selector": selector.state_dict(),
                    "locator_optimizer": loc_opt.state_dict(), "selector_optimizer": sel_opt.state_dict()},
                   out_path / "latest.pt")
        (out_path / "metrics.json").write_text(json.dumps(metrics, indent=2) + "\n", encoding="utf-8")
    elapsed = time.perf_counter() - started
    final = {"status": "completed_smoke_training", "config": config,
             "train_rows": len(train_rows), "train_positive_rows": len(train_positive),
             "train_negative_rows": len(train_rows) - len(train_positive),
             "validation_rows": len(validation_rows), "validation_positive_rows": len(validation_positive),
             "validation_negative_rows": len(validation_rows) - len(validation_positive),
             "train_families": dict(Counter(f for i in train_positive for f in examples[i].get("families", []))),
             "validation_families": dict(Counter(f for i in validation_positive for f in examples[i].get("families", []))),
             "epochs": metrics, "elapsed_seconds": round(elapsed, 2),
             "checkpoint": str((out_path / "latest.pt").relative_to(ROOT)),
             "network_count": 2, "production_ready": False,
             "limitations": ["small stratified sample", "single inherited 1024-value tensor view",
                             "no compiler transaction or transformation execution", "not a quality qualification"]}
    (out_path / "report.json").write_text(json.dumps(final, indent=2) + "\n", encoding="utf-8")
    return final


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=OUT)
    parser.add_argument("--epochs", type=int, default=EPOCHS)
    parser.add_argument("--train-per-family", type=int, default=TRAIN_PER_FAMILY)
    parser.add_argument("--validation-per-family", type=int, default=VALIDATION_PER_FAMILY)
    parser.add_argument("--train-negatives", type=int, default=TRAIN_NEGATIVES)
    parser.add_argument("--validation-negatives", type=int, default=VALIDATION_NEGATIVES)
    args = parser.parse_args()
    print(json.dumps(run(args.out, args.epochs, args.train_per_family,
                         args.validation_per_family, args.train_negatives,
                         args.validation_negatives), indent=2))
