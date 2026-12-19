"""Strict native Win64 capture comparison. One directory per invocation."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct

SSA = {"rows.i64": 56, "args.i64": 256, "live.u8": 1, "mem.i64": 8,
       "call.i64": 8, "targets.i64": 16}
LIVE = ("live_in", "live_out", "edge_uses", "uses", "definitions")
RA_FILES = {name+".u32" for name in LIVE} | {
    name+".i64" for name in ("mir_count", "physical_count", "baseline_home",
    "r9_home", "r6_home", "g2_home", "global_home", "postabi_record",
    "reuse_map", "reuse_keep", "phi_map")}
STAGES = (
    "optimized_ssa", "virtual_mir", "register_liveness_interference",
    "initial_register_assignments", "learned_register_allocation_coalescing",
    "stack_frame_layout", "physical_mir_spill_elimination", "final_machine_code",
)


def index(root):
    """Only associate flat diagnostic files with a unique translation unit."""
    units, flat = {}, {}
    for p in root.iterdir():
        if not p.is_file() or p.suffix not in (".u8", ".i64", ".u32"):
            continue
        m = re.fullmatch(r"unit(\d+)_(.+)", p.name)
        if m:
            files = units.setdefault(int(m[1]), {})
            if m[2] in files:
                raise ValueError(f"duplicate unit tensor {p}")
            files[m[2]] = p
        else:
            flat[p.name] = p
    # RA uses flat filenames, including some capacity-sized duplicates of CLI dumps.
    # Read only the allocation-specific tensors from this separate directory.
    ra = root / "ra"
    if ra.is_dir():
        for p in ra.iterdir():
            if p.is_file() and (p.name.startswith(("pre_e7_", "post_e7_")) or
                    p.name in RA_FILES):
                if p.name in flat:
                    raise ValueError(f"duplicate allocation tensor {p}")
                flat[p.name] = p
    if not units:
        units[0] = {}
    if flat:
        if len(units) != 1:
            raise ValueError(f"ambiguous flat files in multi-unit capture {root}")
        unit = next(iter(units.values()))
        if unit.keys() & flat.keys():
            raise ValueError(f"duplicate prefixed and flat files in {root}")
        unit.update(flat)
    return units


def snapshot(files):
    stages = [dict() for _ in STAGES]
    errors = [[] for _ in STAGES]

    def take(i, name, size=None, stride=1, padded=False, empty=False):
        p = files.get(name)
        if p is None:
            errors[i].append("missing " + name)
            return
        n = p.stat().st_size
        if ((not n and not empty) or n % stride or
                (size is not None and (n < size or (not padded and n != size)))):
            errors[i].append(f"invalid {name} ({n} bytes, expected {size}, stride {stride})")
            return
        # Compare valid prefixes independently on each side. Never use min(left,right).
        with p.open("rb") as stream:
            data = stream.read(size if size is not None else -1)
        stages[i][name] = (len(data), hashlib.sha256(data).hexdigest())
        return data

    def scalar(i, name):
        data = take(i, name, 8)
        if data:
            value = struct.unpack("<q", data)[0]
            if 0 < value <= 32_000_000:
                return value
            errors[i].append("invalid count " + name)

    prefix = "after_"  # Do not silently substitute an earlier source snapshot.
    counts = take(0, prefix+"counts.i64", 64)
    rows = struct.unpack_from("<q", counts)[0] if counts else 0
    if not 0 < rows <= 1_000_000:
        errors[0].append("invalid SSA length")
    for name, width in SSA.items():
        take(0, prefix+name, rows*width if rows > 0 else None, width, True)
    for name, width in (("blocks",32), ("edges",16), ("order",8), ("phi",24)):
        take(0, prefix+name+".i64", stride=width, empty=name != "blocks")
    for name in ("after_active.u8", "before_rep.i64", "before_lp.i64"):
        if name in files:
            width = 1 if name.endswith(".u8") else 8
            take(0, name, None if name == "before_lp.i64" else rows*width, width)

    for i, kind in ((1,"mir"), (6,"physical")):
        count = scalar(i, kind+"_count.i64")
        for field, width in (("headers",128), ("operands",112)):
            take(i, f"{kind}_{field}.i64", count*width if count else None, width)

    home = take(3, "baseline_home.i64", stride=8)
    vbytes = len(home) if home else None
    for name in ("owners", "bank", "width"):
        take(3, name+".i64", vbytes, 8)
    for name in ("begin", "end"):
        take(2, name+".i64", vbytes, 8)
    blocks = files.get(prefix+"blocks.i64")
    if not blocks or not home:
        errors[2].append("missing liveness dimensions")
    bitbytes = (blocks.stat().st_size//32 * ((vbytes//8+31)//32)*4
                if blocks and home else None)
    for name in LIVE:
        take(2, name+".u32", bitbytes, 4)
    for name in ("r9_home","r6_home","g2_home","global_home","homes"):
        take(4, name+".i64", vbytes, 8)
    frame = take(5, "frame.i64", stride=8)
    fbytes = len(frame) if frame else None
    take(5, "saved.i64", fbytes, 8)
    phi = files.get("after_phi.i64")
    # Native E6 uses V=3*C and R=V+C+P. Check the complete frame record.
    record_bytes = None
    if vbytes and phi:
        if vbytes % 24 or vbytes//24 < rows:
            errors[3].append("invalid virtual register capacity")
        record_bytes = vbytes + vbytes//3 + phi.stat().st_size//3
    take(5, "postabi_record.i64", record_bytes, 8)
    for name in ("reuse_map.i64", "reuse_keep.i64", "phi_map.i64"):
        if name in files:
            take(5, name, stride=8)
    for tag in ("pre_e7_", "post_e7_"):
        n = scalar(6, tag+"machine_count.i64")
        for field, width in (("headers",64), ("operands",168)):
            take(6, tag+"machine_"+field+".i64", n*width if n else None, width)

    sizes = take(7, "machine_fn_size.i64", fbytes, 8)
    offsets = take(7, "machine_fn_offsets.i64", fbytes+8 if fbytes else None, 8)
    if sizes and offsets and len(offsets) == len(sizes)+8:
        lengths = [x[0] for x in struct.iter_unpack("<q", sizes)]
        starts = [x[0] for x in struct.iter_unpack("<q", offsets)]
        if starts[0] != 0 or starts[-1] <= 0 or not any(lengths) or any(
                n < 0 or a+n > b for n,a,b in zip(lengths,starts,starts[1:])):
            errors[7].append("invalid function ranges")
        else:
            take(7, "machine_text.u8", starts[-1], padded=True)
    else:
        errors[7].append("missing or inconsistent machine layout")
    return stages, errors


def compare(left, right):
    a, b = index(Path(left)), index(Path(right))
    report = dict(left=str(left), right=str(right), boundaries=[], first_discrepancy=None,
                  left_units=sorted(a), right_units=sorted(b))
    if a.keys() != b.keys():
        report["first_discrepancy"] = "unit_set"
    captures = {u: (snapshot(a[u]), snapshot(b[u])) for u in sorted(a.keys() & b.keys())}
    for i, name in enumerate(STAGES):
        row = dict(boundary=name, status="match", issues=[])
        if not captures:
            row["status"] = "incomplete"
        for unit, ((lhs, le), (rhs, re_)) in captures.items():
            l, r = lhs[i], rhs[i]
            differing = sorted(k for k in l.keys() & r.keys() if l[k] != r[k])
            absent = sorted(l.keys() ^ r.keys())
            if differing or absent or le[i] or re_[i]:
                if differing:
                    row["status"] = "mismatch"
                elif row["status"] == "match":
                    row["status"] = "incomplete"
                row["issues"].append(dict(unit=unit, left_errors=le[i], right_errors=re_[i],
                    unpaired=absent, differences={k: [l[k],r[k]] for k in differing}))
        if row["status"] != "match" and not report["first_discrepancy"]:
            report["first_discrepancy"] = name
        report["boundaries"].append(row)
    return report


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("left", type=Path)
    p.add_argument("right", type=Path)
    p.add_argument("--out", type=Path)
    args = p.parse_args()
    try:
        result = compare(args.left, args.right)
    except (OSError, ValueError) as e:
        result = dict(first_discrepancy="invalid_capture", error=str(e))
    text = json.dumps(result, indent=2)+"\n"
    if args.out:
        args.out.write_text(text, encoding="utf-8")
    print(text, end="")
    return 2 if result["first_discrepancy"] else 0


if __name__ == "__main__":
    raise SystemExit(main())
