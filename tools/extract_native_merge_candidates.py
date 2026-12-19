"""Read-only candidate discovery in native after-SSA diagnostic captures.

Proposals are research records, never executable transformations. The caller
must obtain same-program teacher/native measurements before labeling them.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

# Native ast_lexer/optimize.c uses 3 for constants and 14/15/16 for
# AND/OR/XOR. Types 7 and 9 are unsigned 32/64 in type_forest/literals.c.
CONST, AND, OR = 3, 14, 15
WIDTH = {7: 32, 9: 64}


def read_i64(path, count):
    data = path.read_bytes()
    if len(data) != count * 8:
        raise ValueError(f"{path.name}: expected {count * 8} bytes, got {len(data)}")
    return [v[0] for v in struct.iter_unpack("<q", data)]


def load_unit(files):
    counts = read_i64(files["after_counts.i64"], 8)
    n = counts[0]
    if not 0 < n <= 1_000_000:
        raise ValueError("invalid SSA row count")
    rows = read_i64(files["after_rows.i64"], n * 7)
    args = read_i64(files["after_args.i64"], n * 32)
    mem = read_i64(files["after_mem.i64"], n)
    calls = read_i64(files["after_call.i64"], n)
    live = files["after_live.u8"].read_bytes()
    if len(live) != n or any(v > 1 for v in live):
        raise ValueError("invalid live flags")
    return ([rows[i:i+7] for i in range(0, len(rows), 7)],
            [args[i:i+32] for i in range(0, len(args), 32)], mem, calls, live)


def proposals(rows, args, mem, calls, live):
    n = len(rows)

    def pure(i, op, ty=None, location=None):
        return (0 <= i < n and live[i] and rows[i][0] == op
                and (ty is None or rows[i][1] == ty)
                and (location is None or tuple(rows[i][2:4]) == location)
                and mem[i] < 0 and calls[i] < 0)

    def binary(i, op, ty, location):
        return pure(i, op, ty, location) and all(v == -1 for v in args[i][2:])

    def split_and(i, ty, location, width):
        if not binary(i, AND, ty, location):
            return []
        found = []
        for v, c in (args[i][:2], args[i][:2][::-1]):
            if (0 <= v < n and live[v] and rows[v][1] == ty
                    and pure(c, CONST, ty)
                    and all(a == -1 for a in args[c])):
                found.append((v, c, rows[c][5] & ((1 << width) - 1)))
        return found

    for root, row in enumerate(rows):
        ty = row[1]
        if ty not in WIDTH:
            continue
        location = tuple(row[2:4])
        if min(location) < 0 or not binary(root, OR, ty, location):
            continue
        left, right = args[root][:2]
        width = WIDTH[ty]
        mask = (1 << width) - 1
        seen = set()
        for x, cx, m in split_and(left, ty, location, width):
            for y, cy, inv in split_and(right, ty, location, width):
                if m ^ inv != mask or x == y or m in (0, mask):
                    continue
                key = (x, y, m)
                if key in seen:
                    continue
                seen.add(key)
                yield dict(root=root, type_id=ty, width=width, inputs=[x, y],
                           and_rows=[left, right], mask_rows=[cx, cy],
                           mask=m, family="constant_mask_merge",
                           source="(x & m) | (y & ~m)",
                           proposed="((x ^ y) & m) ^ y",
                           proof="per-bit identity for all x,y,m",
                           legality="requires dominance, placement and use checks",
                           transform_id=None, teacher_label=None)


def index_units(directory):
    units, flat = {}, {}
    import re
    for path in sorted(directory.iterdir()):
        if not path.is_file():
            continue
        match = re.fullmatch(r"unit(\d+)_(after_.+)", path.name)
        if match:
            units.setdefault(match[1], {})[match[2]] = path
        elif path.name.startswith("after_"):
            flat[path.name] = path
    if flat:
        if units:
            raise ValueError("mixed flat and unit-prefixed captures")
        units["0"] = flat
    if not units:
        raise ValueError("no after-SSA captures found")
    return units


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("capture", type=Path, help="NCC_XXHASH_TRACE_DIR directory")
    p.add_argument("--output", type=Path, required=True, help="new JSON report")
    a = p.parse_args()
    required = ("after_counts.i64", "after_rows.i64", "after_args.i64",
                "after_mem.i64", "after_call.i64", "after_live.u8")
    # Live file naming follows xxtrace_ssa; active is a separate tensor.
    report = {"scope": "structural proposals only", "units": []}
    try:
        for unit, files in index_units(a.capture).items():
            missing = set(required) - files.keys()
            if missing:
                raise ValueError(f"unit {unit}: missing {', '.join(sorted(missing))}")
            graph = load_unit(files)
            hits = list(proposals(*graph))
            report["units"].append(dict(unit=unit, rows=len(graph[0]),
                capture_sha256=hashlib.sha256(files["after_rows.i64"].read_bytes()).hexdigest(),
                proposals=hits))
        with a.output.open("x", encoding="utf-8") as f:
            json.dump(report, f, indent=2)
            f.write("\n")
    except (ValueError, OSError) as e:
        p.error(str(e))
    print(f'{len(report["units"])} units, '
          f'{sum(len(u["proposals"]) for u in report["units"])} proposals')


if __name__ == "__main__":
    main()
