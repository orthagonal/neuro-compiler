"""Build a lossless, source-auditable common ISEL dataset overlay.

This packages existing data. It does not alter production banks or weights.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from collections import Counter
from pathlib import Path

import numpy as np


ROOT = Path(__file__).resolve().parents[2]
PACKET_SCHEMA = "isel-training-packet-v1"


def canonical(value) -> str:
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def sha_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha_file(path: Path) -> str:
    return sha_bytes(path.read_bytes())


def read_json(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


def read_jsonl(path: Path):
    return [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines() if line.strip()]


def write_json(path: Path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, sort_keys=True, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def write_jsonl(path: Path, values):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("".join(canonical(value) + "\n" for value in values), encoding="utf-8")


def pkt(kind, packet_id, source_path, source_hash, source_bank=None, source_row=None, teacher_record_id=None,
        representations=None, graph_view=None, status="unknown", transformation_ids=None, targets=None, extra=None):
    result = {
        "schema": PACKET_SCHEMA,
        "packet_id": packet_id,
        "kind": kind,
        "provenance": {
            "source_path": source_path,
            "source_sha256": source_hash,
            "source_bank": source_bank,
            "source_row": source_row,
            "teacher_record_id": teacher_record_id,
        },
        "input": {"representations": representations or [], "graph_view": graph_view},
        "target": {
            "status": status,
            "transformation_ids": transformation_ids or [],
            "representations": targets or [],
        },
    }
    if extra:
        result.update(extra)
    return result


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=ROOT / "optimization_training/isel_unified")
    a = ap.parse_args()
    out = a.out.resolve()
    current = ROOT / "optimization_training/banks/isel"
    raw = ROOT / "optimization_training/banks/legacy/R12_catalogs/isel"
    legacy = ROOT / "optimization_training/banks/legacy/isel"
    packets = []
    coverage = {}

    # Preserve all source teacher observations, including the four rows that
    # the previous graph adapter could not translate.
    raw_bank_path = raw / "bank.json"
    raw_bank = read_json(raw_bank_path)
    raw_rows_path = raw / "training.jsonl"
    raw_rows = read_jsonl(raw_rows_path)
    converted_path = current / "training.jsonl"
    converted = read_jsonl(converted_path)
    converted_by_record = {(x.get("provenance", {}).get("record_id"), x["selector_id"]): x for x in converted}
    raw_bank_hash = sha_file(raw_bank_path)
    raw_rows_hash = sha_file(raw_rows_path)
    conversion_reason = {}
    for i, row in enumerate(raw_rows):
        sid = row["selector_id"]
        entry = raw_bank["entries"][sid]
        recid = row.get("record_id") or row.get("legacy", {}).get("record_id")
        common = converted_by_record.get((recid, sid))
        recipe = entry.get("payload", {}).get("recipe", {})
        reps = [
            {"role": "source", "format": "complete_r12_teacher_row_json", "data": row},
            {"role": "transformation_recipe", "format": "complete_transformation_table_entry_json", "data": entry},
        ]
        if recipe:
            reps.append({"role": "source", "format": "teacher_recipe_source_payload", "data": recipe.get("source")})
            if "destination" in recipe:
                reps.append({"role": "context", "format": "teacher_recipe_destination_payload", "data": recipe["destination"]})
        # The full raw teacher payload above remains authoritative. The graph is
        # an optional derived view; failed translations are represented as
        # typed opaque payloads rather than discarded or guessed.
        graph = common.get("graph") if common else None
        if common:
            status = "transformation"
            conversion_reason[str(i)] = "translated_to_shared_graph"
        else:
            status = "deferred"
            conversion_reason[str(i)] = "retained_raw_no_shared_graph_adapter"
            opaque = {"domain": "opaque_teacher_recipe", "source_format": "complete_r12_teacher_row_json", "source_row": i, "recipe_encoding": recipe.get("encoding")}
            graph = {"schema": "typed-graph-view-v1", "abi": row.get("legacy", {}).get("abi", "unknown"), "substage": "unknown", "anchor": 0, "nodes": [{"id": 0, "kind": "opaque_source_payload", "width": 0, "attrs": opaque}], "edges": []}
        source = row.get("source", "unknown")
        origin = entry.get("origin", {})
        packets.append(pkt(
            "teacher_observation", f"teacher:{i:04d}:{source}:{sid}", str(raw_rows_path.relative_to(ROOT)), raw_rows_hash,
            source, i, recid, reps, graph, status,
            [{"namespace": origin.get("namespace", source), "local_id": origin.get("local_id", sid), "phase_id": sid}],
            [{"role": "teacher_label", "format": "teacher_proof_and_scope", "data": row.get("legacy", {}).get("proof", {})},
             {"role": "legality", "format": "conversion_eligibility", "data": {"eligible_for_phase_training": row.get("eligible_for_phase_training"), "feature_contract": row.get("feature_contract"), "adapter_available": common is not None}}],
            {"source_bank_entry_sha256": sha_bytes(canonical(entry).encode()), "teacher_row_sha256": sha_bytes(canonical(row).encode()), "scope": row.get("legacy", {}).get("scope")}
        ))
    coverage["source_teacher_observations"] = {"path": str(raw_rows_path.relative_to(ROOT)), "sha256": raw_rows_hash, "count": len(raw_rows), "translated": len(converted), "retained_as_opaque": len(raw_rows) - len(converted)}
    if len(raw_rows) != 107 or len(converted) != 103:
        raise SystemExit(f"unexpected source/conversion counts: {len(raw_rows)} raw, {len(converted)} translated")

    # Include graph examples, prototypes, and negative/no-change candidates as
    # first-class examples with their exact source record and label semantics.
    graph_files = [
        ("training.jsonl", "graph_example", "transformation"),
        ("historical_patterns.jsonl", "graph_example", "pattern"),
        ("negative_candidates.jsonl", "graph_example", "negative_candidate"),
    ]
    graph_totals = Counter()
    for filename, kind, status in graph_files:
        path = current / filename
        rows = read_jsonl(path)
        file_hash = sha_file(path)
        for i, row in enumerate(rows):
            sid = row.get("selector_id")
            ids = []
            if sid is not None:
                ids = [{"namespace": row.get("source", "unknown"), "local_id": sid, "phase_id": sid}]
            packets.append(pkt(
                kind, f"{filename}:{i:05d}", str(path.relative_to(ROOT)), file_hash,
                row.get("source"), i, row.get("provenance", {}).get("record_id"),
                [{"role": "source", "format": "complete_existing_graph_example_json", "data": row}],
                row.get("graph"), status, ids,
                [{"role": "teacher_label" if sid is not None else "legality", "format": "existing_dataset_label", "data": dict({k: row.get(k) for k in ("selector_id", "scope", "group", "source")}, semantic_no_change_proved=False if sid is None else None)}],
                {"example_sha256": sha_bytes(canonical(row).encode())}
            ))
            graph_totals[filename] += 1
    coverage["graph_examples"] = dict(graph_totals)

    # Preserve the exact model input and the full multi-label output for every
    # row of the prior 1,024-wide learned experiment.
    features_path = current / "training_features.npz"
    features_hash = sha_file(features_path)
    with np.load(features_path, allow_pickle=False) as archive:
        x = archive["features"]
        positive = archive["positive"].astype(bool)
        packed = archive["selector_targets"]
        ids = archive["selector_ids"].astype(np.int64)
        targets = np.unpackbits(packed, axis=1)[:, :len(ids)].astype(bool)
        holdout = archive["holdout"].astype(bool)
        graph_hashes = archive["graph_sha256"]
        if len(x) != 300 or x.shape[1] != 1024 or not np.array_equal(positive, targets.any(axis=1)):
            raise SystemExit("prior feature tensor shape or locator/selector labels are inconsistent")
        for i in range(len(x)):
            chosen = [int(ids[j]) for j in np.flatnonzero(targets[i])]
            packets.append(pkt(
                "model_tensor_example", f"previous_model_row:{i:05d}", str(features_path.relative_to(ROOT)), features_hash,
                "unified_phase_graph_v1", i, None,
                [{"role": "feature_tensor", "format": "float32_1024_source_graph_hash_features", "shape": [1024], "dtype": "float32", "data": x[i].astype(np.float32).tolist()},
                 {"role": "source", "format": "source_graph_sha256", "data": str(graph_hashes[i])}],
                None, "transformation" if positive[i] else "negative_candidate",
                [{"namespace": "phase_id", "local_id": sid, "phase_id": sid} for sid in chosen],
                [{"role": "teacher_label", "format": "locator_binary_label", "data": bool(positive[i])},
                 {"role": "teacher_label", "format": "multi_hot_selector_ids", "data": chosen}],
                {"holdout": bool(holdout[i]), "feature_row": i, "selector_id_order": ids.tolist(), "packed_target_row": packed[i].tolist()}
            ))
    coverage["prior_model_tensor_rows"] = {"path": str(features_path.relative_to(ROOT)), "sha256": features_hash, "count": len(x), "feature_dim": int(x.shape[1]), "trained_id_count": int(len(ids)), "holdout_count": int(holdout.sum())}

    # Native legacy test/qualification tensors are retained losslessly as
    # common typed tensor bundles. Array lengths deliberately remain intact;
    # the converter does not invent row alignments between differently sized
    # SSA and MIR arrays.
    tensor_inventory = []
    for name in ("fixture.npz", "mir-fixture.npz"):
        path = legacy / "R11" / name
        if not path.exists():
            continue
        digest = sha_file(path)
        arrays = []
        with np.load(path, allow_pickle=False) as archive:
            for key in archive.files:
                arr = archive[key]
                role = "native_output" if key in ("labels", "expected") else "native_input"
                arrays.append({"name": key, "role": role, "dtype": str(arr.dtype), "shape": list(arr.shape), "data": arr.tolist()})
        packets.append(pkt("tensor_bundle", f"R11:{name}", str(path.relative_to(ROOT)), digest, "R11/rotate", None, None,
                           [{"role": "native_input", "format": "named_typed_native_fixture_tensors", "data": arrays}], None, "unknown", [], [],
                           {"bundle_sha256": digest, "alignment_policy": "array-shapes-preserved; no cross-array row alignment inferred"}))
        tensor_inventory.append({"path": str(path.relative_to(ROOT)), "sha256": digest, "arrays": [{"name": v["name"], "role": v["role"], "dtype": v["dtype"], "shape": v["shape"]} for v in arrays]})
        if name == "fixture.npz":
            # These are native candidate-root observations, not 5,127 known
            # no-change labels: only rows marked live are eligible. R11's
            # report holds function 14 out, so preserve that function key for
            # the trainer's held-out split.
            local_to_phase = {int(e["origin"]["local_id"]): int(e["id"]) for e in raw_bank["entries"] if e.get("origin", {}).get("namespace") == "R11/rotate"}
            live_rows = []
            with np.load(path, allow_pickle=False) as archive:
                rows, args, live = archive["rows"], archive["args"], archive["live"]
                labels, expected = archive["labels"], archive["expected"]
                for i in np.flatnonzero(live):
                    i = int(i)
                    visiting = set()
                    node_ids = {}
                    nodes = []
                    edges = []

                    def visit(source_row):
                        source_row = int(source_row)
                        if source_row in node_ids:
                            return node_ids[source_row]
                        if source_row in visiting:
                            raise ValueError(f"cycle in R11 SSA fixture at row {source_row}")
                        visiting.add(source_row)
                        predecessors = [int(v) for v in args[source_row] if int(v) >= 0]
                        pred_nodes = [visit(v) for v in predecessors]
                        native = rows[source_row]
                        node_id = len(nodes)
                        node_ids[source_row] = node_id
                        nodes.append({"id": node_id, "op": f"e2_opcode_{int(native[0])}", "width": 0,
                                      "attrs": {"type_code": int(native[1]), "metadata_0": int(native[4]), "metadata_1": int(native[5]), "metadata_2": int(native[6])}})
                        for port, pred_node in enumerate(pred_nodes):
                            edges.append([pred_node, node_id, "operand", port])
                        visiting.remove(source_row)
                        return node_id

                    root = visit(i)
                    graph = {"schema": "typed-graph-view-v1", "abi": "unknown", "substage": "native_ssa", "anchor": root,
                             "nodes": nodes, "edges": sorted(edges)}
                    label = int(labels[i])
                    function_id = int(rows[i, 3])
                    if label == -1:
                        status = "negative_candidate"
                        transform_ids = []
                    elif label in local_to_phase:
                        if int(expected[i]) != label:
                            raise ValueError(f"R11 label/expected mismatch at fixture row {i}")
                        status = "transformation"
                        transform_ids = [{"namespace": "R11/rotate", "local_id": label, "phase_id": local_to_phase[label]}]
                    else:
                        raise ValueError(f"unknown R11 selector label {label} at fixture row {i}")
                    group = f"native:{function_id}"
                    packets.append(pkt("graph_example", f"R11-fixture:{i:05d}", str(path.relative_to(ROOT)), digest,
                                       "R11/rotate", i, None,
                                       [{"role": "source", "format": "complete_R11_live_candidate_row", "data": {"row": rows[i].tolist(), "args": args[i].tolist(), "live": int(live[i]), "fixture_row": i, "function_id": function_id, "group": group}},
                                        {"role": "context", "format": "heldout_function_group", "data": group}],
                                       graph, status, transform_ids,
                                       [{"role": "teacher_label", "format": "legacy_R11_candidate_selector_id", "data": {"label": label, "expected": int(expected[i]), "eligible": True}},
                                        {"role": "legality", "format": "R11_native_fixture_split", "data": {"function_id": function_id, "heldout_by_original_qualification": function_id == 14, "semantic_equivalence_proof_required_before_commit": True}}],
                                       {"group": group, "fixture_row": i, "source_family": "R11_native_fixture"}))
                    live_rows.append((function_id, status))
            counts = Counter((function_id, status) for function_id, status in live_rows)
            expected_counts = {(14, "transformation"): 20}
            if counts.get((14, "transformation"), 0) != 20 or sum(n for (fn, _), n in counts.items() if fn == 14) != 714:
                raise ValueError(f"R11 function-14 holdout mismatch: {counts}")
            if sum(n for (fn, _), n in counts.items() if fn != 14) != 1561 or sum(n for (fn, status), n in counts.items() if fn != 14 and status == "transformation") != 5:
                raise ValueError(f"R11 training portion mismatch: {counts}")
            coverage["R11_live_candidate_rows"] = {"count": len(live_rows), "positive": sum(status == "transformation" for _, status in live_rows),
                "negative_candidates": sum(status == "negative_candidate" for _, status in live_rows), "heldout_function": 14,
                "heldout_rows": sum(n for (fn, _), n in counts.items() if fn == 14), "heldout_positive": counts.get((14, "transformation"), 0),
                "train_rows": sum(n for (fn, _), n in counts.items() if fn != 14), "train_positive": sum(n for (fn, status), n in counts.items() if fn != 14 and status == "transformation")}
            graph_totals["R11_fixture_live_rows"] = len(live_rows)
    coverage["legacy_native_tensor_bundles"] = tensor_inventory

    # Raw R11 catalog, native IDs, and proof text are included too. The R12
    # phase table above is the active common ID namespace; these records retain
    # the pre-migration spellings and payload bytes for audit/retraining.
    r11_dir = legacy / "R11"
    r11_bank_path = r11_dir / "bank.json"
    r11_bank = read_json(r11_bank_path)
    r11_bank_hash = sha_file(r11_bank_path)
    for i, entry in enumerate(r11_bank):
        packets.append(pkt("transformation_entry", f"R11-native-table:{entry['id']}", str(r11_bank_path.relative_to(ROOT)), r11_bank_hash,
                           "R11/rotate", i, None, [{"role": "transformation_recipe", "format": "complete_R11_native_bank_entry_json", "data": entry}], None,
                           "transformation", [{"namespace": "R11/native", "local_id": entry["id"]}],
                           [{"role": "proof", "format": "SMT_proof_digest_and_solver", "data": {k: entry.get(k) for k in ("proof", "solver")}}]))
    r10_catalog_path = r11_dir / "r10-isel-catalog.json"
    r10_catalog = read_json(r10_catalog_path)
    r10_catalog_hash = sha_file(r10_catalog_path)
    for i, entry in enumerate(r10_catalog.get("entries", [])):
        packets.append(pkt("transformation_entry", f"R11-R10-ISEL-catalog:{i}", str(r10_catalog_path.relative_to(ROOT)), r10_catalog_hash,
                           "R10/isel", i, None, [{"role": "transformation_recipe", "format": "complete_R10_catalog_entry_json", "data": entry}], None,
                           "unknown", [], []))
    proof_files = sorted((r11_dir / "proofs").glob("*.smt2"))
    for i, path in enumerate(proof_files):
        data = path.read_text(encoding="utf-8")
        packets.append(pkt("source_record", f"R11-proof:{path.stem}", str(path.relative_to(ROOT)), sha_file(path), "R11/rotate", i, None,
                           [{"role": "source", "format": "smt2_proof_source", "data": data}], None, "unknown", [],
                           [{"role": "proof", "format": "smt2_proof_source", "data": data}], {"proof_sha256": path.stem}))
    bank_i32_path = r11_dir / "bank.i32"
    bank_i32 = np.fromfile(bank_i32_path, dtype="<i4")
    packets.append(pkt("tensor_bundle", "R11:bank.i32", str(bank_i32_path.relative_to(ROOT)), sha_file(bank_i32_path), "R11/rotate", None, None,
                       [{"role": "transformation_recipe", "format": "little_endian_int32_legacy_lookup_table", "dtype": "int32", "shape": list(bank_i32.shape), "data": bank_i32.tolist(), "bytes_hex": bank_i32_path.read_bytes().hex()}], None,
                       "unknown", [], [], {"bundle_sha256": sha_file(bank_i32_path)}))
    coverage["R11_raw_assets"] = {"native_table_entries": len(r11_bank), "R10_catalog_entries": len(r10_catalog.get("entries", [])), "proof_files": len(proof_files), "bank_i32_values": int(bank_i32.size)}

    # Retain all table entries, including untrained/deferred IDs. These are
    # transformation outputs/contracts, not input examples.
    for entry in raw_bank["entries"]:
        packets.append(pkt("transformation_entry", f"table:{entry['id']}", str(raw_bank_path.relative_to(ROOT)), raw_bank_hash,
                           entry.get("origin", {}).get("namespace"), entry.get("id"), None,
                           [{"role": "transformation_recipe", "format": "complete_transformation_table_entry_json", "data": entry}], None,
                           "deferred" if entry["id"] < 4 else "transformation",
                           [{"namespace": entry.get("origin", {}).get("namespace", "unknown"), "local_id": entry.get("origin", {}).get("local_id"), "phase_id": entry["id"]}],
                           [{"role": "legality", "format": "entry_state_and_guards", "data": {"state": entry.get("state"), "payload": entry.get("payload", {}).get("execution"), "proof_contract": entry.get("payload", {}).get("proof_contract")}}]))
    address_source = ROOT / "selfhost/compiler/optimizer/address_weights/address.c"
    address_kernel = ROOT / "selfhost/compiler/optimizer/address_weights/g4b16c_core.cu"
    address_entry = {
        "id": 50,
        "key": "g4b16c-address-fold-v1",
        "origin": {"namespace": "G4B16C/address_modes", "local_id": "fold-address-into-memory-op"},
        "state": "frozen_native_reference_missing_training_examples",
        "canonical_native_selector": False,
        "payload": {
            "execution": "requires_native_address_mode_transaction_adapter",
            "kind": "parameterized_address_mode_fold",
            "recipe": {
                "source": "single-use 64-bit base plus optional index*scale and signed displacement feeding a 32/64-bit load or store",
                "destination": "fold base/index/scale/displacement into the x86 memory operand; tombstone the now-dead address definition",
                "parameters": {
                    "access_kind": {"type": "enum", "values": ["load", "store"]},
                    "memory_width_bits": {"type": "enum", "values": [32, 64]},
                    "base_value_id": {"type": "ssa_value_id"},
                    "index_value_id": {"type": ["ssa_value_id", "null"]},
                    "scale": {"type": "enum", "values": [1, 2, 4, 8]},
                    "displacement": {"type": "signed_integer", "bits": 32}
                },
                "guards": [
                    "E2/MIR producer and status valid; candidate row live and unguarded",
                    "32-bit or 64-bit load/store in one block and function",
                    "address value has one definition, one use, one reference, is live and is not protected",
                    "address definition precedes the memory operation and shares its block/function",
                    "base is live, unique-definition, same-function, 64-bit and defined before the address expression",
                    "index/base operand ordering and scale match an admitted GEP or displacement form",
                    "scale is 1, 2, 4, or 8; displacement fits signed 32-bit encoding",
                    "deterministic native legality and transaction validation must accept before commit"
                ],
                "contract_source": {"address_c_sha256": sha_file(address_source), "selector_kernel_sha256": sha_file(address_kernel)},
                "training_status": "no original teacher examples or labels available in this checkout"
            }
        }
    }
    packets.append(pkt("transformation_entry", "table:50:G4B16C-address-fold", str(address_source.relative_to(ROOT)), sha_file(address_source),
                       "G4B16C/address_modes", None, None,
                       [{"role": "transformation_recipe", "format": "native_contract_derived_parameterized_entry", "data": address_entry}], None,
                       "deferred", [{"namespace": "G4B16C/address_modes", "local_id": address_entry["origin"]["local_id"], "phase_id": 50}],
                       [{"role": "legality", "format": "native_address_mode_contract", "data": address_entry["payload"]["recipe"]["guards"]}],
                       {"supporting_source_hashes": {"address.c": sha_file(address_source), "g4b16c_core.cu": sha_file(address_kernel)}, "selectable": False}))
    coverage["transformation_entries"] = {"count": len(raw_bank["entries"]) + 1, "phase_catalog_entries": len(raw_bank["entries"]), "added_native_address_mode_entry": 1,
        "deferred_untrained_phase_ids": [e["id"] for e in raw_bank["entries"] if e["id"] < 4] + [50]}

    current_bank_path = current / "bank.json"
    packets.append(pkt("source_record", "current-unified-bank-config", str(current_bank_path.relative_to(ROOT)), sha_file(current_bank_path), "unified_legacy_experiment", None, None,
                       [{"role": "context", "format": "complete_unified_bank_configuration_json", "data": read_json(current_bank_path)}], None,
                       "unknown", [], []))

    # Raw research recipes/variants not represented as individual R12 rows.
    r7_path = legacy / "R7_isel_research" / "bank.json"
    r7 = read_json(r7_path)
    r7_hash = sha_file(r7_path)
    r7_variants = [(bank["id"], j, variant) for bank in r7 for j, variant in enumerate(bank.get("variants", []))]
    for source_id, j, variant in r7_variants:
        packets.append(pkt("source_record", f"R7-research:{source_id}:{j}", str(r7_path.relative_to(ROOT)), r7_hash, "R7/isel_research", j,
                           variant.get("record_id"), [{"role": "source", "format": "complete_R7_llvm_before_and_mir_after_variant", "data": variant}], None,
                           "transformation", [{"namespace": "R7/isel_research", "local_id": source_id}],
                           [{"role": "teacher_output", "format": "complete_R7_mir_after", "data": variant.get("after")},
                            {"role": "proof", "format": "source_proof_metadata", "data": {k: variant.get(k) for k in ("proof_sha256", "scope", "candidate_id", "record_id")}}]))
    coverage["R7_research_variants"] = {"path": str(r7_path.relative_to(ROOT)), "sha256": r7_hash, "count": len(r7_variants)}

    if len({p["packet_id"] for p in packets}) != len(packets):
        raise SystemExit("duplicate packet IDs")
    teacher_packets = [p for p in packets if p["kind"] == "teacher_observation"]
    retained_rows = [r["data"] for p in teacher_packets for r in p["input"]["representations"] if r["format"] == "complete_r12_teacher_row_json"]
    if [canonical(r) for r in retained_rows] != [canonical(r) for r in raw_rows]:
        raise SystemExit("teacher source rows did not round-trip exactly")

    # Include the source identity and exact hashes for frozen production
    # artifacts. The source training examples for these old checkpoints were
    # not present, so this explicitly records that gap rather than claiming
    # those examples are covered.
    artifacts = [
        "selfhost/assets/weights/address_weights/assets/weights.f32",
        "selfhost/assets/manifests/address_weights/assets/provenance.json",
        "selfhost/assets/weights/isel_ids_templates/assets/cost.f32",
        "selfhost/assets/transformation_banks/isel_ids_templates/assets/ids.i64",
        "selfhost/assets/transformation_banks/isel_ids_templates/assets/templates.i64",
        "selfhost/assets/manifests/isel_ids_templates/assets/provenance.json",
        "optimization_training/banks/legacy/isel/R11/checkpoint.pt",
        "optimization_training/banks/legacy/isel/R11/locator.f32",
        "optimization_training/banks/legacy/isel/R11/selector.f32",
        "optimization_training/banks/legacy/isel/R7_isel_research/checkpoint.pt",
        "optimization_training/banks/isel/locator.pt",
        "optimization_training/banks/isel/selector.pt",
    ]
    artifact_manifest = []
    for rel in artifacts:
        path = ROOT / rel
        if path.exists():
            artifact_manifest.append({"path": rel, "size_bytes": path.stat().st_size, "sha256": sha_file(path)})
    coverage["frozen_and_legacy_artifacts"] = artifact_manifest
    coverage["unavailable_original_training_sources"] = [
        {"bank": "G3C", "missing": "original programs.json / per-example teacher corpus", "available": "24 frozen IDs/templates, cost weights, 162 derived algebraic prototypes"},
        {"bank": "G4B16C address_weights", "missing": "original training examples and labels", "available": "frozen weights and provenance manifest"},
        {"bank": "R11/rotate", "missing": "source capture graph per each of the 5,127 tensor fixture rows", "available": "all fixture tensors, 25 translated observations, 7 table entries and proof files"},
    ]

    out.mkdir(parents=True, exist_ok=True)
    write_jsonl(out / "dataset.jsonl", packets)
    write_json(out / "manifest.json", {
        "schema": "isel-training-dataset-manifest-v1",
        "packet_schema": PACKET_SCHEMA,
        "packet_count": len(packets),
        "packet_kind_counts": dict(Counter(p["kind"] for p in packets)),
        "teacher_conversion_outcomes": conversion_reason,
        "coverage": coverage,
        "all_source_rows_retained": len(retained_rows) == len(raw_rows),
        "all_prior_model_rows_retained": coverage["prior_model_tensor_rows"]["count"] == 300,
        "production_assets_modified": False,
        "limits": ["The common graph view is derived when an adapter exists; raw typed payloads remain authoritative for opaque/deferred cases.",
                   "Missing historical training corpora for frozen banks are recorded explicitly; frozen weights and lookup assets cannot reconstruct their original examples.",
                   "This format provides complete available-data coverage; it does not claim that all source cases are presently trainable or qualified."]
    })
    print(json.dumps({"out": str(out), "packet_count": len(packets), "packet_kind_counts": dict(Counter(p["kind"] for p in packets)), "coverage": {k: v for k, v in coverage.items() if k in ("source_teacher_observations", "graph_examples", "prior_model_tensor_rows", "transformation_entries", "R7_research_variants")}}, indent=2))


if __name__ == "__main__":
    main()
