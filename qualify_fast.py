"""Build one candidate and compare it with a saved successful qualification."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import time

import qualify as q


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path, help="Previous validation directory")
    parser.add_argument("--smoke", action="store_true", help="Use only hello and pressure")
    args = parser.parse_args()
    if os.name != "nt":
        parser.error("Windows, MSVC and CUDA are required")
    runs = q.ROOT / "runs"
    baseline = args.baseline
    if baseline is None:
        for p in sorted(runs.glob("validation_*"), reverse=True):
            try:
                summary = json.loads((p/"summary.json").read_text(encoding="utf-8"))
                if summary["status"] == "PASS" and "instrumented" in summary["variants"]:
                    baseline = p
                    break
            except (OSError, ValueError, KeyError):
                continue
    if baseline is None:
        parser.error("No successful baseline found. Run qualify_phase3.py first.")
    baseline = baseline.resolve()
    try:
        summary = json.loads((baseline/"summary.json").read_text(encoding="utf-8"))
        if summary["status"] != "PASS":
            raise ValueError("Baseline must have PASS status")
        inputs = [Path(p) for p in summary["inputs"]]
        if args.smoke:
            inputs = [p for p in inputs if p.name in ("hello.c", "pressure.c")]
        if not inputs or len({p.stem for p in inputs}) != len(inputs):
            raise ValueError("Missing inputs or duplicate case names")
        for p in inputs:
            if q.digest(p.read_bytes()) != summary["inputs"][str(p)]:
                raise ValueError(f"Input changed {p}")
            label = p.stem
            if label not in summary["variants"]["original"]["cases"]:
                raise ValueError(f"Missing original result for {label}")
            if not (baseline/"instrumented"/(label+"_trace")).is_dir():
                raise ValueError(f"Missing instrumented trace for {label}")
    except (OSError, ValueError, KeyError) as exc:
        parser.error(str(exc))
    subprocess.run([sys.executable, q.ROOT/"tools/test_migration.py"], check=True)
    out = runs/time.strftime("fast_%Y%m%d_%H%M%S")
    out.mkdir(parents=True)
    env = {k:v for k,v in os.environ.items() if not k.upper().startswith("NCC_")}
    report = dict(status="running", baseline=str(baseline), cases={}, failures=[])
    print("Results", out, flush=True)
    try:
        # Persistent dedicated build directory enables incremental rebuilds.
        build = q.ROOT/"build_fast_validation"
        print("Building candidate", flush=True)
        q.run(["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass",
               "-File", q.ROOT/"build.ps1", "-BuildDir", build.name],
              q.ROOT, out/"build.log", env, 1800)
        exe = build/"neurocc.exe"
        report["compiler_sha256"] = q.digest(exe.read_bytes())
        for src in inputs:
            label = src.stem
            print("Candidate", label, flush=True)
            try:
                result = q.exercise(exe, src, out/label, env, False)
                report["cases"][label] = result
                expected = summary["variants"]["original"]["cases"][label]["sha256"]
                if result["sha256"] != expected:
                    report["failures"].append(f"{label} object differs from baseline")
                trace = out/(label+"_trace")
                observed = q.exercise(exe, src, trace, env, True)
                if observed["sha256"] != result["sha256"]:
                    report["failures"].append(f"{label} tracing changed object")
                comparison = q.compare(baseline/"instrumented"/trace.name, trace)
                q.save(out/(label+"_comparison.json"), comparison)
                if comparison["first_discrepancy"]:
                    report["failures"].append(f"{label} {comparison['first_discrepancy']}")
            except (OSError, RuntimeError, ValueError, subprocess.TimeoutExpired) as exc:
                report["failures"].append(f"{label} {exc}")
            q.save(out/"summary.json", report)
    except Exception as exc:
        report["failures"].append(str(exc))
    report["status"] = "FAIL" if report["failures"] else "PASS"
    q.save(out/"summary.json", report)
    print(report["status"], *report["failures"], sep="\n")
    return int(bool(report["failures"]))


if __name__ == "__main__":
    sys.exit(main())
