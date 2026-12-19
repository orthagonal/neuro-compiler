"""Build and audit the lossless SSA common-representation v2 dataset."""
from __future__ import annotations

import hashlib
import json
import shutil
from pathlib import Path
from typing import Any

import numpy as np

from common_representation import make_example, tensor_descriptor, tensor_row_view

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "optimization_training" / "ssa_unified" / "common_v2"


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def load_json_records(path: Path) -> list[Any]:
    if path.suffix == ".jsonl":
        return [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines() if line.strip()]
    data = json.loads(path.read_text(encoding="utf-8"))
    if isinstance(data, list):
        return data
    if isinstance(data, dict):
        # Catalogs and bank manifests hold actual examples in a named entry list.
        for key in ("entries", "patterns", "transformations", "records", "examples"):
            if isinstance(data.get(key), list):
                return data[key]
    return []


def bank_for(path: Path, record: Any) -> str:
    if isinstance(record, dict) and isinstance(record.get("source"), str) and record["source"]:
        return record["source"]
    parts = path.relative_to(ROOT).parts
    for name in ("R7_ssa", "R7_cfg", "ssa_xr4", "cfg_xr5", "memory_r13", "R9"):
        if name in parts:
            return name
    if "R12_catalogs" in parts:
        return "R12/ssa"
    if "hard" in parts:
        return "hard/ssa"
    if path.parent.name.startswith("ssa_unified_training"):
        return path.parent.name
    return "ssa"


def known_sources() -> list[Path]:
    bases = [ROOT / "optimization_training/banks/ssa",
             ROOT / "optimization_training/banks/legacy/ssa",
             ROOT / "optimization_training/banks/legacy/R12_catalogs/ssa",
             ROOT / "optimization_training/hard/ssa"]
    found: set[Path] = set()
    for base in bases:
        if not base.exists():
            continue
        found.update(p for p in base.rglob("*.jsonl") if p.is_file())
    # Only these bank.json files contain teacher input/output examples.
    # Other bank.json and expanded-bank.json files are selector catalogs or
    # lookup tables and are inventoried separately, not miscounted as training.
    for rel in ("optimization_training/banks/legacy/ssa/R7_ssa/bank.json",
                "optimization_training/banks/legacy/ssa/R7_cfg/bank.json"):
        p = ROOT / rel
        if p.exists():
            found.add(p)
    # Teacher data created by the unified-bank experiments also belongs in the
    # representation audit; include records without folding duplicate sources.
    for base in (ROOT / "runs").glob("ssa_unified_training*"):
        if base.exists():
            found.update(p for p in base.rglob("*teacher*.jsonl") if p.is_file())
    return sorted(found)


def tensor_store(src: Path, tensor_id: str, array: np.ndarray) -> tuple[dict, Path]:
    if array.dtype.hasobject:
        raise ValueError(f"object dtype is not allowed: {src}")
    arr = np.ascontiguousarray(array)
    raw = arr.tobytes(order="C")
    rel = Path("tensors") / f"{tensor_id}.npy"
    dst = OUT / rel
    dst.parent.mkdir(parents=True, exist_ok=True)
    np.save(dst, arr, allow_pickle=False)
    desc = tensor_descriptor((Path("optimization_training/ssa_unified/common_v2") / rel).as_posix(),
                             dtype=arr.dtype.str, shape=list(arr.shape), sha256=sha256(raw),
                             row_axis=0 if arr.ndim else None)
    return desc, dst


def run() -> dict[str, Any]:
    if OUT.exists():
        shutil.rmtree(OUT)
    OUT.mkdir(parents=True)
    examples_path = OUT / "examples.jsonl"
    coverage: list[dict[str, Any]] = []
    catalogs: list[dict[str, Any]] = []
    total = 0
    with examples_path.open("w", encoding="utf-8", newline="\n") as out:
        for src in known_sources():
            records = load_json_records(src)
            start = total
            source_rel = src.relative_to(ROOT).as_posix()
            for i, record in enumerate(records):
                ex = make_example(example_id=f"json:{source_rel}:{i}", source_path=source_rel,
                                  source_index=i, bank_id=bank_for(src, record), record=record)
                out.write(json.dumps(ex, ensure_ascii=False, separators=(",", ":")) + "\n")
                total += 1
            coverage.append({"source": source_rel, "kind": "json_records", "source_rows": len(records),
                             "represented_rows": len(records), "example_start": start,
                             "example_end_exclusive": total, "source_sha256": sha256(src.read_bytes())})

        # Keep transformation catalogs visible in the audit without treating
        # their selector entries as supervised examples.
        for base in (ROOT / "optimization_training/banks/ssa",
                     ROOT / "optimization_training/banks/legacy/ssa",
                     ROOT / "optimization_training/banks/legacy/R12_catalogs/ssa"):
            for src in sorted(list(base.rglob("bank.json")) + list(base.rglob("expanded-bank.json"))):
                data = json.loads(src.read_text(encoding="utf-8"))
                entries = data if isinstance(data, list) else next(
                    (data[k] for k in ("entries", "patterns", "transformations")
                     if isinstance(data, dict) and isinstance(data.get(k), list)), [])
                catalogs.append({"source": src.relative_to(ROOT).as_posix(), "entry_count": len(entries),
                                 "source_sha256": sha256(src.read_bytes()), "kind": "transformation_catalog"})

        # The unified bank's NPZ contains one feature/label row per training
        # example. Store every array losslessly and attach all row-aligned views.
        npz = ROOT / "optimization_training/banks/ssa/training_features.npz"
        if npz.exists():
            with np.load(npz, allow_pickle=False) as z:
                arrays = {name: np.asarray(z[name]) for name in z.files}
            descs: dict[str, dict] = {}
            for name, arr in arrays.items():
                descs[name], _ = tensor_store(npz, f"ssa_training_features__{name}", arr)
            n = int(arrays["features"].shape[0])
            for i in range(n):
                views = [dict(tensor_id=name, tensor=descs[name],
                              slice=[{"axis": 0, "index": i}], result_shape=list(arr.shape[1:]))
                         for name, arr in arrays.items() if arr.ndim and arr.shape[0] == n]
                record = {"source": "optimization_training/banks/ssa/training_features.npz",
                          "row": i, "kind": "unified_feature_row"}
                ex = make_example(example_id=f"npz:{i}", source_path="optimization_training/banks/ssa/training_features.npz",
                                  source_index=i, bank_id="ssa-unified-training-features", record=record,
                                  labels={"positive": bool(arrays["positive"][i]),
                                          "selector_targets": arrays["selector_targets"][i].tolist(),
                                          "holdout": bool(arrays["holdout"][i]),
                                          "graph_sha256": str(arrays["graph_sha256"][i])}, tensor_views=views)
                out.write(json.dumps(ex, ensure_ascii=False, separators=(",", ":")) + "\n")
                total += 1
            coverage.append({"source": "optimization_training/banks/ssa/training_features.npz", "kind": "npz_rows",
                             "source_rows": n, "represented_rows": n, "tensor_arrays": list(arrays),
                             "shapes": {k: list(v.shape) for k, v in arrays.items()},
                             "example_start": total - n, "example_end_exclusive": total})

        # Native SSA/CFG feature matrices: pair each vector with the label record
        # at the same row and preserve the original dtype and exact array bytes.
        for feature_path in sorted((ROOT / "optimization_training/banks/legacy/ssa").rglob("features.npy")):
            arr = np.load(feature_path, allow_pickle=False)
            labels_path = feature_path.with_name("labels.jsonl")
            labels = [json.loads(s) for s in labels_path.read_text(encoding="utf-8").splitlines() if s.strip()] if labels_path.exists() else []
            if len(labels) != arr.shape[0]:
                raise ValueError(f"feature/label row mismatch: {feature_path}: {arr.shape[0]} vs {len(labels)}")
            rel = feature_path.relative_to(ROOT).as_posix()
            desc, _ = tensor_store(feature_path, "legacy__" + sha256(rel.encode())[:16], arr)
            start = total
            for i, label in enumerate(labels):
                ex = make_example(example_id=f"npy:{rel}:{i}", source_path=rel, source_index=i,
                                  bank_id=feature_path.parent.name,
                                  record={"label_record": label, "feature_source": rel},
                                  labels=label, tensor_views=[{"tensor_id": rel, "tensor": desc,
                                      "slice": [{"axis": 0, "index": i}], "result_shape": list(arr.shape[1:])}])
                out.write(json.dumps(ex, ensure_ascii=False, separators=(",", ":")) + "\n")
                total += 1
            coverage.append({"source": rel, "kind": "npy_rows", "source_rows": int(arr.shape[0]),
                             "represented_rows": len(labels), "labels_source": labels_path.relative_to(ROOT).as_posix(),
                             "tensor_shape": list(arr.shape), "dtype": arr.dtype.str,
                             "example_start": start, "example_end_exclusive": total})

        # R13's 750 table slots have no labels.jsonl rows. Represent them as
        # table examples and attach exact slot slices; the manifest marks them
        # as unlabeled assets rather than supervised examples.
        r13 = ROOT / "optimization_training/banks/legacy/ssa/memory_r13"
        r13_meta = json.loads((r13 / "expanded-bank.json").read_text(encoding="utf-8"))
        slot_count = int(r13_meta["slots"])
        r13_names = {"first": 12, "length": 1, "kinds": 511, "pattern": 511,
                     "roles": 511, "target": 460, "target_roles": 460, "outlen": 1}
        r13_arrays: dict[str, tuple[np.ndarray, dict]] = {}
        for name, per_slot in r13_names.items():
            raw_path = r13 / f"{name}.i64"
            raw = raw_path.read_bytes()
            arr = np.frombuffer(raw, dtype="<i8").copy()
            if arr.size != slot_count * per_slot:
                raise ValueError(f"unexpected R13 tensor length: {raw_path}")
            shaped = arr.reshape((slot_count, per_slot)) if per_slot > 1 else arr
            desc, _ = tensor_store(raw_path, f"r13__{name}", shaped)
            r13_arrays[name] = (shaped, desc)
        start = total
        for i in range(slot_count):
            views = [{"tensor_id": f"r13__{name}", "tensor": desc,
                      "slice": [{"axis": 0, "index": i}],
                      "result_shape": list(arr.shape[1:])}
                     for name, (arr, desc) in r13_arrays.items()]
            ex = make_example(example_id=f"r13-slot:{i}", source_path="optimization_training/banks/legacy/ssa/memory_r13",
                              source_index=i, bank_id="memory_r13",
                              record={"slot": i, "labeled": False, "source": "expanded-bank.json"}, tensor_views=views)
            out.write(json.dumps(ex, ensure_ascii=False, separators=(",", ":")) + "\n")
            total += 1
        coverage.append({"source": "optimization_training/banks/legacy/ssa/memory_r13/*.i64", "kind": "unlabeled_bank_slots",
                         "source_rows": slot_count, "represented_rows": slot_count, "labeled_rows": 0,
                         "tensor_shapes": {k: list(v[0].shape) for k, v in r13_arrays.items()},
                         "example_start": start, "example_end_exclusive": total})

    tensor_catalog = []
    for tensor_file in sorted((OUT / "tensors").glob("*.npy")):
        arr = np.load(tensor_file, mmap_mode="r", allow_pickle=False)
        tensor_catalog.append({"path": tensor_file.relative_to(ROOT).as_posix(),
                              "dtype": arr.dtype.str, "shape": list(arr.shape),
                              "data_sha256": sha256(np.ascontiguousarray(arr).tobytes()),
                              "file_sha256": sha256(tensor_file.read_bytes()),
                              "bytes": tensor_file.stat().st_size})
    manifest = {"schema": "ssa-common-dataset-v2", "description": "Lossless SSA example envelope; open typed graph, exact scalar tree and binary tensor views.",
                "example_count": total, "coverage": coverage, "catalog_inventory": catalogs,
                "tensor_inventory": tensor_catalog}
    (OUT / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    return manifest


if __name__ == "__main__":
    m = run()
    print(json.dumps({"example_count": m["example_count"],
                      "sources": len(m["coverage"]),
                      "tensor_count": len(m["tensor_inventory"]),
                      "manifest": (OUT / "manifest.json").as_posix()}, indent=2))
