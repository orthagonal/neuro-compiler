"""Convert the recovered R13 before/after banks to normalized rewrite IR.

The emitted rules are whole-graph templates for the normalized source graph.
They are not qualified native E2 SSA rewrites and must not be loaded by the
compiler runtime without a native graph bridge and qualification.
"""
from __future__ import annotations

import argparse
import copy
import hashlib
import json
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "data/r13"
CLASS_MAP = ROOT / "optimization_training/ssa_unified/r13_expanded/class_map.json"
DEFAULT_OUT = ROOT / "optimization_training/ssa_unified/r13_rewrite_ir.json"


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def canonical(value: Any) -> str:
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def check_graph(graph: Any, where: str) -> None:
    if not isinstance(graph, dict) or not isinstance(graph.get("args"), list):
        raise ValueError(f"{where}: graph must contain args and blocks")
    if not isinstance(graph.get("blocks"), dict) or not graph["blocks"]:
        raise ValueError(f"{where}: graph must contain at least one block")
    if graph.get("entry") not in graph["blocks"]:
        raise ValueError(f"{where}: entry block is absent")
    for block, rows in graph["blocks"].items():
        if not isinstance(rows, list):
            raise ValueError(f"{where}: block {block} must contain a row list")
        for index, row in enumerate(rows):
            if not isinstance(row, list) or not row or not isinstance(row[0], str):
                raise ValueError(f"{where}: malformed instruction at {block}:{index}")


def rule(global_id: int, category: str, entry: dict, class_map: list[dict]) -> dict:
    before, after = copy.deepcopy(entry.get("before")), copy.deepcopy(entry.get("after"))
    rid = class_map[global_id]["transformation_id"]
    check_graph(before, f"{rid}.before")
    check_graph(after, f"{rid}.after")
    roles = []
    if category == "parameterized":
        names = set()
        for item in entry.get("roles", []):
            name, ty = item.get("name"), item.get("type")
            if not isinstance(name, str) or not name or name in names:
                raise ValueError(f"{rid}: invalid or duplicate role name")
            if ty != "ptr" and (not isinstance(ty, str) or not ty.startswith("i") or not ty[1:].isdigit()):
                raise ValueError(f"{rid}: invalid role type {ty!r}")
            names.add(name)
            roles.append({"name": name, "type": "value", "value_type": ty,
                          "binding": "literal_or_argument_value",
                          "example_value": item.get("example")})
        for role in roles:
            if not any(role["name"] in canonical(graph) for graph in (before, after)):
                raise ValueError(f"{rid}: declared role is unused")

    # The source bank is a whole-function snapshot/template. Preserve that
    # contract explicitly; do not silently claim subgraph generalization.
    match = {"scope": "whole_function_graph", "graph": before,
             "role_bindings": roles, "exact_structure": True}
    edit = {"op": "replace_matched_graph", "graph": after,
            "substitution": "preserve_role_bindings" if roles else "none"}
    if not isinstance(entry.get("id"), int):
        raise ValueError(f"{rid}: source local ID is missing")
    return {
        "schema": "ssa-rewrite-v1", "id": rid, "version": 1,
        "source": {"bank": "G4B19R13", "category": category,
                   "local_id": entry["id"], "source_record": entry.get("key") or
                   (entry.get("origins") or [None])[0]},
        "match": match,
        "bind": roles,
        "guards": [{"op": "whole_graph_structural_match"},
                   {"op": "role_type_and_width_match"}] if roles else
                  [{"op": "whole_graph_structural_match"}],
        "edit": [edit],
        "result": {"scope": "whole_function_graph", "graph": after},
        "proof": {"status": "normalized_source_evidence_only",
                  "native_status": "unqualified",
                  "source_contract": "G4B19R13 normalized semantics; see source banks"},
        "execution_state": "normalized_candidate_requires_native_bridge",
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    args = ap.parse_args()
    class_map = json.loads(CLASS_MAP.read_text(encoding="utf-8"))
    if len(class_map) != 750 or [x["global_id"] for x in class_map] != list(range(750)):
        raise ValueError("R13 class map must contain stable global IDs 0..749")
    files = [("exact", "bank.json", 0),
             ("parameterized", "parameter_bank.json", 332),
             ("cross_teacher", "cross_bank.json", 593)]
    rules = []
    source_hashes = {}
    counts = {}
    for category, filename, offset in files:
        raw = (SOURCE / filename).read_bytes()
        source_hashes[filename] = digest(raw)
        entries = json.loads(raw)
        counts[category] = len(entries)
        for item in entries:
            gid = offset + int(item["id"])
            if not 0 <= gid < 750 or class_map[gid]["category"] != category:
                raise ValueError(f"source/category mismatch at global rule {gid}")
            rules.append(rule(gid, category, item, class_map))
    if len(rules) != 750 or len({r["id"] for r in rules}) != 750:
        raise ValueError("conversion did not preserve all 750 unique rule IDs")
    if [class_map[i]["transformation_id"] for i in range(750)] != [r["id"] for r in rules]:
        raise ValueError("converted rules are not in stable class-map order")
    result = {"schema": "ssa-rewrite-bank-v1", "rule_schema": "ssa-rewrite-v1",
              "rule_count": len(rules), "counts_by_category": counts,
              "source_sha256": source_hashes,
              "qualification": "normalized research templates only; no native E2 rule is executable",
              "rules": rules}
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in result.items() if k != "rules"}, indent=2))
    print(f"output={args.out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
