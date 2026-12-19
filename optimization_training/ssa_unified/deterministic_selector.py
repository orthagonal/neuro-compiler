"""One deterministic selector for qualified SSA transformation families.

This is a deterministic selector, not an edit engine. It returns only stable
lookup-table IDs whose source contract matches the frozen E2 packet. Family
recognizers are internal rule matchers under one selector and one stable-ID
namespace; they are not separate selector models or independently invoked
banks. Legality adapters still validate and commit proposals.
"""
from __future__ import annotations

import json
import re
from dataclasses import dataclass
from pathlib import Path
from typing import Any

try:
    from .common_packet import SCHEMA, PACKET_ARRAYS, validate_extents, _shape
except ImportError:
    from common_packet import SCHEMA, PACKET_ARRAYS, validate_extents, _shape


# Values frozen in selfhost/b3/ops.h and used by add_next_banks.k5_packet.
OP = {"input": 2, "arg": 2, "const": 3, "add": 7, "sub": 8, "mul": 9,
      "and": 14, "or": 15, "xor": 16, "shl": 17, "ashr": 18, "lshr": 19, "copy": 58}
TYPE_WIDTH = {6: 32, 8: 64}


@dataclass(frozen=True)
class Rule:
    transformation_id: str
    source_bank: str
    source_local_id: int
    before: dict[str, Any]
    after: dict[str, Any]
    benefit: int
    operation_count: int
    exact_function_rows: bool = False


def _operation_count(graph: dict[str, Any]) -> int:
    return sum(node.get("op") not in ("input", "const") for node in graph.get("nodes", []))


def expand_rotate_graph(graph: dict[str, Any]) -> dict[str, Any]:
    """Lower fixed-width rotate nodes to the frozen B3 shift/or graph form."""
    nodes = [dict(n, attrs=dict(n.get("attrs", {})), operands=list(n.get("operands", [])))
             for n in graph.get("nodes", [])]
    by_id = {int(n["id"]): n for n in nodes}
    next_id = max(by_id, default=-1) + 1
    for node in list(nodes):
        if node.get("op") not in ("rotl", "rotr"):
            continue
        operands = node["operands"]
        width = int(node.get("type", {}).get("bits", 0))
        if len(operands) != 2 or width not in (32, 64):
            raise ValueError("rotate graph must have two operands and 32/64-bit width")
        count = by_id.get(int(operands[1]))
        if not count or count.get("op") != "const":
            raise ValueError("only constant-count rotates lower to the frozen packet")
        amount = int(count.get("attrs", {}).get("value", -1))
        if not 0 < amount < width:
            raise ValueError("rotate count must be strictly between zero and the bit width")
        complement = next_id; next_id += 1
        shift_a = next_id; next_id += 1
        shift_b = next_id; next_id += 1
        nodes.extend([
            {"id": complement, "op": "const", "type": dict(node["type"]),
             "attrs": {"value": width - amount}, "operands": []},
            {"id": shift_a, "op": "lshr" if node["op"] == "rotr" else "shl",
             "type": dict(node["type"]), "attrs": {}, "operands": [operands[0], operands[1]]},
            {"id": shift_b, "op": "shl" if node["op"] == "rotr" else "lshr",
             "type": dict(node["type"]), "attrs": {}, "operands": [operands[0], complement]},
        ])
        by_id.update({int(n["id"]): n for n in nodes})
        node["op"] = "or"
        node["operands"] = [shift_a, shift_b]
    ordered: list[dict[str, Any]] = []
    visited: set[int] = set()
    active: set[int] = set()

    def emit(node_id: int) -> None:
        if node_id in visited: return
        if node_id in active or node_id not in by_id:
            raise ValueError("rotate expansion produced an invalid or cyclic graph")
        active.add(node_id)
        for operand in by_id[node_id].get("operands", []):
            emit(int(operand))
        active.remove(node_id); visited.add(node_id); ordered.append(by_id[node_id])

    for output in graph.get("outputs", []): emit(int(output))
    for node in nodes:
        if int(node["id"]) not in visited: emit(int(node["id"]))
    return {**graph, "nodes": ordered}


def _r9_graph(expression: Any, width: int) -> dict[str, Any] | None:
    """Translate an XR4 expression recipe to the common scalar graph form."""
    if not isinstance(expression, list) or not expression:
        return None
    nodes: list[dict[str, Any]] = []
    variables: dict[int, int] = {}

    def visit(term: Any) -> int:
        if not isinstance(term, list):
            raise ValueError("XR4 expression node must be a list")
        if len(term) == 2 and term[0] == "v":
            port = int(term[1])
            if port < 0: raise ValueError("negative XR4 variable")
            if port not in variables:
                variables[port] = len(nodes)
                nodes.append({"id": variables[port], "op": "input", "type": {"bits": width},
                              "attrs": {"port": port}, "operands": []})
            return variables[port]
        if len(term) == 2 and term[0] == "c":
            node_id = len(nodes)
            nodes.append({"id": node_id, "op": "const", "type": {"bits": width},
                          "attrs": {"value": int(term[1])}, "operands": []})
            return node_id
        if len(term) != 3 or term[0] not in OP:
            raise ValueError("unsupported XR4 operation")
        left, right = visit(term[1]), visit(term[2])
        node_id = len(nodes)
        nodes.append({"id": node_id, "op": term[0], "type": {"bits": width},
                      "attrs": {}, "operands": [left, right]})
        return node_id

    try:
        root = visit(expression)
    except (TypeError, ValueError):
        return None
    return {"encoding": "scalar-bv-v1", "nodes": nodes, "outputs": [root]}


def _gimple_scalar_graph(snapshot: Any) -> dict[str, Any] | None:
    """Parse the restricted straight-line unsigned GIMPLE R10 SSA snapshots."""
    if not isinstance(snapshot, list) or not snapshot or not isinstance(snapshot[0], str): return None
    header = snapshot[0].strip()
    signature = re.search(r"^(.*?)\s+[A-Za-z_$][\w.$]*\s*\((.*)\)$", header)
    if not signature: return None

    def width_of(typ: str) -> int:
        t = " ".join(typ.split())
        if t in ("xxh_u32", "unsigned int"): return 32
        if t in ("xxh_u64", "unsigned long", "long unsigned int", "long long unsigned int"): return 64
        return 0

    result_width = width_of(signature.group(1).strip())
    if not result_width: return None
    nodes: list[dict[str, Any]] = []
    env: dict[str, int] = {}

    def add(op: str, width: int, operands: list[int] | None = None, attrs: dict[str, Any] | None = None) -> int:
        nid = len(nodes)
        nodes.append({"id": nid, "op": op, "type": {"bits": width},
                      "attrs": attrs or {}, "operands": operands or []})
        return nid

    params = signature.group(2).strip()
    if params and params != "void":
        for port, param in enumerate(params.split(",")):
            parts = param.strip().rsplit(None, 1)
            if len(parts) != 2: return None
            width = width_of(parts[0]); name = parts[1].strip()
            if not width: return None
            env[name] = add("arg", width, attrs={"port": port})

    def value(token: str, width: int) -> int | None:
        token = token.strip()
        if re.fullmatch(r"-?\d+", token):
            return add("const", width, attrs={"value": int(token)})
        formal = re.fullmatch(r"([\w.$]+)_\d+\(D\)", token)
        if formal and formal.group(1) in env: return env[formal.group(1)]
        return env.get(token)

    ret = None
    assign_re = re.compile(r"^([\w.$]+)\s*=\s*(.*?)\s*;\s*$")
    for line in snapshot[1:]:
        line = line.strip()
        if not line or line in ("{", "}") or line.startswith(("<bb", "return")):
            if line.startswith("return "):
                expr = line[len("return "):].rstrip(";").strip()
                ret = value(expr, result_width)
                if ret is None: return None
            continue
        if line.startswith(("unsigned ", "long ", "xxh_u")): continue
        match = assign_re.match(line)
        if not match: return None
        lhs, expr = match.groups()
        width = result_width
        op_match = re.fullmatch(r"(.+?)\s+(r>>|>>|\+|\*|\^|&)\s+(.+)", expr)
        if op_match:
            left_s, token, right_s = op_match.groups()
            left, right = value(left_s, width), value(right_s, width)
            if left is None or right is None: return None
            op = {"+": "add", "*": "mul", "^": "xor", "&": "and",
                  ">>": "lshr", "r>>": "rotr"}[token]
            env[lhs] = add(op, width, [left, right])
        else:
            src = value(expr, width)
            if src is None: return None
            env[lhs] = add("copy", width, [src])
    if ret is None: return None
    return {"encoding": "scalar-bv-v1", "nodes": nodes, "outputs": [ret]}


def _llvm_scalar_graph(snapshot: Any) -> dict[str, Any] | None:
    """Parse one-block integer LLVM snapshots used by the proved R10 SSA rules."""
    if not isinstance(snapshot, dict) or len(snapshot.get("blocks", [])) != 1: return None
    signature = snapshot.get("signature", {})
    ret_width = {"i32": 32, "i64": 64}.get(signature.get("ret"))
    if not ret_width: return None
    nodes: list[dict[str, Any]] = []
    env: dict[str, int] = {}

    def add(op: str, width: int, operands: list[int] | None = None, attrs: dict[str, Any] | None = None) -> int:
        nid = len(nodes)
        nodes.append({"id": nid, "op": op, "type": {"bits": width},
                      "attrs": attrs or {}, "operands": operands or []})
        return nid

    widths = {"i32": 32, "i64": 64}
    for port, ty in enumerate(signature.get("args", [])):
        width = widths.get(ty)
        if not width: return None
        env[f"%a{port}"] = add("arg", width, attrs={"port": port})

    def value(token: str, width: int) -> int | None:
        token = token.strip()
        if re.fullmatch(r"-?\d+", token): return add("const", width, attrs={"value": int(token)})
        return env.get(token)

    ret = None
    for raw in snapshot["blocks"][0][1]:
        line = raw.strip()
        if line.startswith("ret "):
            m = re.fullmatch(r"ret\s+i(?:32|64)\s+(.+)", line)
            if not m: return None
            ret = value(m.group(1), ret_width)
            if ret is None: return None
            continue
        m = re.fullmatch(r"%(v\d+)\s*=\s*(add|sub|mul|and|or|xor|shl|lshr)\s+(i32|i64)\s+(.+)", line)
        if m:
            name, op, ty, operands_s = m.groups(); width = widths[ty]
            parts = [x.strip() for x in operands_s.split(",")]
            if len(parts) != 2: return None
            left, right = value(parts[0], width), value(parts[1], width)
            if left is None or right is None: return None
            env[f"%{name}"] = add(op, width, [left, right]); continue
        m = re.fullmatch(r"%(v\d+)\s*=\s*call\s+i(32|64)\s+@llvm\.fshl\.i(?:32|64)\((.*)\)", line)
        if m:
            name, width_s, operands_s = m.groups(); width = int(width_s)
            parts = [x.strip().rsplit(" ", 1)[-1] for x in operands_s.split(",")]
            if len(parts) != 3 or parts[0] != parts[1]: return None
            source, shift = value(parts[0], width), value(parts[2], width)
            if source is None or shift is None: return None
            env[f"%{name}"] = add("rotl", width, [source, shift]); continue
        return None
    if ret is None: return None
    return {"encoding": "scalar-bv-v1", "nodes": nodes, "outputs": [ret]}


def _load_rules(table: dict[str, Any]) -> list[Rule]:
    if table.get("schema") != "ssa-transformation-table-v1":
        raise ValueError("unsupported SSA transformation table")
    rules = []
    for entry in table["entries"]:
        if entry.get("qualification") != "qualified_experimental" or entry.get("source_bank") not in ("R7/ssa", "R9/xr4", "R10/ssa"):
            continue
        payload = entry.get("parameters", {})
        exact_function_rows = False
        if entry.get("source_bank") == "R9/xr4":
            if not payload.get("enabled") or payload.get("proof") != "unsat":
                continue
            width = int(payload.get("width", 0))
            before, after = _r9_graph(payload.get("source"), width), _r9_graph(payload.get("destination"), width)
        elif entry.get("source_bank") == "R10/ssa":
            recipe = payload.get("recipe", {})
            if recipe.get("proof_contract", {}).get("status") != "proved": continue
            if recipe.get("stage") == "gimple":
                before, after = _gimple_scalar_graph(recipe.get("source")), _gimple_scalar_graph(recipe.get("destination"))
            elif recipe.get("stage") == "llvm_ir":
                before, after = _llvm_scalar_graph(recipe.get("source")), _llvm_scalar_graph(recipe.get("destination"))
            else:
                continue
            if before is None or after is None: continue
            try:
                before, after = expand_rotate_graph(before), expand_rotate_graph(after)
            except ValueError:
                continue
            exact_function_rows = True
        else:
            before, after = payload.get("before"), payload.get("after")
            if entry.get("source_bank") == "R7/ssa" and isinstance(before, dict) and isinstance(after, dict):
                try:
                    before, after = expand_rotate_graph(before), expand_rotate_graph(after)
                except ValueError:
                    continue
        if not isinstance(before, dict) or not isinstance(after, dict):
            continue
        if before.get("encoding") != "scalar-bv-v1" or after.get("encoding") != "scalar-bv-v1":
            continue
        if len(before.get("outputs", [])) != 1 or len(after.get("outputs", [])) != 1:
            continue
        operations = {n.get("op") for n in before.get("nodes", [])}
        if not operations <= OP.keys():
            continue
        rules.append(Rule(entry["transformation_id"], entry["source_bank"], int(entry["source_local_id"]),
                          before, after, max(0, _operation_count(before) - _operation_count(after)),
                          _operation_count(before), exact_function_rows))
    return rules


class DeterministicSSASelector:
    """Unified exact selector for qualified R7, R13, E14 and E6 SSA rules."""

    def __init__(self, table: dict[str, Any] | Path):
        if isinstance(table, Path):
            table = json.loads(table.read_text(encoding="utf-8"))
        self.rules = _load_rules(table)
        self.table = {e["transformation_id"]: e for e in table["entries"]
                      if e.get("qualification") == "qualified_experimental"}
        self.rules_by_source = {}
        for entry in self.table.values():
            self.rules_by_source.setdefault(entry["source_bank"], {})[entry["source_local_id"]] = entry
        self.by_root: dict[tuple[str, int], list[Rule]] = {}
        for rule in self.rules:
            nodes = {int(n["id"]): n for n in rule.before["nodes"]}
            root = nodes[int(rule.before["outputs"][0])]
            width = int(root.get("type", {}).get("bits", 0))
            self.by_root.setdefault((root["op"], width), []).append(rule)
        for rules in self.by_root.values():
            rules.sort(key=lambda r: r.transformation_id)

    @staticmethod
    def _packet_rows(packet: dict[str, Any]) -> tuple[dict[str, Any], int, int]:
        if packet.get("schema") != SCHEMA:
            raise ValueError("unsupported common SSA packet")
        ext = validate_extents(packet["extents"])
        raw = packet["raw"]
        if not isinstance(raw, dict):
            raise ValueError("packet raw arrays must be an object")
        for name in PACKET_ARRAYS:
            if name not in raw:
                raise ValueError(f"packet is missing {name}")
            if len(raw[name]) != _shape(ext, name):
                raise ValueError(f"packet array {name} does not match frozen E2 extents")
        B, C = int(ext["B"]), int(ext["C"])
        return raw, B, C

    @staticmethod
    def _row(raw: dict[str, Any], index: int) -> list[int]:
        return raw["rows"][index * 7:(index + 1) * 7]

    def _match(self, rule: Rule, raw: dict[str, Any], C: int, batch: int,
               root_row: int) -> dict[str, Any] | None:
        graph = rule.before
        nodes = {int(n["id"]): n for n in graph["nodes"]}
        root_id = int(graph["outputs"][0])
        function = self._row(raw, root_row)[3]
        block = self._row(raw, root_row)[2]
        lo, hi = batch * C, (batch + 1) * C
        mapping: dict[int, int] = {}
        active: set[int] = set()
        op_rows: set[int] = set()

        def match(pattern_id: int, actual: int) -> bool:
            if actual < lo or actual >= hi:
                return False
            if pattern_id in mapping:
                return mapping[pattern_id] == actual
            if pattern_id in active:
                return False
            pattern = nodes.get(pattern_id)
            if pattern is None:
                return False
            row = self._row(raw, actual)
            if row[1] not in TYPE_WIDTH or TYPE_WIDTH[row[1]] != int(pattern.get("type", {}).get("bits", 0)):
                return False
            if row[3] != function or row[2] != block or not raw["live"][actual]:
                return False
            pat_op = pattern.get("op")
            expected_op = OP.get(pat_op)
            if expected_op is None:
                return False
            if pat_op == "input":
                # K5's input nodes are typed value placeholders. They may bind
                # to any same-function SSA value, but repeated uses share one ID.
                mapping[pattern_id] = actual
                return True
            if pat_op == "arg":
                port = int(pattern.get("attrs", {}).get("port", -1))
                if row[0] != OP["arg"] or row[5] != port or any(int(x) != -1 for x in raw["args"][actual*32:(actual+1)*32]):
                    return False
            if row[0] != expected_op:
                return False
            if pat_op == "const":
                attrs = pattern.get("attrs", {})
                if "value" not in attrs:
                    return False
                width = TYPE_WIDTH[row[1]]
                expected_value = int(attrs["value"]) & ((1 << width) - 1)
                actual_value = int(row[5]) & ((1 << width) - 1)
                if actual_value != expected_value:
                    return False
            operands = [int(x) for x in pattern.get("operands", [])]
            actual_args = raw["args"][actual * 32:(actual + 1) * 32]
            arity = sum(value >= 0 for value in actual_args)
            if arity != len(operands):
                return False
            mapping[pattern_id] = actual
            active.add(pattern_id)
            for port, operand in enumerate(operands):
                source = actual_args[port]
                if source < 0 or not match(operand, source):
                    mapping.pop(pattern_id, None)
                    active.remove(pattern_id)
                    return False
            active.remove(pattern_id)
            op_rows.add(actual)
            return True

        if not match(root_id, root_row):
            return None
        if len(mapping) != len(nodes):
            return None
        bindings = {str(pid): actual for pid, actual in sorted(mapping.items())
                    if nodes[pid].get("op") == "input"}
        return {"root_row": root_row, "matched_rows": sorted(set(mapping.values())),
                "operation_rows": sorted(op_rows), "input_bindings": bindings}

    def _scalar_graph_candidates(self, packet: dict[str, Any]) -> list[dict[str, Any]]:
        raw, B, C = self._packet_rows(packet)
        found = []
        for batch in range(B):
            for row in range(batch * C, (batch + 1) * C):
                op, typ = self._row(raw, row)[:2]
                width = TYPE_WIDTH.get(typ)
                if width is None:
                    continue
                # Reverse map the frozen B3 opcode to the table's operation.
                op_name = next((name for name, code in OP.items() if code == op), None)
                if op_name is None:
                    continue
                for rule in self.by_root.get((op_name, width), []):
                    match = self._match(rule, raw, C, batch, row)
                    if match is not None:
                        if rule.exact_function_rows:
                            function = self._row(raw, row)[3]
                            function_rows = [q for q in range(batch*C, (batch+1)*C)
                                             if raw["live"][q] and self._row(raw, q)[3] == function]
                            if len(function_rows) != len(rule.before["nodes"]) + 1:
                                continue
                        found.append({"transformation_id": rule.transformation_id,
                                      "source_bank": rule.source_bank, "source_local_id": rule.source_local_id,
                                      "root_row": row, "benefit": rule.benefit,
                                      "pattern_operations": rule.operation_count, **match})
        return found

    @staticmethod
    def _packet_arrays(packet: dict[str, Any]) -> tuple[dict[str, Any], dict[str, list[int]]]:
        DeterministicSSASelector._packet_rows(packet)
        return packet["extents"], packet["raw"]

    def _r13_candidates(self, packet: dict[str, Any]) -> list[dict[str, Any]]:
        """Recognize the four frozen R13 contracts, allowing row/block relabeling."""
        ext, raw = self._packet_arrays(packet)
        C, K, F = ext["C"], ext["K"], ext["F"]
        rows = [self._row(raw, i) for i in range(C)]
        args = [raw["args"][i * 32:(i + 1) * 32] for i in range(C)]
        live = raw["live"]
        out = []
        local_ids = (136, 155, 528, 729)  # frozen teacher map: R13 patterns 0..3
        for f in range(F):
            rs = [i for i, r in enumerate(rows) if live[i] and r[3] == f]
            bs = [b for b in range(K) if raw["blocks"][4 * b] == f and raw.get("reach", [1] * K)[b]]
            if not rs or not bs:
                continue
            byop: dict[int, list[int]] = {}
            for i in rs:
                byop.setdefault(rows[i][0], []).append(i)
            pattern = None
            if len(bs) == 1 and not [e for e in range(ext["G"]) if raw["edges"][2*e] >= 0
                                      and 0 <= raw["edges"][2*e] < K
                                      and raw["blocks"][4*raw["edges"][2*e]] == f]:
                # Private scalar alloca -> store -> load -> return; exact token chain.
                for width, local in ((64, 136), (32, 155)):
                    ty = 8 if width == 64 else 6
                    if (len(rs) == 6 and len(byop.get(2, [])) == 1 and len(byop.get(1, [])) == 1
                        and len(byop.get(35, [])) == 1 and len(byop.get(38, [])) == 1
                        and len(byop.get(37, [])) == 1 and len(byop.get(42, [])) == 1):
                        a0, root, slot, st, ld, ret = (byop[x][0] for x in (2, 1, 35, 38, 37, 42))
                        if (rows[a0][1] == ty and rows[slot][1] == 16 + ty and rows[ld][1] == ty
                            and args[st][:2] == [slot, a0] and args[st][2:] == [-1] * 30
                            and args[ld][0] == slot and args[ld][1:] == [-1] * 31
                            and args[ret][0] == ld and args[ret][1:] == [-1] * 31
                            and raw["mem"][st] == root and raw["mem"][ld] == st
                            and rows[slot][2] == rows[st][2] == rows[ld][2] == rows[ret][2]):
                            pattern = 0 if width == 64 else 1
                            break
            if pattern is None and len(bs) == 2 and len(rs) == 5:
                # Constant-return CFG contraction (R13's exact 64-bit literal).
                cs, brs, rets = byop.get(3, []), byop.get(40, []), byop.get(42, [])
                if (len(byop.get(2, [])) == 2 and len(cs) == len(brs) == len(rets) == 1
                    and rows[cs[0]][1] == 8 and rows[cs[0]][5] == -769974921742649141
                    and args[rets[0]][0] == cs[0] and args[rets[0]][1:] == [-1] * 31
                    and raw["targets"][2*brs[0]] == rows[rets[0]][2]
                    and rows[brs[0]][2] != rows[rets[0]][2]):
                    pattern = 2
            if pattern is None and len(bs) == 3 and len(rs) == 8:
                # Compare/branch diamond with exact 3-edge topology and memory phi.
                cs, eqs, cbrs, brs, phis, rets = (byop.get(x, []) for x in (3, 20, 41, 40, 6, 42))
                if (len(byop.get(2, [])) == 1 and len(byop.get(1, [])) == 1 and len(cs) == len(eqs) == len(cbrs) == len(brs) == len(phis) == len(rets) == 1
                    and rows[cs[0]][1] == 8 and rows[cs[0]][5] == 0 and rows[phis[0]][1] == 1):
                    bentry = rows[cbrs[0]][2]; bthen = rows[brs[0]][2]; bend = rows[rets[0]][2]
                    edge_set = {(raw["edges"][2*j], raw["edges"][2*j+1]) for j in range(ext["G"])
                                if raw["edges"][2*j] >= 0 and 0 <= raw["edges"][2*j] < K
                                and raw["blocks"][4*raw["edges"][2*j]] == f}
                    target_then, target_else = raw["targets"][2*cbrs[0]:2*cbrs[0]+2]
                    if (target_then == bthen and target_else == bend and rows[phis[0]][2] == bend
                        and rows[eqs[0]][2] == bentry and len(edge_set) == 3
                        and edge_set == {(bentry,bthen),(bentry,bend),(bthen,bend)}
                        and args[eqs[0]][:2] == [byop[2][0],cs[0]]
                        and args[cbrs[0]][0] == eqs[0] and args[rets[0]][0] == byop[2][0]):
                        pattern = 3
            if pattern is not None:
                entry = self.rules_by_source.get("R10/memory_r13", {}).get(local_ids[pattern])
                if entry:
                    out.append({"transformation_id": entry["transformation_id"], "source_bank": "R10/memory_r13",
                        "source_local_id": local_ids[pattern], "root_row": min(rs), "function": f,
                        "pattern": pattern, "selection": "exact_native_contract", "deterministic": True})
        return out

    def _e14_candidates(self, packet: dict[str, Any]) -> list[dict[str, Any]]:
        ext, raw = self._packet_arrays(packet)
        K, C = ext["K"], ext["C"]
        rows = [self._row(raw, i) for i in range(C)]
        blockrows = [raw["blocks"][i*4:(i+1)*4] for i in range(K)]
        preds = [[] for _ in range(K)]
        succs = [[] for _ in range(K)]
        # Match the native E14 ABI: its authoritative CFG is the terminator
        # successor array. The generic packet edge list can be stale on an
        # intentionally conflicting negative example.
        for b in range(K):
            terms = [i for i, r in enumerate(rows) if raw["live"][i] and r[2] == b and r[0] in (40, 41)]
            if terms:
                term = terms[-1]
                for d in raw["targets"][term*2:term*2+2]:
                    if 0 <= d < K and d not in succs[b]:
                        succs[b].append(d); preds[d].append(b)
        entry_by_function = {block[0]: b for b, block in enumerate(blockrows) if block[2] == 1}
        if not entry_by_function:
            return []
        block_rows = [[i for i, r in enumerate(rows) if r[2] == b and raw["live"][i]] for b in range(K)]
        out = []
        for b in range(K):
            owner = blockrows[b][0]
            entry = entry_by_function.get(owner, -1)
            if entry < 0:
                continue
            if b == entry or len(block_rows[b]) != 1:
                continue
            term = block_rows[b][0]
            if rows[term][0] != 40:
                continue
            d = raw["targets"][2*term]
            if d < 0 or d >= K or d == b or d in preds[b]:
                continue
            if any(d in succs[p] for p in preds[b]):
                continue
            nb = nc = 0
            for p in preds[b]:
                pr = block_rows[p]
                if not pr: continue
                kind = rows[pr[-1]][0]
                nb += kind == 40
                nc += kind == 41
            if not (nb or nc):
                continue
            has_phi = 0
            valid_phi = True
            for r in block_rows[d]:
                if rows[r][0] == 6:
                    has_phi = 1
                    if not any(q[0] == r and q[1] == b for q in (raw["phi"][i:i+3] for i in range(0, len(raw["phi"]), 3))):
                        valid_phi = False
                        break
            if not valid_phi: continue
            for sid, candidate in self.rules_by_source.get("native_e14", {}).items():
                record = candidate.get("parameters", {}).get("record", [])
                if len(record) == 4 and record[:3] == [nb, nc, has_phi]:
                    out.append({"transformation_id": candidate["transformation_id"], "source_bank": "native_e14",
                        "source_local_id": sid, "root_row": term, "block": b, "successor": d,
                        "selection": "exact_native_contract", "deterministic": True})
                    break
        return out

    def _e6_candidates(self, packet: dict[str, Any]) -> list[dict[str, Any]]:
        ext, raw = self._packet_arrays(packet)
        C, E, B = ext["C"], ext["E"], ext["B"]
        out = []
        entries = list(self.rules_by_source.get("native_e6", {}).values())
        if not entries: return out
        for batch in range(B):
            base = batch*C
            count = raw["counts"][batch*8]
            rank = {v: j for j, v in enumerate(raw["order"][batch*E:(batch+1)*E]) if 0 <= v < C}
            for i in range(count):
                q=base+i; r=self._row(raw,q)
                if not raw["live"][q] or r[0] != 41: continue
                a=raw["args"][q*32:(q+1)*32]; x=a[0]
                if x < 0 or x >= count: continue
                p=self._row(raw,base+x); pa=raw["args"][(base+x)*32:(base+x+1)*32]
                if p[0] != 33 or p[1] != 6 or any(v != -1 for v in pa[1:]) or raw["mem"][base+x] >= 0 or raw["call"][base+x] >= 0: continue
                y=raw["args"][(base+x)*32];
                if y < 0 or y >= count: continue
                v=self._row(raw,base+y)
                if (r[1] != 0 or any(vv != -1 for vv in a[1:]) or raw["mem"][q] >= 0 or raw["call"][q] >= 0
                    or not raw["live"][base+y] or not 2 <= v[1] <= 9 or r[2] < 0 or r[3] < 0
                    or p[2:4] != r[2:4] or v[2:4] != r[2:4]): continue
                if not (rank.get(base+y, E) < rank.get(base+x, E) < rank.get(q, E) < E): continue
                if raw.get("producer", [0] * B)[batch] != 0: continue
                for entry in entries:
                    out.append({"transformation_id": entry["transformation_id"], "source_bank": "native_e6",
                        "source_local_id": 0, "root_row": q, "producer_row": base+x, "value_row": base+y,
                        "selection": "exact_native_contract", "deterministic": True})
        return out

    def _r7_cfg_candidates(self, packet: dict[str, Any]) -> list[dict[str, Any]]:
        """Match the two proof-carrying literal conditional-branch recipes."""
        ext, raw = self._packet_arrays(packet)
        C, K = ext["C"], ext["K"]
        rules = self.rules_by_source.get("R7/cfg", {})
        if not rules: return []
        rows = [self._row(raw, i) for i in range(C)]
        out = []
        for q, branch in enumerate(rows):
            if not raw["live"][q] or branch[0] != 41: continue
            args = raw["args"][q*32:(q+1)*32]
            condition = args[0]
            if condition < 0 or condition >= C: continue
            literal = rows[condition]
            if not raw["live"][condition] or literal[0] != 3 or literal[1] not in TYPE_WIDTH: continue
            if args[1:] != [-1] * 31: continue
            t0, t1 = raw["targets"][q*2:q*2+2]
            if not (0 <= t0 < K and 0 <= t1 < K and t0 != t1): continue
            value = int(literal[5]) & ((1 << TYPE_WIDTH[literal[1]]) - 1)
            truth = 0 if value == 0 else 1 if value == 1 else None
            if truth is None: continue
            for entry in rules.values():
                recipe = entry["parameters"].get("recipe", {})
                expected = int(recipe.get("source", {}).get("condition", -1))
                if truth != expected: continue
                target_port = int(recipe.get("target", {}).get("target_port", -1))
                out.append({"transformation_id": entry["transformation_id"], "source_bank": "R7/cfg",
                    "source_local_id": entry["source_local_id"], "root_row": q,
                    "condition_row": condition, "condition_value": value,
                    "target_block": (t0, t1)[target_port], "target_port": target_port,
                    "selection": "exact_hashed_literal_branch_contract", "deterministic": True})
        return out

    def _r10_cfg_candidates(self, packet: dict[str, Any]) -> list[dict[str, Any]]:
        """Recognize the proved GIMPLE constant-return goto-elimination snapshot."""
        ext, raw = self._packet_arrays(packet)
        rules = self.rules_by_source.get("R10/cfg", {})
        if 0 not in rules: return []
        C, K, F = ext["C"], ext["K"], ext["F"]
        rows = [self._row(raw, i) for i in range(C)]
        out = []
        reach = raw.get("reach", [1] * K)
        for f in range(F):
            blocks = [b for b in range(K) if raw["blocks"][b*4] == f and reach[b]]
            if len(blocks) != 2: continue
            entries = [b for b in blocks if raw["blocks"][b*4+2] == 1]
            if len(entries) != 1: continue
            entry = entries[0]
            entry_rows = [i for i, r in enumerate(rows) if raw["live"][i] and r[2] == entry and r[3] == f]
            other = next(b for b in blocks if b != entry)
            other_rows = [i for i, r in enumerate(rows) if raw["live"][i] and r[2] == other and r[3] == f]
            if len(entry_rows) != 2 or len(other_rows) != 1: continue
            const = next((i for i in entry_rows if rows[i][0] == 3), -1)
            branch = next((i for i in entry_rows if rows[i][0] == 40), -1)
            ret = other_rows[0]
            if const < 0 or branch < 0 or rows[ret][0] != 42 or rows[const][1] != 6: continue
            if (int(rows[const][5]) & 0xFFFFFFFF) != 803: continue
            if any(raw["mem"][i] >= 0 or raw["call"][i] >= 0 for i in (const, branch, ret)): continue
            if any(v != -1 for v in raw["args"][branch*32:(branch+1)*32]): continue
            ca = raw["args"][const*32:(const+1)*32]
            ra = raw["args"][ret*32:(ret+1)*32]
            if any(v != -1 for v in ca) or ra[0] != const or any(v != -1 for v in ra[1:]): continue
            if raw["targets"][branch*2:branch*2+2] != [other, -1]: continue
            edges = {(raw["edges"][i*2], raw["edges"][i*2+1]) for i in range(ext["G"])
                     if raw["edges"][i*2] >= 0}
            if edges != {(entry, other)}: continue
            function_rows = [i for i, r in enumerate(rows) if raw["live"][i] and r[3] == f]
            if len(function_rows) != 3: continue
            entry_recipe = rules[0]
            out.append({"transformation_id": entry_recipe["transformation_id"], "source_bank": "R10/cfg",
                "source_local_id": 0, "root_row": branch, "function": f,
                "constant_row": const, "return_row": ret, "selection": "exact_gimple_cfg_contract",
                "deterministic": True})
        return out

    def candidates(self, packet: dict[str, Any]) -> list[dict[str, Any]]:
        """Return the union of candidates from all qualified SSA families."""
        self._packet_rows(packet)
        return (self._scalar_graph_candidates(packet) + self._r13_candidates(packet) + self._r7_cfg_candidates(packet)
                + self._r10_cfg_candidates(packet) + self._e14_candidates(packet) + self._e6_candidates(packet))

    def select(self, packet: dict[str, Any]) -> list[dict[str, Any]]:
        """Choose deterministic nonoverlapping proposals for one source graph."""
        candidates = self.candidates(packet)
        candidates.sort(key=lambda x: (-x.get("benefit", 0), -x.get("pattern_operations", 0),
                                       x.get("root_row", -1), x["transformation_id"]))
        selected = []
        claimed: set[int] = set()
        selected_roots: set[int] = set()
        for candidate in candidates:
            if candidate["root_row"] in selected_roots:
                continue
            operations = set(candidate.get("operation_rows", ()))
            if operations & claimed:
                continue
            selected.append({**candidate, "selection": "exact_graph_match",
                             "deterministic": True})
            selected_roots.add(candidate["root_row"])
            claimed.update(operations)
        return selected

