#!/usr/bin/env python3
"""Compare freshly emitted PTX and metadata with the archived 0.6.0 modules."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parent
REF = ROOT / "reference_v060"
VENDOR = ROOT / "vendor_v060"
GROUPS = ("math", "live", "records", "search", "neural", "fused", "history",
          "neural_local", "chunk4", "chunk8", "chunk16")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def run(command, env):
    subprocess.run([str(x) for x in command], check=True, env=env)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emitter", type=Path, required=True)
    parser.add_argument("--frontend", type=Path, help="Reparse source instead of using archived ASTs")
    parser.add_argument("--out", type=Path, required=True, help="New or empty output directory")
    args = parser.parse_args()
    out = args.out.resolve()
    if out.exists() and any(out.iterdir()):
        parser.error("--out must be new or empty")
    out.mkdir(parents=True, exist_ok=True)
    manifest = json.loads((REF / "ast_checkpoint.json").read_text())["groups"]
    env = {k: v for k, v in os.environ.items() if not k.startswith(("NCC_", "MOCK_CUDA_"))}
    env["NCC_BACKEND"] = "scalar"
    results = {}
    with ZipFile(REF / "ast_checkpoints.zip") as archive:
        for group in GROUPS:
            row = manifest[group]
            source = REF / (group + ".c")
            if digest(source.read_bytes()) != row["source_sha256"]:
                raise ValueError("Source checkpoint mismatch: " + group)
            ast = out / (group + ".ast")
            if args.frontend:
                run([args.frontend.resolve(), VENDOR / "assets/weights.bin",
                     VENDOR / "assets/grammar.bin", source, ast], env)
            else:
                ast.write_bytes(archive.read(group + ".ast"))
            if digest(ast.read_bytes()) != row["ast_sha256"]:
                raise ValueError("AST checkpoint mismatch: " + group)
            ptx, meta = out / (group + ".ptx"), out / (group + ".json")
            run([args.emitter.resolve(), source, ast, ptx, meta], env)
            actual = {"ptx_sha256": digest(ptx.read_bytes()),
                      "metadata_sha256": digest(meta.read_bytes())}
            for key, value in actual.items():
                if value != row[key]:
                    raise ValueError(f"{group}: {key} mismatch")
            results[group] = actual
            print(group, "PASS", flush=True)
    # Bundle freshly emitted modules using the historical symbol renaming rules.
    from bundle_ptx import bundle
    bundle(out)
    combined = digest((out / "kernels_live_sm75.ptx").read_bytes())
    if combined != digest((REF / "kernels_live_sm75.ptx").read_bytes()):
        raise ValueError("Combined live module mismatch")
    report = {"passed": True, "frontend": "fresh" if args.frontend else "archived AST",
              "groups": results, "combined_sha256": combined, "hardware_tested": False}
    (out / "qualification.json").write_text(json.dumps(report, indent=2) + "\n")
    print("PASS: 11 modules and combined live PTX")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
