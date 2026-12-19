"""Version 2 SSA common representation.

The representation has a lossless JSON value, an open-vocabulary graph
projection, and references to exact binary tensor slices. The JSON value is
the source of truth; graph edges and tensor views are indexable projections.
"""
from __future__ import annotations

import base64
import hashlib
import json
import math
from typing import Any

SCHEMA = "ssa-common-example-v2"


def canonical_json(value: Any) -> bytes:
    return json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"),
                      allow_nan=False).encode("utf-8")


def encode_value(value: Any) -> dict[str, Any]:
    """Encode JSON-compatible values with explicit types and exact scalars."""
    if value is None:
        return {"type": "null"}
    if isinstance(value, bool):
        return {"type": "bool", "value": value}
    if isinstance(value, int):
        return {"type": "integer", "decimal": str(value)}
    if isinstance(value, float):
        if not math.isfinite(value):
            raise ValueError("non-finite float cannot be represented in JSON source data")
        return {"type": "float64", "hex": value.hex()}
    if isinstance(value, str):
        return {"type": "string", "value": value}
    if isinstance(value, list):
        return {"type": "list", "items": [encode_value(x) for x in value]}
    if isinstance(value, dict):
        if not all(isinstance(k, str) for k in value):
            raise ValueError("object keys must be strings")
        return {"type": "object", "fields": [
            {"key": k, "value": encode_value(v)} for k, v in value.items()]}
    raise TypeError(f"unsupported value type: {type(value).__name__}")


def decode_value(value: dict[str, Any]) -> Any:
    kind = value["type"]
    if kind == "null": return None
    if kind == "bool": return value["value"]
    if kind == "integer": return int(value["decimal"])
    if kind == "float64": return float.fromhex(value["hex"])
    if kind == "string": return value["value"]
    if kind == "list": return [decode_value(v) for v in value["items"]]
    if kind == "object": return {f["key"]: decode_value(f["value"]) for f in value["fields"]}
    raise ValueError(f"unknown typed value kind: {kind}")


def generic_graph(value: Any) -> dict[str, Any]:
    """Declare the JSON value as an implicit, fully lossless containment graph.

    Object fields and list items are the graph's outgoing edges. Their names or
    indices are the edge roles. Keeping this as a view avoids serializing the
    same graph twice; consumers can materialize node/edge arrays on demand.
    """
    del value  # The graph view points to the adjacent value field.
    return {"encoding": "typed-value-containment-v1", "root": "$",
            "relation_vocabulary": ["contains"],
            "edge_role_encoding": "object-key-or-list-index"}


def semantic_graph_views(value: Any) -> list[dict[str, Any]]:
    """Normalize embedded SSA/CFG node-and-edge graphs to common typed graphs.

    Unknown node attributes and relation kinds are retained verbatim. The
    original payload remains available alongside these projections.
    """
    views: list[dict[str, Any]] = []

    def walk(v: Any, path: str) -> None:
        if isinstance(v, dict):
            nodes = v.get("nodes")
            edges = v.get("edges")
            if isinstance(nodes, list) and isinstance(edges, list):
                id_map = {}
                normalized_nodes = []
                for i, node in enumerate(nodes):
                    source_id = node.get("id", i) if isinstance(node, dict) else i
                    canonical_id = f"n{i}"
                    id_map[str(source_id)] = canonical_id
                    attrs = dict(node) if isinstance(node, dict) else {"value": node}
                    op = attrs.pop("op", attrs.pop("kind", "unknown"))
                    normalized_nodes.append({"id": canonical_id, "kind": "ssa_value",
                                             "op": op, "attributes": attrs,
                                             "source_index": i})
                normalized_relations = []
                unresolved = []

                def add_relation(src: Any, dst: Any, kind: Any, attrs: Any = None) -> None:
                    src_id, dst_id = id_map.get(str(src)), id_map.get(str(dst))
                    relation = {"kind": str(kind), "source": src_id or str(src),
                                "target": dst_id or str(dst), "attributes": attrs or {}}
                    if src_id is None or dst_id is None:
                        unresolved.append(relation)
                    else:
                        normalized_relations.append(relation)

                for edge in edges:
                    if isinstance(edge, list) and len(edge) >= 2:
                        src, dst = edge[:2]
                        kind = edge[2] if len(edge) > 2 else "edge"
                        attrs = {"port": edge[3]} if len(edge) > 3 else {}
                        add_relation(src, dst, kind, attrs)
                    elif isinstance(edge, dict):
                        src = edge.get("src", edge.get("from", edge.get("source")))
                        dst = edge.get("dst", edge.get("to", edge.get("target")))
                        kind = edge.get("kind", edge.get("relation", "edge"))
                        attrs = {k: val for k, val in edge.items()
                                 if k not in ("src", "from", "source", "dst", "to", "target", "kind", "relation")}
                        add_relation(src, dst, kind, attrs)

                # Scalar graph families encode operands on each node instead of
                # using their top-level edges array.
                for i, node in enumerate(nodes):
                    if isinstance(node, dict):
                        for port, operand in enumerate(node.get("operands", [])):
                            add_relation(operand, i, "operand", {"port": port})

                for bi, block in enumerate(v.get("blocks", [])):
                    if not isinstance(block, dict):
                        continue
                    block_id = f"b{bi}"
                    normalized_nodes.append({"id": block_id, "kind": "basic_block",
                                             "op": "block", "attributes": dict(block),
                                             "source_index": bi})
                    for member in block.get("nodes", []):
                        node_id = id_map.get(str(member))
                        if node_id is None:
                            unresolved.append({"kind": "block_member", "source": str(member),
                                               "target": block_id, "attributes": {}})
                        else:
                            normalized_relations.append({"kind": "block_member", "source": node_id,
                                                         "target": block_id, "attributes": {}})
                for key in ("inputs", "outputs"):
                    for j, ref in enumerate(v.get(key, [])):
                        node_id = id_map.get(str(ref))
                        boundary = f"${key}:{j}"
                        normalized_nodes.append({"id": boundary, "kind": "interface", "op": key[:-1],
                                                 "attributes": {"position": j}, "source_index": j})
                        rel = {"kind": "interface_value", "source": boundary if key == "inputs" else node_id,
                               "target": node_id if key == "inputs" else boundary,
                               "attributes": {"direction": key, "position": j}}
                        if node_id is None:
                            unresolved.append(rel)
                        else:
                            normalized_relations.append(rel)

                views.append({"view_path": path, "nodes": normalized_nodes,
                              "relations": normalized_relations, "unresolved_links": unresolved,
                              "relation_vocabulary": sorted({r["kind"] for r in normalized_relations + unresolved})})
            for key, child in v.items():
                walk(child, f"{path}/{_escape(key)}")
        elif isinstance(v, list):
            for i, child in enumerate(v):
                walk(child, f"{path}/{i}")

    walk(value, "$")
    return views


def _escape(token: str) -> str:
    return token.replace("~", "~0").replace("/", "~1")


def make_example(*, example_id: str, source_path: str, source_index: int,
                 bank_id: str, record: Any, labels: dict[str, Any] | None = None,
                 tensor_views: list[dict[str, Any]] | None = None) -> dict[str, Any]:
    raw = canonical_json(record)
    return {
        "schema": SCHEMA,
        "example_id": example_id,
        "provenance": {"source_path": source_path.replace("\\", "/"),
                       "source_index": source_index, "bank_id": bank_id,
                       "source_record_sha256": hashlib.sha256(raw).hexdigest()},
        "labels": labels or {},
        "input": {"value": record, "graph": generic_graph(record),
                  "semantic_graphs": semantic_graph_views(record),
                  "tensor_views": tensor_views or []},
    }


def tensor_descriptor(path: str, *, dtype: str, shape: list[int], sha256: str,
                      row_axis: int | None = None) -> dict[str, Any]:
    """Reference a separately stored exact binary tensor; never cast values."""
    return {"path": path.replace("\\", "/"), "dtype": dtype,
            "endianness": "little" if dtype.startswith("<") else "not-applicable",
            "shape": shape, "sha256": sha256, "row_axis": row_axis}


def tensor_row_view(tensor_id: str, row: int, shape: list[int]) -> dict[str, Any]:
    return {"tensor_id": tensor_id, "slice": [{"axis": 0, "index": row}],
            "result_shape": shape[1:]}

