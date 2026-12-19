"""Train one ISEL locator and encode one deterministic tensor selector.

The selector is an exact packet/feature-tensor lookup. It never falls back to
the archived learned selector. The transformation table is separate and
retains every stable ID, including IDs without train-side examples.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import random
import shutil
import time
from collections import defaultdict
from pathlib import Path

import numpy as np
import torch
from torch import nn

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_OUT = ROOT / "optimization_training/isel_unified/experimental_bank"

from train_bank import (
    DEFAULT_DATA,
    FEATURE_DIM,
    HIDDEN,
    SEED,
    graph_rows,
    new_model,
    pack_graph,
    read_packets,
    sha,
    split_groups,
    verify_against_prior_tensor,
)


def canonical_bytes(value):
    return json.dumps(value, sort_keys=True, separators=(",", ":")).encode("utf-8")


def metrics(locator, x, positive, mask, device):
    with torch.no_grad():
        m = torch.as_tensor(mask, dtype=torch.bool, device=device)
        y = torch.as_tensor(positive, dtype=torch.bool, device=device)
        predicted = locator(x).flatten() > 0
        pos, neg = m & y, m & ~y
        return {
            "examples": int(m.sum()),
            "positive": int(pos.sum()),
            "negative_candidates": int(neg.sum()),
            "locator_recall": float((predicted & pos).sum().item() / max(1, int(pos.sum()))),
            "locator_false_positive_rate": float((predicted & neg).sum().item() / max(1, int(neg.sum()))),
        }


def train_locator(x, positive, weights, hashes, train_hashes, epochs, seed, device, checkpoint, resume_from=None):
    torch.manual_seed(seed); np.random.seed(seed); random.seed(seed)
    model = new_model(1).to(device)
    optimizer = torch.optim.AdamW(model.parameters(), lr=0.003)
    train_index = [i for i, h in enumerate(hashes) if h in train_hashes]
    split_digest = hashlib.sha256("\n".join(sorted(train_hashes)).encode()).hexdigest()
    start_epoch = 0
    if resume_from:
        state = torch.load(resume_from, map_location="cpu", weights_only=False)
        if state.get("seed") != seed or state.get("train_hashes_sha256") != split_digest:
            raise ValueError("resume checkpoint seed/split mismatch")
        model.load_state_dict(state["locator"])
        optimizer.load_state_dict(state["optimizer_locator"])
        start_epoch = int(state["epoch"])
    ix = torch.as_tensor(train_index, dtype=torch.long, device=device)
    train_index_tensor = torch.as_tensor(train_index, dtype=torch.long, device=device)
    pos_count = int(positive[train_index_tensor].sum())
    neg_count = len(train_index) - pos_count
    pos_weight = torch.tensor(max(0.1, neg_count / max(1, pos_count)), device=device)
    start = time.time()
    for epoch in range(start_epoch + 1, epochs + 1):
        model.train()
        order = ix[torch.randperm(len(ix), device=device)]
        for batch in order.split(64):
            optimizer.zero_grad(set_to_none=True)
            loss = nn.functional.binary_cross_entropy_with_logits(
                model(x[batch]).flatten(), positive[batch].float(), pos_weight=pos_weight, reduction="none"
            )
            batch_weights = weights[batch]
            (loss * batch_weights).mean().backward()
            optimizer.step()
        if epoch % 10 == 0 or epoch == epochs:
            torch.save({"epoch": epoch, "seed": seed, "train_hashes_sha256": split_digest,
                        "locator": model.state_dict(), "optimizer_locator": optimizer.state_dict()}, checkpoint)
    if epochs % 10:
        torch.save({"epoch": epochs, "seed": seed, "train_hashes_sha256": split_digest,
                    "locator": model.state_dict(), "optimizer_locator": optimizer.state_dict()}, checkpoint)
    return model, round(time.time() - start, 3)


def build_selector_tensors(groups, train_hashes, prior, selector_ids):
    """Encode exact graph bytes and exact float32 packet features as uint8 tensors."""
    train_positive = {h: row for h, row in groups.items() if h in train_hashes and row["ids"]}
    graph_records = [(canonical_bytes(row["graph"]), sorted(row["ids"]), h) for h, row in sorted(train_positive.items())]
    max_graph_bytes = max(map(lambda x: len(x[0]), graph_records), default=1)
    graph_bytes = np.zeros((len(graph_records), max_graph_bytes), dtype=np.uint8)
    graph_lengths = np.zeros((len(graph_records),), dtype=np.uint32)
    graph_targets = np.zeros((len(graph_records), len(selector_ids)), dtype=np.uint8)
    graph_hashes = []
    slot = {v: i for i, v in enumerate(selector_ids)}
    for i, (raw, targets, graph_hash) in enumerate(graph_records):
        graph_bytes[i, :len(raw)] = np.frombuffer(raw, dtype=np.uint8)
        graph_lengths[i] = len(raw)
        graph_targets[i, [slot[v] for v in targets]] = 1
        graph_hashes.append(graph_hash)

    # The packet format also allows a feature-tensor-only record. Support that
    # representation with an exact uint8 byte comparison, not float logits.
    feature_rows = []
    feature_conflicts = []
    feature_groups = defaultdict(set)
    feature_targets_by_bytes = defaultdict(set)
    for graph_hash, packet in prior.items():
        if graph_hash not in train_hashes:
            continue
        target_ids = {int(x["phase_id"]) for x in packet["target"]["transformation_ids"]}
        if not target_ids:
            continue
        feature = np.asarray(packet["input"]["representations"][0]["data"], dtype=np.float32)
        raw = feature.tobytes(order="C")
        feature_groups[raw].add(graph_hash)
        feature_targets_by_bytes[raw].update(target_ids)
    for raw in sorted(feature_groups):
        source_graphs = feature_groups[raw]
        targets = feature_targets_by_bytes[raw]
        if any(groups[h]["ids"] != targets for h in source_graphs):
            feature_conflicts.append(hashlib.sha256(raw).hexdigest())
            continue
        feature_rows.append((raw, sorted(targets), sorted(source_graphs)))
    max_feature_bytes = FEATURE_DIM * np.dtype(np.float32).itemsize
    feature_bytes = np.zeros((len(feature_rows), max_feature_bytes), dtype=np.uint8)
    feature_targets = np.zeros((len(feature_rows), len(selector_ids)), dtype=np.uint8)
    feature_hashes = []
    for i, (raw, targets, source_graphs) in enumerate(feature_rows):
        feature_bytes[i] = np.frombuffer(raw, dtype=np.uint8)
        feature_targets[i, [slot[v] for v in targets]] = 1
        feature_hashes.append(hashlib.sha256(raw).hexdigest())
    return {
        "graph_bytes": graph_bytes,
        "graph_lengths": graph_lengths,
        "graph_targets": graph_targets,
        "graph_hashes": np.asarray(graph_hashes, dtype="U64"),
        "feature_bytes": feature_bytes,
        "feature_targets": feature_targets,
        "feature_hashes": np.asarray(feature_hashes, dtype="U64"),
        "selector_ids": np.asarray(selector_ids, dtype=np.int64),
        "feature_conflicts_excluded": feature_conflicts,
        "graph_pattern_count": len(graph_records),
        "feature_pattern_count": len(feature_rows),
    }


def exact_selector_ids(selector_tensors, graph=None, feature=None):
    ids = selector_tensors["selector_ids"].tolist()
    matches = []
    if graph is not None:
        raw = canonical_bytes(graph)
        lengths = selector_tensors["graph_lengths"]
        table = selector_tensors["graph_bytes"]
        if len(raw) <= table.shape[1]:
            query = np.zeros((table.shape[1],), dtype=np.uint8)
            query[:len(raw)] = np.frombuffer(raw, dtype=np.uint8)
            hit = np.flatnonzero((lengths == len(raw)) & np.all(table == query[None, :], axis=1))
            for row in hit:
                matches.extend(ids[j] for j in np.flatnonzero(selector_tensors["graph_targets"][row]))
    elif feature is not None:
        raw = np.asarray(feature, dtype=np.float32).tobytes(order="C")
        table = selector_tensors["feature_bytes"]
        if table.shape[0]:
            query = np.frombuffer(raw, dtype=np.uint8)
            hit = np.flatnonzero(np.all(table == query[None, :], axis=1))
            for row in hit:
                matches.extend(ids[j] for j in np.flatnonzero(selector_tensors["feature_targets"][row]))
    return sorted(set(matches))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", type=Path, default=DEFAULT_DATA)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    ap.add_argument("--epochs", type=int, default=120)
    ap.add_argument("--seed", type=int, default=SEED)
    ap.add_argument("--device", default="cuda" if torch.cuda.is_available() else "cpu")
    ap.add_argument("--resume-from", type=Path, help="resume the full-data locator from latest_checkpoint.pt")
    a = ap.parse_args()
    if a.epochs < 1:
        raise SystemExit("epochs must be positive")
    packets = read_packets(a.data)
    groups = graph_rows(packets)
    ids, prior = verify_against_prior_tensor(packets, groups)
    table_packets = [p for p in packets if p["kind"] == "transformation_entry" and
                     (p["provenance"].get("source_path", "").endswith("R12_catalogs\\isel\\bank.json") or
                      p["provenance"].get("source_bank") == "G4B16C/address_modes")]
    table_entries = [p["input"]["representations"][0]["data"] for p in table_packets]
    table_entries.sort(key=lambda e: e["id"])
    entry_by_id = {int(e["id"]): e for e in table_entries}
    if sorted(entry_by_id) != list(range(51)):
        raise SystemExit("expected all 51 stable phase table IDs")

    hashes = sorted(groups)
    train_hashes, val_hashes, val_group_names = split_groups(groups)
    seen_ids = sorted(set().union(*(groups[h]["ids"] for h in train_hashes)))
    x_np = np.stack([groups[h]["feature"] for h in hashes]).astype(np.float32)
    positive_np = np.asarray([groups[h]["positive"] for h in hashes], dtype=np.bool_)
    weights_np = np.asarray([groups[h]["weight"] for h in hashes], dtype=np.float32)
    train_mask = np.asarray([h in train_hashes for h in hashes], dtype=np.bool_)
    val_mask = np.asarray([h in val_hashes for h in hashes], dtype=np.bool_)
    observed_mask = np.asarray([groups[h]["observed"] for h in hashes], dtype=np.bool_)
    r11_mask = np.asarray([groups[h]["r11_function14"] for h in hashes], dtype=np.bool_)

    out = a.out.resolve(); out.mkdir(parents=True, exist_ok=True)
    device = torch.device(a.device)
    if device.type == "cuda" and not torch.cuda.is_available():
        raise SystemExit("CUDA requested but unavailable")
    if device.type == "cuda" and torch.cuda.mem_get_info(device)[0] < 128 * 1024 * 1024:
        raise SystemExit("less than 128 MiB free GPU memory; refusing to start locator training")
    torch.use_deterministic_algorithms(True)
    x = torch.as_tensor(x_np, device=device)
    positive = torch.as_tensor(positive_np, device=device)
    weights = torch.as_tensor(weights_np, device=device)

    # Archive the prior learned selector/checkpoints as a baseline, then make
    # the active bank contain exactly one learned locator and one deterministic
    # tensor selector.
    archive = out / "learned_selector_baseline"
    archive.mkdir(exist_ok=True)
    for name in ("selector.pt", "latest_checkpoint.pt", "validation_checkpoint.pt", "training_report.json"):
        old = out / name
        saved = archive / name
        if old.exists() and not saved.exists():
            shutil.copy2(old, saved)
        if name == "selector.pt" and old.exists():
            old.unlink()

    split_model, split_seconds = train_locator(x, positive, weights, hashes, train_hashes, a.epochs, a.seed, device,
                                               out / "validation_checkpoint.pt")
    with torch.no_grad():
        split_locator_metrics = metrics(split_model, x, positive_np, val_mask, device)
        split_train_metrics = metrics(split_model, x, positive_np, train_mask, device)
    observed_metrics = metrics(split_model, x, positive_np, val_mask & observed_mask, device)
    r11_metrics = metrics(split_model, x, positive_np, val_mask & r11_mask, device)

    # The exact selector is encoded from train-side teacher/pattern graphs only.
    # Validation graphs stay out even after the locator is refit for the saved
    # experimental bank.
    tensor_data = build_selector_tensors(groups, train_hashes, prior, seen_ids)
    np.savez_compressed(out / "selector_tensors.npz", **{k: v for k, v in tensor_data.items() if isinstance(v, np.ndarray)})
    graph_pattern_set = set(tensor_data["graph_hashes"].tolist())
    graph_match_hits = sum(h in graph_pattern_set for h in train_hashes if groups[h]["ids"])
    graph_train_positive = sum(bool(groups[h]["ids"]) for h in train_hashes)
    graph_val_positive = [h for h in val_hashes if groups[h]["ids"]]
    selector_val_hits = sum(h in graph_pattern_set for h in graph_val_positive)
    selector_val_false = sum(h in graph_pattern_set for h in val_hashes if not groups[h]["ids"])
    r11_val_positive = [h for h in val_hashes if groups[h]["r11_function14"] and groups[h]["ids"]]
    r11_selector_hits = sum(h in graph_pattern_set for h in r11_val_positive)

    # Train the saved locator on all available graph examples after validation.
    all_hashes = set(hashes)
    final_locator, final_seconds = train_locator(x, positive, weights, hashes, all_hashes, a.epochs, a.seed, device,
                                                 out / "latest_checkpoint.pt", a.resume_from)
    torch.save({"schema": "isel-unified-bank-v1", "phase": "isel", "network": "locator", "feature_dim": FEATURE_DIM,
                "hidden_dim": HIDDEN, "seed": a.seed, "epochs": a.epochs,
                "state_dict": {k: v.detach().cpu() for k, v in final_locator.state_dict().items()}}, out / "locator.pt")
    (out / "selector_id_map.json").write_text(json.dumps({"selector_ids": seen_ids, "encoding": "stable phase IDs in exact tensor selector table"}, indent=2) + "\n", encoding="utf-8")

    lookup = []
    for phase_id, entry in entry_by_id.items():
        payload, origin = entry.get("payload", {}), entry.get("origin", {})
        if phase_id in seen_ids:
            status = "selectable_by_train_side_exact_tensor_pattern"
        elif phase_id in ids:
            status = "heldout_only_no_train_side_selector_pattern"
        else:
            status = "retained_but_unselectable_missing_training_data_or_adapter"
        lookup.append({
            "phase_id": phase_id,
            "selector_slot": seen_ids.index(phase_id) if phase_id in seen_ids else None,
            "source_namespace": origin.get("namespace"),
            "source_local_id": origin.get("local_id"),
            "status": status,
            "parameter_schema": payload.get("recipe", {}).get("parameters", {"encoding": "preserved_teacher_recipe; no normalized parameter schema supplied"}),
            "legality_contract": payload.get("recipe", {}).get("guards", payload.get("proof_contract", {"status": "preserved_native_contract_only", "source_state": entry.get("state")})),
            "teacher_entry": entry,
        })
    lookup_doc = {"schema": "isel-transformation-lookup-v1", "phase": "isel", "selector_ids": seen_ids, "entries": lookup}
    (out / "transformation_lookup.json").write_text(json.dumps(lookup_doc, sort_keys=True, indent=2) + "\n", encoding="utf-8")

    with np.load(out / "selector_tensors.npz", allow_pickle=False) as z:
        selector_hash = hashlib.sha256((out / "selector_tensors.npz").read_bytes()).hexdigest()
    locator_hash = hashlib.sha256((out / "locator.pt").read_bytes()).hexdigest()
    report = {
        "schema": "isel-unified-bank-v1", "phase": "isel", "bank_count": 1,
        "learned_network_count": 1, "deterministic_selector_count": 1,
        "source_dataset_sha256": hashlib.sha256(a.data.read_bytes()).hexdigest(),
        "feature_dim": FEATURE_DIM, "hidden_dim": HIDDEN, "seed": a.seed, "epochs": a.epochs, "device": str(device),
        "source_examples": {"unique_graphs": len(hashes), "positives": int(positive_np.sum()), "negative_candidates": int((~positive_np).sum()),
                            "lookup_entries": len(lookup), "all_phase_ids_with_examples": ids, "train_side_selector_ids": seen_ids,
                            "heldout_only_ids": sorted(set(ids) - set(seen_ids)), "unselectable_ids": sorted(set(entry_by_id) - set(ids))},
        "r11_native_fixture": {"live_candidate_rows": sum(p["packet_id"].startswith("R11-fixture:") for p in packets),
                               "positive_rows": sum(p["packet_id"].startswith("R11-fixture:") and p["target"]["status"] == "transformation" for p in packets),
                               "function14_validation_positive_graphs": len(r11_val_positive)},
        "split": {"method": "function/group SHA-256 holdout; graph hashes atomic; native:14 forced held out",
                  "validation_percent_target": 20, "validation_percent_actual": round(100 * float(val_mask.mean()), 2),
                  "validation_group_count": len(val_group_names), "train_graphs": int(train_mask.sum()), "validation_graphs": int(val_mask.sum()),
                  "train_selector_ids_seen": seen_ids, "independent_source_program_holdout": False},
        "locator_validation_metrics": split_locator_metrics,
        "locator_training_metrics": split_train_metrics,
        "observed_locator_validation_metrics": observed_metrics,
        "R11_function14_locator_validation_metrics": r11_metrics,
        "deterministic_selector": {
            "kind": "exact_tensor_lookup_no_neural_head_no_legacy_fallback",
            "graph_patterns": int(tensor_data["graph_pattern_count"]),
            "feature_tensor_patterns": int(tensor_data["feature_pattern_count"]),
            "feature_tensor_conflicts_excluded": len(tensor_data["feature_conflicts_excluded"]),
            "training_positive_graphs": int(graph_train_positive),
            "training_exact_hits": int(graph_match_hits),
            "validation_positive_graphs": len(graph_val_positive),
            "validation_exact_hits": int(selector_val_hits),
            "validation_negative_proposals": int(selector_val_false),
            "R11_function14_positive_graphs": len(r11_val_positive),
            "R11_function14_exact_hits": int(r11_selector_hits),
        },
        "training_seconds": {"split_locator": split_seconds, "full_data_locator_refit": final_seconds},
        "correctness_scope": "proposal matching only; no native transformation execution, legality transaction qualification, compiler parity, or production promotion",
        "reproduction": "python optimization_training/isel_unified/build_dataset.py; python optimization_training/isel_unified/train_deterministic_bank.py --epochs 120 --seed 43117 --device cuda",
        "artifacts": {"locator_sha256": locator_hash, "selector_tensors_sha256": selector_hash},
    }
    (out / "training_report.json").write_text(json.dumps(report, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    config = {"data": str(a.data.resolve()), "out": str(out), "epochs": a.epochs, "seed": a.seed, "device": str(device),
              "resume_from": str(a.resume_from.resolve()) if a.resume_from else None, "feature_dim": FEATURE_DIM, "hidden_dim": HIDDEN,
              "locator_learning_rate": 0.003, "locator_batch_size": 64, "selector": "exact packet graph/feature tensor lookup; train-side patterns only",
              "split": "group_sha256_mod_100_lt_20 plus forced native:14 holdout"}
    (out / "training_config.json").write_text(json.dumps(config, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    bank_manifest = {
        "schema": "isel-unified-bank-v1", "phase": "isel", "bank_count": 1,
        "learned_network_count": 1,
        "locator": {"file": "locator.pt", "sha256": locator_hash},
        "selector": {"kind": "deterministic_exact_tensor_lookup", "file": "selector_tensors.npz", "sha256": selector_hash,
                     "graph_patterns": int(tensor_data["graph_pattern_count"]), "feature_tensor_patterns": int(tensor_data["feature_pattern_count"]),
                     "selector_ids": seen_ids},
        "selector_id_map": "selector_id_map.json",
        "transformation_lookup": {"file": "transformation_lookup.json", "entry_count": len(lookup)},
        "source_dataset_sha256": report["source_dataset_sha256"], "production_ready": False,
    }
    (out / "bank.json").write_text(json.dumps(bank_manifest, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"out": str(out), "bank_count": 1, "learned_network_count": 1,
                      "deterministic_selector_patterns": tensor_data["graph_pattern_count"], "selector_ids": seen_ids,
                      "locator_validation": split_locator_metrics,
                      "selector_validation_hits": f"{selector_val_hits}/{len(graph_val_positive)}",
                      "lookup_entries": len(lookup), "device": str(device)}, indent=2))


if __name__ == "__main__":
    main()
