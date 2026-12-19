#!/usr/bin/env python3
"""Compile a bounded CUDA source or normalized C source with the archived frontend."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile
from normalize_cuda import normalize

ROOT = Path(__file__).resolve().parent


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("source", type=Path)
    p.add_argument("--frontend", required=True, type=Path)
    p.add_argument("--emitter", required=True, type=Path)
    p.add_argument("--normalized", action="store_true", help="Input is already normalized C")
    p.add_argument("--output", required=True, type=Path)
    a = p.parse_args()
    if a.source.resolve() == a.output.resolve():
        p.error("output must differ from source")
    env = {k: v for k, v in os.environ.items() if not k.startswith(("NCC_", "MOCK_CUDA_"))}
    env["NCC_BACKEND"] = "scalar"
    source = a.source.read_bytes().decode("ascii")
    normalized = source if a.normalized else normalize(source)
    with tempfile.TemporaryDirectory() as temp:
        d = Path(temp)
        c, ast, ptx, meta = [d / n for n in ("input.c", "input.ast", "output.ptx", "output.json")]
        c.write_bytes(normalized.encode("ascii"))
        assets = ROOT / "vendor_v060/assets"
        subprocess.run([str(a.frontend.resolve()), str(assets / "weights.bin"),
                        str(assets / "grammar.bin"), str(c), str(ast)], check=True, env=env)
        subprocess.run([str(a.emitter.resolve()), str(c), str(ast), str(ptx), str(meta)],
                       check=True, env=env)
        a.output.parent.mkdir(parents=True, exist_ok=True)
        a.output.write_bytes(ptx.read_bytes())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
