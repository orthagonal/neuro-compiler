"""Cross-check native R13 candidate encodings against their proved graphs."""
from __future__ import annotations

import json
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

from convert_r13_scalar_native import graph_nodes
from qualify_r13_e2 import load_opcodes

BANK = HERE / "r13_rewrite_ir.json"
CANDIDATES = HERE / "r13_native_scalar_candidates.json"
SAFETY = HERE / "r13_e2_safety.jsonl"
OUT = HERE / "r13_native_scalar_qualification.json"
NATIVE_OPS = {"const": 3, "phi": 6, "add": 7, "sub": 8, "mul": 9,
    "and": 14, "or": 15, "xor": 16, "shl": 17, "ashr": 18,
    "lshr": 19, "copy": 58, "ret": 42}


def main() -> int:
    bank = json.loads(BANK.read_text(encoding="utf-8"))
    candidates = json.loads(CANDIDATES.read_text(encoding="utf-8"))
    opcodes = load_opcodes()
    rules = {r["id"]: r for r in bank["rules"]}
    safety = {}
    for line in SAFETY.read_text(encoding="utf-8").splitlines():
        if line:
            row = json.loads(line)
            safety[row["transformation_id"]] = row

    results = []
    counts: Counter[str] = Counter()
    for candidate in candidates["converted"]:
        rid = candidate["transformation_id"]
        rule = rules.get(rid)
        proof = safety.get(rid)
        issues = []
        if rule is None:
            issues.append("candidate has no source rule")
        if proof is None or proof.get("status") != "safe" or not proof.get("safe_for_activation"):
            issues.append("source graph does not have a passing safety proof")
        elif proof.get("conversion_status") != "mapped":
            issues.append("source graph E2 mapping is incomplete")
        if rule is not None:
            for side, key in (("before", "match"), ("after", "result")):
                try:
                    expected = graph_nodes(rule[key]["graph"])
                    actual = candidate[side]
                    if actual != expected:
                        issues.append(f"native {side} nodes differ from the proved graph")
                    if len(actual) > 32:
                        issues.append(f"native {side} pattern exceeds the runtime node limit")
                    if not actual or actual[-1]["op"] != opcodes["OP_ret"]:
                        issues.append(f"native {side} pattern root is not OP_ret")
                    for index, n in enumerate(actual):
                        if n["op"] >= 0:
                            name = next((name for name, code in NATIVE_OPS.items()
                                         if code == n["op"]), None)
                            if name is None or opcodes.get("OP_" + name) != n["op"]:
                                issues.append(f"native opcode {n['op']} is not in the compiler opcode table")
                        elif n["port"] < 0 or n["port"] >= 16:
                            issues.append(f"native {side} input port is outside runtime binding range")
                        if n["arity"] < 0 or n["arity"] > 2:
                            issues.append(f"native {side} node has unsupported arity")
                        if n["arity"] >= 1 and not (0 <= n["a"] < index):
                            issues.append(f"native {side} node has invalid first operand")
                        if n["arity"] >= 2 and not (0 <= n["b"] < index):
                            issues.append(f"native {side} node has invalid second operand")
                except (KeyError, TypeError, ValueError) as exc:
                    issues.append(f"native {side} graph validation failed: {exc}")
            before_ops = sum(n["op"] >= 0 for n in candidate["before"])
            after_ops = sum(n["op"] >= 0 for n in candidate["after"])
            if after_ops > before_ops:
                issues.append("native replacement needs more operation rows than the match")
        status = "ready" if not issues else "not_ready"
        counts[status] += 1
        results.append({"transformation_id": rid, "status": status,
            "safe_for_activation": status == "ready", "issues": issues,
            "proof": proof.get("proof") if proof else None})

    report = {"schema": "r13-native-scalar-qualification-v1",
        "candidate_count": len(candidates["converted"]),
        "status_counts": dict(counts), "results": results,
        "qualification_scope": "SMT equivalence proof plus exact native-pattern serialization cross-check",
        "not_claimed": "This does not benchmark compiler output or validate whole-function runtime integration.",
        "output": str(OUT)}
    OUT.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "results"}, indent=2))
    return 0 if counts.get("not_ready", 0) == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
