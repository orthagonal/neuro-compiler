"""Emit C for the scalar normalized SSA subset used by the xxHash probe."""
from __future__ import annotations

import re


def c_type(ty: str) -> str:
    if ty == "ptr": return "const uint8_t *"
    if ty == "i1": return "uint8_t"
    if ty.startswith("i") and ty[1:].isdigit():
        return f"uint{min(64, max(8, int(ty[1:])))}_t"
    if ty == "void": return "void"
    raise ValueError(f"unsupported C type {ty}")


def cname(name: str) -> str:
    return "v_" + re.sub(r"\W", "_", name.lstrip("%"))


def value(v) -> str:
    if isinstance(v, str) and v.startswith("%"):
        return cname(v)
    if v == "null": return "NULL"
    if v == "true": return "1"
    if v == "false": return "0"
    return str(v)


def _expr(v, env: dict[str, str]) -> str:
    if isinstance(v, str) and v.startswith("%"):
        if v not in env: raise ValueError(f"undefined value {v}")
        return env[v]
    return value(v)


def _return_paths(graph: dict) -> list[tuple[list[str], str]]:
    paths: list[tuple[list[str], str]] = []
    def walk(block: str, pred: str | None, env: dict[str, str], conds: list[str], seen: frozenset[str]):
        if block in seen: raise ValueError("cyclic graph is outside expression lowering")
        local = dict(env)
        for inst in graph["blocks"][block]:
            kind = inst[0]
            if kind == "load":
                _, out, ty, ptr, _ = inst
                local[out] = f"(*(({c_type(ty)} *)(const void *)({_expr(ptr,local)})))"
            elif kind == "gep":
                _, out, _elem, ptr, _ity, offset = inst
                local[out] = f"(({_expr(ptr,local)}) + (ptrdiff_t)({_expr(offset,local)}))"
            elif kind == "cmp":
                _, out, op, ty, left, right = inst
                signed = op in ("slt", "sle", "sgt", "sge")
                cty = f"int{min(64, max(8, int(ty[1:])))}_t" if signed else c_type(ty)
                sym = {"eq":"==", "ne":"!=", "ugt":">", "uge":">=", "ult":"<", "ule":"<=", "sgt":">", "sge":">=", "slt":"<", "sle":"<="}[op]
                local[out] = f"((({cty})({_expr(left,local)}) {sym} ({cty})({_expr(right,local)})))"
            elif kind == "cast":
                _, out, op, _src, operand, to_ty = inst
                src = _expr(operand, local)
                local[out] = f"(({c_type(to_ty)})(({src}) ? -1 : 0))" if op == "sext" and to_ty != "i1" else f"(({c_type(to_ty)})({src}))"
            elif kind == "bin":
                _, out, op, ty, left, right = inst
                sym = {"add":"+", "sub":"-", "mul":"*", "and":"&", "or":"|", "xor":"^", "shl":"<<", "lshr":">>", "ashr":">>"}[op]
                local[out] = f"(({c_type(ty)})({_expr(left,local)} {sym} {_expr(right,local)}))"
            elif kind == "copy":
                _, out, _ty, operand = inst; local[out] = _expr(operand, local)
            elif kind == "select":
                _, out, cond, _ty, yes, no = inst
                local[out] = f"({_expr(cond,local)} ? {_expr(yes,local)} : {_expr(no,local)})"
            elif kind == "phi":
                _, out, _ty, pairs = inst
                values = [v for v, source in pairs if source == pred]
                if len(values) != 1: raise ValueError(f"phi at {block} has no unique input from {pred}")
                local[out] = _expr(values[0], local)
            elif kind == "cond":
                _, _, cond, yes, no = inst; test = _expr(cond, local)
                walk(yes, block, dict(local), conds + [f"({test})"], seen | {block})
                walk(no, block, dict(local), conds + [f"!({test})"], seen | {block})
                return
            elif kind == "br":
                walk(inst[2], block, local, conds, seen | {block}); return
            elif kind == "ret":
                paths.append((list(conds), "0" if inst[3] is None else _expr(inst[3], local))); return
            elif kind == "store":
                raise ValueError("side-effecting stores are outside expression lowering")
            else: raise ValueError(f"unsupported instruction {kind}")
        raise ValueError(f"block {block} falls through")
    walk(graph["entry"], None, {name: cname(name) for _, name in graph.get("args", [])}, [], frozenset())
    return paths


def normalized_graph_to_c(graph: dict, function_name: str) -> str:
    args = graph["args"]
    sig = ", ".join(f"{c_type(ty)} {cname(name)}" for ty, name in args) or "void"
    blocks = graph["blocks"]
    order = list(blocks)
    successors = {}
    for block, insts in blocks.items():
        last = insts[-1]
        successors[block] = ([last[3], last[4]] if last[0] == "cond" else
                             [last[2]] if last[0] == "br" else [])

    def distances(start):
        dist = {start: 0}; todo = [start]
        for block in todo:
            for nxt in successors[block]:
                if nxt not in dist: dist[nxt] = dist[block] + 1; todo.append(nxt)
        return dist

    def join_for(a, b):
        da, db = distances(a), distances(b)
        common = set(da) & set(db)
        if not common: raise ValueError(f"branch {a}/{b} has no common postdominator")
        return min(common, key=lambda x: (max(da[x], db[x]), da[x] + db[x], order.index(x)))

    declarations = []
    for insts in blocks.values():
        for inst in insts:
            kind = inst[0]
            if kind in ("br", "cond", "store", "ret"): continue
            out = inst[1]
            ty = (inst[2] if kind == "load" else "ptr" if kind == "gep" else
                  "i1" if kind == "cmp" else inst[5] if kind == "cast" else
                  inst[3] if kind in ("bin", "select") else inst[2])
            declarations.append(f"    {c_type(ty)} {cname(out)};")
    lines = ["#include <stdint.h>", "#include <stddef.h>",
             f"{c_type(graph['ret'])} {function_name}({sig}) {{"] + declarations
    phi_prepared: set[str] = set()

    def emit_phi(block: str, pred: str, indent: str):
        for inst in blocks[block]:
            if inst[0] != "phi": break
            _, out, _ty, pairs = inst
            choices = [v for v, source in pairs if source == pred]
            if len(choices) != 1: raise ValueError(f"phi {out} has no unique input from {pred}")
            lines.append(f"{indent}{cname(out)} = {value(choices[0])};")
        phi_prepared.add(block)

    def emit_until(block: str, pred: str | None, stop: str | None, level: int, seen: frozenset[str]):
        indent = "    " * level
        if block == stop:
            if pred is not None: emit_phi(block, pred, indent)
            return
        if block in seen: raise ValueError("cyclic graph is outside the initial emitter")
        for inst in blocks[block]:
            kind = inst[0]
            if kind == "phi":
                if block not in phi_prepared and pred is not None: emit_phi(block, pred, indent)
            elif kind == "load":
                _, out, ty, ptr, _align = inst
                lines.append(f"{indent}{cname(out)} = *(({c_type(ty)} *)(const void *)({value(ptr)}));")
            elif kind == "gep":
                _, out, _elem, ptr, _ity, offset = inst
                lines.append(f"{indent}{cname(out)} = {value(ptr)} + (ptrdiff_t)({value(offset)});")
            elif kind == "cmp":
                _, out, op, ty, a, b = inst
                signed = op in ("slt", "sle", "sgt", "sge")
                cty = f"int{min(64, max(8, int(ty[1:])))}_t" if signed else c_type(ty)
                sym = {"eq":"==", "ne":"!=", "ugt":">", "uge":">=", "ult":"<", "ule":"<=", "sgt":">", "sge":">=", "slt":"<", "sle":"<="}[op]
                lines.append(f"{indent}{cname(out)} = (({cty}){value(a)} {sym} ({cty}){value(b)});")
            elif kind == "cast":
                _, out, op, _src, operand, to_ty = inst
                expr = f"({c_type(to_ty)})({value(operand)})"
                if op == "sext" and to_ty != "i1": expr = f"({c_type(to_ty)})(({value(operand)}) ? -1 : 0)"
                lines.append(f"{indent}{cname(out)} = {expr};")
            elif kind == "bin":
                _, out, op, ty, a, b = inst
                sym = {"add":"+", "sub":"-", "mul":"*", "and":"&", "or":"|", "xor":"^", "shl":"<<", "lshr":">>", "ashr":">>"}[op]
                lines.append(f"{indent}{cname(out)} = ({c_type(ty)})({value(a)} {sym} {value(b)});")
            elif kind == "copy":
                _, out, _ty, operand = inst
                lines.append(f"{indent}{cname(out)} = {value(operand)};")
            elif kind == "select":
                _, out, cond, _ty, yes, no = inst
                lines.append(f"{indent}{cname(out)} = {value(cond)} ? {value(yes)} : {value(no)};")
            elif kind == "cond":
                _, _, cond, yes, no = inst
                merge = join_for(yes, no)
                lines.append(f"{indent}if ({value(cond)}) {{")
                emit_until(yes, block, merge, level + 1, seen | {block})
                lines.append(f"{indent}}} else {{")
                emit_until(no, block, merge, level + 1, seen | {block})
                lines.append(f"{indent}}}")
                emit_until(merge, block, stop, level, seen | {block})
                return
            elif kind == "br":
                emit_until(inst[2], block, stop, level, seen | {block}); return
            elif kind == "ret":
                lines.append(f"{indent}return;" if inst[3] is None else f"{indent}return {value(inst[3])};")
                return
            elif kind == "store":
                raise ValueError("stores are outside the initial xxHash emitter")
            else: raise ValueError(f"unsupported instruction {kind}")
    emit_until(graph["entry"], None, None, 1, frozenset())
    lines.append("}")
    return "\n".join(lines) + "\n"
