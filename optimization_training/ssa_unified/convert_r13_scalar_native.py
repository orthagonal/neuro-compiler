"""Convert the pure, single-return R13 subset to native scalar E2 patterns.

This is deliberately conservative. It converts only one-block graphs made
from integer binops, copies, and one return. It emits match/replacement node
tables for the shared native scalar matcher and records every deferred ID.
Converted rules remain inactive until separately proven and selected.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_BANK = ROOT / "optimization_training/ssa_unified/r13_rewrite_ir.json"
DEFAULT_OUT = ROOT / "optimization_training/ssa_unified/r13_native_scalar_candidates.json"

WIDTH = {"i32": 6, "i64": 8}
OP = {"add": 7, "sub": 8, "mul": 9, "and": 14, "or": 15,
      "xor": 16, "shl": 17, "ashr": 18, "lshr": 19, "copy": 58,
      "ret": 42}


def graph_nodes(graph: dict[str, Any]) -> list[dict[str, int]]:
    blocks = graph.get("blocks")
    if not isinstance(blocks, dict) or len(blocks) != 1:
        raise ValueError("requires exactly one basic block")
    rows = next(iter(blocks.values()))
    args: dict[str, tuple[int, int]] = {}
    for port, item in enumerate(graph.get("args", [])):
        if len(item) != 2 or item[0] not in WIDTH:
            raise ValueError("only i32/i64 value arguments are supported")
        args[str(item[1])] = (port, WIDTH[item[0]])

    defs: dict[str, tuple[list[Any], int]] = {}
    returns = []
    for row in rows:
        if not row or not isinstance(row[0], str):
            raise ValueError("malformed instruction")
        kind = row[0]
        if kind == "ret":
            returns.append(row)
            continue
        if kind == "bin" and len(row) == 6 and row[3] in WIDTH and row[2] in OP:
            defs[str(row[1])] = (row, WIDTH[row[3]])
        elif kind == "copy" and len(row) == 4 and row[2] in WIDTH:
            defs[str(row[1])] = (row, WIDTH[row[2]])
        else:
            raise ValueError(f"unsupported operation {kind}")
    if len(returns) != 1:
        raise ValueError("requires exactly one return")
    ret = returns[0]
    if len(ret) != 4 or ret[2] not in WIDTH:
        raise ValueError("requires an i32/i64 value return")
    nodes: list[dict[str, int]] = []
    memo: dict[str, int] = {}
    active: set[str] = set()

    def add(op: int, typ: int, port: int = -1, a: int = -1,
            b: int = -1, arity: int = 0, value: int = 0) -> int:
        nodes.append({"op": op, "type": typ, "port": port, "a": a,
                      "b": b, "arity": arity, "value": value})
        return len(nodes) - 1

    def value(token: Any, typ: int) -> int:
        text = str(token)
        if text in memo:
            node = nodes[memo[text]]
            if node["type"] != typ:
                raise ValueError("value is used at inconsistent widths")
            return memo[text]
        if text in active:
            raise ValueError("cyclic value graph")
        if text in args:
            port, arg_type = args[text]
            if arg_type != typ:
                raise ValueError("argument width mismatch")
            memo[text] = add(-1, typ, port)
            return memo[text]
        if text.lstrip("-").isdigit():
            number = int(text, 10)
            bits = 32 if typ == 6 else 64
            number &= (1 << bits) - 1
            if number >= (1 << (bits - 1)):
                number -= 1 << bits
            memo[text] = add(3, typ, value=number)
            return memo[text]
        if text not in defs:
            raise ValueError(f"unknown value {text}")
        active.add(text)
        row, out_type = defs[text]
        if out_type != typ:
            raise ValueError("definition width mismatch")
        if row[0] == "bin":
            left = value(row[4], typ)
            right = value(row[5], typ)
            idx = add(OP[row[2]], typ, a=left, b=right, arity=2)
        else:
            source = value(row[3], typ)
            idx = add(OP["copy"], typ, a=source, arity=1)
        active.remove(text)
        memo[text] = idx
        return idx

    root_value = value(ret[3], WIDTH[ret[2]])
    add(OP["ret"], WIDTH[ret[2]], a=root_value, arity=1)
    if len(nodes) > 32:
        raise ValueError("pattern exceeds native 32-node rule limit")
    return nodes


def convert(bank: dict[str, Any]) -> dict[str, Any]:
    converted, deferred = [], []
    for rule in bank["rules"]:
        try:
            before = graph_nodes(rule["match"]["graph"])
            after = graph_nodes(rule["result"]["graph"])
            if sum(n["op"] >= 0 for n in after) > sum(n["op"] >= 0 for n in before):
                raise ValueError("replacement needs more rows than the matched graph")
            converted.append({"transformation_id": rule["id"],
                "global_id": int(rule["id"].rsplit(":", 1)[1]),
                "source_local_id": rule["source"]["local_id"],
                "before": before, "after": after,
                "active": False,
                "execution_state": "native_shape_converted_unqualified"})
        except (KeyError, TypeError, ValueError) as exc:
            deferred.append({"transformation_id": rule.get("id"), "reason": str(exc)})
    return {"schema": "r13-native-scalar-candidates-v1",
        "source_rule_count": len(bank["rules"]), "converted_count": len(converted),
        "deferred_count": len(deferred),
        "qualification": "unqualified; candidates are inactive",
        "converted": converted, "deferred": deferred}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--bank", type=Path, default=DEFAULT_BANK)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    ap.add_argument("--activate-qualified", action="store_true",
        help="enable only candidates marked ready by the native qualification report")
    ap.add_argument("--qualification", type=Path,
        default=ROOT / "optimization_training/ssa_unified/r13_native_scalar_qualification.json")
    args = ap.parse_args()
    bank = json.loads(args.bank.read_text(encoding="utf-8"))
    result = convert(bank)
    if args.activate_qualified:
        qualification = json.loads(args.qualification.read_text(encoding="utf-8"))
        ready = {row["transformation_id"] for row in qualification.get("results", [])
                 if row.get("status") == "ready" and row.get("safe_for_activation")}
        if qualification.get("candidate_count") != len(result["converted"]):
            raise SystemExit("qualification report does not cover the converted candidate count")
        missing = {row["transformation_id"] for row in result["converted"]} - ready
        if missing:
            raise SystemExit(f"refusing to activate unqualified candidates: {sorted(missing)[:8]}")
        for candidate in result["converted"]:
            candidate["active"] = True
            candidate["execution_state"] = "safety_qualified_active"
        result["qualification"] = "all converted candidates pass SMT and native-pattern checks; activated"
    else:
        result["qualification"] = "converted candidates remain inactive"
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in result.items() if k not in ("converted", "deferred")}, indent=2))
    print(f"output={args.out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
