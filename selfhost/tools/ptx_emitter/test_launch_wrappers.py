#!/usr/bin/env python3
"""Compile every generated launch wrapper with a host-only stub."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("header", type=Path)
    args = parser.parse_args()
    header = args.header.resolve()
    compiler = shutil.which("cl" if os.name == "nt" else "c++")
    if not compiler:
        raise SystemExit("C++ compiler missing. On Windows use Developer PowerShell.")
    wrappers = header.read_text(encoding="ascii")
    fields = sorted(set(re.findall(r"&\w+\.(\w+)", wrappers)))
    mock = "struct MockAggregate { " + " ".join("long long " + f + ";" for f in fields) + " };\n"
    calls = []
    for name, params in re.findall(r"inline int (ncc_launch_\w+)\((.*?)\)\s*\{", wrappers):
        declarations = params.split(",")
        args = ["MockAggregate{}" if "NccAggregate" in p else "0" for p in declarations]
        calls.append(name + "(" + ",".join(args) + ");")
    if not calls:
        raise SystemExit("No launch wrappers found.")
    with tempfile.TemporaryDirectory() as tmp:
        source = Path(tmp) / "wrapper_check.cpp"
        source.write_text(
            'int ncc_native_launch(const char *, unsigned, unsigned, void **);\n'
            '#include "native_launch_wrappers.cuh"\n' + mock +
            'void check_wrappers() {\n' + "\n".join(calls) + '\n}\n',
            encoding="ascii",
        )
        if os.name == "nt":
            command = [compiler, "/nologo", "/Zs", "/TP", "/std:c++17",
                       "/I" + str(header.parent), str(source)]
        else:
            command = [compiler, "-fsyntax-only", "-std=c++17",
                       "-I", str(header.parent), str(source)]
        subprocess.run(command, cwd=tmp, check=True)
    print("PASS: generated launch wrappers compile")


if __name__ == "__main__":
    main()
