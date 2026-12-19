#!/usr/bin/env python3
"""Verify address-model source lowering with host math, without a GPU."""
import argparse
import ctypes
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from extract_address_probe import generate, WORK_FLOATS


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", required=True, type=Path)
    root = p.parse_args().root.resolve()
    folder = root / "compiler/optimizer/address_weights"
    original = (folder / "g4b16c_core.cu").read_text(encoding="utf-8-sig").split("__global__")[0]
    original = re.sub(r"(?m)^#include[^\n]*", "", original)
    lowered = generate(root).split("__global__")[0]
    compiler = shutil.which("cl" if os.name == "nt" else "c++")
    if not compiler:
        raise SystemExit("C++ compiler required.")
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as temp:
        d = Path(temp)
        src = d / "compare.cpp"
        lib = d / ("compare.dll" if os.name == "nt" else "compare.so")
        src.write_text(
            '#include <math.h>\n#include "' + (folder / "g4b16c_weights.h").as_posix() + '"\n'
            '#define __device__\n#define NCC_EXPORT ' +
            ('__declspec(dllexport)' if os.name == "nt" else '') + '\n'
            'static float rsqrtf(float x){return 1.0f/sqrtf(x);}\n'
            'static float ncc_ptx_erf_f32(float x){return erff(x);}\n'
            'static float ncc_ptx_rsqrt_f32(float x){return rsqrtf(x);}\n'
            'static float ncc_ptx_abs_f32(float x){return fabsf(x);}\n'
            'static float ncc_ptx_log2_f32(float x){return log2f(x);}\n'
            'static float ncc_ptx_exp_f32(float x){return expf(x);}\n'
            'static float ncc_ptx_max_f32(float x,float y){return fmaxf(x,y);}\n' +
            original + "\n" + lowered +
            '\nextern "C" NCC_EXPORT void original(const long long*q,const float*w,int*p)'
            '{model(q,w,(int (*)[7])p);}\n'
            'extern "C" NCC_EXPORT void lowered(const long long*q,const float*w,int*p,float*work)'
            '{ncc_dev_addr_model(q,w,p,work);}\n', encoding="ascii")
        if os.name == "nt":
            cmd = [compiler, "/nologo", "/LD", "/O2", "/fp:strict", "/std:c++17",
                   str(src), "/link", "/OUT:" + str(lib)]
        else:
            cmd = [compiler, "-shared", "-fPIC", "-O2", "-ffp-contract=off",
                   "-std=c++17", str(src), "-o", str(lib)]
        subprocess.run(cmd, cwd=d, check=True)
        dll = ctypes.CDLL(str(lib))
        i64, i32, f32 = ctypes.c_longlong, ctypes.c_int, ctypes.c_float
        dll.original.argtypes = [ctypes.POINTER(i64),ctypes.POINTER(f32),ctypes.POINTER(i32)]
        dll.lowered.argtypes = dll.original.argtypes + [ctypes.POINTER(f32)]
        dll.original.restype = dll.lowered.restype = None
        raw = (root / "assets/weights/g4b16c/weights.f32").read_bytes()
        if len(raw) != 79457*4:
            raise ValueError("Unexpected address weight length.")
        weights = (f32 * 79457).from_buffer_copy(raw)
        for ld, gep, width, disp, scale in ((0,0,32,8,1),(1,1,64,-32,4),(1,0,32,0,1)):
            query = (i64 * 11)(1,ld,gep,width,0,0,0,0,disp,scale,0)
            a, b, work = (i32 * 56)(), (i32 * 56)(), (f32 * WORK_FLOATS)()
            dll.original(query,weights,a)
            dll.lowered(query,weights,b,work)
            if bytes(a) != bytes(b):
                raise AssertionError(f"Address source lowering differs: {ld,gep,width,disp,scale}")
    print("PASS: address source lowering matches host predictions")


if __name__ == "__main__":
    main()
