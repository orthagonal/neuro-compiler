"""Convert all R13 function snapshots into explicit normalized graph records.

The output preserves each source instruction verbatim while exposing function,
argument, block, instruction, value-use, CFG, and phi-input relations as graph
nodes and edges. This is an intermediate representation for later native E2
conversion; it is not itself an executable compiler rule bank.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_BANK = ROOT / "optimization_training/ssa_unified/r13_rewrite_ir.json"
DEFAULT_OUT = ROOT / "optimization_training/ssa_unified/r13_function_graphs.jsonl"


def canonical(value: Any) -> str:
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def value_refs(value: Any, path: list[int] | None = None):
    path = path or []
    if isinstance(value, str) and value.startswith("%"):
        yield value, path
    elif isinstance(value, list):
        for i, item in enumerate(value):
            yield from value_refs(item, path + [i])


def function_graph(source: dict[str, Any]) -> dict[str, Any]:
    blocks = source.get("blocks")
    if not isinstance(blocks, dict) or source.get("entry") not in blocks:
        raise ValueError("missing blocks or invalid entry block")
    nodes: list[dict[str, Any]] = [{"id": "function", "kind": "function",
        "return_type": source.get("ret"), "raw_args": source.get("args", [])}]
    edges: list[dict[str, Any]] = []
    def add_edge(src: str, dst: str, kind: str, **attrs: Any) -> None:
        edges.append({"src": src, "dst": dst, "kind": kind, **attrs})

    arg_ids: dict[str, str] = {}
    for port, arg in enumerate(source.get("args", [])):
        if not isinstance(arg, list) or len(arg) != 2:
            raise ValueError("malformed function argument")
        typ, name = str(arg[0]), str(arg[1])
        node_id = f"arg:{port}"
        arg_ids[name] = node_id
        nodes.append({"id": node_id, "kind": "argument", "port": port,
                      "type": typ, "name": name})
        add_edge("function", node_id, "argument", port=port)

    block_ids = {str(name): f"block:{i}" for i, name in enumerate(blocks)}
    inst_ids: dict[tuple[str, int], str] = {}
    definitions: dict[str, str] = {}
    for block_name, rows in blocks.items():
        if not isinstance(rows, list):
            raise ValueError(f"block {block_name} is not a row list")
        bid = block_ids[str(block_name)]
        nodes.append({"id": bid, "kind": "basic_block", "source_name": str(block_name)})
        add_edge("function", bid, "function_block")
        if str(block_name) == str(source["entry"]):
            add_edge("function", bid, "entry_block")
        for ordinal, row in enumerate(rows):
            if not isinstance(row, list) or not row or not isinstance(row[0], str):
                raise ValueError(f"malformed instruction in {block_name}:{ordinal}")
            iid = f"inst:{len(inst_ids)}"
            inst_ids[(str(block_name), ordinal)] = iid
            nodes.append({"id": iid, "kind": "instruction", "op": row[0],
                          "block": bid, "ordinal": ordinal, "raw": row})
            add_edge(bid, iid, "block_instruction", ordinal=ordinal)
            if len(row) > 1 and isinstance(row[1], str) and row[1].startswith("%"):
                if row[1] in definitions:
                    raise ValueError(f"multiple definitions of {row[1]}")
                definitions[row[1]] = iid

    for block_name, rows in blocks.items():
        for ordinal, row in enumerate(rows):
            iid = inst_ids[(str(block_name), ordinal)]
            op = row[0]
            if op == "br":
                target = next((str(x) for x in reversed(row[1:]) if str(x) in block_ids), None)
                if target is None:
                    raise ValueError("branch target is not a known block")
                add_edge(iid, block_ids[target], "cfg", branch="unconditional")
            elif op == "cond":
                if len(row) < 5 or row[3] not in block_ids or row[4] not in block_ids:
                    raise ValueError("conditional branch target is not a known block")
                add_edge(iid, block_ids[str(row[3])], "cfg", branch="true", port=0)
                add_edge(iid, block_ids[str(row[4])], "cfg", branch="false", port=1)
            if op == "phi":
                incoming = row[3] if len(row) > 3 else []
                if not isinstance(incoming, list):
                    raise ValueError("malformed phi incoming list")
                for port, pair in enumerate(incoming):
                    if not isinstance(pair, list) or len(pair) != 2 or str(pair[1]) not in block_ids:
                        raise ValueError("malformed phi input or predecessor")
                    ref, pred = pair
                    source_id = arg_ids.get(str(ref), definitions.get(str(ref)))
                    if source_id is None and isinstance(ref, str) and ref.startswith("%"):
                        raise ValueError(f"unresolved phi value {ref}")
                    if source_id is not None:
                        add_edge(source_id, iid, "phi_input", port=port,
                                 predecessor=block_ids[str(pred)])
                    else:
                        add_edge(iid, iid, "phi_literal", port=port,
                                 predecessor=block_ids[str(pred)], value=ref)
                continue

            # The raw row is retained in full. These edges expose every SSA
            # value use without trying to reinterpret constants or op attrs.
            start = 2 if op != "ret" else 2
            for ref, path in value_refs(row[start:]):
                full_path = path[:]
                source_id = arg_ids.get(ref, definitions.get(ref))
                if source_id is None:
                    raise ValueError(f"unresolved SSA value {ref} at {iid}")
                add_edge(source_id, iid, "value_use", path=full_path)

    result = {"schema": "r13-function-graph-v1", "root": "function",
              "nodes": nodes, "edges": edges,
              "source_graph": source}
    result["graph_sha256"] = hashlib.sha256(canonical(result).encode()).hexdigest()
    return result


def convert(bank: dict[str, Any]) -> list[dict[str, Any]]:
    records = []
    for rule in bank["rules"]:
        before = function_graph(rule["match"]["graph"])
        after = function_graph(rule["result"]["graph"])
        records.append({"schema": "r13-graph-rewrite-example-v1",
            "transformation_id": rule["id"], "source": rule["source"],
            "before": before, "after": after,
            "edit": {"op": "replace_function_graph", "graph": after},
            "native_e2_state": "requires_semantic_and_runtime_adapter"})
    return records


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--bank", type=Path, default=DEFAULT_BANK)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    args = ap.parse_args()
    bank = json.loads(args.bank.read_text(encoding="utf-8"))
    records = convert(bank)
    if len(records) != bank["rule_count"]:
        raise ValueError("did not preserve every rule")
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with args.out.open("w", encoding="utf-8", newline="\n") as out:
        for record in records:
            out.write(canonical(record) + "\n")
    print(json.dumps({"schema": "r13-function-graph-corpus-v1",
        "rules": len(records), "before_graph_nodes": sum(len(r["before"]["nodes"]) for r in records),
        "after_graph_nodes": sum(len(r["after"]["nodes"]) for r in records),
        "records_with_cfg": sum(any(e["kind"] == "cfg" for e in r["before"]["edges"]) for r in records),
        "records_with_phi": sum(any(e["kind"] == "phi_input" for e in r["before"]["edges"]) for r in records),
        "output": str(args.out)}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
