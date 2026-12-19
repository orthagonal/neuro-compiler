"""Compare two NeuroCompiler executables on identical inputs without tracing."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import statistics
import struct
import subprocess
import time

ROOT = Path(__file__).resolve().parent


def digest(data):
    return hashlib.sha256(data).hexdigest()


def text_sections(path):
    data = path.read_bytes()
    if len(data) < 20:
        raise ValueError("Truncated COFF header")
    machine, count, _, _, _, optional, _ = struct.unpack_from("<HHIIIHH", data)
    if machine != 0x8664 or not count or 20 + optional + 40*count > len(data):
        raise ValueError("Invalid x64 COFF header")
    sections = []
    for i in range(count):
        pos = 20 + optional + 40*i
        name = data[pos:pos+8].rstrip(b"\0").decode("ascii", errors="replace")
        if not name.startswith(".text"):
            continue
        size, offset, reloc, _, nr = struct.unpack_from("<IIIIH", data, pos+16)
        if (size and (not offset or offset+size > len(data))) or (nr and (not reloc or reloc+10*nr > len(data))):
            raise ValueError("Truncated text or relocations")
        sections.append(dict(name=name, size=size, sha256=digest(data[offset:offset+size]),
                             relocations_sha256=digest(data[reloc:reloc+10*nr])))
    if not any(s["size"] for s in sections):
        raise ValueError("No executable text section")
    return sections


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline-exe", required=True, type=Path)
    parser.add_argument("--candidate-exe", required=True, type=Path)
    parser.add_argument("--source", nargs="+", type=Path,
                        default=[ROOT/"tools/fixtures/hello.c", ROOT/"tools/fixtures/pressure.c"])
    parser.add_argument("--runs", type=int, default=5)
    parser.add_argument("--warmups", type=int, default=1)
    parser.add_argument("--timeout", type=int, default=600)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if args.runs < 3 or args.warmups < 0 or args.timeout < 1:
        parser.error("Use at least 3 runs, nonnegative warmups and a positive timeout")
    exes = [args.baseline_exe.resolve(), args.candidate_exe.resolve()]
    sources = [p.resolve() for p in args.source]
    for p in exes + sources:
        if not p.is_file():
            parser.error(f"File not found {p}")
    if exes[0] == exes[1]:
        parser.error("Baseline and candidate must be distinct executables")
    out = (args.output or ROOT/"runs"/time.strftime("benchmark_%Y%m%d_%H%M%S")).resolve()
    out.mkdir(parents=True, exist_ok=False)
    env = {k:v for k,v in os.environ.items() if not k.upper().startswith("NCC_")}
    report = dict(executables=[dict(path=str(p), sha256=digest(p.read_bytes())) for p in exes],
                  runs=args.runs, warmups=args.warmups, cases=[], errors=[])
    for index, src in enumerate(sources):
        case = dict(source=str(src), sha256=digest(src.read_bytes()),
                    baseline_seconds=[], candidate_seconds=[], text_sections={})
        report["cases"].append(case)
        for iteration in range(args.warmups + args.runs):
            for side in ([0, 1] if iteration % 2 == 0 else [1, 0]):
                label = ["baseline", "candidate"][side]
                folder = out/f"{index:02d}_{src.stem}"/f"{iteration:02d}_{label}"
                folder.mkdir(parents=True)
                obj = folder/"output.obj"
                try:
                    start = time.perf_counter()
                    with (folder/"compile.log").open("wb") as log:
                        proc = subprocess.run([str(exes[side]), str(src), str(obj)], cwd=ROOT,
                                              env=env, stdout=log, stderr=subprocess.STDOUT,
                                              timeout=args.timeout)
                    elapsed = time.perf_counter() - start
                    if proc.returncode:
                        raise RuntimeError(f"exit {proc.returncode}")
                    sections = text_sections(obj)
                    previous = case["text_sections"].setdefault(label, sections)
                    if previous != sections:
                        raise ValueError("Text changed between runs")
                    if iteration >= args.warmups:
                        case[label+"_seconds"].append(elapsed)
                except (OSError, ValueError, RuntimeError, subprocess.TimeoutExpired) as exc:
                    report["errors"].append(f"{folder}: {exc}")
        for label in ("baseline", "candidate"):
            values = case[label+"_seconds"]
            case[label+"_median_seconds"] = statistics.median(values) if len(values) == args.runs else None
        b, c = case["baseline_median_seconds"], case["candidate_median_seconds"]
        case["speedup"] = b/c if b and c else None
        case["text_matches"] = (len(case["text_sections"]) == 2 and
                                case["text_sections"]["baseline"] == case["text_sections"]["candidate"])
        print(f"{src.name} baseline={b} candidate={c} speedup={case['speedup']} text_matches={case['text_matches']}", flush=True)
    (out/"summary.json").write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
    print("Results", out)
    return int(bool(report["errors"]))


if __name__ == "__main__":
    raise SystemExit(main())
