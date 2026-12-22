#!/usr/bin/env python3
"""Recover and integrity-check paired GCC/LLVM xxhash pass snapshots.

This restores source observations from the archived raw trace. It does not
claim that a recovered pair is equivalent or profitable. Only externally
recorded semantic proof status is copied into the candidate metadata.
"""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_TRACE = ROOT / "optimization_training/runs/xxhash_trace_v2"
DEFAULT_EVIDENCE = ROOT / "optimization_training/banks/evidence.jsonl"
DEFAULT_LEDGER = ROOT / "optimization_training/runs/xxhash_verify_v5/semantic-ledger.jsonl"


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def canonical_sha(value) -> str:
    data = json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
    return sha(data)


def rows(path: Path):
    with path.open("r", encoding="utf-8") as stream:
        for line_no, line in enumerate(stream, 1):
            if line.strip():
                try:
                    yield line_no, json.loads(line)
                except json.JSONDecodeError as error:
                    raise ValueError(f"{path}:{line_no}: invalid JSON: {error}") from error


def load_proof_status(evidence_path: Path, ledger_path: Path):
    status = {}
    for _, row in rows(evidence_path):
        rid = row.get("record_id")
        if rid:
            status[rid] = row.get("legacy", {}).get("proof_status", "unknown")
    if ledger_path.is_file():
        for _, row in rows(ledger_path):
            rid = row.get("record_id")
            if rid:
                # The v5 semantic ledger is the more specific proof result.
                status[rid] = row.get("status", status.get(rid, "unknown"))
    return status


class SnapshotReader:
    def __init__(self, raw_root: Path, manifest: dict):
        self.raw_root = raw_root.resolve()
        self.manifest = manifest
        self.cache = {}

    def read(self, evidence):
        if not evidence:
            return None, "missing_side"
        rel = evidence.get("path")
        if not isinstance(rel, str):
            return None, "missing_path"
        path = (self.raw_root / rel).resolve()
        if not path.is_relative_to(self.raw_root):
            return None, "path_escape"
        if not path.is_file():
            return None, "file_missing"
        if rel not in self.cache:
            data = path.read_bytes()
            digest = sha(data)
            expected = self.manifest.get(rel)
            if expected is None or digest != expected:
                return None, "raw_file_hash_mismatch"
            try:
                lines = data.decode("utf-8", errors="replace").splitlines()
            except UnicodeError:
                return None, "decode_error"
            self.cache[rel] = (digest, lines)
        digest, lines = self.cache[rel]
        if evidence.get("sha256") != digest:
            return None, "span_file_hash_mismatch"
        start, end = evidence.get("start_line"), evidence.get("end_line")
        if not isinstance(start, int) or not isinstance(end, int) or start < 1 or end < start or end > len(lines):
            return None, "invalid_line_range"
        snippet = [line.rstrip() for line in lines[start - 1:end]]
        if canonical_sha(snippet) != evidence.get("content_sha256"):
            return None, "content_hash_mismatch"
        return {"path": rel, "start_line": start, "end_line": end,
                "file_sha256": digest, "content_sha256": evidence["content_sha256"],
                "lines": snippet}, None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--trace-root", type=Path, default=DEFAULT_TRACE)
    parser.add_argument("--evidence", type=Path, default=DEFAULT_EVIDENCE)
    parser.add_argument("--semantic-ledger", type=Path, default=DEFAULT_LEDGER)
    parser.add_argument("--proof-root", type=Path, default=ROOT / "optimization_training/runs/xxhash_verify_v5/proofs")
    parser.add_argument("--out", type=Path, default=ROOT / "optimization_training/runs/xxhash_recovery_v5")
    args = parser.parse_args()
    trace_root = args.trace_root.resolve()
    raw_root = trace_root / "raw"
    manifest_rows = json.loads((trace_root / "raw-manifest.json").read_text(encoding="utf-8"))
    manifest = {row["path"]: row["sha256"] for row in manifest_rows}
    statuses = load_proof_status(args.evidence.resolve(), args.semantic_ledger.resolve())
    semantic_rows = {record["record_id"]: record for _, record in rows(args.semantic_ledger.resolve())}
    trace_rows = {record["record_id"]: record for _, record in rows(trace_root / "trace-observations.jsonl")}
    reader = SnapshotReader(raw_root, manifest)
    meta = json.loads((raw_root / "provenance.json").read_text(encoding="utf-8"))
    llvm_trace_path = raw_root / "llvm/trace.stderr"
    llvm_trace_hash = sha(llvm_trace_path.read_bytes())
    llvm_lines = llvm_trace_path.read_text(encoding="utf-8", errors="replace").splitlines()
    sys.path.insert(0, str(ROOT / "optimization_training"))
    from verify_pipeline import callee_context, index_ir
    from verify import solve
    _, ir_index = index_ir(raw_root)
    args.out.mkdir(parents=True, exist_ok=False)

    counts = collections.Counter()
    by_compiler = collections.Counter()
    by_status = collections.Counter()
    failure_reasons = collections.Counter()
    proof_supported_ids = []
    conditional_results = []
    conditional_by_id = {}
    with (args.out / "recovered_pairs.jsonl").open("w", encoding="utf-8", newline="\n") as recovered, \
         (args.out / "recovered_remarks.jsonl").open("w", encoding="utf-8", newline="\n") as remarks, \
         (args.out / "blocked_records.jsonl").open("w", encoding="utf-8", newline="\n") as blocked:
        for line_no, record in rows(trace_root / "trace-observations.jsonl"):
            rid = record.get("record_id", f"line-{line_no}")
            compiler = record.get("teacher", "unknown")
            proof = statuses.get(rid, "unknown")
            before, before_error = reader.read(record.get("before"))
            after, after_error = reader.read(record.get("after"))
            counts["records"] += 1
            by_compiler[compiler] += 1
            by_status[proof] += 1
            if record.get("kind") == "remark" and ((before is None) != (after is None)):
                present = before if before is not None else after
                absent_error = after_error if before is not None else before_error
                if absent_error == "missing_side":
                    counts["remark_evidence_recovered"] += 1
                    remarks.write(json.dumps({"record_id": rid, "teacher": compiler,
                        "stage": record.get("stage"), "family": record.get("family"),
                        "pass": record.get("pass"), "symbol": record.get("symbol"),
                        "proof_status": proof, "snapshot": present,
                        "remark": record.get("remark"), "source_trace_line": line_no},
                        sort_keys=True, ensure_ascii=False) + "\n")
                    continue
            if proof == "proved_conditional":
                semantic = semantic_rows.get(rid, {})
                conditional_result = discharge_conditional(
                    record, semantic, before, after, reader, meta, llvm_lines,
                    llvm_trace_hash, ir_index, trace_rows, args.proof_root.resolve(), solve)
                conditional_results.append(conditional_result)
                conditional_by_id[rid] = conditional_result["result"]
            reasons = [x for x in (before_error, after_error) if x]
            if reasons:
                reason = ",".join(reasons)
                failure_reasons.update(reasons)
                counts["not_recovered"] += 1
                blocked.write(json.dumps({"record_id": rid, "teacher": compiler,
                    "stage": record.get("stage"), "family": record.get("family"),
                    "kind": record.get("kind"), "symbol": record.get("symbol"),
                    "proof_status": proof, "reason": reason,
                    "before": record.get("before"), "after": record.get("after")},
                    sort_keys=True) + "\n")
                continue

            changed = record.get("kind") == "changed"
            eligible = changed and proof == "proved"
            counts["paired_and_hash_verified"] += 1
            counts["changed_pairs"] += int(changed)
            counts["proved_changed_pairs"] += int(eligible)
            counts["conditional_changed_pairs"] += int(changed and proof == "proved_conditional")
            counts["unknown_changed_pairs"] += int(changed and proof not in ("proved", "proved_conditional"))
            if eligible:
                proof_supported_ids.append(rid)
            output = {"record_id": rid, "teacher": compiler,
                "compiler_version": record.get("provenance", {}).get("compiler_version"),
                "target": record.get("provenance", {}).get("target"),
                "stage": record.get("stage"), "family": record.get("family"),
                "pass": record.get("pass"), "kind": record.get("kind"),
                "symbol": record.get("symbol"), "proof_status": proof,
                "conditional_proof_replay": conditional_by_id.get(rid),
                "proof_supported_candidate": eligible,
                "before": before, "after": after,
                "edits": record.get("edits", []),
                "objective": record.get("objective", {}),
                "source_trace_line": line_no}
            recovered.write(json.dumps(output, sort_keys=True, ensure_ascii=False) + "\n")

    summary = {
        "scope": "Exact recovery of archived pass snapshots; not semantic proof, profitability measurement, or bank integration.",
        "trace_root": str(trace_root),
        "raw_manifest_files": len(manifest),
        "counts": dict(counts),
        "by_compiler": dict(by_compiler),
        "by_existing_proof_status": dict(by_status),
        "snapshot_failure_reasons": dict(failure_reasons),
        "proved_changed_record_ids": len(set(proof_supported_ids)),
        "proof_supported_output": "recovered_pairs.jsonl entries with proof_supported_candidate=true",
        "remark_output": "recovered_remarks.jsonl contains hash-verified one-sided teacher remarks",
        "all_recovered_pairs_still_require_phase_graph_conversion_and_native_legality": True
    }
    conditional_counts = collections.Counter(item["result"] for item in conditional_results)
    summary["conditional_proof_replay"] = {
        "records": len(conditional_results), "results": dict(conditional_counts),
        "scope": "Replays the archived SMT proof and source-domain query, then checks each recorded ABI or transitive callee-context snapshot condition against the archived trace. Passing discharges the recorded condition for these exact snapshots; it does not create a general native rewrite rule."
    }
    with (args.out / "conditional_proofs.jsonl").open("w", encoding="utf-8", newline="\n") as stream:
        for item in conditional_results:
            stream.write(json.dumps(item, sort_keys=True, ensure_ascii=False) + "\n")
    (args.out / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(summary, indent=2))


def discharge_conditional(record, semantic, before, after, reader, meta, llvm_lines,
                          llvm_trace_hash, ir_index, trace_rows, proof_root, solve):
    from verify_pipeline import callee_context, direct_names
    rid = record.get("record_id")
    out = {"record_id": rid, "teacher": record.get("teacher"),
           "stage": record.get("stage"), "symbol": record.get("symbol"),
           "pass": record.get("pass"), "original_proof_status": semantic.get("status"),
           "result": "still_conditional", "checks": []}
    try:
        if not before or not after:
            raise ValueError("paired pass snapshots are unavailable")
        contexts = semantic.get("conditional_context", [])
        if not contexts:
            raise ValueError("conditional proof has no recorded context to discharge")
        obs = trace_rows[rid]
        if record.get("stage") == "rtl":
            gcc = meta["gcc"]
            llvm = meta["llvm"]
            version_ok = bool(re.search(r"\b14\.\d+\.\d+\b", gcc.get("compiler_version", "")))
            source_ok = gcc.get("source_sha256") == llvm.get("source_sha256")
            abi_ok = ("linux" in gcc.get("target", "")) == ("linux" in llvm.get("target", ""))
            if not version_ok:
                raise ValueError("GCC RTL proof requires the recorded GCC 14 ABI model")
            if not source_ok or not abi_ok:
                raise ValueError("GCC/LLVM source or target ABI agreement failed")
            for context in contexts:
                if context.get("kind") != "cross_teacher_abi_signature":
                    raise ValueError("unexpected GCC RTL proof context")
                if context.get("symbol") != record.get("symbol") or context.get("raw_sha256") != llvm_trace_hash:
                    raise ValueError("ABI signature context is for a different symbol or trace")
                ev = {"path": "llvm/trace.stderr", "sha256": context["raw_sha256"],
                      "start_line": context["start_line"], "end_line": context["end_line"],
                      "content_sha256": context["content_sha256"]}
                snap, error = reader.read(ev)
                if error or not snap:
                    raise ValueError("ABI signature snapshot failed hash/range check: " + str(error))
                ranges = ir_index.get(context["symbol"], [])
                if (context["start_line"], context["end_line"]) not in ranges:
                    raise ValueError("recorded ABI context is not the indexed LLVM function body")
                out["checks"].append("gcc14_source_target_and_llvm_abi_signature")
        elif record.get("stage") == "llvm_ir":
            for context in contexts:
                side = context.get("side")
                if side not in ("before", "after") or context.get("raw_sha256") != llvm_trace_hash:
                    raise ValueError("callee context points to a different trace or side")
                caller = before["lines"] if side == "before" else after["lines"]
                caller_ev = obs.get(side) or {}
                _, available = callee_context(caller, llvm_lines, ir_index,
                                               caller_ev.get("start_line", -1))
                name = context.get("symbol")
                actual = available.get(name)
                if not actual:
                    raise ValueError("callee is not in the reconstructed direct-call closure: " + str(name))
                for key in ("start_line", "end_line", "content_sha256"):
                    if actual.get(key) != context.get(key):
                        raise ValueError("callee snapshot binding changed for " + str(name))
                out["checks"].append("callee_closure_snapshot:" + str(name) + ":" + side)
        else:
            raise ValueError("conditional proof stage has no discharge adapter")

        proof_hash = semantic.get("proof_sha256")
        domain_hash = semantic.get("source_domain_sha256")
        proof_path = proof_root / (str(proof_hash) + ".smt2")
        domain_path = proof_root / (str(domain_hash) + ".smt2")
        if not proof_hash or not proof_path.is_file() or sha(proof_path.read_text(encoding="utf-8").encode("utf-8")) != proof_hash:
            raise ValueError("archived equivalence proof file missing or hash mismatch")
        if not domain_hash or not domain_path.is_file() or sha(domain_path.read_text(encoding="utf-8").encode("utf-8")) != domain_hash:
            raise ValueError("archived source-domain proof file missing or hash mismatch")
        proof_result, proof_solver = solve(proof_path.read_text(encoding="utf-8"))
        domain_result, domain_solver = solve(domain_path.read_text(encoding="utf-8"))
        if proof_result != "unsat":
            raise ValueError("equivalence query replay returned " + proof_result)
        if domain_result != "sat":
            raise ValueError("source-domain query replay returned " + domain_result)
        out.update(result="condition_and_proof_replayed", proof_solver=proof_solver,
                   domain_solver=domain_solver, proof_sha256=proof_hash,
                   source_domain_sha256=domain_hash)
    except Exception as error:
        out["reason"] = str(error)
    return out


if __name__ == "__main__":
    main()
