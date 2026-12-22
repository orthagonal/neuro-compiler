#!/usr/bin/env python3
"""Convert multi-block R13 snapshots to explicit, verifier-checked native E2 CFG records.

This is a lossless rule-format converter, not an activation switch.  Each
record carries both complete normalized function graphs and its operations
classified for the current native matcher/edit engine.  Unsupported cases stay
present with a concrete reason so no rule silently disappears.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from collections import Counter
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_BANK = ROOT / "optimization_training/ssa_unified/r13_rewrite_ir.json"
DEFAULT_OUT = ROOT / "optimization_training/ssa_unified/r13_cfg_native_candidates.json"

# The existing E2 importer and native ABI have stable codes for these terms.
# Operations not listed are still preserved by name, but cannot be activated.
OP = {
    "arg": 2, "const": 3, "phi": 6, "add": 7, "sub": 8, "mul": 9,
    "sdiv": 10, "udiv": 11, "srem": 12, "urem": 13, "and": 14,
    "or": 15, "xor": 16, "shl": 17, "ashr": 18, "lshr": 19,
    "eq": 20, "ne": 21, "slt": 22, "sle": 23, "sgt": 24,
    "sge": 25, "ult": 26, "ule": 27, "ugt": 28, "uge": 29,
    "cast": 34, "alloca": 35, "gep": 36, "load": 37, "store": 38,
    "br": 40, "cond": 41, "ret": 42, "copy": 58, "select": 83,
}
TYPE = {"void": 0, "i1": 1, "i8": 2, "i16": 4, "i32": 6, "i64": 8, "ptr": 8}
NATIVE_OPS = {"arg", "const", "phi", "add", "sub", "mul", "and", "or", "xor",
              "shl", "ashr", "lshr", "eq", "ne", "slt", "sle", "sgt", "sge",
              "ult", "ule", "ugt", "uge", "br", "cond", "ret", "copy"}


def canonical(obj: Any) -> str:
    return json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def refs(value: Any):
    if isinstance(value, str) and value.startswith("%"):
        yield value
    elif isinstance(value, list):
        for item in value:
            yield from refs(item)


def encode_graph(graph: dict[str, Any]) -> dict[str, Any]:
    blocks = graph.get("blocks")
    if not isinstance(blocks, dict) or not blocks:
        raise ValueError("missing ordered blocks")
    names = list(blocks)
    block_ids = {name: i for i, name in enumerate(names)}
    if graph.get("entry") not in block_ids:
        raise ValueError("entry block is not present")
    defs: dict[str, tuple[int, int]] = {}
    encoded_blocks = []
    cfg_edges = []
    phi_edges = []
    node_count = 0
    for bi, name in enumerate(names):
        rows = blocks[name]
        if not isinstance(rows, list):
            raise ValueError(f"malformed block {name}")
        encoded_rows = []
        for oi, row in enumerate(rows):
            if not isinstance(row, list) or not row or not isinstance(row[0], str):
                raise ValueError(f"malformed instruction {name}:{oi}")
            kind = row[0]
            e2op = str(row[2]) if kind in ("bin", "cmp") and len(row) > 2 else kind
            if e2op not in OP:
                raise ValueError(f"unmapped operation {kind}")
            if len(row) > 1 and isinstance(row[1], str) and row[1].startswith("%"):
                if row[1] in defs:
                    raise ValueError(f"multiple definitions: {row[1]}")
                defs[row[1]] = (bi, oi)
            encoded_rows.append({"op_name": e2op if kind in ("bin", "cmp") else kind,
                                 "op": OP[e2op], "raw": row,
                                 "block": bi, "ordinal": oi})
            node_count += 1
            if kind == "br":
                target = next((str(x) for x in reversed(row[1:]) if str(x) in block_ids), None)
                if target is None:
                    raise ValueError(f"unknown branch target at {name}:{oi}")
                cfg_edges.append([bi, block_ids[target], 0])
            elif kind == "cond":
                if len(row) < 5 or str(row[3]) not in block_ids or str(row[4]) not in block_ids:
                    raise ValueError(f"unknown conditional target at {name}:{oi}")
                cfg_edges.extend([[bi, block_ids[str(row[3])], 0],
                                  [bi, block_ids[str(row[4])], 1]])
            elif kind == "phi":
                incoming = row[3] if len(row) > 3 else []
                if not isinstance(incoming, list):
                    raise ValueError(f"malformed phi at {name}:{oi}")
                for port, pair in enumerate(incoming):
                    if not isinstance(pair, list) or len(pair) != 2 or str(pair[1]) not in block_ids:
                        raise ValueError(f"malformed phi input at {name}:{oi}:{port}")
                    phi_edges.append([bi, oi, port, block_ids[str(pair[1])], pair[0]])
        encoded_blocks.append({"id": bi, "name": name,
                               "entry": int(str(name) == str(graph["entry"])),
                               "rows": encoded_rows})

    for arg in graph.get("args", []):
        if not isinstance(arg, list) or len(arg) != 2 or arg[0] not in TYPE:
            raise ValueError("unsupported argument type")
        defs[str(arg[1])] = (-1, len(defs))
    # All SSA references must resolve; phi refs are included in the raw rows.
    for bi, name in enumerate(names):
        for oi, row in enumerate(blocks[name]):
            for ref in refs(row[2:] if row[0] != "ret" else row[3:]):
                if ref not in defs:
                    raise ValueError(f"unresolved SSA use {ref} at {name}:{oi}")
    return {"args": graph.get("args", []), "return_type": graph.get("ret"),
            "blocks": encoded_blocks, "cfg_edges": cfg_edges, "phi_edges": phi_edges,
            "instruction_count": node_count}


def native_reasons(before: dict[str, Any], after: dict[str, Any]) -> list[str]:
    reasons: list[str] = []
    if len(before["blocks"]) != len(after["blocks"]):
        reasons.append("edit changes block count")
    elif [len(b["rows"]) for b in before["blocks"]] != [len(b["rows"]) for b in after["blocks"]]:
        reasons.append("edit changes per-block instruction count")
    if len(before["args"]) != len(after["args"]):
        reasons.append("edit changes argument count")
    for side, graph in (("before", before), ("after", after)):
        for block in graph["blocks"]:
            for row in block["rows"]:
                if row["op_name"] not in NATIVE_OPS:
                    reasons.append(f"{side} uses unsupported operation {row['op_name']}")
                raw = row["raw"]
                if row["op_name"] == "phi":
                    if any(not isinstance(v, int) and not (isinstance(v, str) and v.lstrip("-").isdigit())
                           and not (isinstance(v, str) and v.startswith("%"))
                           for pair in raw[3] for v in pair[:1]):
                        reasons.append(f"{side} has unsupported phi literal")
    # Presently the native transaction supports row/edge/phi rewrites only when
    # storage topology is fixed; it rechecks all mapped uses before commit.
    if len(before["cfg_edges"]) != len(after["cfg_edges"]):
        reasons.append("edit changes CFG edge count")
    if len(before["phi_edges"]) != len(after["phi_edges"]):
        reasons.append("edit changes phi input count")
    return sorted(set(reasons))


def convert(bank: dict[str, Any]) -> dict[str, Any]:
    out = []
    for rule in bank["rules"]:
        before = encode_graph(rule["match"]["graph"])
        after = encode_graph(rule["result"]["graph"])
        reasons = native_reasons(before, after)
        record = {"transformation_id": rule["id"], "source": rule["source"],
                  "before": before, "after": after,
                  "match_scope": "whole_function_cfg_phi_graph",
                  "status": "converted_deferred" if reasons else "converted_native_shape",
                  "active": False, "deferred_reasons": reasons}
        record["record_sha256"] = hashlib.sha256(canonical(record).encode()).hexdigest()
        out.append(record)
    return {"schema": "r13-native-e2-cfg-candidates-v1", "source_rule_count": len(out),
            "converted_count": len(out), "multi_block_count": sum(len(r["before"]["blocks"]) > 1 for r in out),
            "native_shape_count": sum(r["status"] == "converted_native_shape" for r in out),
            "deferred_count": sum(r["status"] != "converted_native_shape" for r in out),
            "rules": out}


def verify(bank: dict[str, Any], converted: dict[str, Any]) -> None:
    if converted["source_rule_count"] != bank["rule_count"] or len(converted["rules"]) != bank["rule_count"]:
        raise ValueError("converter did not preserve the full source bank")
    source_ids = [r["id"] for r in bank["rules"]]
    out_ids = [r["transformation_id"] for r in converted["rules"]]
    if source_ids != out_ids or len(set(out_ids)) != len(out_ids):
        raise ValueError("rule IDs changed, reordered, or duplicated")
    for source, record in zip(bank["rules"], converted["rules"]):
        if record["before"] != encode_graph(source["match"]["graph"]):
            raise ValueError(f"before graph round-trip mismatch: {record['transformation_id']}")
        if record["after"] != encode_graph(source["result"]["graph"]):
            raise ValueError(f"after graph round-trip mismatch: {record['transformation_id']}")
        if record["record_sha256"] != hashlib.sha256(canonical({k: v for k, v in record.items() if k != "record_sha256"}).encode()).hexdigest():
            raise ValueError(f"record digest mismatch: {record['transformation_id']}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bank", type=Path, default=DEFAULT_BANK)
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT)
    args = parser.parse_args()
    bank = json.loads(args.bank.read_text(encoding="utf-8"))
    converted = convert(bank)
    verify(bank, converted)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(converted, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    counts = Counter(reason for r in converted["rules"] for reason in r["deferred_reasons"])
    print(json.dumps({"schema": converted["schema"], "source_rules": converted["source_rule_count"],
                      "multi_block_rules": converted["multi_block_count"],
                      "native_shape_rules": converted["native_shape_count"],
                      "deferred_rules": converted["deferred_count"],
                      "deferred_reasons": dict(sorted(counts.items())),
                      "round_trip_verified": True, "output": str(args.out)}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
