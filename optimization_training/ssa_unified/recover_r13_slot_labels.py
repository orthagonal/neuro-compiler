"""Recover the R13 labels supported by its frozen four-query teacher assets.

This exports only query/slot pairs that the frozen teacher selects and whose
rewritten packet matches its stored expected or alternative output. It does
not manufacture labels for the other 746 pattern slots.
"""
from __future__ import annotations

import hashlib
import json
from pathlib import Path

import numpy as np

try:
    from .build_teacher_dataset import load_r13_assets, r13_teacher
except ImportError:
    from build_teacher_dataset import load_r13_assets, r13_teacher


ROOT = Path(__file__).resolve().parents[2]
TABLE = ROOT / "optimization_training/ssa_unified/transformation_table.json"
OUT = ROOT / "optimization_training/ssa_unified/r13_recovered"


def main() -> int:
    assets = load_r13_assets()
    table = json.loads(TABLE.read_text(encoding="utf-8"))
    slot_to_id = {
        int(entry["source_local_id"]): entry["transformation_id"]
        for entry in table["entries"]
        if entry.get("source_bank") == "R10/memory_r13"
    }

    rows = []
    for query_index in range(len(assets["query"])):
        slot, score, _output, output_length, accepted = r13_teacher(assets, query_index)
        transform_id = slot_to_id.get(slot)
        if slot < 0 or not accepted or transform_id is None:
            raise ValueError(
                f"R13 query {query_index} failed frozen teacher/output/table validation: "
                f"slot={slot}, accepted={accepted}"
            )
        rows.append({
            "query_index": query_index,
            "selected_slot": slot,
            "transformation_id": transform_id,
            "locator_score": score,
            "output_length": output_length,
            "frozen_output_contract_accepted": True,
            "label_origin": "frozen R13 teacher replay; not independent teacher evidence",
        })

    if len({row["selected_slot"] for row in rows}) != len(rows):
        raise ValueError("frozen R13 queries did not resolve to distinct slots")

    OUT.mkdir(parents=True, exist_ok=True)
    tensor_path = OUT / "teacher_tensors.npz"
    np.savez_compressed(
        tensor_path,
        features=np.asarray(assets["features"], dtype=np.float32),
        selected_slots=np.asarray([r["selected_slot"] for r in rows], dtype=np.int32),
        transformation_ids=np.asarray([r["transformation_id"] for r in rows], dtype="U96"),
        input_queries=np.asarray(assets["query"], dtype=np.int8),
        expected_outputs=np.asarray(assets["expected"], dtype=np.int8),
        expected_output_lengths=np.asarray(assets["expected_len"], dtype=np.int8),
    )
    labels_path = OUT / "slot_labels.jsonl"
    labels_path.write_text(
        "".join(json.dumps(row, separators=(",", ":")) + "\n" for row in rows),
        encoding="utf-8",
    )
    manifest = {
        "schema": "r13-recovered-teacher-tensors-v1",
        "source_asset_sha256": assets["asset_sha"],
        "transformation_table_sha256": hashlib.sha256(TABLE.read_bytes()).hexdigest(),
        "tensor_file": tensor_path.name,
        "labels_file": labels_path.name,
        "feature_shape": list(assets["features"].shape),
        "feature_contract": "legacy R13 selector input (256 float features; 750 slot outputs)",
        "verified_query_labels": len(rows),
        "selected_slots": [row["selected_slot"] for row in rows],
        "unlabeled_slots": 750 - len(rows),
        "limitation": (
            "These are four frozen teacher queries, not labels for all 750 bank slots. "
            "The original per-slot training corpus is absent from the available files."
        ),
    }
    (OUT / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(manifest, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
