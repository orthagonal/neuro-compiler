"""Compare diagnostic GPU compiler captures in boundary order."""
from __future__ import annotations
import argparse, hashlib, json, struct
from pathlib import Path

BOUNDARIES = [
    ("optimized_ssa", ("before_rows.i64", "before_args.i64", "before_live.u8")),
    ("virtual_mir", ("mir_headers.i64", "mir_operands.i64")),
    ("register_liveness_interference", ("before_live.u8",)),
    ("initial_register_assignments", ("homes.i64", "owners.i64", "bank.i64")),
    ("learned_register_allocation_coalescing", ("homes.i64", "owners.i64", "width.i64")),
    ("stack_frame_layout", ("frame.i64", "saved.i64")),
    ("physical_mir_spill_elimination", ("physical_headers.i64", "physical_operands.i64")),
    ("final_machine_code", ("machine_fn_size.i64", "machine_fn_offsets.i64")),
]

def locate(root: Path, name: str) -> Path:
    direct = root / name
    if direct.exists(): return direct
    matches = sorted(root.glob(f"unit*_{name}"))
    return matches[0] if matches else direct

def count(path: Path, index: int = 0) -> int:
    if not path.exists() or path.stat().st_size < 8 * (index + 1): return 0
    return max(0, struct.unpack_from("<q", path.read_bytes(), index * 8)[0])

def normalized(path: Path, counts: dict[str, int]) -> bytes:
    raw, name = path.read_bytes(), path.name
    if name.endswith("_rows.i64"): return raw[:counts["ssa"] * 7 * 8]
    if name.endswith("_args.i64"): return raw[:counts["ssa"] * 32 * 8]
    if name.endswith("_live.u8"): return raw[:counts["ssa"]]
    if name.endswith("mir_headers.i64"): return raw[:counts["mir"] * 16 * 8]
    if name.endswith("mir_operands.i64"): return raw[:counts["mir"] * 14 * 8]
    if name.endswith("physical_headers.i64"): return raw[:counts["physical"] * 16 * 8]
    if name.endswith("physical_operands.i64"): return raw[:counts["physical"] * 14 * 8]
    return raw

def compare(left: Path, right: Path) -> dict:
    lssa, rssa = locate(left, "before_counts.i64"), locate(right, "before_counts.i64")
    counts = {"ssa": min(count(lssa), count(rssa)), "mir": 0, "physical": 0}
    for root in (left, right):
        counts["mir"] = max(counts["mir"], locate(root, "mir_headers.i64").stat().st_size // (16 * 8) if locate(root, "mir_headers.i64").exists() else 0)
        counts["physical"] = max(counts["physical"], locate(root, "physical_headers.i64").stat().st_size // (16 * 8) if locate(root, "physical_headers.i64").exists() else 0)
    rows = []
    first = None
    for boundary, names in BOUNDARIES:
        missing = [n for n in names if not locate(left, n).exists() or not locate(right, n).exists()]
        mismatches = []
        if not missing:
            for name in names:
                a, b = normalized(locate(left, name), counts), normalized(locate(right, name), counts)
                if a != b: mismatches.append({"tensor": name, "left_sha256": hashlib.sha256(a).hexdigest(), "right_sha256": hashlib.sha256(b).hexdigest(), "left_bytes": len(a), "right_bytes": len(b)})
        status = "missing" if missing else ("mismatch" if mismatches else "match")
        row = {"boundary": boundary, "status": status}
        if missing: row["missing"] = missing
        if mismatches: row["mismatches"] = mismatches
        rows.append(row)
        if first is None and status != "match": first = boundary
    return {"left": str(left), "right": str(right), "first_discrepancy": first, "boundaries": rows}

def main() -> int:
    p = argparse.ArgumentParser(); p.add_argument("left", type=Path); p.add_argument("right", type=Path); p.add_argument("--out", type=Path); a = p.parse_args()
    report = compare(a.left, a.right); text = json.dumps(report, indent=2) + "\n"
    if a.out: a.out.write_text(text, encoding="utf-8")
    print(text, end=""); return 0 if report["first_discrepancy"] is None else 2

if __name__ == "__main__": raise SystemExit(main())
