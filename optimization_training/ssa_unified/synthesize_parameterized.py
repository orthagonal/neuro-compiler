"""Create explicitly synthetic role-instantiated R13 examples.

Each parameterized bank rule gets one role assignment for training and a
different assignment for synthetic holdout. This measures generalization over
parameter bindings to a known template; it is not independent source-program
evaluation.
"""
from __future__ import annotations

import copy
import hashlib
import json
import random
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
R13 = ROOT / "data/r13"
OUT = ROOT / "runs/ssa_synthetic_parameterized"
sys.path.insert(0, str(R13))
sys.path.insert(0, str(ROOT / "optimization_training/ssa_unified"))
from tensor_lookup import instantiate  # noqa: E402
from import_g4b19r13 import packet_from_graph  # noqa: E402
from contract import width  # noqa: E402


def assignments(entry: dict, rng: random.Random) -> list[list[str]]:
    result = []
    for _ in range(2):
        vals = [str(rng.randrange(1 << min(width(r["type"]), 12))) for r in entry["roles"]]
        result.append(vals)
    if result[0] == result[1] and result[1]:
        result[1][0] = str((int(result[1][0]) + 1) % (1 << min(width(entry["roles"][0]["type"]), 12)))
    return result


def main() -> None:
    rng = random.Random(43117)
    bank = json.loads((R13 / "parameter_bank.json").read_text(encoding="utf-8"))
    outputs = {"train": [], "heldout": []}
    for entry in bank:
        rule_num = 332 + int(entry["id"])
        rid = f"ssa:G4B19R13:{rule_num:03d}"
        for split, values in zip(("train", "heldout"), assignments(entry, rng)):
            before, after = instantiate(entry, values)
            key = hashlib.sha256(json.dumps(
                [rule_num, split, values, before], sort_keys=True, separators=(",", ":")
            ).encode()).hexdigest()
            family = f"synthetic/R13-parameterized/{rule_num}"
            packet = packet_from_graph(before, key, family, [rid])
            packet["provenance"].update({
                "program_id": f"synthetic:{rule_num}:{split}",
                "synthetic": True, "synthetic_method": "parameter_role_instantiation",
                "synthetic_rule_id": rid, "coverage_split": split,
            })
            site = packet["extents"]["C"] + packet["extents"]["K"]
            outputs[split].append({
                "packet": packet,
                "labels": {"locator_positive_sites": [site],
                            "selector": [{"site_id": site, "transform_id": rid}],
                            "outcome": "positive"},
                "source_payload": {"synthetic": True, "rule_id": rid,
                                   "role_values": values, "before": before, "after": after,
                                   "template_id": int(entry["id"])},
            })
    OUT.mkdir(parents=True, exist_ok=True)
    for split, rows in outputs.items():
        with (OUT / f"{split}.jsonl").open("w", encoding="utf-8", newline="\n") as f:
            for row in rows:
                f.write(json.dumps(row, separators=(",", ":")) + "\n")
    report = {
        "schema": "ssa-synthetic-parameterized-v1", "seed": 43117,
        "method": "Instantiate each universally parameterized template with two distinct role assignments.",
        "qualification": "Synthetic holdout measures parameter-binding generalization to known templates; it is not independent source-program evaluation.",
        "parameterized_rules": len(bank), "train_records": len(outputs["train"]),
        "synthetic_heldout_records": len(outputs["heldout"]),
        "train_rule_ids": sorted(r["labels"]["selector"][0]["transform_id"] for r in outputs["train"]),
        "heldout_rule_ids": sorted(r["labels"]["selector"][0]["transform_id"] for r in outputs["heldout"]),
    }
    (OUT / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if not k.endswith("rule_ids")}, indent=2))


if __name__ == "__main__":
    main()
