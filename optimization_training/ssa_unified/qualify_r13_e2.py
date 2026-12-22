"""Translate R13 examples to an E2 semantic graph and classify safety.

Only pure, single-block integer rewrites are currently given an SMT proof.
Other rewrites are still translated structurally, but remain ``unproven``;
known opcode mismatches and solver counterexamples are ``unsafe``.
"""
from __future__ import annotations

import argparse
import json
import re
from collections import Counter
from pathlib import Path
from typing import Any

import z3

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_BANK = ROOT / "optimization_training/ssa_unified/r13_rewrite_ir.json"
DEFAULT_OUT = ROOT / "optimization_training/ssa_unified/r13_e2_safety.jsonl"
DEFAULT_SUMMARY = ROOT / "optimization_training/ssa_unified/r13_e2_safety_summary.json"

BIN_OPS = {"add", "sub", "mul", "sdiv", "udiv", "srem", "urem", "and", "or",
           "xor", "shl", "ashr", "lshr"}
PURE_OPS = BIN_OPS | {"copy", "cmp", "cast", "ret"}
CMP_OPS = {"eq", "ne", "slt", "sle", "sgt", "sge", "ult", "ule", "ugt", "uge"}


def load_opcodes() -> dict[str, int]:
    text = (ROOT / "selfhost/b3/ops.h").read_text(encoding="utf-8-sig")
    return {name: int(value) for name, value in
            re.findall(r"(?m)^#define\s+(OP_\w+)\s+(\d+)\s*$", text)}


def scalar_type(name: Any) -> dict[str, Any]:
    if name == "ptr":
        return {"kind": "pointer", "bits": 64}
    if isinstance(name, str) and name.startswith("i") and name[1:].isdigit():
        bits = int(name[1:])
        if 1 <= bits <= 64:
            return {"kind": "integer", "bits": bits,
                    "signedness": "operation-defined"}
    raise ValueError(f"unsupported source type {name!r}")


def row_opcode(row: list[Any], opcodes: dict[str, int]) -> tuple[int | None, list[str]]:
    kind = row[0]
    if kind == "bin":
        name = f"OP_{row[2]}"
    elif kind == "cmp":
        name = f"OP_{row[2]}"
    elif kind == "select":
        # OP 83 is OP_ld_eval in this compiler. It is not a native select.
        return None, ["source select has no direct native E2 opcode; OP_ld_eval is not equivalent"]
    else:
        name = {"copy": "OP_copy", "cast": "OP_cast", "alloca": "OP_alloca",
                "gep": "OP_gep", "load": "OP_load", "store": "OP_store",
                "phi": "OP_phi", "br": "OP_br", "cond": "OP_cbr",
                "ret": "OP_ret"}.get(kind, "")
    if not name or name not in opcodes:
        return None, [f"no E2 opcode mapping for source operation {kind}"]
    issues = []
    if kind == "cast":
        issues.append("cast mode must be represented by source/target signedness in E2 types")
    return opcodes[name], issues


def result_type(row: list[Any]) -> dict[str, Any] | None:
    kind = row[0]
    if kind == "bin": return scalar_type(row[3])
    if kind == "cmp" or kind == "cond": return {"kind": "integer", "bits": 1, "signedness": "boolean"}
    if kind == "cast": return scalar_type(row[5])
    if kind in ("copy", "load", "alloca", "phi"): return scalar_type(row[2])
    if kind == "gep": return scalar_type("ptr")
    if kind == "select":
        # Preserve source type conservatively; inference depends on operands.
        for token in reversed(row[3:]):
            if isinstance(token, str) and (token == "ptr" or re.fullmatch(r"i\d+", token)):
                return scalar_type(token)
        raise ValueError("could not infer select result type")
    if kind in ("store", "br", "ret"): return None
    raise ValueError(f"unsupported result type for {kind}")


def e2_graph(graph: dict[str, Any], opcodes: dict[str, int]) -> tuple[dict[str, Any], list[str]]:
    # The normalized graph adapter has already validated blocks, targets,
    # definitions, value uses, and phi predecessor references.
    from normalize_r13_function_graphs import function_graph
    normalized = function_graph(graph)
    issues: list[str] = []
    by_instruction = {n["id"]: n for n in normalized["nodes"]
                      if n.get("kind") == "instruction"}
    for node in by_instruction.values():
        code, node_issues = row_opcode(node["raw"], opcodes)
        node["e2_opcode"] = code
        node["e2_type"] = result_type(node["raw"])
        if node_issues:
            issues.extend(f"{node['id']}: {x}" for x in node_issues)
    return {"schema": "e2-semantic-graph-v1", "root": "function",
            "nodes": normalized["nodes"], "edges": normalized["edges"]}, issues


def bv_value(token: Any, width: int, env: dict[str, Any]):
    if isinstance(token, str) and token in env:
        value = env[token]
        if value.size() != width:
            raise ValueError("value width mismatch")
        return value
    if token in ("true", True): return z3.BitVecVal(1, width)
    if token in ("false", "null", False): return z3.BitVecVal(0, width)
    try:
        return z3.BitVecVal(int(token, 0) if isinstance(token, str) else int(token), width)
    except (TypeError, ValueError):
        raise ValueError(f"non-scalar value {token!r}")


def evaluate_scalar(graph: dict[str, Any], vars_by_name: dict[str, Any]):
    if len(graph.get("blocks", {})) != 1:
        raise ValueError("SMT subset requires one block")
    args = graph.get("args", [])
    env: dict[str, Any] = dict(vars_by_name)
    returns = []
    defined: list[Any] = []
    rows = next(iter(graph["blocks"].values()))
    for row in rows:
        kind = row[0]
        if kind not in {"bin", "copy", "cmp", "cast", "ret"}:
            raise ValueError(f"SMT subset does not model {kind}")
        if kind == "ret":
            if row[3] is None:
                raise ValueError("void return is not in scalar proof subset")
            returns.append(bv_value(row[3], int(row[2][1:]), env))
            continue
        dest = row[1]
        if not isinstance(dest, str) or not dest.startswith("%"):
            raise ValueError(f"malformed scalar result for {kind}")
        if kind == "copy":
            width = int(row[2][1:]); value = bv_value(row[3], width, env)
        elif kind == "bin":
            width = int(row[3][1:]); left = bv_value(row[4], width, env); right = bv_value(row[5], width, env)
            op = row[2]
            if op == "add": value = left + right
            elif op == "sub": value = left - right
            elif op == "mul": value = left * right
            elif op == "and": value = left & right
            elif op == "or": value = left | right
            elif op == "xor": value = left ^ right
            elif op == "shl":
                defined.append(z3.ULT(right, z3.BitVecVal(width, width)))
                value = left << right
            elif op == "lshr":
                defined.append(z3.ULT(right, z3.BitVecVal(width, width)))
                value = z3.LShR(left, right)
            elif op == "ashr":
                defined.append(z3.ULT(right, z3.BitVecVal(width, width)))
                value = left >> right
            else:
                raise ValueError(f"SMT subset does not model {op}")
        elif kind == "cmp":
            width = int(row[3][1:]); left = bv_value(row[4], width, env); right = bv_value(row[5], width, env)
            op = row[2]
            condition = {"eq": left == right, "ne": left != right,
                "slt": left < right, "sle": left <= right, "sgt": left > right, "sge": left >= right,
                "ult": z3.ULT(left, right), "ule": z3.ULE(left, right),
                "ugt": z3.UGT(left, right), "uge": z3.UGE(left, right)}.get(op)
            if condition is None: raise ValueError(f"unsupported comparison {op}")
            value = z3.If(condition, z3.BitVecVal(1, 1), z3.BitVecVal(0, 1))
        elif kind == "cast":
            source_width, target_width = int(row[3][1:]), int(row[5][1:])
            source = bv_value(row[4], source_width, env)
            mode = row[2]
            if target_width < source_width: value = z3.Extract(target_width - 1, 0, source)
            elif target_width == source_width: value = source
            elif mode == "sext": value = z3.SignExt(target_width - source_width, source)
            elif mode == "zext": value = z3.ZeroExt(target_width - source_width, source)
            else: raise ValueError(f"unsupported cast mode {mode}")
        else:
            raise ValueError(f"SMT subset does not model {kind}")
        env[dest] = value
    if len(returns) != 1:
        raise ValueError("SMT subset requires one return")
    return returns[0], defined


def prove_pair(before: dict[str, Any], after: dict[str, Any]) -> dict[str, Any]:
    before_args, after_args = before.get("args", []), after.get("args", [])
    if before_args != after_args:
        return {"status": "unproven", "reason": "function argument signatures differ"}
    variables = {}
    try:
        for typ, name in before_args:
            if typ == "ptr": raise ValueError("pointer argument outside bit-vector proof subset")
            width = int(str(typ)[1:])
            if not 1 <= width <= 64: raise ValueError("argument width outside 1..64")
            variables[str(name)] = z3.BitVec(f"arg_{len(variables)}", width)
        left, left_defined = evaluate_scalar(before, variables)
        right, right_defined = evaluate_scalar(after, variables)
        if left.size() != right.size():
            return {"status": "unsafe", "reason": "return widths differ"}
        solver = z3.SolverFor("QF_BV")
        solver.set(timeout=5000)
        # The source IR treats an out-of-range shift as undefined. Prove that
        # every input where the before graph is defined also leaves the after
        # graph defined and produces the same bit-vector result.
        before_is_defined = z3.And(*left_defined)
        after_is_defined = z3.And(*right_defined)
        solver.add(before_is_defined)
        solver.add(z3.Or(z3.Not(after_is_defined), left != right))
        result = solver.check()
        if result == z3.unsat:
            return {"status": "proved", "method": "z3 QF_BV", "claim":
                "for every input where the before graph is defined, the after graph is defined and outputs are equal"}
        if result == z3.sat:
            model = solver.model()
            witness = {name: str(model.eval(v, model_completion=True)) for name, v in variables.items()}
            return {"status": "counterexample", "method": "z3 QF_BV", "inputs": witness}
        return {"status": "unproven", "reason": "solver returned unknown"}
    except (ValueError, TypeError, z3.Z3Exception) as exc:
        return {"status": "unproven", "reason": str(exc)}


def classify_rule(rule: dict[str, Any], opcodes: dict[str, int]) -> dict[str, Any]:
    before = rule["match"]["graph"]
    after = rule["result"]["graph"]
    before_e2, before_issues = e2_graph(before, opcodes)
    after_e2, after_issues = e2_graph(after, opcodes)
    issues = sorted(set(before_issues + after_issues))
    proof = prove_pair(before, after)
    # Missing or ambiguous native encodings mean the rule is not qualified;
    # they do not prove that its source rewrite is mathematically incorrect.
    # Reserve "unsafe" for an actual semantic counterexample.
    if proof["status"] == "counterexample":
        status, reason = "unsafe", "bit-vector counterexample found"
    elif issues:
        status, reason = "unproven", "; ".join(issues[:8])
    elif proof["status"] == "proved":
        status, reason = "safe", "native opcode mapping and bit-vector equivalence proved"
    else:
        status, reason = "unproven", proof.get("reason", "proof subset does not cover this rule")
    conversion = "mapped" if not issues else "incomplete"
    return {"schema": "r13-e2-safety-record-v1", "transformation_id": rule["id"],
        "source": rule["source"], "status": status,
        "safe_for_activation": status == "safe", "reason": reason,
        "conversion_status": conversion, "conversion_issues": issues,
        "proof": proof, "e2_before": before_e2, "e2_after": after_e2}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--bank", type=Path, default=DEFAULT_BANK)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    ap.add_argument("--summary", type=Path, default=DEFAULT_SUMMARY)
    args = ap.parse_args()
    opcodes = load_opcodes()
    bank = json.loads(args.bank.read_text(encoding="utf-8"))
    counts: Counter[str] = Counter()
    proof_counts: Counter[str] = Counter()
    reasons: Counter[str] = Counter()
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with args.out.open("w", encoding="utf-8", newline="\n") as out:
        for rule in bank["rules"]:
            record = classify_rule(rule, opcodes)
            counts[record["status"]] += 1
            proof_counts[record["proof"]["status"]] += 1
            reasons[record["reason"]] += 1
            out.write(json.dumps(record, sort_keys=True, separators=(",", ":")) + "\n")
    summary = {"schema": "r13-e2-safety-summary-v1", "rules": len(bank["rules"]),
        "status_counts": dict(counts), "proof_counts": dict(proof_counts),
        "conversion_counts": {"mapped": sum(1 for line in args.out.open(encoding="utf-8")
            if json.loads(line).get("conversion_status") == "mapped"),
            "incomplete": sum(1 for line in args.out.open(encoding="utf-8")
            if json.loads(line).get("conversion_status") != "mapped")},
        "common_reasons": reasons.most_common(20),
        "safe_definition": "native E2 mapping has no known mismatch and SMT proves the after graph is defined and equal for every input where the before graph is defined",
        "unproven_definition": "conversion or semantic proof is incomplete; not eligible for activation",
        "unsafe_definition": "a bit-vector counterexample proves the before/after outputs differ",
        "output": str(args.out)}
    args.summary.parent.mkdir(parents=True, exist_ok=True)
    args.summary.write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(summary, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
