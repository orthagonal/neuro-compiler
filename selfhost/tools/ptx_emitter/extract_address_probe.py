#!/usr/bin/env python3
"""Lower the frozen address model to a native-emitter research probe."""
import argparse
from pathlib import Path
import re
from extract_device_batch import end_brace

WORK_FLOATS = 5137
NAMES = ("gelu", "dense", "argmax", "lit", "lgabs", "model")


def generate(root):
    folder = root / "compiler/optimizer/address_weights"
    source = (folder / "g4b16c_core.cu").read_text(encoding="utf-8-sig")
    header = (folder / "g4b16c_weights.h").read_text(encoding="utf-8-sig")
    constants = dict(re.findall(r"(?m)^#define\s+(G4B16C_\w+)\s+(\d+)\s*$", header))
    constants.update(N="16", D="64", S="8")
    result = []
    for name in NAMES:
        m = re.search(r"static\s+__device__\s+(?:float|int|bool)\s+" + name + r"\s*\(", source)
        if not m:
            raise ValueError("Missing address model function " + name)
        brace = source.index("{", m.end())
        body = source[m.start():end_brace(source, brace)]
        body = re.sub(r"^static\s+__device__\s+", "", body)
        if name == "lit":
            body = ("float lit(int i){float a[11];" +
                    "".join(f"a[{i}]={v};" for i,v in enumerate((0,1,2,3,4,8,12,16,24,32,-1))) +
                    "return a[i];}")
        if name == "model":
            body = body.replace("int out[S][7]", "int *out,float *work")
            old = "float x[N][9]={0},z[N][D],kp[N][D],vp[N][D],qp[S][D],att[D],v[D],hid[96],logit[97];"
            layout = [("x",144),("z",1024),("kp",1024),("vp",1024),("qp",512),
                      ("att",64),("v",64),("hid",96),("logit",97),("nz",1024),("pooled",64)]
            offset, offsets = 0, {}
            for field, size in layout:
                offsets[field] = offset
                offset += size
            assert offset == WORK_FLOATS
            if old not in body:
                raise ValueError("Address model layout changed.")
            body = body.replace(old, "".join(f"float *{field}=work+{offsets[field]};" for field,_ in layout) +
                                "for(int k=0;k<144;k++)*(x+k)=0;")
            body = body.replace("int op[N]={1,0,0,0,0};", "int op[N];for(int k=0;k<N;k++)op[k]=0;op[0]=1;")
            body = body.replace("bool mask[N]={};", "int mask[N];for(int k=0;k<N;k++)mask[k]=0;")
            body = body.replace("float nz[N][D];", "")
            body = body.replace("float msg[D]={0};", "float msg[D];for(int k=0;k<D;k++)msg[k]=0;")
            body = body.replace("float pooled[D]={0};", "for(int k=0;k<D;k++)pooled[k]=0;")
            for arr in ("mw","mb","uw","ub","gg","bb"):
                def init(m, arr=arr):
                    values = m[1].split(",")
                    return f"int {arr}[{len(values)}];" + "".join(
                        f"{arr}[{i}]={v};" for i,v in enumerate(values))
                body = re.sub(r"int " + arr + r"\[\]=\{([^}]+)\};", init, body)
            for arr, stride in (("x",9),("z",64),("kp",64),("vp",64),("qp",64),("nz",64),("out",7)):
                body = re.sub(r"\b" + arr + r"\[([^\]]+)\]\[([^\]]+)\]",
                              lambda m, a=arr, s=stride: f"NCCIDX_{a}[({m[1]})*{s}+({m[2]})]", body)
            for arr, stride in (("x",9),("z",64),("kp",64),("vp",64),("qp",64),("nz",64)):
                body = re.sub(r"\b" + arr + r"\[([^\]]+)\]",
                              lambda m, a=arr, s=stride: f"({a}+({m[1]})*{s})", body)
            body = body.replace("NCCIDX_", "")
            body = body.replace("return true;", "return 1;")
        for function in NAMES:
            body = re.sub(r"\b" + function + r"\b", "ncc_dev_addr_" + function, body)
        for key, value in constants.items():
            body = re.sub(r"\b" + key + r"\b", value, body)
        for old, new in (("erff","erf"),("rsqrtf","rsqrt"),("fabsf","abs"),
                         ("log2f","log2"),("expf","exp"),("fmaxf","max")):
            body = body.replace(old + "(", "ncc_ptx_" + new + "_f32(")
        body = re.sub(r"\bI\b", "long long", body)
        body = re.sub(r"\bbool\b", "int", body)
        body = re.sub(r"\btrue\b", "1", body)
        body = re.sub(r"\bfalse\b", "0", body)
        result.append(body)
    result.append("""__global__ void ncc_native_address_probe(const long long*q,const float*w,
int*pred,float*work){
 if(threadIdx.x==0&&blockIdx.x==0)ncc_dev_addr_model(q,w,pred,work);
}""")
    return "\n\n".join(result) + "\n"


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", required=True, type=Path)
    p.add_argument("--output", required=True, type=Path)
    a = p.parse_args()
    a.output.write_text(generate(a.root), encoding="ascii")
