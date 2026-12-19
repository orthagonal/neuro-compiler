#!/usr/bin/env python3
"""Check emitted compaction kernels using the archived bounded PTX model."""
import argparse
import random
import struct
from pathlib import Path
from ptx_model import Memory, parse, run


def pack(values):
    return b"".join(struct.pack("<q", v) for v in values)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("ptx", type=Path)
    a = p.parse_args()
    funcs = parse(a.ptx.read_text(encoding="ascii"))
    names = ("ncc_g3c_keep_kernel", "ncc_g3c_snapshot_kernel", "ncc_g3c_preserve_kernel")
    rng = random.Random(42)
    cases = 0
    for rows, count in [(1, 0), (1, 1), (7, 4), (8, 8), (9, 8), (19, 19), (19, 23)]:
        headers = [rng.randrange(4) for _ in range(rows * 16)]
        old = [rng.randrange(2) for _ in range(rows)]
        for name in names:
            mem = Memory()
            c = mem.add(pack([count]))
            h = mem.add(pack(headers))
            o = mem.add(pack(old))
            dest = mem.add(pack([-7] * (rows + 4)))
            args = [rows, c, h, dest] if name == names[0] else (
                [rows, c, h, dest] if name == names[1] else [rows, c, o, h, dest])
            for block in range((rows + 7) // 8):
                run(funcs, name, args, mem, block=block, nt=8, quantum=100)
            actual = list(struct.unpack("<" + "q" * (rows + 4), mem.read(dest, 8 * (rows + 4))))
            expected = []
            for j in range(rows):
                if name == names[0]:
                    value = j < count and headers[16*j] != 2
                elif name == names[1]:
                    value = j < count and headers[16*j] == 2
                else:
                    value = j < count and (old[j] or headers[16*j] != 2)
                expected.append(int(value))
            assert actual == expected + [-7] * 4, (name, rows, count, actual, expected)
            cases += 1
    for n in (1, 7, 8, 9, 19):
        flags = [rng.randrange(2) for _ in range(n)]
        prefix = []
        for flag in flags:
            prefix.append((prefix[-1] if prefix else 0) + flag)
        for k in (1, n):
            mem = Memory()
            a = mem.add(pack(flags))
            b = mem.add(pack(prefix))
            dst = mem.add(pack([-7] * (n + 4)))
            for block in range((n + 7) // 8):
                run(funcs, "ncc_r20_ep_pack_kernel", [n, k, a, b, dst], mem,
                    block=block, nt=8, quantum=100)
            actual = list(struct.unpack("<" + "q" * (n + 4), mem.read(dst, 8 * (n + 4))))
            expected = [-7] * (n + 4)
            if prefix[-1] <= k:
                for j, flag in enumerate(flags):
                    if flag:
                        expected[prefix[j] - 1] = j
            assert actual == expected, (n, k, actual, expected)
            cases += 1
    print(f"PASS: {cases} modeled kernel cases")


if __name__ == "__main__":
    main()
