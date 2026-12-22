"""Compile a recovered xxHash function before/after a rewrite with NeuroCompiler."""
from __future__ import annotations

import json
import os
import random
import shutil
import statistics
import struct
import subprocess
import time
import argparse
from pathlib import Path

from normalized_graph_c import normalized_graph_to_c
from rewrite_engine import RewriteEngine

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "runs/ssa_rewrite_xxhash_native_benchmark"
CORPUS = ROOT / "optimization_training/ssa_unified/r13_expanded/corpus.jsonl"
BANK = ROOT / "optimization_training/ssa_unified/r13_rewrite_ir.json"


def text_bytes(path: Path) -> int:
    data = path.read_bytes()
    machine, nsec, _, _, _, opt, _ = struct.unpack_from("<HHIIIHH", data)
    if machine != 0x8664: raise ValueError(f"not x64 COFF: {path}")
    total = 0
    for i in range(nsec):
        p = 20 + opt + 40 * i
        name = data[p:p+8].rstrip(b"\0").decode("ascii", "replace")
        size = struct.unpack_from("<I", data, p+16)[0]
        if name.startswith(".text"): total += size
    return total


def run(cmd: list[str], cwd: Path, log: Path) -> None:
    with log.open("wb") as f:
        p = subprocess.run(cmd, cwd=cwd, stdout=f, stderr=subprocess.STDOUT)
    if p.returncode:
        raise RuntimeError(f"command failed ({p.returncode}): {' '.join(cmd)}; see {log}")


def main() -> int:
    global OUT
    ap = argparse.ArgumentParser()
    ap.add_argument("--rule-id", default="ssa:G4B19R13:110")
    args = ap.parse_args()
    compiler = Path(os.environ.get("NCC_REWRITE_COMPILER", ROOT / "build_bswap_r17/neurocc.exe"))
    clang = shutil.which("clang.exe") or shutil.which("clang")
    if not compiler.is_file(): raise SystemExit(f"missing NeuroCompiler executable: {compiler}")
    if not clang: raise SystemExit("clang is required to link the benchmark harness")
    OUT.mkdir(parents=True, exist_ok=True)
    bank = json.loads(BANK.read_text(encoding="utf-8"))
    engine = RewriteEngine(bank)
    records = [json.loads(x) for x in CORPUS.read_text(encoding="utf-8").splitlines() if x]
    record = next(r for r in records if args.rule_id in r["labels"]["selector"][0].get("transform_ids", []))
    before_graph = record["source_payload"]["before"]
    rule_id = args.rule_id
    after_graph = engine.apply(rule_id, before_graph)
    if after_graph is None: raise RuntimeError("selected rule did not match its xxHash graph")

    OUT = OUT / rule_id.replace(":", "_").replace("/", "_")
    OUT.mkdir(parents=True, exist_ok=True)
    before_c, after_c = OUT / "before.c", OUT / "after.c"
    before_obj, after_obj = OUT / "before.obj", OUT / "after.obj"
    before_c.write_text(normalized_graph_to_c(before_graph, "xxh_before"), encoding="utf-8")
    after_c.write_text(normalized_graph_to_c(after_graph, "xxh_after"), encoding="utf-8")
    for path in (before_obj, after_obj):
        path.unlink(missing_ok=True)
    run([str(compiler), str(before_c), str(before_obj)], ROOT, OUT / "compile_before.log")
    run([str(compiler), str(after_c), str(after_obj)], ROOT, OUT / "compile_after.log")

    correctness = OUT / "correctness.c"
    correctness.write_text(r'''#include <stdint.h>
#include <stdio.h>
uint32_t xxh_before(const uint8_t *, const uint8_t *);
uint32_t xxh_after(const uint8_t *, const uint8_t *);
int main(void) {
  uint64_t x[64][2], y[64][2];
  uint64_t s = 0x9e3779b185ebca87ULL;
  for (int i=0;i<64;i++) for (int j=0;j<2;j++) {
    s ^= s << 7; s ^= s >> 9; x[i][j]=s;
    s ^= s << 8; s ^= s >> 11; y[i][j]=s;
  }
  for (int i=0;i<64;i++) {
    uint32_t a=xxh_before((const uint8_t*)x[i],(const uint8_t*)y[i]);
    uint32_t b=xxh_after((const uint8_t*)x[i],(const uint8_t*)y[i]);
    if(a!=b){printf("mismatch %d %u %u\n",i,a,b);return 1;}
  }
  puts("64 deterministic input pairs match"); return 0;
}
''', encoding="ascii")
    verify_exe = OUT / "correctness.exe"
    run([clang, "-O2", str(correctness), str(before_obj), str(after_obj), "-o", str(verify_exe)], ROOT, OUT / "link_correctness.log")
    verify_output = subprocess.check_output([str(verify_exe)], cwd=ROOT, text=True).strip()

    harness = OUT / "timing.c"
    harness.write_text(r'''#include <stdint.h>
#include <stdio.h>
#include <time.h>
#ifndef FN
#define FN xxh_before
#endif
uint32_t FN(const uint8_t *, const uint8_t *);
int main(void) {
  uint64_t x[64][2], y[64][2], s=0x9e3779b185ebca87ULL;
  for(int i=0;i<64;i++) for(int j=0;j<2;j++){s^=s<<7;s^=s>>9;x[i][j]=s;s^=s<<8;s^=s>>11;y[i][j]=s;}
  uint64_t sum=0; const int n=150000000; clock_t start=clock();
  for(int i=0;i<n;i++){int k=i&63;sum+=FN((const uint8_t*)x[k],(const uint8_t*)y[k]);}
  printf("%llu %.6f\n",(unsigned long long)sum,(double)(clock()-start)/CLOCKS_PER_SEC);return 0;
}
''', encoding="ascii")
    exes = {}
    for side, obj in (("before", before_obj), ("after", after_obj)):
        exe = OUT / f"timing_{side}.exe"
        run([clang, "-O2", f"-DFN=xxh_{side}", str(harness), str(obj), "-o", str(exe)], ROOT, OUT / f"link_{side}.log")
        exes[side] = exe
    samples = {"before": [], "after": []}
    checksums = {"before": set(), "after": set()}
    for i in range(11):
        order = ("before", "after") if i % 2 == 0 else ("after", "before")
        for side in order:
            out = subprocess.check_output([str(exes[side])], cwd=ROOT, text=True).strip().split()
            checksums[side].add(int(out[0]))
            if i >= 2: samples[side].append(float(out[1]))
    if len(checksums["before"]) != 1 or checksums["before"] != checksums["after"]:
        raise RuntimeError("timed before/after checksums differ or are nondeterministic")
    med = {k: statistics.median(v) for k, v in samples.items()}
    report = {
        "schema": "xxhash-native-rewrite-microbenchmark-v1", "rule_id": rule_id,
        "function": "XXH128_cmp", "compiler": str(compiler), "compiler_mode": "current NeuroCompiler executable; normalized graph lowered to C input",
        "rewrite_engine_match": True, "correctness": verify_output,
        "iterations_per_sample": 150000000, "warmups": 2, "measured_runs": 9,
        "before_text_bytes": text_bytes(before_obj), "after_text_bytes": text_bytes(after_obj),
        "text_delta_bytes": text_bytes(after_obj) - text_bytes(before_obj),
        "before_seconds": samples["before"], "after_seconds": samples["after"],
        "before_median_seconds": med["before"], "after_median_seconds": med["after"],
        "speedup": med["before"] / med["after"] if med["after"] else None,
        "checksum": next(iter(checksums["before"])),
        "scope": "single recovered xxHash function; not a full-library benchmark",
        "limitations": "Generated source is derived from normalized teacher graphs. The compiler was not changed to load or select this rule at runtime.",
    }
    (OUT / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
