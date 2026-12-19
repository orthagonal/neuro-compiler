#!/usr/bin/env python3
"""Extract unchanged CUDA reference kernels for the production PTX comparison."""
import argparse
from pathlib import Path
from extract_neural_batch import source_kernel

p=argparse.ArgumentParser()
p.add_argument("--root",type=Path,required=True)
p.add_argument("--output",type=Path,required=True)
a=p.parse_args()
src=(a.root/"compiler/optimizer/g4b15_branch/branch.cu").read_text(encoding="utf-8-sig")
out=['#include <cuda_runtime.h>', '#include "compiler/optimizer/g4b15_branch/branch_core.h"',
     '#include "compiler/optimizer/g4b15_branch/shared_core.cuh"']
for name in ("g15b_infer","g15b_imm_infer"):
    sig,body=source_kernel(src,name)
    out.append(sig+body)
a.output.parent.mkdir(parents=True,exist_ok=True)
a.output.write_text("\n".join(out)+"\n",encoding="ascii")
