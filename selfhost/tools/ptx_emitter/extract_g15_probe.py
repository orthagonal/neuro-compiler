#!/usr/bin/env python3
"""Lower the original G15 model into a standalone native PTX candidate."""
import argparse
from pathlib import Path
import re
from extract_device_batch import end_brace

def generate(root):
    folder = root / "compiler/optimizer/g4b15_branch"
    source = (folder / "branch_core.h").read_text(encoding="utf-8-sig")
    weights = (folder / "weights.h").read_text(encoding="utf-8-sig")
    constants = dict(re.findall(r"(?m)^#define\s+(W_\w+)\s+(\d+)\s*$", weights))
    names = ("g15_clamp", "g15_gelu", "g15_input", "g15_features", "g15_dense")
    parts = []
    for name in names:
        m = re.search(r"G15_FN\s+(?:int|float|void)\s+" + name + r"\s*\(", source)
        if not m:
            raise ValueError("Missing " + name)
        brace = source.index("{", m.end())
        body = source[m.start():end_brace(source, brace)].replace("G15_FN ", "", 1)
        body = re.sub(r"\bGI\b", "long long", body)
        body = body.replace("erff(", "ncc_ptx_erf_f32(")
        for n in names:
            body = re.sub(r"\b" + n + r"\b", "ncc_dev_" + n, body)
        for k, v in constants.items():
            body = re.sub(r"\b" + k + r"\b", v, body)
        parts.append(body)
    parts.append("""__global__ void ncc_native_g15_probe(const long long*h,const long long*o,
const float*w,int j,float*logit){
 if(threadIdx.x||blockIdx.x)return;
 float in[238],local[168],hidden[48];long long cat[6];unsigned char links[5];
 for(int p=0;p<238;p++){
  ncc_dev_g15_features(h,o,j,p/34,cat,links);
  in[p]=ncc_dev_g15_input(w,cat,links,p%34);
 }
 for(int p=0;p<168;p++)
  local[p]=ncc_dev_g15_gelu(ncc_dev_g15_dense(w+W_LOCAL_0_WEIGHT,w+W_LOCAL_0_BIAS,in+(p/24)*34,34,p%24));
 for(int t=0;t<48;t++)
  hidden[t]=ncc_dev_g15_gelu(ncc_dev_g15_dense(w+W_HEAD_0_WEIGHT,w+W_HEAD_0_BIAS,local,168,t));
 for(int t=0;t<80;t++)
  logit[t]=t<17?ncc_dev_g15_dense(w+W_COND_WEIGHT,w+W_COND_BIAS,hidden,48,t):
   ncc_dev_g15_dense(w+W_EDITS_WEIGHT,w+W_EDITS_BIAS,hidden,48,t-17);
}""")
    result = "\n\n".join(parts)
    for k,v in constants.items():
        result = re.sub(r"\b" + k + r"\b", v, result)
    return result + "\n"

if __name__ == "__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", required=True, type=Path)
    p.add_argument("--output", required=True, type=Path)
    a=p.parse_args()
    a.output.write_text(generate(a.root), encoding="ascii")
