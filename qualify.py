"""Run from an x64 Visual Studio Developer PowerShell. Python standard library only."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "tools"))
from compare_migration_captures import compare

FILES = ("middleend/adapters_r9/pipeline_e15.c",
         "cli/gate_backend_plan_trace/preview.c",
         "cli/production_driver/driver.inc", "cli/production_driver/cli.inc")
MDA = ("trr.i", "trr_seek.i", "xdrfile_xtc.i", "xtc_seek.i")
DEFAULT_MDA = Path(r"C:\GitHub\neuro-compiler-integrated\runs\mda_g4b17r_windows_20261211_184141_815700")
VARIANTS = ("original", "instrumented", "candidate")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def save(path, data):
    path.write_text(json.dumps(data, indent=2, default=str)+"\n", encoding="utf-8")


def stage(work, variant):
    """Stage each variant from a clean project copy before isolated rebuild."""
    staged = work/"selfhost"
    if staged.exists():
        shutil.rmtree(staged)
    shutil.copytree(ROOT/"selfhost", staged)
    shutil.copyfile(ROOT/"build.ps1", work/"build.ps1")
    if variant == "original":
        # The reference pipeline still calls the pre-rename G4B15 entry
        # points. Pair it with the archived pre-rename implementation so the
        # reconstructed baseline does not mix old declarations with the
        # current descriptive API.
        branch = staged/"compiler/optimizer/g4b15_branch"
        for name in ("branch.h", "branch.cu"):
            shutil.copyfile(branch/(name+".names-backup"), branch/name)
    for rel in FILES:
        dest = work/"selfhost/compiler"/rel
        source = ROOT/"selfhost/compiler"/rel
        if variant == "original" or (variant == "instrumented" and rel != FILES[0]):
            source = ROOT/"tools/reference"/dest.name
        if dest.read_bytes() != source.read_bytes():
            shutil.copyfile(source, dest)


def coff(path):
    raw = path.read_bytes()
    machine, count, _, _, _, extra, _ = struct.unpack_from("<HHIIIHH", raw)
    if machine != 0x8664 or not count or len(raw) < 20+extra+count*40:
        raise ValueError(f"Invalid x64 COFF object {path}")
    sections = []
    for index in range(count):
        pos = 20+extra+index*40
        name = raw[pos:pos+8].rstrip(b"\0").decode("ascii")
        size, offset, reloc, _, nrel = struct.unpack_from("<IIIIH", raw, pos+16)
        if (offset and offset+size > len(raw)) or (nrel and (not reloc or reloc+nrel*10 > len(raw))):
            raise ValueError(f"Truncated section {name}")
        sections.append(dict(name=name, size=size,
                             sha256=digest(raw[offset:offset+size]) if offset else None,
                             relocations=digest(raw[reloc:reloc+nrel*10])))
    if not any(s["name"].startswith(".text") and s["sha256"] and s["size"] for s in sections):
        raise ValueError("No executable text")
    return dict(bytes=len(raw), sha256=digest(raw), sections=sections)


def run(cmd, cwd, log, env, timeout=300):
    start = time.perf_counter()
    with log.open("wb") as output:
        result = subprocess.run(cmd, cwd=cwd, env=env, stdout=output,
                                stderr=subprocess.STDOUT, timeout=timeout)
    if result.returncode:
        raise RuntimeError(f"Exit {result.returncode} from {cmd[0]} See {log}")
    return round(time.perf_counter()-start, 4)


def exercise(exe, src, directory, env, traced):
    directory.mkdir()
    obj = directory/"output.obj"
    local = env.copy()
    if traced:
        (directory/"ra").mkdir()
        local.update(NCC_XXHASH_TRACE_DIR=str(directory), NCC_RA_CAPTURE_DIR=str(directory/"ra"))
    seconds = run([exe, src, obj], directory, directory/"compile.log", local)
    stats = coff(obj)
    stats["seconds"] = seconds
    if src.name in ("hello.c", "pressure.c"):
        app = directory/"check.exe"
        run(["cl.exe", "/nologo", ROOT/"tools/fixtures/check.c", obj,
             "/Fe:"+str(app)], directory, directory/"link.log", env)
        run([app, src.stem], directory, directory/"runtime.log", env, 20)
        stats["runtime_check"] = "pass"
    return stats


def qualify(work, out, cases, report):
    env = {k:v for k,v in os.environ.items() if not k.upper().startswith("NCC_")}
    env["CLICOLOR"] = "0"
    for variant in VARIANTS:
        dest = out/variant
        dest.mkdir()
        stage(work, variant)
        build_dir = work/("build_"+variant)
        print(f"Building {variant} and running asset and K5 checks", flush=True)
        run(["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
             work/"build.ps1", "-BuildDir", build_dir.name], work, dest/"build.log", env, 1800)
        exe = build_dir/"neurocc.exe"
        cache = (build_dir/"CMakeCache.txt").read_text(errors="replace")
        if not all(k+":BOOL=ON" in cache for k in ("NCC_R20_INLINE","NCC_K5_CUDA_GRAPH")):
            raise RuntimeError("R20 or K5 disabled")
        shutil.copyfile(build_dir/"CMakeCache.txt", dest/"CMakeCache.txt")
        shutil.copyfile(exe, dest/"neurocc.exe")
        results = report["variants"][variant] = dict(compiler=digest(exe.read_bytes()), cases={})
        for src in cases:
            label = src.stem
            print(variant, label, flush=True)
            try:
                plain = exercise(exe, src, dest/label, env, False)
                results["cases"][label] = plain
                original = report["variants"]["original"]["cases"].get(label)
                if not original or original["sha256"] != plain["sha256"]:
                    report["failures"].append(f"{variant} {label} object differs from original")
                if variant != "original":
                    trace = dest/(label+"_trace")
                    observed = exercise(exe, src, trace, env, True)
                    plain["trace_sha256"] = observed["sha256"]
                    if observed["sha256"] != plain["sha256"]:
                        report["failures"].append(f"{variant} {label} tracing changed output")
                    if variant == "candidate":
                        comparison = compare(out/"instrumented"/trace.name, trace)
                        save(dest/(label+"_comparison.json"), comparison)
                        if comparison["first_discrepancy"]:
                            report["failures"].append(f"{label} {comparison['first_discrepancy']}")
            except (OSError, RuntimeError, ValueError, struct.error, subprocess.TimeoutExpired) as exc:
                report["failures"].append(f"{variant} {label} {exc}")
            save(out/"summary.json", report)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mda", type=Path, help="Directory containing all four qualified .i files")
    parser.add_argument("--smoke", action="store_true", help="Only use bundled fixtures")
    args = parser.parse_args()
    subprocess.run([sys.executable, ROOT/"tools/test_migration.py"], check=True)
    if os.name != "nt":
        parser.error("Windows with MSVC and CUDA is required for GPU qualification")
    cases = [ROOT/"tools/fixtures"/name for name in ("hello.c","pressure.c")]
    mda = (args.mda or DEFAULT_MDA).resolve()
    if not args.smoke:
        if not mda.is_dir():
            parser.error("MDAnalysis directory not found. Supply --mda or use --smoke.")
        for name in MDA:
            if not (mda/name).is_file():
                parser.error(f"Missing {mda/name}. Use --smoke for bundled fixtures only.")
            cases.append(mda/name)
    out = ROOT/"runs"/time.strftime("validation_%Y%m%d_%H%M%S")
    out.mkdir(parents=True)
    print("Results", out, flush=True)
    report = dict(status="running", inputs={str(p): digest(p.read_bytes()) for p in cases},
                  mda="included" if len(cases)>2 else "skipped", variants={}, failures=[])
    try:
        with tempfile.TemporaryDirectory(prefix="nc_", dir=ROOT) as work:
            qualify(Path(work), out, cases, report)
        for p in cases:
            if digest(p.read_bytes()) != report["inputs"][str(p)]:
                report["failures"].append(f"Input changed during run {p}")
    except Exception as exc:
        report["failures"].append(str(exc))
    report["status"] = "FAIL" if report["failures"] else "PASS"
    save(out/"summary.json", report)
    print(report["status"], "MDAnalysis", report["mda"], *report["failures"], sep="\n")
    return int(bool(report["failures"]))


if __name__ == "__main__":
    sys.exit(main())
