"""Compile full xxHash translation units with one normalized rewrite substituted."""
from __future__ import annotations

import json
import os
import shutil
import struct
import subprocess
from pathlib import Path

from normalized_graph_c import normalized_graph_to_c
from rewrite_engine import RewriteEngine

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "runs/ssa_native_xxhash_archive/inputs/xxhash_configured/native"
OUT = ROOT / "runs/ssa_rewrite_xxhash_full_benchmark"
CORPUS = ROOT / "optimization_training/ssa_unified/r13_expanded/corpus.jsonl"
BANK = ROOT / "optimization_training/ssa_unified/r13_rewrite_ir.json"


def replace_function_body(header: str, generated: str) -> str:
    marker = "XXH_PUBLIC_API int XXH128_cmp("
    at = header.find(marker)
    if at < 0: raise ValueError("XXH128_cmp definition not found in xxHash header")
    start = header.find("{", at)
    depth = 0; end = None
    for i in range(start, len(header)):
        if header[i] == "{": depth += 1
        elif header[i] == "}":
            depth -= 1
            if depth == 0: end = i; break
    if end is None: raise ValueError("unterminated XXH128_cmp definition")
    body = generated[generated.index("{") + 1:generated.rfind("}")]
    body = body.replace("v_a0", "((const uint8_t *)h128_1)").replace("v_a1", "((const uint8_t *)h128_2)")
    return header[:start + 1] + body + header[end:]


def text_size(path: Path) -> int:
    data = path.read_bytes(); machine, nsec, _, _, _, opt, _ = struct.unpack_from("<HHIIIHH", data)
    if machine != 0x8664: raise ValueError(f"not x64 COFF: {path}")
    total = 0
    for i in range(nsec):
        p = 20 + opt + i * 40
        name = data[p:p+8].rstrip(b"\0").decode("ascii", "replace")
        if name.startswith(".text"): total += struct.unpack_from("<I", data, p + 16)[0]
    return total


def main() -> int:
    compiler = Path(os.environ.get("NCC_REWRITE_COMPILER", ROOT / "build_bswap_r17/neurocc.exe"))
    if not compiler.is_file(): raise SystemExit(f"missing compiler {compiler}")
    implementation = (SRC / "xxhash64.c").read_text(encoding="utf-8")
    if any(line.strip() == "#define XXH_NO_XXH3" for line in implementation.splitlines()):
        raise SystemExit("xxhash64.c defines XXH_NO_XXH3, so XXH128_cmp is excluded; this is not a valid full-function rewrite benchmark")
    bank = json.loads(BANK.read_text(encoding="utf-8")); engine = RewriteEngine(bank)
    records = [json.loads(x) for x in CORPUS.read_text(encoding="utf-8").splitlines() if x]
    record = next(r for r in records if "ssa:G4B19R13:110" in r["labels"]["selector"][0].get("transform_ids", []))
    before = record["source_payload"]["before"]
    after = engine.apply("ssa:G4B19R13:110", before)
    if after is None: raise RuntimeError("xxHash rule did not match")
    OUT.mkdir(parents=True, exist_ok=True)
    results = {}
    for label, graph in (("before", before), ("after", after)):
        d = OUT / label; d.mkdir(exist_ok=True)
        header = (SRC / "xxhash.h").read_text(encoding="utf-8")
        generated = normalized_graph_to_c(graph, "XXH128_cmp")
        (d / "xxhash.h").write_text(replace_function_body(header, generated), encoding="utf-8")
        shutil.copy2(SRC / "xxhash64.c", d / "xxhash64.c")
        for stub in SRC.glob("*.h"):
            if stub.name != "xxhash.h": shutil.copy2(stub, d / stub.name)
        obj = d / "xxhash.obj"
        log = d / "compile.log"
        with log.open("wb") as f:
            obj.unlink(missing_ok=True)
            proc = subprocess.run([str(compiler), "xxhash64.c", "xxhash.obj"],
                                  cwd=d, stdout=f, stderr=subprocess.STDOUT)
        if proc.returncode:
            raise RuntimeError(f"full xxHash {label} build failed; inspect {log}")
        results[label] = {"object_bytes": obj.stat().st_size, "text_bytes": text_size(obj),
                          "object": str(obj), "log": str(log)}
    report = {"schema": "xxhash-full-rewrite-build-benchmark-v1", "rule_id": "ssa:G4B19R13:110",
              "function": "XXH128_cmp", "compiler": str(compiler), "results": results,
              "text_delta_bytes": results["after"]["text_bytes"] - results["before"]["text_bytes"],
              "object_delta_bytes": results["after"]["object_bytes"] - results["before"]["object_bytes"],
              "scope": "full recovered xxHash translation unit; one function body replaced from normalized rule",
              "runtime_scope": "see single-function timed correctness benchmark; full-library runtime not linked",
              "limitations": "The compiler does not load the rule bank. The rewrite is applied by the reference engine before source emission."}
    (OUT / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__": raise SystemExit(main())
