"""Fail-closed coverage and lossless round-trip audit for common_v2."""
from __future__ import annotations

import hashlib
import json
from collections import Counter
from pathlib import Path

import numpy as np

from common_representation import canonical_json
from build_common_dataset import load_json_records

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "optimization_training/ssa_unified/common_v2"


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def run() -> dict:
    manifest = json.loads((DATA / "manifest.json").read_text(encoding="utf-8"))
    counts: Counter[str] = Counter()
    ids: set[str] = set()
    source_rows: dict[str, list] = {}
    for src in manifest["coverage"]:
        if src["kind"] != "json_records":
            continue
        path = ROOT / src["source"]
        if digest(path.read_bytes()) != src["source_sha256"]:
            raise AssertionError(f"JSON source changed since dataset build: {src['source']}")
        rows = load_json_records(path)
        if len(rows) != src["source_rows"]:
            raise AssertionError(f"live source row count changed: {src['source']}")
        source_rows[src["source"]] = rows
    for entry in manifest["tensor_inventory"]:
        path = ROOT / entry["path"]
        raw = path.read_bytes()
        if digest(raw) != entry["file_sha256"]:
            raise AssertionError(f"stored tensor file hash mismatch: {entry['path']}")
        arr = np.load(path, allow_pickle=False)
        if arr.dtype.hasobject:
            raise AssertionError(f"object tensor dtype: {entry['path']}")
        if list(arr.shape) != entry["shape"] or arr.dtype.str != entry["dtype"]:
            raise AssertionError(f"tensor catalog shape/dtype mismatch: {entry['path']}")
        if digest(np.ascontiguousarray(arr).tobytes()) != entry["data_sha256"]:
            raise AssertionError(f"stored tensor data hash mismatch: {entry['path']}")

    lines = 0
    with (DATA / "examples.jsonl").open(encoding="utf-8") as f:
        for line in f:
            ex = json.loads(line)
            if ex.get("schema") != "ssa-common-example-v2":
                raise AssertionError(f"bad schema on line {lines + 1}")
            eid = ex["example_id"]
            if eid in ids:
                raise AssertionError(f"duplicate example id: {eid}")
            ids.add(eid)
            prov = ex["provenance"]
            src = prov["source_path"]
            counts[src] += 1
            reconstructed = ex["input"]["value"]
            if digest(canonical_json(reconstructed)) != prov["source_record_sha256"]:
                raise AssertionError(f"source payload round-trip mismatch: {eid}")
            if src in source_rows:
                row = prov["source_index"]
                if not 0 <= row < len(source_rows[src]):
                    raise AssertionError(f"source index outside original rows: {eid}")
                if canonical_json(source_rows[src][row]) != canonical_json(reconstructed):
                    raise AssertionError(f"training example differs from original source: {eid}")
            graph = ex["input"]["graph"]
            if graph["encoding"] != "typed-value-containment-v1" or graph["root"] != "$":
                raise AssertionError(f"invalid graph view: {eid}")
            for semantic in ex["input"]["semantic_graphs"]:
                node_ids = {node["id"] for node in semantic["nodes"]}
                for rel in semantic["relations"]:
                    if rel["source"] not in node_ids or rel["target"] not in node_ids:
                        raise AssertionError(f"unresolved relation not recorded: {eid}")
            for view in ex["input"]["tensor_views"]:
                desc = view["tensor"]
                tensor_path = ROOT / desc["path"]
                if not tensor_path.is_file():
                    raise AssertionError(f"missing tensor for {eid}: {tensor_path}")
                arr = np.load(tensor_path, mmap_mode="r", allow_pickle=False)
                tensor_key = str(tensor_path.resolve())
                if list(arr.shape) != desc["shape"] or arr.dtype.str != desc["dtype"]:
                    raise AssertionError(f"tensor shape/dtype mismatch for {eid}")
                for slc in view["slice"]:
                    if slc["axis"] != 0 or not 0 <= slc["index"] < arr.shape[0]:
                        raise AssertionError(f"tensor slice outside bounds for {eid}")
            lines += 1
    if lines != manifest["example_count"]:
        raise AssertionError(f"example count {lines} != manifest {manifest['example_count']}")
    for src in manifest["coverage"]:
        if src["source_rows"] != src["represented_rows"]:
            raise AssertionError(f"incomplete source coverage: {src['source']}")
        if src["kind"] == "json_records" and counts[src["source"]] != src["source_rows"]:
            raise AssertionError(f"JSON row coverage mismatch: {src['source']}")
    return {"status": "pass", "examples": lines, "sources": len(manifest["coverage"]),
            "tensor_files": len(manifest["tensor_inventory"]),
            "catalogs": len(manifest["catalog_inventory"]),
            "represented_json_source_files": sum(x["kind"] == "json_records" for x in manifest["coverage"])}


if __name__ == "__main__":
    print(json.dumps(run(), indent=2))
