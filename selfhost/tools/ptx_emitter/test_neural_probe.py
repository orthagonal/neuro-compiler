#!/usr/bin/env python3
"""Check the array lowering against the original model using host math.

This verifies source transformation only. It does not validate PTX math
approximations or GPU execution.
"""
import argparse
import ctypes
import os
from pathlib import Path
import random
import shutil
import subprocess
import tempfile
from extract_neural_probe import generate


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", required=True, type=Path)
    root = p.parse_args().root.resolve()
    folder = root / "compiler/optimizer/g4b15_branch"
    compiler = shutil.which("cl" if os.name == "nt" else "c++")
    if not compiler:
        raise SystemExit("C++ compiler required.")
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as temp:
        d = Path(temp)
        source = d / "compare.cpp"
        lib = d / ("compare.dll" if os.name == "nt" else "compare.so")
        lowered = generate(root).split("__global__ void ncc_native_b15b_probe")[0]
        source.write_text(
            '#include <math.h>\n'
            '#ifdef _WIN32\n#define NCC_EXPORT __declspec(dllexport)\n#else\n#define NCC_EXPORT\n#endif\n'
            'using E2I=long long;\n'
            'static float ncc_ptx_erf_f32(float x){return erff(x);}\n'
            'static float ncc_ptx_rsqrt_f32(float x){return 1.0f/sqrtf(x);}\n'
            'static float rsqrtf(float x){return 1.0f/sqrtf(x);}\n'
            '#define __device__\n#define __forceinline__ inline\n'
            '#include "' + (folder / "shared_core.cuh").as_posix() + '"\n' +
            lowered +
            '\nextern "C" NCC_EXPORT void original(const long long*h,const long long*o,int j,const float*w,int*p,float*d,int n)'
            '{b15b_model_nodes(h,o,j,w,(int (*)[5])p,d,n);}\n'
            'extern "C" NCC_EXPORT void lowered(const long long*h,const long long*o,int j,const float*w,int*p,float*d,int n)'
            '{ncc_dev_b15b_model_nodes(h,o,j,w,p,d,n);}\n',
            encoding="ascii")
        if os.name == "nt":
            cmd = [compiler, "/nologo", "/LD", "/O2", "/fp:strict", "/std:c++17",
                   str(source), "/link", "/OUT:" + str(lib)]
        else:
            cmd = [compiler, "-shared", "-fPIC", "-O2", "-ffp-contract=off",
                   "-std=c++17", str(source), "-o", str(lib)]
        subprocess.run(cmd, cwd=d, check=True)
        dll = ctypes.CDLL(str(lib))
        i64, i32, f32 = ctypes.c_longlong, ctypes.c_int, ctypes.c_float
        signature = [ctypes.POINTER(i64), ctypes.POINTER(i64), i32, ctypes.POINTER(f32),
                     ctypes.POINTER(i32), ctypes.POINTER(f32), i32]
        for fn in (dll.original, dll.lowered):
            fn.argtypes, fn.restype = signature, None
        raw = (root / "assets/weights/g4b15b_shared/weights.f32").read_bytes()
        if len(raw) != 27244 * 4:
            raise ValueError("Unexpected B15B weight length.")
        weights = (f32 * 27244).from_buffer_copy(raw)
        rng = random.Random(42)
        for nodes in (1, 2, 7):
            h = (i64 * (8*16))(*(rng.randrange(-2, 100) for _ in range(8*16)))
            o = (i64 * (8*14))(*(rng.randrange(-2, 12) for _ in range(8*14)))
            pred1, pred2 = (i32 * 35)(), (i32 * 35)()
            dbg1, dbg2 = (f32 * 1526)(), (f32 * 1526)()
            dll.original(h, o, 1, weights, pred1, dbg1, nodes)
            dll.lowered(h, o, 1, weights, pred2, dbg2, nodes)
            if bytes(pred1) != bytes(pred2) or bytes(dbg1) != bytes(dbg2):
                raise AssertionError(f"Source lowering differs for {nodes} nodes.")
    print("PASS: B15B source lowering matches host reference for 1, 2 and 7 nodes")


if __name__ == "__main__":
    main()
