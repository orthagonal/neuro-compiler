"""Import the recovered G4B19R13 source graphs into the unified SSA packet set.

The source graphs and labels are preserved verbatim in each JSONL record's
``source_payload``. The packet is the unified model view of the normalized
source graph; it is research training data and does not qualify runtime rules.
"""
from __future__ import annotations

import hashlib
import json
from collections import Counter
from pathlib import Path
from typing import Any

try:
    from .common_packet import make_packet
    from .train_incremental import family_split
except ImportError:
    from common_packet import make_packet
    from train_incremental import family_split


ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "data/r13"
OUT = ROOT / "optimization_training/ssa_unified/r13_expanded"
OP = {
    "arg": 2, "const": 3, "phi": 6, "add": 7, "sub": 8, "mul": 9,
    "sdiv": 10, "udiv": 11, "srem": 12, "urem": 13, "and": 14,
    "or": 15, "xor": 16, "shl": 17, "ashr": 18, "lshr": 19,
    "eq": 20, "ne": 21, "slt": 22, "sle": 23, "sgt": 24,
    "sge": 25, "ult": 26, "ule": 27, "ugt": 28, "uge": 29,
    "cast": 34, "alloca": 35, "gep": 36, "load": 37, "store": 38,
    "br": 40, "cond": 41, "ret": 42, "copy": 58, "select": 83,
}


def type_width(value: Any, default: int = 64) -> int:
    if value == "ptr":
        return 64
    if isinstance(value, str) and value.startswith("i") and value[1:].isdigit():
        return max(1, min(64, int(value[1:])))
    return default


def signed_literal(value: Any) -> int:
    if value in ("null", "false"):
        return 0
    if value == "true":
        return 1
    if isinstance(value, bool):
        return int(value)
    return int(value)


def is_type(value: Any) -> bool:
    return value == "ptr" or (isinstance(value, str) and value.startswith("i") and value[1:].isdigit())


def normalized_ops(graph: dict) -> list[tuple[str, list[Any]]]:
    return [(block, instruction) for block, rows in graph["blocks"].items() for instruction in rows]


def packet_from_graph(graph: dict, key: str, family: str, transform_ids: list[str]) -> dict:
    block_names = list(graph["blocks"])
    if graph.get("entry") in block_names:
        block_names.remove(graph["entry"])
        block_names.insert(0, graph["entry"])
    block_id = {name: i for i, name in enumerate(block_names)}

    rows: list[list[int]] = []
    args: list[list[int]] = []
    targets: list[list[int]] = []
    mem: list[int] = []
    call: list[int] = []
    live: list[int] = []
    row_by_name: dict[str, int] = {}
    value_types: dict[str, int] = {}
    pending: list[dict[str, Any]] = []

    def add_row(op: int, ty: int, block: int, value: int = 0, aux: int = 0) -> int:
        index = len(rows)
        rows.append([op, ty, block, 0, 0, value, aux])
        args.append([-1] * 32)
        targets.append([-1, -1])
        mem.append(-1)
        call.append(-1)
        live.append(1)
        return index

    for arg_index, arg in enumerate(graph.get("args", [])):
        ty, name = arg[0], arg[1]
        row = add_row(OP["arg"], type_width(ty), 0, value=arg_index)
        row_by_name[str(name)] = row
        value_types[str(name)] = type_width(ty)

    for _block, inst in normalized_ops(graph):
        if not isinstance(inst, list) or len(inst) < 2 or not isinstance(inst[1], str):
            continue
        kind, result = inst[0], inst[1]
        if kind == "bin": ty = inst[3]
        elif kind == "cmp": ty = "i1"
        elif kind == "cast": ty = next((v for v in reversed(inst[3:]) if is_type(v)), "i64")
        elif kind in ("load", "alloca", "phi", "copy"): ty = inst[2]
        elif kind == "gep": ty = "ptr"
        elif kind == "select":
            inferred = next((value_types[v] for v in inst[4:]
                             if isinstance(v, str) and v in value_types), 64)
            ty = "ptr" if inferred == 64 else f"i{inferred}"
        else: continue
        value_types[result] = type_width(ty)

    for block_name in block_names:
        for inst in graph["blocks"][block_name]:
            kind = inst[0]
            if kind == "bin":
                opcode, result, variant, ty = OP.get(str(inst[2])), inst[1], str(inst[2]), inst[3]
                operands = [inst[4], inst[5]]
            elif kind == "cmp":
                variant, result, pred, ty = "cmp", inst[1], str(inst[2]), inst[3]
                opcode, operands = OP.get(pred), [inst[4], inst[5]]
            elif kind == "cast":
                variant, result = str(inst[2]), inst[1]
                ty = next((v for v in reversed(inst[3:]) if is_type(v)), inst[3])
                operands = [inst[4]]
                opcode = OP["cast"]
            elif kind == "gep":
                variant, result, ty, operands = kind, inst[1], "ptr", [inst[3], inst[5]]
                opcode = OP[kind]
            elif kind == "load":
                variant, result, ty, operands = kind, inst[1], inst[2], [inst[3]]
                opcode = OP[kind]
            elif kind == "store":
                variant, result, ty, operands = kind, None, inst[2], [inst[3], inst[4]]
                opcode = OP[kind]
            elif kind == "alloca":
                variant, result, ty, operands = kind, inst[1], inst[2], []
                opcode = OP[kind]
            elif kind == "phi":
                variant, result, ty, operands = kind, inst[1], inst[2], [v for v, _b in inst[3]]
                opcode = OP[kind]
            elif kind == "copy":
                variant, result, ty, operands = kind, inst[1], inst[2], [inst[3]]
                opcode = OP[kind]
            elif kind == "select":
                variant, result = kind, inst[1]
                width = value_types.get(result, 64)
                ty, operands = kind, [inst[2], inst[4], inst[5]]
                opcode = OP[kind]
            elif kind == "cond":
                variant, result, ty, operands = kind, None, "i1", [inst[2]]
                opcode = OP[kind]
            elif kind == "br":
                variant, result, ty, operands = kind, None, "void", []
                opcode = OP[kind]
            elif kind == "ret":
                variant, result, ty, operands = kind, None, inst[2], ([] if inst[3] is None else [inst[3]])
                opcode = OP[kind]
            else:
                raise ValueError(f"unsupported normalized SSA operation: {kind!r}")
            if opcode is None:
                raise ValueError(f"unsupported normalized SSA operation variant: {kind}:{variant}")
            width = type_width(ty, 0) if is_type(ty) else 0
            if kind == "select":
                width = value_types.get(result, 64)
            if kind == "cmp":
                width = 1
            elif kind == "store" or kind in ("br", "cond", "ret") and ty == "void":
                width = 0
            row = add_row(opcode, width, block_id[block_name])
            if isinstance(result, str) and result.startswith("%"):
                if result in row_by_name:
                    raise ValueError(f"duplicate SSA definition {result}")
                row_by_name[result] = row
            pending.append({"row": row, "block": block_id[block_name], "kind": kind,
                            "instruction": inst, "operands": operands, "variant": variant})

    def resolve(value: Any, width: int, block: int) -> int:
        if isinstance(value, str) and value.startswith("%"):
            if value not in row_by_name:
                raise ValueError(f"unbound SSA name {value}")
            return row_by_name[value]
        if isinstance(value, str) and value.startswith("b") and value[1:].isdigit():
            raise ValueError(f"basic block used as value operand: {value}")
        row = add_row(OP["const"], width or 64, block, value=signed_literal(value))
        return row

    phi_rows: list[list[int]] = []
    cfg_edges: list[list[int]] = []
    for item in pending:
        row, block, kind, inst = item["row"], item["block"], item["kind"], item["instruction"]
        operand_values = item["operands"]
        if kind in ("bin", "cmp"):
            widths = [type_width(inst[3])] * len(operand_values)
        elif kind == "cast":
            widths = [type_width(inst[3])] * len(operand_values)
        elif kind == "gep":
            widths = [64, type_width(inst[4])]
        elif kind == "load":
            widths = [64]
        elif kind == "store":
            widths = [type_width(inst[2]), 64]
        elif kind == "phi":
            widths = [type_width(inst[2])] * len(operand_values)
        elif kind == "select":
            widths = [1, rows[row][1], rows[row][1]]
        elif kind == "cond":
            widths = [1]
        elif kind == "ret":
            widths = [type_width(inst[2])]
        elif kind == "copy":
            widths = [type_width(inst[2])]
        else:
            widths = [rows[row][1]] * len(operand_values)
        values = [resolve(value, widths[i] if i < len(widths) else 64, block)
                  for i, value in enumerate(operand_values)]
        if len(values) > len(args[row]):
            raise ValueError(f"too many operands on row {row}")
        args[row][:len(values)] = values
        if kind == "phi":
            for (value, pred), source in zip(inst[3], values):
                phi_rows.append([row, block_id[pred], source])
        if kind == "br":
            dest = block_id[inst[2]]
            targets[row][0] = dest
            cfg_edges.append([block, dest])
        elif kind == "cond":
            dsts = [block_id[inst[3]], block_id[inst[4]]]
            targets[row] = dsts
            cfg_edges.extend([[block, dsts[0]], [block, dsts[1]]])

    # Memory order is represented explicitly as a conservative chain.
    last_memory = -1
    for item in pending:
        if item["kind"] in ("load", "store"):
            row = item["row"]
            mem[row] = last_memory
            last_memory = row

    # Include all source rows, then constants created while resolving operands.
    C, K, F = len(rows), len(block_names), 1
    block_rows = []
    for b, name in enumerate(block_names):
        count = sum(1 for row in rows if row[2] == b)
        block_rows.extend([0, 0, int(name == graph.get("entry")), count])
    raw = {
        "counts": [C, C, K, len(cfg_edges), len(phi_rows), len(cfg_edges), 0, F],
        "rows": [v for row in rows for v in row],
        "args": [v for row in args for v in row],
        "targets": [v for row in targets for v in row], "mem": mem, "call": call,
        "order": list(range(C)), "edges": [v for edge in cfg_edges for v in edge],
        "blocks": block_rows, "phi": [v for row in phi_rows for v in row],
        "live": live, "producer": [0], "active": [1] * C,
        "reach": [1] * K, "rep": [-1] * C,
    }
    ext = {"B": 1, "C": C, "E": C, "K": K, "F": F, "G": len(cfg_edges),
           "P": len(phi_rows), "O": 64}
    packet = make_packet(ext, raw, {
        "program_id": f"G4B19R13:{key[:16]}", "source_family": family,
        "source_sha256": key, "teacher_bank": "R13",
        "teacher_transform_id": transform_ids[0], "split": family_split(family),
    })
    return packet


def load_rule_map() -> dict[int, dict]:
    exact = json.loads((SOURCE / "bank.json").read_text(encoding="utf-8"))
    parameterized = json.loads((SOURCE / "parameter_bank.json").read_text(encoding="utf-8"))
    cross = json.loads((SOURCE / "cross_bank.json").read_text(encoding="utf-8"))
    rules = {int(e["id"]): {"category": "exact", "entry": e} for e in exact}
    rules.update({332 + int(e["id"]): {"category": "parameterized", "entry": e} for e in parameterized})
    rules.update({593 + int(e["id"]): {"category": "cross_teacher", "entry": e} for e in cross})
    if set(rules) != set(range(750)):
        raise ValueError("R13 source rule bank does not map to all 750 output IDs")
    return rules


def build() -> dict:
    bank = json.loads((SOURCE / "bank.json").read_text(encoding="utf-8"))
    labels = json.loads((SOURCE / "all_labels.json").read_text(encoding="utf-8"))
    rules = load_rule_map()
    by_key = {entry["source_key"]: entry for entry in bank}
    OUT.mkdir(parents=True, exist_ok=True)
    records = []
    output = OUT / "corpus.jsonl"
    with output.open("w", encoding="utf-8", newline="\n") as stream:
        for index, label in enumerate(labels):
            key, ids = label["key"], sorted(set(int(x) for x in label["ids"]))
            if key not in by_key or not ids or any(x not in rules for x in ids):
                raise ValueError(f"label record {index} lacks an exact source graph or rule mapping")
            source_entry = by_key[key]
            source = (source_entry.get("sources") or [{}])[0]
            family = "G4B19R13/" + "/".join(str(source.get(k, "unknown")) for k in ("library", "unit", "function"))
            transform_ids = [f"ssa:G4B19R13:{i:03d}" for i in ids]
            packet = packet_from_graph(source_entry["before"], key, family, transform_ids)
            payload = {"before": source_entry["before"], "label_ids": ids,
                       "rule_targets": [rules[i] for i in ids], "source_observations": source_entry.get("sources", [])}
            record = {"packet": packet, "labels": {
                "locator_positive_sites": [packet["extents"]["C"] + packet["extents"]["K"]],
                "selector": [{"site_id": packet["extents"]["C"] + packet["extents"]["K"],
                              "transform_ids": transform_ids}],
                "outcome": "positive"}, "source_payload": payload}
            stream.write(json.dumps(record, separators=(",", ":")) + "\n")
            records.append(record)

    counts = Counter(i for row in labels for i in row["ids"])
    manifest = {
        "schema": "ssa-g4b19r13-import-v1",
        "source_files": {name: hashlib.sha256((SOURCE / name).read_bytes()).hexdigest()
                         for name in ("bank.json", "parameter_bank.json", "cross_bank.json", "all_labels.json")},
        "dataset": output.name, "records": len(records), "unique_rule_ids": len(counts),
        "label_pairs": sum(counts.values()), "multi_label_records": sum(len(r["labels"]["selector"][0]["transform_ids"]) > 1 for r in records),
        "records_by_split": dict(Counter(r["packet"]["provenance"]["split"] for r in records)),
        "records_by_library": dict(Counter(r["packet"]["provenance"]["source_family"].split("/")[1] for r in records)),
        "rule_ids": {"exact": [0, 331], "parameterized": [332, 592], "cross_teacher": [593, 749]},
        "qualification": "training_only; normalized-contract evidence is not a production adapter qualification",
        "opcode_select": OP["select"],
    }
    (OUT / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    class_map = [{"transformation_id": f"ssa:G4B19R13:{i:03d}", "global_id": i,
                  "category": rules[i]["category"], "source_local_id": i if i < 332 else i - 332 if i < 593 else i - 593,
                  "qualification": "research_only_unqualified"} for i in range(750)]
    (OUT / "class_map.json").write_text(json.dumps(class_map, indent=2) + "\n", encoding="utf-8")
    return manifest


def main() -> int:
    print(json.dumps(build(), indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
