#!/usr/bin/env python3
"""Emit the qualified scalar SSA rules as a compact native C header."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3]))
from optimization_training.ssa_unified.deterministic_selector import DeterministicSSASelector

OPS = {"input": -1, "arg": 2, "const": 3, "add": 7, "sub": 8, "mul": 9,
       "and": 14, "or": 15, "xor": 16, "shl": 17, "ashr": 18,
       "lshr": 19, "copy": 58}
TYPES = {32: 6, 64: 8}


def encode_graph(graph: dict) -> list[tuple[int, int, int, int, int, int, int]]:
    nodes = {int(n["id"]): n for n in graph["nodes"]}
    ordered = graph["nodes"]
    index = {int(n["id"]): i for i, n in enumerate(ordered)}
    out = []
    for node in ordered:
        op = str(node["op"])
        if op not in OPS:
            raise ValueError(f"unsupported unified SSA rule op {op}")
        width = int(node.get("type", {}).get("bits", 0))
        typ = TYPES.get(width, 0)
        attrs = node.get("attrs", {})
        value = int(attrs.get("value", 0)) & ((1 << 64) - 1)
        if value >= (1 << 63):
            value -= 1 << 64
        port = int(attrs.get("position", attrs.get("port", -1)))
        operands = [index[int(x)] for x in node.get("operands", [])]
        if len(operands) > 2:
            raise ValueError("scalar SSA rules have arity greater than two")
        a, b = (operands + [-1, -1])[:2]
        out.append((OPS[op], typ, port, a, b, len(operands), value))
    return out


def emit(table_path: Path) -> str:
    table = json.loads(table_path.read_text(encoding="utf-8"))
    selector = DeterministicSSASelector(table)
    nodes: list[tuple[int, int, int, int, int, int, int]] = []
    rules = []
    ordered_rules = sorted(selector.rules,
                           key=lambda r: (-r.benefit, -r.operation_count, r.transformation_id))
    for rule in ordered_rules:
        before = encode_graph(rule.before)
        after = encode_graph(rule.after)
        before_root = int(rule.before["outputs"][0])
        after_root = int(rule.after["outputs"][0])
        before_idx = {int(n["id"]): i for i, n in enumerate(rule.before["nodes"])}
        after_idx = {int(n["id"]): i for i, n in enumerate(rule.after["nodes"])}
        bo, ao = len(nodes), len(nodes) + len(before)
        nodes.extend(before)
        nodes.extend(after)
        bank = {"R7/ssa": 0, "R9/xr4": 1, "R10/ssa": 2}[rule.source_bank]
        rules.append((bo, len(before), before_idx[before_root], ao, len(after),
                      after_idx[after_root], bank, rule.source_local_id,
                      int(rule.exact_function_rows)))
    lines = ["/* Generated from optimization_training/ssa_unified/transformation_table.json. */",
             "#ifndef NCC_UNIFIED_SSA_RULES_H", "#define NCC_UNIFIED_SSA_RULES_H",
             "typedef struct { int op, type, port, a, b, arity; long long value; } NccUnifiedRuleNode;",
             "typedef struct { int before, before_n, before_root, after, after_n, after_root, bank, local, exact_fn; } NccUnifiedRule;",
             f"#define NCC_UNIFIED_SCALAR_RULE_COUNT {len(rules)}",
             f"#define NCC_UNIFIED_SCALAR_NODE_COUNT {len(nodes)}",
             "#ifndef NCC_UNIFIED_TABLE_STORAGE", "#define NCC_UNIFIED_TABLE_STORAGE static const", "#endif",
             "NCC_UNIFIED_TABLE_STORAGE NccUnifiedRuleNode ncc_unified_scalar_nodes[NCC_UNIFIED_SCALAR_NODE_COUNT] = {"]
    lines += ["{%d,%d,%d,%d,%d,%d,%dLL}," % n for n in nodes]
    lines += ["};", "NCC_UNIFIED_TABLE_STORAGE NccUnifiedRule ncc_unified_scalar_rules[NCC_UNIFIED_SCALAR_RULE_COUNT] = {"]
    lines += ["{%d,%d,%d,%d,%d,%d,%d,%d,%d}," % r for r in rules]
    lines += ["};", "#endif", ""]
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, required=True, help="repository root")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(emit(args.root / "optimization_training/ssa_unified/transformation_table.json"),
                          encoding="ascii", newline="\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
