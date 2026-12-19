"""Historical learned-selector baseline trainer; not the active unified bank."""
from __future__ import annotations

import argparse
import hashlib
import json
import random
import time
from collections import Counter, defaultdict
from pathlib import Path

import numpy as np
import torch
from torch import nn


ROOT = Path(__file__).resolve().parents[2]
DEFAULT_DATA = ROOT / "optimization_training/isel_unified/dataset.jsonl"
DEFAULT_OUT = ROOT / "optimization_training/isel_unified/learned_selector_experiment"
SEED = 43117
FEATURE_DIM = 1024
HIDDEN = 128


def canonical(x):
    return json.dumps(x, sort_keys=True, separators=(",", ":"))


def sha(x):
    return hashlib.sha256(canonical(x).encode()).hexdigest()


def pack_graph(g):
    """The v1 graph encoder; raw graph and source payload remain in packets."""
    a = np.zeros(FEATURE_DIM, np.float32)
    nodes = g["nodes"]
    root = int(g["anchor"])
    incoming = defaultdict(list)

    def token(*values, weight=1.0):
        digest = hashlib.blake2b(canonical(values).encode(), digest_size=8, person=b"NCCgraph").digest()
        index = int.from_bytes(digest[:4], "little") % FEATURE_DIM
        a[index] += weight if digest[4] & 1 else -weight

    token("abi", g.get("abi", "unknown"))
    token("substage", g.get("substage", "unknown"))
    token("size", len(nodes))
    token("root", nodes[root]["op"], nodes[root]["width"], weight=2)
    for i, node in enumerate(nodes):
        op, width = node["op"], int(node["width"])
        is_root = i == root
        token("node", op, width, is_root)
        token("position", i, op, width)
        for key, value in node.get("attrs", {}).items():
            token("attr", op, key, value, is_root)
            token("positionattr", i, key, value)
            if key == "value" and isinstance(value, int):
                for byte in range(8):
                    token("constant-byte", i, byte, (value >> (8 * byte)) & 255)
    for src, dst, kind, port in g.get("edges", []):
        incoming[dst].append((src, kind, port))
        token("edge", nodes[src]["op"], nodes[dst]["op"], kind, port, src == root, dst == root)
        token("edge-position", src, dst, kind, port)

    def paths(node, sequence, depth):
        if depth == 0:
            return
        for parent, kind, port in incoming[node]:
            path = sequence + ((kind, port, nodes[parent]["op"], nodes[parent]["width"]),)
            token("rootpath", path, weight=2)
            paths(parent, path, depth - 1)

    paths(root, (), 2)
    return a / max(1.0, float(np.linalg.norm(a))) * 8.0


def read_packets(path):
    packets = [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines() if line.strip()]
    if not packets or any(p.get("schema") != "isel-training-packet-v1" for p in packets):
        raise ValueError("input is not an isel-training-packet-v1 dataset")
    return packets


def graph_rows(packets):
    groups = {}
    for packet in packets:
        if packet["kind"] != "graph_example":
            continue
        graph = packet["input"].get("graph_view")
        if graph is None:
            continue
        graph_hash = sha(graph)
        source_row = packet["input"]["representations"][0]["data"]
        entry = groups.setdefault(graph_hash, {"graph": graph, "ids": set(), "group_keys": set(), "weights": [], "sources": set(), "negative": False, "observed": False, "r11_function14": False})
        if entry["graph"] != graph:
            raise ValueError("canonical graph hash collision")
        source = packet["provenance"].get("source_bank") or "unknown"
        entry["sources"].add(source)
        entry["observed"] = entry["observed"] or packet["packet_id"].startswith("training.jsonl:") or packet["packet_id"].startswith("R11-fixture:")
        entry["r11_function14"] = entry["r11_function14"] or (packet["packet_id"].startswith("R11-fixture:") and int(source_row.get("function_id", -1)) == 14)
        key = str(source_row.get("group") or source_row.get("provenance", {}).get("symbol") or "unknown")
        entry["group_keys"].add(key)
        if packet["target"]["status"] == "negative_candidate":
            entry["negative"] = True
            entry["weights"].append(0.5)
        elif packet["target"]["status"] == "pattern":
            ids = packet["target"].get("transformation_ids", [])
            entry["ids"].update(int(v["phase_id"]) for v in ids if v.get("phase_id") is not None)
            entry["weights"].append(0.4)
        elif packet["target"]["status"] == "transformation":
            ids = packet["target"].get("transformation_ids", [])
            entry["ids"].update(int(v["phase_id"]) for v in ids if v.get("phase_id") is not None)
            entry["weights"].append(1.0)
    for key, entry in groups.items():
        if entry["ids"] and entry["negative"]:
            raise ValueError(f"graph {key} has conflicting positive and negative supervision")
        entry["positive"] = bool(entry["ids"])
        entry["weight"] = max(entry["weights"], default=1.0)
        entry["feature"] = pack_graph(entry["graph"])
        if not entry["group_keys"]:
            entry["group_keys"].add("unknown")
    return groups


def verify_against_prior_tensor(packets, groups):
    prior = {p["input"]["representations"][1]["data"]: p for p in packets if p["kind"] == "model_tensor_example"}
    if len(prior) != 300:
        raise ValueError(f"expected 300 preserved prior model rows, got {len(prior)}")
    if not set(prior) <= set(groups):
        raise ValueError(f"some preserved model rows lack graph examples: graph={len(groups)} tensor={len(prior)}")
    ids = sorted(set().union(*(row["ids"] for row in groups.values())))
    ids_by_row = {h: {int(x["phase_id"]) for x in p["target"]["transformation_ids"]} for h, p in prior.items()}
    for graph_hash, previous_packet in prior.items():
        group = groups[graph_hash]
        expected = ids_by_row[graph_hash]
        if group["ids"] != expected or group["positive"] != bool(expected):
            raise ValueError(f"packet labels do not match previous unified target for graph {graph_hash}")
        prior_feature = np.asarray(previous_packet["input"]["representations"][0]["data"], dtype=np.float32)
        if not np.array_equal(group["feature"], prior_feature):
            delta = float(np.max(np.abs(group["feature"] - prior_feature)))
            raise ValueError(f"graph encoder differs from preserved tensor for {graph_hash}: max delta={delta}")
    return ids, prior


def split_groups(groups, validation_percent=20):
    """Keep functions together; synthetic prototype pool is split by graph hash."""
    row_groups = {
        h: {f"prototype:{h}" if k == "prototype" else k for k in row["group_keys"]}
        for h, row in groups.items()
    }
    all_keys = sorted({k for values in row_groups.values() for k in values})
    val_groups = {k for k in all_keys if k == "native:14" or int(hashlib.sha256(k.encode()).hexdigest()[:8], 16) % 100 < validation_percent}
    validation = {h for h, keys in row_groups.items() if keys & val_groups}
    train = set(groups) - validation
    if not validation or not train:
        raise ValueError("group split yielded an empty train or validation split")
    return train, validation, sorted(val_groups)


def new_model(outputs):
    return nn.Sequential(nn.Linear(FEATURE_DIM, HIDDEN), nn.ReLU(), nn.Linear(HIDDEN, outputs))


def metrics(locator, selector, x, positive, target_sets, mask, ids, device):
    with torch.no_grad():
        m = torch.as_tensor(mask, dtype=torch.bool, device=device)
        loc = locator(x).flatten() > 0
        pred = selector(x).argmax(1)
        hit = torch.tensor([int(ids[pred_i]) in target_sets[i] for i, pred_i in enumerate(pred.cpu().tolist())], device=device)
        pos = torch.as_tensor(positive, dtype=torch.bool, device=device)
        p = m & pos
        n = m & ~pos
        return {
            "examples": int(m.sum()),
            "positive": int(p.sum()),
            "negative_candidates": int(n.sum()),
            "locator_recall": float((loc & p).sum().item() / max(1, int(p.sum()))),
            "locator_false_positive_rate": float((loc & n).sum().item() / max(1, int(n.sum()))),
            "selector_hit_rate_on_positive": float((hit & p).sum().item() / max(1, int(p.sum()))),
            "joint_hit_rate_on_positive": float((loc & hit & p).sum().item() / max(1, int(p.sum()))),
        }


def family_metrics(locator, selector, x, target_sets, mask, ids, family_by_id, device):
    result = {}
    with torch.no_grad():
        pred_slots = selector(x).argmax(1).cpu().tolist()
        loc = (locator(x).flatten() > 0).cpu().tolist()
    for family in sorted(set(family_by_id.values())):
        examples = [i for i, targets in enumerate(target_sets) if mask[i] and any(family_by_id.get(t) == family for t in targets)]
        hits = [i for i in examples if ids[pred_slots[i]] in target_sets[i] and family_by_id.get(ids[pred_slots[i]]) == family]
        result[family] = {
            "positive_examples": len(examples),
            "selector_hit_rate": len(hits) / max(1, len(examples)),
            "joint_hit_rate": sum(bool(loc[i]) for i in hits) / max(1, len(examples)),
        }
    return result


def fit_pair(x, positive, targets, ids, weights, rows, epochs, seed, device, out, checkpoint_prefix, resume_from=None):
    torch.manual_seed(seed)
    np.random.seed(seed)
    random.seed(seed)
    locator, selector = new_model(1).to(device), new_model(len(ids)).to(device)
    opt_loc = torch.optim.AdamW(locator.parameters(), lr=0.003)
    opt_sel = torch.optim.AdamW(selector.parameters(), lr=0.003)
    train_idx = torch.tensor([i for i, h in enumerate(rows) if h in rows.train_hashes], dtype=torch.long, device=device)
    pos_idx = torch.tensor([i for i, h in enumerate(rows) if h in rows.train_hashes and positive[i]], dtype=torch.long, device=device)
    pos_weight = torch.tensor(max(0.1, float((~positive[train_idx.cpu().numpy()]).sum() / max(1, positive[train_idx.cpu().numpy()].sum()))), dtype=torch.float32, device=device)
    split_hash = hashlib.sha256("\n".join(sorted(rows.train_hashes)).encode()).hexdigest()
    start_epoch = 0
    if resume_from is not None:
        saved = torch.load(resume_from, map_location="cpu", weights_only=False)
        if saved.get("seed") != seed or saved.get("train_hashes_sha256") != split_hash:
            raise ValueError("resume checkpoint seed or training split does not match this run")
        locator.load_state_dict(saved["locator"])
        selector.load_state_dict(saved["selector"])
        opt_loc.load_state_dict(saved["optimizer_locator"])
        opt_sel.load_state_dict(saved["optimizer_selector"])
        start_epoch = int(saved["epoch"])
    start = time.time()
    for epoch in range(start_epoch + 1, epochs + 1):
        locator.train(); selector.train()
        for batch in train_idx[torch.randperm(len(train_idx), device=device)].split(64):
            opt_loc.zero_grad(set_to_none=True)
            loss = nn.functional.binary_cross_entropy_with_logits(locator(x[batch]).flatten(), positive[batch].float(), pos_weight=pos_weight, reduction="none")
            (loss * weights[batch]).mean().backward(); opt_loc.step()
        for batch in pos_idx[torch.randperm(len(pos_idx), device=device)].split(64):
            opt_sel.zero_grad(set_to_none=True)
            logp = nn.functional.log_softmax(selector(x[batch]), dim=-1)
            label_mask = targets[batch]
            loss = -torch.logsumexp(logp.masked_fill(~label_mask, -torch.inf), dim=1)
            (loss * weights[batch]).mean().backward(); opt_sel.step()
        if epoch % 10 == 0 or epoch == epochs:
            torch.save({"epoch": epoch, "seed": seed, "train_hashes_sha256": split_hash, "locator": locator.state_dict(), "selector": selector.state_dict(), "optimizer_locator": opt_loc.state_dict(), "optimizer_selector": opt_sel.state_dict()}, out / f"{checkpoint_prefix}.pt")
    if epochs % 10:
        torch.save({"epoch": epochs, "seed": seed, "train_hashes_sha256": split_hash, "locator": locator.state_dict(), "selector": selector.state_dict(), "optimizer_locator": opt_loc.state_dict(), "optimizer_selector": opt_sel.state_dict()}, out / f"{checkpoint_prefix}.pt")
    return locator, selector, round(time.time() - start, 3)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", type=Path, default=DEFAULT_DATA)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    ap.add_argument("--epochs", type=int, default=120)
    ap.add_argument("--seed", type=int, default=SEED)
    ap.add_argument("--device", default="cuda" if torch.cuda.is_available() else "cpu")
    ap.add_argument("--resume-from", type=Path, help="resume the full-data fit from latest_checkpoint.pt")
    a = ap.parse_args()
    if a.epochs < 1:
        raise SystemExit("epochs must be positive")
    packets = read_packets(a.data)
    groups = graph_rows(packets)
    ids, prior = verify_against_prior_tensor(packets, groups)
    table_packets = [p for p in packets if p["kind"] == "transformation_entry" and
                     (p["provenance"].get("source_path", "").endswith("R12_catalogs\\isel\\bank.json") or
                      p["provenance"].get("source_bank") == "G4B16C/address_modes")]
    if not table_packets:
        raise SystemExit("phase lookup entries are missing from packet dataset")
    table_entries = [p["input"]["representations"][0]["data"] for p in table_packets]
    table_entries.sort(key=lambda e: e["id"])
    entry_by_id = {int(e["id"]): e for e in table_entries}
    if sorted(entry_by_id) != list(range(51)):
        raise SystemExit("expected all 51 stable phase table IDs, including G4B16C address folding")
    if not set(ids) <= set(entry_by_id):
        raise SystemExit("training target is missing a transformation lookup entry")

    hashes = sorted(groups)
    train_hashes, val_hashes, val_group_names = split_groups(groups)
    x_np = np.stack([groups[h]["feature"] for h in hashes]).astype(np.float32)
    positive_np = np.asarray([groups[h]["positive"] for h in hashes], dtype=np.bool_)
    target_sets = [groups[h]["ids"] for h in hashes]
    index = {phase_id: j for j, phase_id in enumerate(ids)}
    target_np = np.zeros((len(hashes), len(ids)), dtype=np.bool_)
    for i, target_set in enumerate(target_sets):
        for phase_id in target_set:
            target_np[i, index[phase_id]] = True
    weights_np = np.asarray([groups[h]["weight"] for h in hashes], dtype=np.float32)
    train_mask = np.asarray([h in train_hashes for h in hashes], dtype=np.bool_)
    val_mask = np.asarray([h in val_hashes for h in hashes], dtype=np.bool_)
    observed_mask = np.asarray([groups[h]["observed"] for h in hashes], dtype=np.bool_)
    r11_function14_mask = np.asarray([groups[h]["r11_function14"] for h in hashes], dtype=np.bool_)
    out = a.out.resolve(); out.mkdir(parents=True, exist_ok=True)
    device = torch.device(a.device)
    if device.type == "cuda" and not torch.cuda.is_available():
        raise SystemExit("CUDA requested but unavailable")
    if device.type == "cuda":
        free, total_mem = torch.cuda.mem_get_info(device)
        if free < 128 * 1024 * 1024:
            raise SystemExit("less than 128 MiB free GPU memory; refusing to start training")
    torch.use_deterministic_algorithms(True)
    x = torch.as_tensor(x_np, device=device)
    positive = torch.as_tensor(positive_np, device=device)
    targets = torch.as_tensor(target_np, device=device)
    weights = torch.as_tensor(weights_np, device=device)

    # Use an array with stable graph order for split indices.
    class SplitRows(list):
        pass
    ordered_hashes = hashes
    rows = SplitRows(ordered_hashes); rows.train_hashes = train_hashes
    # Fit on group-held-out training examples, retain checkpoint for resume,
    # and measure validation before fitting the deliverable pair on all data.
    eval_loc, eval_sel, eval_seconds = fit_pair(x, positive, targets, ids, weights, rows, a.epochs, a.seed, device, out, "validation_checkpoint")
    val_metrics = metrics(eval_loc, eval_sel, x, positive, target_sets, val_mask, ids, device)
    train_metrics = metrics(eval_loc, eval_sel, x, positive, target_sets, train_mask, ids, device)
    seen_ids = sorted(set().union(*(groups[h]["ids"] for h in train_hashes)))
    family_by_id = {int(entry["id"]): entry.get("origin", {}).get("namespace", "unknown") for entry in table_entries}
    val_family_metrics = family_metrics(eval_loc, eval_sel, x, target_sets, val_mask, ids, family_by_id, device)
    observed_val_metrics = metrics(eval_loc, eval_sel, x, positive, target_sets, val_mask & observed_mask, ids, device)
    r11_function14_metrics = metrics(eval_loc, eval_sel, x, positive, target_sets, val_mask & r11_function14_mask, ids, device)

    class AllRows(list):
        pass
    all_rows = AllRows(ordered_hashes); all_rows.train_hashes = set(ordered_hashes)
    final_loc, final_sel, fit_seconds = fit_pair(x, positive, targets, ids, weights, all_rows, a.epochs, a.seed, device, out, "latest_checkpoint", a.resume_from)
    all_mask = np.ones(len(hashes), dtype=np.bool_)
    final_metrics = metrics(final_loc, final_sel, x, positive, target_sets, all_mask, ids, device)

    # ID lookup preserves the complete teacher payload and exact contracts.
    lookup = []
    for phase_id, entry in entry_by_id.items():
        payload = entry.get("payload", {})
        origin = entry.get("origin", {})
        trained = phase_id in ids
        lookup.append({
            "phase_id": phase_id,
            "selector_slot": index[phase_id] if trained else None,
            "source_namespace": origin.get("namespace"),
            "source_local_id": origin.get("local_id"),
            "status": "trained_lookup_entry" if trained else "retained_but_unselectable_missing_adapter_or_training_data",
            "parameter_schema": payload.get("recipe", {}).get("parameters", {"encoding": "preserved_teacher_recipe; no normalized parameter schema supplied"}),
            "legality_contract": payload.get("recipe", {}).get("guards", payload.get("proof_contract", {"status": "preserved_native_contract_only", "source_state": entry.get("state")})),
            "teacher_entry": entry,
        })
    lookup_doc = {"schema": "isel-transformation-lookup-v1", "phase": "isel", "selector_ids": ids, "entries": lookup}
    (out / "transformation_lookup.json").write_text(json.dumps(lookup_doc, sort_keys=True, indent=2) + "\n", encoding="utf-8")

    common_meta = {"schema": "isel-unified-bank-v1", "phase": "isel", "feature_schema": "isel-training-packet-v1", "feature_encoder": "phase-graph-pack-v1-1024", "feature_dim": FEATURE_DIM, "hidden_dim": HIDDEN, "seed": a.seed, "epochs": a.epochs, "device": str(device), "selector_ids": ids, "lookup_path": "transformation_lookup.json", "production_ready": False}
    torch.save({**common_meta, "network": "locator", "state_dict": {k: v.detach().cpu() for k, v in final_loc.state_dict().items()}}, out / "locator.pt")
    torch.save({**common_meta, "network": "selector", "state_dict": {k: v.detach().cpu() for k, v in final_sel.state_dict().items()}}, out / "selector.pt")
    with (out / "selector_id_map.json").open("w", encoding="utf-8") as f:
        json.dump({"selector_slot_to_phase_id": ids}, f, indent=2); f.write("\n")
    report = {
        **common_meta,
        "source_dataset_sha256": hashlib.sha256(a.data.read_bytes()).hexdigest(),
        "source_examples": {"unique_graphs": len(hashes), "positives": int(positive_np.sum()), "negative_candidates": int((~positive_np).sum()), "lookup_entries": len(lookup), "trained_selector_ids": len(ids), "unselectable_ids": sorted(set(entry_by_id) - set(ids))},
        "r11_native_fixture": {"live_candidate_rows": sum(p["packet_id"].startswith("R11-fixture:") for p in packets),
                               "positive_rows": sum(p["packet_id"].startswith("R11-fixture:") and p["target"]["status"] == "transformation" for p in packets),
                               "negative_candidates": sum(p["packet_id"].startswith("R11-fixture:") and p["target"]["status"] == "negative_candidate" for p in packets),
                               "heldout_function_14_rows": sum(p["packet_id"].startswith("R11-fixture:") and p["input"]["representations"][0]["data"]["function_id"] == 14 for p in packets),
                               "heldout_function_14_positive": sum(p["packet_id"].startswith("R11-fixture:") and p["input"]["representations"][0]["data"]["function_id"] == 14 and p["target"]["status"] == "transformation" for p in packets)},
        "split": {"method": "function/group SHA-256 holdout; graph hashes atomic; native:14 forced held out", "validation_percent_target": 20, "validation_percent_actual": round(100 * float(val_mask.mean()), 2), "forced_validation_groups": ["native:14"], "validation_group_count": len(val_group_names), "validation_groups": val_group_names, "train_graphs": int(train_mask.sum()), "validation_graphs": int(val_mask.sum()), "train_selector_ids_seen": seen_ids, "validation_ids_without_train_examples": sorted({i for h in val_hashes for i in groups[h]["ids"]} - set(seen_ids)), "independent_source_program_holdout": False},
        "validation_metrics_before_full_data_refit": val_metrics,
        "validation_by_transformation_family": val_family_metrics,
        "observed_teacher_validation_metrics": observed_val_metrics,
        "original_R11_function14_holdout_metrics": r11_function14_metrics,
        "training_metrics_before_full_data_refit": train_metrics,
        "full_data_fit_metrics": final_metrics,
        "training_seconds": {"split_model": eval_seconds, "full_data_refit": fit_seconds},
        "correctness_scope": "offline learned proposal only; no native rewrite execution, legality transaction qualification, compiler parity, or production promotion",
        "provenance_weights": {"teacher_observation": 1.0, "frozen_pattern": 0.4, "negative_candidate": 0.5},
        "resume": "python optimization_training/isel_unified/train_bank.py --epochs N --seed 43117 --device cuda --resume-from optimization_training/isel_unified/experimental_bank/latest_checkpoint.pt",
    }
    (out / "training_report.json").write_text(json.dumps(report, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    (out / "training_config.json").write_text(json.dumps({"data": str(a.data.resolve()), "out": str(out), "epochs": a.epochs, "seed": a.seed, "device": str(device), "resume_from": str(a.resume_from.resolve()) if a.resume_from else None, "feature_dim": FEATURE_DIM, "hidden_dim": HIDDEN, "learning_rate": 0.003, "batch_size": 64, "split": "group_sha256_mod_100_lt_20", "source_weighting": report["provenance_weights"]}, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    def file_sha(path):
        return hashlib.sha256(path.read_bytes()).hexdigest()
    bank_manifest = {
        "schema": "isel-unified-bank-v1",
        "phase": "isel",
        "bank_count": 1,
        "learned_network_count": 2,
        "locator": {"file": "locator.pt", "sha256": file_sha(out / "locator.pt")},
        "selector": {"file": "selector.pt", "sha256": file_sha(out / "selector.pt"), "output_count": len(ids)},
        "selector_id_map": "selector_id_map.json",
        "transformation_lookup": {"file": "transformation_lookup.json", "entry_count": len(lookup)},
        "source_dataset_sha256": report["source_dataset_sha256"],
        "production_ready": False,
    }
    (out / "bank.json").write_text(json.dumps(bank_manifest, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"out": str(out), "unique_graphs": len(hashes), "trained_selector_ids": len(ids), "validation": val_metrics, "full_data_fit": final_metrics, "lookup_entries": len(lookup), "device": str(device)}, indent=2))


if __name__ == "__main__":
    main()
