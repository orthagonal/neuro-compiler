#!/usr/bin/env python3
"""Export the deterministic unified ISEL graph selector and G3C recipes."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

import numpy as np
import torch

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))
from optimization_training.isel_unified.train_bank import new_model, pack_graph

OPS = {
    "input": "OP_arg", "const": "OP_const", "add": "OP_add", "sub": "OP_sub",
    "mul": "OP_mul", "and": "OP_and", "or": "OP_or", "xor": "OP_xor",
    "shl": "OP_shl", "ashr": "OP_ashr", "lshr": "OP_lshr", "copy": "OP_copy",
}


def generate(root: Path) -> str:
    bank = root / "optimization_training/isel_unified/experimental_bank"
    lookup = json.loads((bank / "transformation_lookup.json").read_text(encoding="utf-8"))
    entries = {int(e["phase_id"]): e for e in lookup["entries"]}
    op_text = (root / "selfhost/b3/ops.h").read_text(encoding="utf-8-sig")
    op_ids = {name: int(value) for name, value in re.findall(r"(?m)^#define\s+(OP_\w+)\s+(\d+)\s*$", op_text)}
    op_code = {name: op_ids[macro] for name, macro in OPS.items() if macro in op_ids}
    if len(op_code) != len(OPS):
        raise ValueError("missing SSA opcode constants for unified ISEL graphs")

    locator_meta = torch.load(bank / "locator.pt", map_location="cpu", weights_only=False)
    if locator_meta.get("network") != "locator" or locator_meta.get("feature_dim") != 1024:
        raise ValueError("unified ISEL locator metadata mismatch")
    locator = new_model(1)
    locator.load_state_dict(locator_meta["state_dict"])
    locator.eval()
    archive = np.load(bank / "selector_tensors.npz", allow_pickle=False)
    selector_ids = [int(x) for x in archive["selector_ids"]]
    graph_targets = archive["graph_targets"]
    graph_bytes = archive["graph_bytes"]
    graph_lengths = archive["graph_lengths"]

    patterns: list[tuple[int, int, int, int]] = []
    nodes: list[tuple[int, int, int, int, int, int, int, int]] = []
    for row in range(len(graph_lengths)):
        raw = bytes(graph_bytes[row, :int(graph_lengths[row])])
        graph = json.loads(raw)
        if graph.get("abi") != "unknown" or graph.get("substage") != "unknown":
            continue
        ids = [selector_ids[k] for k in np.flatnonzero(graph_targets[row])
               if selector_ids[k] in entries and entries[selector_ids[k]]["source_namespace"] == "frozen/G3C"]
        if not ids:
            continue
        feature = torch.as_tensor(pack_graph(graph), dtype=torch.float32).reshape(1, 1024)
        with torch.no_grad():
            locator_logit = float(locator(feature).flatten()[0])
        if locator_logit <= 0:
            continue
        source_nodes = graph["nodes"]
        incoming: list[list[tuple[int, int]]] = [[] for _ in source_nodes]
        for src, dst, kind, port in graph["edges"]:
            if kind != "operand" or dst < 0 or dst >= len(source_nodes):
                raise ValueError("unsupported edge in exact unified ISEL selector graph")
            incoming[dst].append((int(port), int(src)))
        mask = 0
        for phase_id in ids:
            slot = entries[phase_id]["teacher_entry"]["payload"].get("slot")
            if slot is None or not 0 <= int(slot) < 24:
                continue
            mask |= 1 << int(slot)
        if not mask:
            continue
        node_offset = len(nodes)
        for i, item in enumerate(source_nodes):
            name = str(item["op"])
            if name not in op_code:
                raise ValueError(f"unhandled ISEL graph operation: {name}")
            attrs = item.get("attrs", {})
            attr = 1 if name == "input" else 2 if name == "const" else 0
            value = int(attrs.get("port", attrs.get("value", 0)))
            value &= (1 << 64) - 1
            if value >= (1 << 63):
                value -= 1 << 64
            operands = sorted(incoming[i])
            arity = len(operands)
            if [port for port, _ in operands] != list(range(arity)):
                raise ValueError(f"non-contiguous operand ports in ISEL graph node {i}")
            if arity > 2 or (attr and arity):
                raise ValueError(f"unsupported ISEL graph node {name} with arity {arity}")
            a = operands[0][1] if arity else -1
            b = operands[1][1] if arity > 1 else -1
            nodes.append((op_code[name], int(item["width"]), attr, value, a, b,
                          arity, int(i == int(graph["anchor"]))))
        patterns.append((node_offset, len(source_nodes), int(graph["anchor"]), mask))

    template_rows = [[0] * 15 for _ in range(24)]
    for phase_id, entry in entries.items():
        if entry["source_namespace"] != "frozen/G3C":
            continue
        payload = entry["teacher_entry"]["payload"]
        slot, template = int(payload["slot"]), [int(x) for x in payload["template"]]
        if len(template) != 15 or not 0 <= slot < 24:
            raise ValueError(f"bad unified G3C template at phase ID {phase_id}")
        template_rows[slot] = template

    lines = ["/* Generated from the unified ISEL deterministic selector and lookup. */",
             "#ifndef NCC_UNIFIED_ISEL_RULES_H", "#define NCC_UNIFIED_ISEL_RULES_H",
             "typedef struct { int op,type,attr; long long value; int a,b,arity,root; } NccUnifiedIselNode;",
             "typedef struct { int node,n,root,template_mask; } NccUnifiedIselPattern;",
             f"#define NCC_UNIFIED_ISEL_PATTERN_COUNT {len(patterns)}",
             "#ifdef __CUDACC__", "#define NCC_UNIFIED_ISEL_DEVICE __device__ __constant__", "#else",
             "#define NCC_UNIFIED_ISEL_DEVICE", "#endif",
             "NCC_UNIFIED_ISEL_DEVICE NccUnifiedIselNode ncc_unified_isel_nodes[] = {"]
    lines += ["{%d,%d,%d,%dLL,%d,%d,%d,%d}," % item for item in nodes]
    lines += ["};", "NCC_UNIFIED_ISEL_DEVICE NccUnifiedIselPattern ncc_unified_isel_patterns[] = {"]
    lines += ["{%d,%d,%d,%d}," % item for item in patterns]
    lines += ["};", "static const long long ncc_unified_isel_templates[24][15] = {"]
    lines += ["{" + ",".join(str(x) for x in row) + "}," for row in template_rows]
    lines += ["};", "#endif", ""]
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(generate(args.root), encoding="ascii", newline="\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
