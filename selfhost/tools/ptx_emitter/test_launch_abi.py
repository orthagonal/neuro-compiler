#!/usr/bin/env python3
"""Check generated host argument arrays against the lowered CUDA and PTX ABI."""
import argparse
from pathlib import Path
import re

def name_of(decl):
    m = re.search(r"(\w+)$", decl.strip())
    if not m:
        raise ValueError("Cannot parse parameter: " + decl)
    return m[1]

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--source", required=True, type=Path)
    p.add_argument("--wrappers", required=True, type=Path)
    p.add_argument("--ptx", required=True, type=Path)
    a = p.parse_args()
    source = a.source.read_text(encoding="ascii")
    wrappers = a.wrappers.read_text(encoding="ascii")
    ptx = a.ptx.read_text(encoding="ascii")
    kernels = dict(re.findall(r"__global__ void ncc_native_(\w+)\((.*?)\)\{", source, re.S))
    entries = dict(re.findall(r"(?m)^\.visible \.entry ncc_native_(\w+)\(\n([^)]*)\)", ptx))
    pattern = (r"inline int ncc_launch_(\w+)\((.*?)\)\s*\{(.*?)"
               r'return ncc_native_launch\("ncc_native_(\w+)",\s*\w+,\s*\w+,\s*(\w+)\);')
    seen, errors = set(), []
    for name, host, body, target, array in re.findall(pattern, wrappers, re.S):
        if name != target or name in seen:
            errors.append(name + ": duplicate or wrong target")
        seen.add(name)
        if name not in kernels or name not in entries:
            errors.append(name + ": missing CUDA or PTX entry")
            continue
        m = re.search(r"void\s*\*\s*" + re.escape(array) + r"\[\]\s*=\s*\{([^}]*)\}", body)
        if not m:
            errors.append(name + ": missing argument array")
            continue
        actual = [x.strip() for x in m[1].split(",")]
        native = [x.strip() for x in kernels[name].split(",")]
        ptx_count = len(re.findall(r"\.param\s+\.\w+\s+arg\d+", entries[name]))
        if len(actual) != len(native) or len(native) != ptx_count:
            errors.append(f"{name}: host {len(actual)}, CUDA {len(native)}, PTX {ptx_count}")
            continue
        aggregates = {name_of(d) for d in host.split(",") if "NccAggregate" in d}
        for decl, arg in zip(native, actual):
            field = name_of(decl)
            prefix, sep, member = field.partition("_")
            if sep and prefix in aggregates:
                expected = "&" + prefix + "." + member
            elif "*" not in decl and re.search(r"\b(?:char|short)\b", decl):
                expected = "&ncc_wide_" + field
            else:
                expected = "&" + field
            if arg != expected:
                errors.append(f"{name}: {field} expects {expected}, got {arg}")
    if seen != set(kernels) or set(kernels) != set(entries):
        errors.append("Kernel, wrapper and PTX entry sets differ")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"PASS: {len(seen)} host launch arrays match CUDA and PTX entries")

if __name__ == "__main__":
    main()
