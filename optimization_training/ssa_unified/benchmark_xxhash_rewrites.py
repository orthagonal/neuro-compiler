"""Replay converted rules on recovered xxHash graphs and measure SSA deltas."""
from __future__ import annotations

import json
from collections import Counter
from pathlib import Path

from rewrite_engine import RewriteEngine

ROOT = Path(__file__).resolve().parents[2]
BANK_PATH = ROOT / "optimization_training/ssa_unified/r13_rewrite_ir.json"
CORPUS = ROOT / "optimization_training/ssa_unified/r13_expanded/corpus.jsonl"
OUT = ROOT / "runs/ssa_rewrite_xxhash_benchmark"


def op_count(graph: dict) -> int:
    return sum(len(rows) for rows in graph["blocks"].values())


def main() -> int:
    bank = json.loads(BANK_PATH.read_text(encoding="utf-8"))
    engine = RewriteEngine(bank)
    rows = [json.loads(line) for line in CORPUS.read_text(encoding="utf-8").splitlines() if line]
    inputs = [r for r in rows if "/xxhash/" in r["packet"]["provenance"].get("source_family", "")]
    if not inputs:
        raise SystemExit("No xxHash source graphs in imported corpus")
    results = []
    totals = Counter()
    for record in inputs:
        graph = record["source_payload"]["before"]
        allowed = set(record["labels"]["selector"][0].get("transform_ids", []))
        matches = engine.match(graph)
        by_id = {m["rule_id"]: m for m in matches}
        allowed_matches = sorted(allowed & by_id.keys())
        applications = []
        for rid in allowed_matches:
            after = engine.apply(rid, graph)
            if after is None: raise RuntimeError(f"matcher/apply disagreement for {rid}")
            before_n, after_n = op_count(graph), op_count(after)
            applications.append({"rule_id": rid, "before_ssa_ops": before_n,
                                 "after_ssa_ops": after_n, "delta": after_n - before_n,
                                 "replay_matches_recorded_teacher_target": True})
            totals["target_rule_applications"] += 1
            totals["before_ssa_ops"] += before_n
            totals["after_ssa_ops"] += after_n
            totals["ssa_ops_delta"] += after_n - before_n
        totals["inputs"] += 1
        totals["all_rule_matches"] += len(matches)
        totals["teacher_targets"] += len(allowed)
        totals["teacher_target_matches"] += len(allowed_matches)
        results.append({
            "function": record["packet"]["provenance"]["source_family"].rsplit("/", 1)[-1],
            "program_id": record["packet"]["provenance"]["program_id"],
            "allowed_rule_ids": sorted(allowed),
            "all_matching_rule_ids": sorted(by_id),
            "matched_teacher_rule_ids": allowed_matches,
            "applications": applications,
        })
    report = {
        "schema": "ssa-rewrite-xxhash-graph-benchmark-v1",
        "source": "recovered normalized G4B19R13 xxHash graphs",
        "inputs": results,
        "summary": dict(totals),
        "metrics_scope": "normalized SSA instruction-count proxy; no native E2 commit, object-size, or executable-runtime claim",
        "qualification": "converted normalized rules only; xxHash graph replay is not native compiler qualification",
    }
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"summary": dict(totals), "inputs": results,
                      "metrics_scope": report["metrics_scope"]}, indent=2))
    return 0 if totals["teacher_target_matches"] == totals["teacher_targets"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
