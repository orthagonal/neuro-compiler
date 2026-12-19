#!/usr/bin/env python3
"""Generate a native-emitter research probe from the frozen B15B model.

The PTX math operations are approximate. This probe is never used by the
production optimizer until device results have been compared with CUDA.
"""
import argparse
from pathlib import Path
import re
from extract_device_batch import end_brace

NAMES = ("b15b_gelu", "b15b_i", "b15b_lit", "b15b_ln", "b15b_node", "b15b_model_nodes")


def flatten_model(body):
    body = body.replace("int pred[7][5]", "int *pred")
    body = body.replace("float z[7][48],next[7][48],msg[48],x[102];int cat[7][12],edge[7][7][6];",
                        "float NCCDECL_z[336],NCCDECL_next[336],msg[48],x[102];int NCCDECL_cat[84],NCCDECL_edge[294];")
    for name, width in (("z",48), ("next",48), ("cat",12), ("pred",5)):
        body = re.sub(r"\b" + name + r"\[([^\]]+)\]\[([^\]]+)\]",
                      lambda m: f"NCCINDEX_{name}[({m[1]})*{width}+({m[2]})]", body)
    body = re.sub(r"\bedge\[([^\]]+)\]\[([^\]]+)\]\[([^\]]+)\]",
                  r"edge[((\1)*7+(\2))*6+(\3)]", body)
    for name, width in (("z",48), ("next",48), ("cat",12)):
        body = re.sub(r"\b" + name + r"\[([^\]]+)\]", lambda m: f"({name}+({m[1]})*{width})", body)
    return body.replace("NCCINDEX_", "").replace("NCCDECL_", "")


def generate(root):
    directory = root / "compiler/optimizer/g4b15_branch"
    source = (directory / "shared_core.cuh").read_text(encoding="utf-8-sig")
    weights = (directory / "shared_weights.h").read_text(encoding="utf-8-sig")
    constants = dict(re.findall(r"(?m)^#define\s+(B15B_\w+)\s+(\d+)\s*$", weights))
    result = []
    for name in NAMES:
        m = re.search(r"static\s+__device__\s+__forceinline__\s+(?:float|int|void)\s+" + name + r"\s*\(", source)
        if not m:
            raise ValueError("Missing model function " + name)
        brace = source.index("{", m.end())
        body = source[m.start():end_brace(source, brace)]
        body = re.sub(r"^static\s+__device__\s+__forceinline__\s+", "", body)
        if name == "b15b_node":
            body = body.replace("int cat[12]", "int *cat")
        if name == "b15b_model_nodes":
            body = flatten_model(body)
        for function in NAMES:
            body = re.sub(r"\b" + function + r"\b", "ncc_dev_" + function, body)
        body = re.sub(r"\bB15BI\b", "long long", body)
        body = body.replace("erff(", "ncc_ptx_erf_f32(").replace("rsqrtf(", "ncc_ptx_rsqrt_f32(")
        for key, value in constants.items():
            body = re.sub(r"\b" + key + r"\b", value, body)
        result.append(body)
    result.append("""__global__ void ncc_native_b15b_probe(const long long*h,const long long*o,
int j,const float*w,int*pred,float*dbg,int nodes){
 if(threadIdx.x==0&&blockIdx.x==0)ncc_dev_b15b_model_nodes(h,o,j,w,pred,dbg,nodes);
}""")
    return "\n\n".join(result) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    args.output.write_text(generate(args.root), encoding="ascii")
