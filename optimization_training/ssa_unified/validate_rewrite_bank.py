"""Replay normalized rewrite rules against their source examples."""
from __future__ import annotations

import argparse
import json
import random
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "data/r13"))
from tensor_lookup import instantiate  # noqa: E402
from rewrite_engine import RewriteEngine, canonical_graph  # noqa: E402


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--bank", type=Path, default=ROOT / "optimization_training/ssa_unified/r13_rewrite_ir.json")
    ap.add_argument("--out", type=Path, default=ROOT / "optimization_training/ssa_unified/r13_rewrite_validation.json")
    ap.add_argument("--random-role-replays", type=int, default=3)
    args = ap.parse_args()
    bank = json.loads(args.bank.read_text(encoding="utf-8"))
    engine = RewriteEngine(bank)
    sources = [json.loads((ROOT / "data/r13" / name).read_text(encoding="utf-8"))
               for name in ("bank.json", "parameter_bank.json", "cross_bank.json")]
    entries = [("exact", x) for x in sources[0]] + [("parameterized", x) for x in sources[1]] + [("cross_teacher", x) for x in sources[2]]
    rng = random.Random(43117)
    passed = {"exact": 0, "parameterized": 0, "cross_teacher": 0}
    role_replays = 0
    failures = []
    for global_id, (category, entry) in enumerate(entries):
        rule = bank["rules"][global_id]
        try:
            if category == "parameterized":
                example_values = [r["example"] for r in entry["roles"]]
                assignments = [example_values]
                for _ in range(args.random_role_replays):
                    assignments.append([str(rng.randrange(1 << min(12, 64 if x["type"] == "ptr" else int(x["type"][1:])))) for x in entry["roles"]])
                for values in assignments:
                    before, expected = instantiate(entry, values)
                    actual = engine.apply(rule["id"], before)
                    if actual is None or canonical_graph(actual) != canonical_graph(expected):
                        raise ValueError(f"role replay mismatch for values {values}")
                    role_replays += 1
            else:
                actual = engine.apply(rule["id"], entry["before"])
                if actual is None or canonical_graph(actual) != canonical_graph(entry["after"]):
                    raise ValueError("before/after replay mismatch")
            passed[category] += 1
        except Exception as exc:
            failures.append({"rule_id": rule["id"], "category": category, "error": str(exc)})
    report = {"schema": "ssa-rewrite-validation-v1", "rules": len(entries),
              "passed_by_category": passed, "parameter_role_replays": role_replays,
              "failed": len(failures), "failures": failures,
              "qualification": "normalized graph interpreter replay only; native E2 remains unqualified"}
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return int(bool(failures))


if __name__ == "__main__":
    raise SystemExit(main())
