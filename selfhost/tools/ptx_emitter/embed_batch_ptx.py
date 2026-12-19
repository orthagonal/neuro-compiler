#!/usr/bin/env python3
"""Validate the extracted kernel ABI and embed the emitted PTX."""
import argparse
import re
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--source", required=True, type=Path)
p.add_argument("--ptx", required=True, type=Path)
p.add_argument("--output", required=True, type=Path)
p.add_argument("--symbol", default="native_batch_ptx")
a = p.parse_args()
if not re.fullmatch(r"[A-Za-z_][A-Za-z_0-9]*", a.symbol):
    raise SystemExit("Invalid C symbol")
source = a.source.read_text(encoding="ascii")
# Normalize Windows line endings before checking and embedding PTX.
ptx = a.ptx.read_bytes().replace(b"\r\n", b"\n")
text = ptx.decode("ascii")
if not text.startswith(".version 7.0\n.target sm_75\n.address_size 64\n"):
    raise SystemExit("Unexpected PTX target: " + repr(text[:80]))
expected = {}
for name, params in re.findall(r"__global__ void (\w+)\((.*?)\)\{", source, re.S):
    types = []
    for decl in params.split(","):
        if "*" in decl or "long long" in decl:
            types.append("u64")
        elif re.search(r"\b(?:int|unsigned|char|short)\b", decl):
            types.append("u32")
        else:
            raise SystemExit("Unsupported parameter " + decl)
    expected[name] = types
actual = {}
for name, params in re.findall(r"(?m)^\.visible \.entry (\w+)\(\n([^)]*)\)", text):
    if name in actual:
        raise SystemExit("Duplicate PTX entry " + name)
    actual[name] = re.findall(r"\.param \.(\w+) arg\d+", params)
if not expected or expected != actual:
    raise SystemExit("PTX entry ABI mismatch: " + str({k: (v, actual.get(k)) for k, v in expected.items() if actual.get(k) != v}))
data = ptx + b"\0"
lines = [", ".join(str(v) for v in data[i:i+24]) for i in range(0, len(data), 24)]
a.output.parent.mkdir(parents=True, exist_ok=True)
a.output.write_text(f"/* Generated PTX. */\nstatic const unsigned char {a.symbol}[] = {{\n"
                    + ",\n".join(lines) + "\n};\n", encoding="ascii")
