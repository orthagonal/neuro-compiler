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
CFG_TYPES = {"void": 0, "i1": 1, "i8": 2, "i16": 4, "i32": 6, "i64": 8, "ptr": 8}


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


def cfg_row_type(raw: list, value_types: dict[str, str]) -> int:
    kind = raw[0]
    if kind == "bin": name = raw[3]
    elif kind == "cmp": name = "i1"
    elif kind == "const": name = raw[2]
    elif kind in ("phi", "copy", "load", "alloca"): name = raw[2]
    elif kind == "gep": name = "ptr"
    elif kind == "store": name = "void"
    elif kind == "cond": name = "void"
    elif kind == "br": name = "void"
    elif kind == "ret": name = raw[2]
    elif kind == "cast": name = next((x for x in reversed(raw[3:]) if x in CFG_TYPES), "")
    elif kind == "select": name = value_types.get(str(raw[1]), "")
    else: name = ""
    return CFG_TYPES.get(str(name), -1)


def cfg_operand_type(raw: list, port: int, value_types: dict[str, str]) -> int:
    kind = raw[0]
    if kind in ("bin", "cmp"): name = raw[3]
    elif kind == "cast": name = raw[3]
    elif kind == "gep": name = "ptr" if port == 0 else raw[4]
    elif kind == "load": name = "ptr"
    elif kind == "store": name = raw[2] if port == 0 else "ptr"
    elif kind == "select": name = "i1" if port == 0 else value_types.get(str(raw[1]), "")
    elif kind in ("phi", "const"): name = raw[2]
    elif kind == "copy": name = raw[2]
    elif kind == "cond": name = "i1"
    elif kind == "ret": name = raw[2]
    else: name = ""
    return CFG_TYPES.get(str(name), -1)


def cfg_operands(raw: list, block_ids: dict[str, int], value_types: dict[str, str]) -> list[tuple[object, int, int]]:
    kind = raw[0]
    if kind in ("bin", "cmp"): vals = [raw[4], raw[5]]
    elif kind == "cast": vals = [raw[4]]
    elif kind == "gep": vals = [raw[3], raw[5]]
    elif kind == "load": vals = [raw[3]]
    elif kind == "store": vals = [raw[3], raw[4]]
    elif kind == "select": vals = [raw[2], raw[4], raw[5]]
    elif kind == "copy": vals = [raw[3]]
    elif kind == "cond": vals = [raw[2]]
    elif kind == "ret" and len(raw) > 3 and raw[3] is not None: vals = [raw[3]]
    elif kind == "const": vals = []
    elif kind == "phi": return [(value, block_ids[str(pred)], CFG_TYPES.get(str(raw[2]), -1))
                                  for value, pred in raw[3]]
    else: vals = []
    if vals: return [(value, -1, cfg_operand_type(raw, port, value_types)) for port, value in enumerate(vals)]
    return []


def encode_cfg_snapshot(graph: dict, rows: list, uses: list, blocks: list,
                        edges: list, arg_types: list) -> tuple[int, int, int, int]:
    """Append one fully explicit function snapshot; return its table ranges."""
    row_start, use_start, block_start, edge_start = len(rows), len(uses), len(blocks), len(edges)
    block_names = [b["name"] for b in graph["blocks"]]
    block_ids = {name: i for i, name in enumerate(block_names)}
    value_ids = {}
    for port, (typ, name) in enumerate(graph["args"]): value_ids[str(name)] = port
    value_types = {str(name): str(typ) for typ, name in graph["args"]}
    next_value = len(value_ids)
    # Allocate all SSA definitions first so phi references to later blocks work.
    for block in graph["blocks"]:
        for item in block["rows"]:
            raw = item["raw"]
            if len(raw) > 1 and isinstance(raw[1], str) and raw[1].startswith("%"):
                if raw[1] in value_ids: raise ValueError(f"duplicate CFG value {raw[1]}")
                value_ids[raw[1]] = next_value; next_value += 1
                kind = raw[0]
                if kind in ("bin", "const", "phi", "copy", "load", "alloca"): value_types[raw[1]] = str(raw[3] if kind == "bin" else raw[2])
                elif kind == "cmp": value_types[raw[1]] = "i1"
                elif kind == "gep": value_types[raw[1]] = "ptr"
                elif kind == "cast": value_types[raw[1]] = next((str(x) for x in reversed(raw[3:]) if str(x) in CFG_TYPES), "")
                elif kind == "select":
                    value_types[raw[1]] = next((value_types[str(x)] for x in raw[4:] if str(x) in value_types), "")
    per_block_start = []
    row_index_by_block_ordinal = {}
    for block in graph["blocks"]:
        per_block_start.append(len(rows))
        for item in block["rows"]:
            raw = item["raw"]
            rid = len(rows)
            row_index_by_block_ordinal[(item["block"], item["ordinal"])] = rid
            start = len(uses)
            for port, (value, pred, typ) in enumerate(cfg_operands(raw, block_ids, value_types)):
                if isinstance(value, str) and value in value_ids:
                    uses.append((rid, port, 0, value_ids[value], pred, typ, 0))
                elif isinstance(value, bool):
                    uses.append((rid, port, 1, -1, pred, typ, int(value)))
                elif isinstance(value, int) or (isinstance(value, str) and value.lstrip("-").isdigit()):
                    uses.append((rid, port, 1, -1, pred, typ, int(value)))
                elif value in ("null", "false", "true"):
                    uses.append((rid, port, 1, -1, pred, typ, int(value == "true")))
                else:
                    uses.append((rid, port, 2, -1, pred, typ, 0))
            result = value_ids.get(raw[1], -1) if len(raw) > 1 and isinstance(raw[1], str) else -1
            literal = 0
            if raw[0] == "const" and len(raw) > 3:
                value = raw[3]
                if isinstance(value, int) or (isinstance(value, str) and value.lstrip("-").isdigit()):
                    literal = int(value)
                elif value == "true": literal = 1
            rows.append((item["op"], cfg_row_type(raw, value_types), item["block"], item["ordinal"],
                         result, start, len(uses) - start, literal))
    for bi, block in enumerate(graph["blocks"]):
        blocks.append((block["entry"], per_block_start[bi], len(block["rows"])))
    for from_block, to_block, port in graph["cfg_edges"]:
        candidates = [item for item in graph["blocks"][from_block]["rows"]
                      if item["op_name"] in ("br", "cond")]
        if not candidates: raise ValueError("CFG edge has no branch instruction")
        branch_row = row_index_by_block_ordinal[(from_block, candidates[-1]["ordinal"])]
        edges.append((from_block, to_block, branch_row, port))
    # Emit phi inputs as typed uses with the original predecessor block.
    for bi, ordinal, port, pred, value in graph["phi_edges"]:
        rid = row_index_by_block_ordinal[(bi, ordinal)]
        # The ordinary use entry was emitted in source phi order; add explicit
        # relation records below through predecessor_block in that same row.
        for ui in range(use_start, len(uses)):
            if uses[ui][0] == rid and uses[ui][1] == port:
                row, up, kind, value_id, _old_pred, typ, literal = uses[ui]
                uses[ui] = (row, up, kind, value_id, pred, typ, literal)
                break
    for typ, _name in graph["args"]: arg_types.append(CFG_TYPES.get(str(typ), -1))
    return row_start, len(rows) - row_start, use_start, len(uses) - use_start


def encode_cfg_table(path: Path) -> tuple[list[str], int]:
    """Emit inactive CFG/phi records from the fully verified converter output."""
    if not path.exists(): return [], 0
    data = json.loads(path.read_text(encoding="utf-8"))
    if data.get("schema") != "r13-native-e2-cfg-candidates-v1" or data.get("source_rule_count") != len(data.get("rules", [])):
        raise ValueError("unsupported or incomplete native R13 CFG candidate bank")
    rows: list[tuple[int, ...]] = []; uses: list[tuple[int, ...]] = []
    blocks: list[tuple[int, ...]] = []; edges: list[tuple[int, ...]] = []; arg_types: list[int] = []
    snapshots = []; rules = []
    for candidate in data["rules"]:
        sides = []
        for key in ("before", "after"):
            g = candidate[key]
            offsets = encode_cfg_snapshot(g, rows, uses, blocks, edges, arg_types)
            row_start, row_count, use_start, use_count = offsets
            block_start = len(blocks) - len(g["blocks"])
            edge_start = len(edges) - len(g["cfg_edges"])
            arg_start = len(arg_types) - len(g["args"])
            snapshots.append((row_start, row_count, use_start, use_count,
                              block_start, len(g["blocks"]), edge_start, len(g["cfg_edges"]),
                              arg_start, len(g["args"]), CFG_TYPES.get(str(g.get("return_type")), -1)))
            sides.append(len(snapshots) - 1)
        rid = int(candidate["transformation_id"].rsplit(":", 1)[1])
        rules.append((rid, sides[0], sides[1], int(candidate["status"] == "converted_native_shape"),
                      int(len(candidate["before"]["blocks"]) > 1), 0))

    lines = ["/* Inactive whole-function R13 CFG/phi candidate table. */",
             "#if defined(NCC_ENABLE_R13_CFG_TABLE)",
             f"#define NCC_UNIFIED_CFG_RULE_COUNT {len(rules)}",
             f"#define NCC_UNIFIED_CFG_SNAPSHOT_COUNT {len(snapshots)}",
             f"#define NCC_UNIFIED_CFG_ROW_COUNT {len(rows)}",
             f"#define NCC_UNIFIED_CFG_USE_COUNT {len(uses)}",
             f"#define NCC_UNIFIED_CFG_BLOCK_COUNT {len(blocks)}",
             f"#define NCC_UNIFIED_CFG_EDGE_COUNT {len(edges)}",
             f"#define NCC_UNIFIED_CFG_ARG_TYPE_COUNT {len(arg_types)}",
             "NCC_UNIFIED_TABLE_STORAGE NccE2CfgRowRecord ncc_unified_cfg_rows[NCC_UNIFIED_CFG_ROW_COUNT] = {"]
    lines += ["{%d,%d,%d,%d,%d,%d,%d,%dLL}," % x for x in rows]
    lines += ["};", "NCC_UNIFIED_TABLE_STORAGE NccE2CfgUseRecord ncc_unified_cfg_uses[NCC_UNIFIED_CFG_USE_COUNT] = {"]
    lines += ["{%d,%d,%d,%d,%d,%d,%dLL}," % x for x in uses]
    lines += ["};", "NCC_UNIFIED_TABLE_STORAGE NccE2CfgBlockRecord ncc_unified_cfg_blocks[NCC_UNIFIED_CFG_BLOCK_COUNT] = {"]
    lines += ["{%d,%d,%d}," % x for x in blocks]
    lines += ["};", "NCC_UNIFIED_TABLE_STORAGE NccE2CfgEdgeRecord ncc_unified_cfg_edges[NCC_UNIFIED_CFG_EDGE_COUNT] = {"]
    lines += ["{%d,%d,%d,%d}," % x for x in edges]
    lines += ["};", "NCC_UNIFIED_TABLE_STORAGE NccE2CfgSnapshotRecord ncc_unified_cfg_snapshots[NCC_UNIFIED_CFG_SNAPSHOT_COUNT] = {"]
    lines += ["{%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d}," % x for x in snapshots]
    lines += ["};", "NCC_UNIFIED_TABLE_STORAGE int ncc_unified_cfg_arg_types[NCC_UNIFIED_CFG_ARG_TYPE_COUNT] = {"]
    lines += [str(x) + "," for x in arg_types]
    lines += ["};", "NCC_UNIFIED_TABLE_STORAGE NccE2CfgRuleRecord ncc_unified_cfg_rules[NCC_UNIFIED_CFG_RULE_COUNT] = {"]
    lines += ["{%d,%d,%d,%d,%d,%d}," % x for x in rules]
    lines += ["};", "#endif /* NCC_ENABLE_R13_CFG_TABLE */"]
    return lines, len(rules)


def emit(table_path: Path, r13_candidates_path: Path | None = None,
         r13_cfg_candidates_path: Path | None = None) -> str:
    root = table_path.resolve().parents[2]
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
                      int(rule.exact_function_rows), 1))

    # Converted R13 candidates enter the shared matcher/executor only when
    # their qualification report explicitly marks them active.
    r13_path = r13_candidates_path or root / "optimization_training/ssa_unified/r13_native_scalar_candidates.json"
    if r13_path.exists():
        r13 = json.loads(r13_path.read_text(encoding="utf-8"))
        if r13.get("schema") != "r13-native-scalar-candidates-v1":
            raise ValueError("unsupported R13 native candidate format")
        for candidate in r13["converted"]:
            before, after = candidate["before"], candidate["after"]
            bo = len(nodes)
            nodes.extend(tuple(int(n[k]) for k in ("op", "type", "port", "a", "b", "arity", "value"))
                         for n in before)
            ao = len(nodes)
            nodes.extend(tuple(int(n[k]) for k in ("op", "type", "port", "a", "b", "arity", "value"))
                         for n in after)
            rules.append((bo, len(before), len(before) - 1, ao, len(after),
                          len(after) - 1, 3, int(candidate["global_id"]), 0,
                          int(bool(candidate.get("active", False)))))
    lines = ["/* Generated from optimization_training/ssa_unified/transformation_table.json. */",
             "#ifndef NCC_UNIFIED_SSA_RULES_H", "#define NCC_UNIFIED_SSA_RULES_H",
             "#include \"compiler/middleend/ssa_mir/native_e2_graph_match.cuh\"",
             "typedef NccE2PatternNode NccUnifiedRuleNode;",
             "typedef struct { int before, before_n, before_root, after, after_n, after_root, bank, local, exact_fn, active; } NccUnifiedRule;",
             f"#define NCC_UNIFIED_SCALAR_RULE_COUNT {len(rules)}",
             f"#define NCC_UNIFIED_SCALAR_NODE_COUNT {len(nodes)}",
             "#ifndef NCC_UNIFIED_TABLE_STORAGE", "#define NCC_UNIFIED_TABLE_STORAGE static const", "#endif",
             "NCC_UNIFIED_TABLE_STORAGE NccUnifiedRuleNode ncc_unified_scalar_nodes[NCC_UNIFIED_SCALAR_NODE_COUNT] = {"]
    lines += ["{%d,%d,%d,%d,%d,%d,%dLL}," % n for n in nodes]
    lines += ["};", "NCC_UNIFIED_TABLE_STORAGE NccUnifiedRule ncc_unified_scalar_rules[NCC_UNIFIED_SCALAR_RULE_COUNT] = {"]
    lines += ["{%d,%d,%d,%d,%d,%d,%d,%d,%d,%d}," % r for r in rules]
    lines += ["};"]
    cfg_path = r13_cfg_candidates_path or root / "optimization_training/ssa_unified/r13_cfg_native_candidates.json"
    cfg_lines, _ = encode_cfg_table(cfg_path)
    lines += cfg_lines
    lines += ["#endif", ""]
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, required=True, help="repository root")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--r13-candidates", type=Path)
    parser.add_argument("--r13-cfg-candidates", type=Path)
    args = parser.parse_args()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(emit(args.root / "optimization_training/ssa_unified/transformation_table.json",
                                args.r13_candidates, args.r13_cfg_candidates),
                          encoding="ascii", newline="\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
