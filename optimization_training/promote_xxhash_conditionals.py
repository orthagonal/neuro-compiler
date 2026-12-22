#!/usr/bin/env python3
"""Turn discharged xxhash conditional proofs into gated native-rule proposals.

This tool automates grouping and promotion checks. It never allocates production
bank IDs. A proposal is eligible only when a native phase adapter, native proof,
registered GPU executor, and qualification evidence all exist.
"""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_RECOVERY = ROOT / "optimization_training/runs/xxhash_recovery_v6"
DEFAULT_LEDGER = ROOT / "optimization_training/runs/xxhash_verify_v5/semantic-ledger.jsonl"
DEFAULT_OUT = ROOT / "optimization_training/runs/xxhash_rule_pipeline_v1"


def read_rows(path: Path):
    with path.open("r", encoding="utf-8") as stream:
        for line_no, line in enumerate(stream, 1):
            if line.strip():
                try:
                    yield line_no, json.loads(line)
                except json.JSONDecodeError as error:
                    raise ValueError(f"{path}:{line_no}: invalid JSON: {error}") from error


def digest(value) -> str:
    data = json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--recovery", type=Path, default=DEFAULT_RECOVERY)
    parser.add_argument("--semantic-ledger", type=Path, default=DEFAULT_LEDGER)
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT)
    args = parser.parse_args()
    recovery = args.recovery.resolve()
    out = args.out.resolve()
    if out.exists():
        raise FileExistsError(f"output already exists: {out}")

    pairs = {row["record_id"]: row for _, row in read_rows(recovery / "recovered_pairs.jsonl")}
    proofs = {row["record_id"]: row for _, row in read_rows(recovery / "conditional_proofs.jsonl")}
    semantics = {row["record_id"]: row for _, row in read_rows(args.semantic_ledger.resolve())
                 if row.get("status") == "proved_conditional"}

    if not proofs:
        raise ValueError("no conditional proof replay results were found")
    failed = [row for row in proofs.values() if row.get("result") != "condition_and_proof_replayed"]
    if failed:
        raise ValueError(f"conditional proof replay has {len(failed)} failed or unresolved records")

    grouped = {}
    for record_id, proof in proofs.items():
        pair = pairs.get(record_id)
        semantic = semantics.get(record_id)
        if not pair or not semantic:
            raise ValueError(f"missing recovered pair or semantic ledger row for {record_id}")
        before = pair.get("before", {}).get("lines")
        after = pair.get("after", {}).get("lines")
        if not before or not after:
            raise ValueError(f"missing before/after snapshots for {record_id}")
        condition_kinds = sorted({item.get("kind") or
                                  ("cross_teacher_abi_signature" if semantic.get("stage") == "rtl"
                                   else "callee_snapshot" if semantic.get("stage") == "llvm_ir"
                                   else "unspecified")
                                  for item in semantic.get("conditional_context", [])})
        # Keep proof-relevant features and context class, but omit symbol, file
        # location, and exact context hash so repeated observations can group.
        pattern = {"stage": semantic.get("stage"), "features": sorted(semantic.get("features", [])),
                   "condition_kinds": condition_kinds, "before": before, "after": after}
        candidate_id = digest(pattern)
        grouped.setdefault(candidate_id, {"candidate_id": candidate_id, "pattern": pattern,
            "members": [], "proofs": [], "symbols": set(), "passes": set()})
        group = grouped[candidate_id]
        group["members"].append(record_id)
        group["proofs"].append({"record_id": record_id, "equivalence": semantic.get("proof_sha256"),
                                "source_domain": semantic.get("source_domain_sha256"),
                                "replay": proof.get("result")})
        group["symbols"].add(semantic.get("symbol"))
        group["passes"].add(semantic.get("pass"))

    out.mkdir(parents=True)
    proposals = []
    blocked = []
    for candidate_id, group in sorted(grouped.items()):
        pattern = group["pattern"]
        stage = pattern["stage"]
        features = set(pattern["features"])
        reasons = []
        if stage == "rtl":
            adapter = "offline GCC 14 RTL parser/verifier exists; missing export to the compiler's native RegAlloc graph"
            reasons.append("teacher RTL proof is not a proof over the compiler's native RegAlloc graph")
        elif stage == "llvm_ir":
            unsupported = sorted(features & {"direct_call", "external_memory", "private_memory", "cfg"})
            if unsupported:
                adapter = "unsupported by current scalar-bv-v1 adapter: " + ",".join(unsupported)
                reasons.append("native graph conversion does not support calls, memory, or CFG in this candidate")
            else:
                adapter = "scalar candidate; native conversion still required"
                reasons.append("no native phase graph binding has been established")
        else:
            adapter = "missing: phase adapter for " + str(stage)
            reasons.append("no native phase adapter is registered")

        condition_kinds = pattern["condition_kinds"]
        guard_proposals = []
        for kind in condition_kinds:
            if kind == "cross_teacher_abi_signature":
                guard_proposals.append({"kind": kind, "status": "needs_generalization",
                    "required": ["target ABI", "calling convention", "pointer and integer widths", "endianness"]})
                reasons.append("captured cross-teacher ABI context needs a reusable runtime guard")
            elif kind == "callee_snapshot":
                guard_proposals.append({"kind": kind, "status": "needs_generalization",
                    "required": ["callee semantics in match or a proved summary predicate"]})
                reasons.append("captured callee snapshot needs a semantic match or proved summary guard")
            else:
                guard_proposals.append({"kind": kind, "status": "unrecognized", "required": []})
                reasons.append("conditional context kind has no guard generator")

        # The archived SMT replay is not a native graph proof. No IDs are
        # assigned until an adapter and executor are linked in a manifest.
        gates = {
            "deduplicated": {"pass": True, "group_size": len(group["members"])},
            "native_graph_conversion": {"pass": False, "adapter": adapter},
            "reusable_guard": {"pass": False, "proposals": guard_proposals},
            "archived_proof_replay": {"pass": True, "proof_count": len(group["proofs"])},
            "native_semantic_proof": {"pass": False, "reason": "must be reproved on converted native graphs"},
            "registered_gpu_executor": {"pass": False, "reason": "no matching registered native bank ID/executor"},
            "qualification": {"pass": False, "reason": "native positive/negative compile qualification and benchmark unavailable until executor exists"},
        }
        proposal = {"candidate_id": candidate_id, "stage": stage,
            "features": pattern["features"], "condition_kinds": condition_kinds,
            "members": sorted(group["members"]), "symbols": sorted(x for x in group["symbols"] if x),
            "passes": sorted(x for x in group["passes"] if x),
            "before": pattern["before"], "after": pattern["after"],
            "proofs": group["proofs"], "guards": guard_proposals,
            "qualification_plan": {"positive": "compile captured matching graph and verify expected rewrite",
                "negative": "mutate each guard independently and confirm the rule is rejected",
                "semantic": "compare before/after behavior on boundary inputs and side effects",
                "performance": "benchmark code size and runtime against the same compiler baseline"},
            "gates": gates, "native_bank_id": None,
            "eligible_for_bank": all(gate["pass"] for gate in gates.values()),
            "blocked_reasons": sorted(set(reasons + [g["reason"] for g in gates.values() if not g["pass"] and "reason" in g]))}
        proposals.append(proposal)
        if not proposal["eligible_for_bank"]:
            blocked.append({"candidate_id": candidate_id, "members": proposal["members"],
                            "stage": stage, "reasons": proposal["blocked_reasons"]})

    with (out / "rule_proposals.jsonl").open("w", encoding="utf-8", newline="\n") as stream:
        for proposal in proposals:
            stream.write(json.dumps(proposal, sort_keys=True, ensure_ascii=False) + "\n")
    with (out / "blocked.jsonl").open("w", encoding="utf-8", newline="\n") as stream:
        for row in blocked:
            stream.write(json.dumps(row, sort_keys=True, ensure_ascii=False) + "\n")

    counts = collections.Counter()
    for proposal in proposals:
        counts[proposal["stage"]] += 1
    summary = {"input_conditional_records": len(proofs), "unique_rule_proposals": len(proposals),
        "deduplicated_observations": len(proofs) - len(proposals),
        "eligible_for_bank": sum(p["eligible_for_bank"] for p in proposals),
        "blocked_proposals": len(blocked), "proposals_by_stage": dict(counts),
        "promotion_policy": "fail closed: a proposal needs native graph conversion, reusable guards, native proof, registered GPU executor, and qualification before receiving a bank ID",
        "outputs": {"proposals": "rule_proposals.jsonl", "blocked": "blocked.jsonl"}}
    (out / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    main()
