#!/usr/bin/env python3
"""Adapt and reverify the 47 discharged GCC RTL xxhash observations.

The output is a typed, lossless RegAlloc-facing RTL graph package with replayed
equivalence and source-domain proofs. It deliberately does not assign a GPU
bank ID: that requires a runtime matcher/executor for this graph encoding.
"""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
from pathlib import Path
import sys


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_RECOVERY = ROOT / "optimization_training/runs/xxhash_recovery_v6"
DEFAULT_TRACE = ROOT / "optimization_training/runs/xxhash_trace_v2"
DEFAULT_LEDGER = ROOT / "optimization_training/runs/xxhash_verify_v5/semantic-ledger.jsonl"
DEFAULT_PROOFS = ROOT / "optimization_training/runs/xxhash_verify_v5/proofs"
DEFAULT_OUT = ROOT / "optimization_training/runs/xxhash_rtl_adapter_v1"


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def read_rows(path: Path):
    with path.open("r", encoding="utf-8") as stream:
        for line_no, line in enumerate(stream, 1):
            if line.strip():
                try:
                    yield line_no, json.loads(line)
                except json.JSONDecodeError as error:
                    raise ValueError(f"{path}:{line_no}: invalid JSON: {error}") from error


def form_text(value):
    if value is None:
        return "[]"
    if isinstance(value, list):
        return "(" + " ".join(form_text(item) for item in value) + ")"
    return str(value)


def forms_to_lines(forms):
    return [form_text(form) for form in forms]


def transfer_graph(forms, stage, symbol, target):
    instructions = []
    blocks = 0
    has_return = False
    for form in forms:
        if not form or not isinstance(form[0], str):
            continue
        kind = form[0].split(":", 1)[0]
        if kind == "note" and "NOTE_INSN_BASIC_BLOCK" in form:
            blocks += 1
        if kind == "jump_insn" and len(form) > 5 and form[5] == ["simple_return"]:
            has_return = True
        if kind not in ("insn", "jump_insn") or len(form) <= 5:
            continue
        pattern = form[5]
        if not isinstance(pattern, list) or not pattern:
            continue
        instructions.append({"kind": pattern[0].split(":", 1)[0] if isinstance(pattern[0], str) else "unknown",
                             "mode": pattern[0] if isinstance(pattern[0], str) else None,
                             "pattern": pattern})
    return {"encoding": "gcc-rtl-regalloc-graph-v1", "phase": "regalloc",
            "teacher": "gcc", "compiler_major": 14, "target": target,
            "abi_guard": {"source_symbol": symbol, "target": target,
                          "calling_convention": "ccc", "signature_source": "paired LLVM function snapshot"},
            "control": {"basic_blocks": blocks, "simple_return": has_return},
            "instructions": instructions,
            # Full parsed form keeps RTL notes/annotations and lets the verifier
            # independently reconstruct the exact executable statements.
            "rtl_forms": forms}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--recovery", type=Path, default=DEFAULT_RECOVERY)
    parser.add_argument("--trace-root", type=Path, default=DEFAULT_TRACE)
    parser.add_argument("--semantic-ledger", type=Path, default=DEFAULT_LEDGER)
    parser.add_argument("--proof-root", type=Path, default=DEFAULT_PROOFS)
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT)
    args = parser.parse_args()
    out = args.out.resolve()
    if out.exists():
        raise FileExistsError(f"output already exists: {out}")

    sys.path.insert(0, str(ROOT / "optimization_training"))
    from extract import digest
    from rtl_semantic import forms, prove_rtl
    from verify import solve
    from verify_pipeline import index_ir

    recovery = args.recovery.resolve()
    trace_root = args.trace_root.resolve()
    raw = trace_root / "raw"
    records = {row["record_id"]: row for _, row in read_rows(recovery / "recovered_pairs.jsonl")
               if row.get("stage") == "rtl" and row.get("proof_status") == "proved_conditional"}
    replay = {row["record_id"]: row for _, row in read_rows(recovery / "conditional_proofs.jsonl")
              if row.get("stage") == "rtl"}
    ledger = {row["record_id"]: row for _, row in read_rows(args.semantic_ledger.resolve())
              if row.get("stage") == "rtl" and row.get("status") == "proved_conditional"}
    meta = json.loads((raw / "provenance.json").read_text(encoding="utf-8"))
    llvm_path = raw / "llvm/trace.stderr"
    llvm_lines, ir_index = index_ir(raw)
    llvm_hash = sha(llvm_path.read_bytes())
    gcc_target = meta["gcc"]["target"]
    proof_root = args.proof_root.resolve()
    if len(records) != 47 or len(replay) != 47:
        raise ValueError(f"expected 47 RTL records/replays; got {len(records)}/{len(replay)}")

    out.mkdir(parents=True)
    results = []
    failures = []
    for record_id, pair in sorted(records.items()):
        row = ledger.get(record_id)
        replay_row = replay.get(record_id)
        if not row or not replay_row or replay_row.get("result") != "condition_and_proof_replayed":
            failures.append({"record_id": record_id, "reason": "archived conditional proof/context replay missing"})
            continue
        context = next((x for x in row.get("conditional_context", [])
                        if x.get("kind") == "cross_teacher_abi_signature"), None)
        if not context or context.get("raw_sha256") != llvm_hash:
            failures.append({"record_id": record_id, "reason": "ABI signature context binding missing or changed"})
            continue
        ranges = ir_index.get(context.get("symbol"), [])
        if (context.get("start_line"), context.get("end_line")) not in ranges:
            failures.append({"record_id": record_id, "reason": "ABI context is not an indexed LLVM function"})
            continue
        signature = llvm_lines[context["start_line"] - 1:context["end_line"]]
        if digest(signature) != context.get("content_sha256"):
            failures.append({"record_id": record_id, "reason": "ABI signature content hash mismatch"})
            continue

        before_forms = forms(pair["before"]["lines"])
        after_forms = forms(pair["after"]["lines"])
        before_graph = transfer_graph(before_forms, "rtl", pair["symbol"], gcc_target)
        after_graph = transfer_graph(after_forms, "rtl", pair["symbol"], gcc_target)
        # Verify the adapted representation by round-tripping its full parsed
        # forms through the semantic verifier; proof hashes must remain bound
        # to the archived equivalence and source-domain obligations.
        query, before_count, after_count, domain = prove_rtl(
            forms_to_lines(before_graph["rtl_forms"]), forms_to_lines(after_graph["rtl_forms"]),
            signature, gcc_target)
        query_hash = sha(query.encode("utf-8"))
        domain_hash = sha(domain.encode("utf-8"))
        if query_hash != row.get("proof_sha256") or domain_hash != row.get("source_domain_sha256"):
            failures.append({"record_id": record_id, "reason": "adapted graph proof differs from archived proof binding",
                             "adapted_proof_sha256": query_hash, "archived_proof_sha256": row.get("proof_sha256"),
                             "adapted_domain_sha256": domain_hash, "archived_domain_sha256": row.get("source_domain_sha256")})
            continue
        proof_result, solver = solve(query)
        domain_result, domain_solver = solve(domain)
        if proof_result != "unsat" or domain_result != "sat":
            failures.append({"record_id": record_id, "reason": "adapted proof replay failed",
                             "equivalence": proof_result, "source_domain": domain_result})
            continue
        result = {"record_id": record_id, "candidate_id": row.get("candidate_id"),
            "teacher": "gcc", "stage": "rtl", "pass": pair.get("pass"), "symbol": pair.get("symbol"),
            "before_graph": before_graph, "after_graph": after_graph,
            "verification": {"status": "proved_conditional", "equivalence_query": "unsat",
                "source_domain_query": "sat", "proof_sha256": query_hash,
                "source_domain_sha256": domain_hash, "solver": solver,
                "domain_solver": domain_solver, "abi_context_sha256": context["content_sha256"]},
            "cost": {"before_rtl_sets": before_count, "after_rtl_sets": after_count},
            "native_bank_id": None,
            "runtime_eligible": False,
            "runtime_blocker": "No GPU matcher/executor is registered for gcc-rtl-regalloc-graph-v1; this adapter package is offline proof evidence."}
        results.append(result)

    with (out / "adapted_rules.jsonl").open("w", encoding="utf-8", newline="\n") as stream:
        for row in results:
            stream.write(json.dumps(row, sort_keys=True, ensure_ascii=False) + "\n")
    with (out / "blocked.jsonl").open("w", encoding="utf-8", newline="\n") as stream:
        for row in failures:
            stream.write(json.dumps(row, sort_keys=True, ensure_ascii=False) + "\n")
    noops = sum(row["cost"]["before_rtl_sets"] == row["cost"]["after_rtl_sets"] for row in results)
    summary = {"records_seen": len(records), "adapted_and_reverified": len(results),
        "adapter_failures": len(failures), "verified_conditional_records": len(results),
        "semantic_set_count_unchanged": noops,
        "semantic_set_count_reduced": len(results) - noops,
        "native_bank_eligible": 0,
        "encoding": "gcc-rtl-regalloc-graph-v1",
        "scope": "Lossless offline teacher-RTL graph adapter plus independent replay of equivalence and source-domain SMT queries under the captured ABI signature. Not a production GPU executor or a general target-independent rewrite.",
        "outputs": {"rules": "adapted_rules.jsonl", "failures": "blocked.jsonl"}}
    (out / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(summary, indent=2))
    if failures:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
