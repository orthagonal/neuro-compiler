#!/usr/bin/env python3
"""Embed the generated compaction PTX with a checked entry ABI."""
import argparse
import re
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("source", type=Path)
p.add_argument("output", type=Path)
a = p.parse_args()
data = a.source.read_bytes()
text = data.decode("ascii")
if not text.startswith(".version 7.0\n.target sm_75\n.address_size 64\n"):
    raise SystemExit("Unexpected PTX target")
entries = re.findall(r"(?m)^\.visible \.entry (\w+)\(\n([^)]*)\)", text)
expected = {"ncc_g3c_keep_kernel": 4, "ncc_g3c_snapshot_kernel": 4,
            "ncc_g3c_preserve_kernel": 5, "ncc_r20_ep_pack_kernel": 5}
if len(entries) != len(expected) or {n: len(re.findall(r"\.param \.u64 arg\d+", s))
                                      for n, s in entries} != expected:
    raise SystemExit("Compaction entry ABI mismatch")
data += b"\0"
a.output.parent.mkdir(parents=True, exist_ok=True)
lines = [", ".join(str(v) for v in data[i:i+24]) for i in range(0, len(data), 24)]
a.output.write_text("/* Generated PTX. */\nstatic const unsigned char compact_ptx[] = {\n"
                    + ",\n".join(lines) + "\n};\n", encoding="ascii")
