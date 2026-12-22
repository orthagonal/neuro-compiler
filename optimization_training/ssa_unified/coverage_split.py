"""Count rule coverage and create a function-grouped, class-covered split."""
from __future__ import annotations

import argparse
import json
import random
import re
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OLD = ROOT / "runs/ssa_unified_training_e6_k5/r13_e14_e6_k5_teacher.jsonl"
NEW = ROOT / "optimization_training/ssa_unified/r13_expanded/corpus.jsonl"


def read(path: Path) -> list[dict]:
    with path.open(encoding="utf-8") as f:
        return [json.loads(line) for line in f if line.strip()]


def rule_ids(record: dict) -> set[str]:
    ids = set()
    for label in record["labels"].get("selector", []):
        values = label.get("transform_ids", [label.get("transform_id")])
        ids.update(str(x) for x in values if x and x != "__ABSTAIN__")
    return ids


def group_id(record: dict) -> str:
    p = record["packet"]["provenance"]
    # The older R13 teacher contains several examples generated from one
    # canonical pattern. Keep those together; current source captures have a
    # unique program_id per source function.
    program = re.sub(r"-example-\d+$", "", str(p.get("program_id", "")))
    return f"{p.get('source_family', '')}|{program or p.get('source_sha256', '')}"


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=ROOT / "runs/ssa_coverage_split")
    ap.add_argument("--seed", type=int, default=43117)
    ap.add_argument("--heldout-fraction", type=float, default=0.2)
    args = ap.parse_args()
    if not 0.05 <= args.heldout_fraction <= 0.5:
        ap.error("heldout fraction must be between .05 and .5")
    records = read(OLD) + read(NEW)
    groups: dict[str, list[int]] = defaultdict(list)
    group_rules: dict[str, set[str]] = defaultdict(set)
    rule_records: Counter[str] = Counter()
    rule_groups: dict[str, set[str]] = defaultdict(set)
    rule_programs: dict[str, set[str]] = defaultdict(set)
    for i, record in enumerate(records):
        gid = group_id(record)
        groups[gid].append(i)
        ids = rule_ids(record)
        group_rules[gid].update(ids)
        rule_records.update(ids)
        for rid in ids:
            rule_groups[rid].add(gid)
            rule_programs[rid].add(str(record["packet"]["provenance"].get("program_id", "")))

    eligible = {rid for rid, gs in rule_groups.items() if len(gs) >= 2}
    singleton = set(rule_groups) - eligible
    # Groups containing a singleton class must remain in training, otherwise
    # that class would become an unseen held-out target.
    candidates = {g for g, ids in group_rules.items() if ids and ids <= eligible}
    support = Counter(rid for g in candidates for rid in group_rules[g])
    coverable = {rid for rid in eligible if support[rid] > 0}
    rng = random.Random(args.seed)
    tie = {g: rng.random() for g in candidates}
    target = max(1, round(len(candidates) * args.heldout_fraction)) if candidates else 0
    selected: set[str] = set()
    covered: set[str] = set()
    heldout_support: Counter[str] = Counter()
    while candidates - selected and len(selected) < target:
        remaining = [g for g in candidates - selected if all(
            heldout_support[rid] < support[rid] - 1 for rid in group_rules[g]
        )]
        if not remaining:
            break
        best = max(remaining, key=lambda g: (
            len((group_rules[g] & coverable) - covered),
            sum(1 / len(rule_groups[r]) for r in group_rules[g] if r not in covered),
            tie[g],
        ))
        selected.add(best)
        covered.update(group_rules[best] & coverable)
        heldout_support.update(group_rules[best])

    out_records = []
    split_by = {}
    for gid, indices in groups.items():
        split = "heldout" if gid in selected else "train"
        split_by[gid] = split
        for i in indices:
            r = records[i]
            r["packet"]["provenance"]["coverage_split"] = split
            out_records.append((i, r))
    args.out.mkdir(parents=True, exist_ok=True)
    with (args.out / "train.jsonl").open("w", encoding="utf-8") as f:
        for _, r in out_records:
            if r["packet"]["provenance"]["coverage_split"] == "train":
                f.write(json.dumps(r, separators=(",", ":")) + "\n")
    with (args.out / "heldout.jsonl").open("w", encoding="utf-8") as f:
        for _, r in out_records:
            if r["packet"]["provenance"]["coverage_split"] == "heldout":
                f.write(json.dumps(r, separators=(",", ":")) + "\n")

    heldout_ids = set().union(*(group_rules[g] for g in selected)) if selected else set()
    train_groups = set(groups) - selected
    train_ids = set().union(*(group_rules[g] for g in train_groups)) if train_groups else set()
    report = {
        "schema": "ssa-coverage-aware-split-v1", "seed": args.seed,
        "requested_heldout_fraction": args.heldout_fraction,
        "records": len(records), "groups": len(groups),
        "train_records": sum(len(groups[g]) for g in groups if g not in selected),
        "heldout_records": sum(len(groups[g]) for g in selected),
        "train_groups": len(groups) - len(selected), "heldout_groups": len(selected),
        "unique_rules": len(rule_groups),
        "rules_by_distinct_groups": dict(sorted(Counter(len(v) for v in rule_groups.values()).items())),
        "singleton_rules_training_only": sorted(singleton),
        "eligible_rules": len(eligible), "eligible_rules_covered_in_heldout": len(heldout_ids & eligible),
        "eligible_rules_covered_in_train": len(train_ids & eligible),
        "eligible_rules_on_both_sides": len((heldout_ids & eligible) & (train_ids & eligible)),
        "heldout_rules_missing_from_train": sorted(heldout_ids - train_ids),
        "rules": {rid: {"records": rule_records[rid], "distinct_groups": len(rule_groups[rid]),
                        "distinct_program_ids": len(rule_programs[rid]),
                        "split": "train+heldout" if rid in heldout_ids and rid in train_ids else
                                 "heldout_only" if rid in heldout_ids else "train_only"}
                  for rid in sorted(rule_groups)},
    }
    (args.out / "coverage_report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "rules" and k != "singleton_rules_training_only"}, indent=2))


if __name__ == "__main__":
    main()
