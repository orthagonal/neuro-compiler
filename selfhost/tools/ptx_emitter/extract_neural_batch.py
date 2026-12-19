#!/usr/bin/env python3
"""Generate native PTX source and typed launch adapters for frozen neural kernels."""
import argparse
from pathlib import Path
import re
import json
from extract_device_batch import end_brace, AGGREGATES, device_types
import extract_g15_cert_probe
import extract_neural_probe
import extract_address_probe

FIELDS = ("C","E","K","counts","rows","args","targets","mem","call","live","producer")
SSA_NATIVE = ",".join(AGGREGATES["E2SSA"][f]+" s_"+f for f in FIELDS)
SSA_ARGS = ",".join("s_"+f for f in FIELDS)

def source_kernel(text, name):
    m = re.search(r"__global__\s+(?:static\s+)?void\s+"+name+r"\s*\(", text)
    if not m: raise ValueError("Missing kernel "+name)
    brace=text.index("{",m.end())
    return text[m.start():brace], text[brace:end_brace(text,brace)]

def lower_body(body):
    body = re.sub(r"\bGI\b","long long",body)
    body = re.sub(r"\bI\b","long long",body)
    body = re.sub(r"\bbool\b","int",body)
    body = re.sub(r"\btrue\b","1",body)
    body = re.sub(r"\bfalse\b","0",body)
    body = body.replace("nullptr","0").replace("G15_FLAGS","4294967296LL").replace("LLONG_MIN","(-9223372036854775807LL-1)").replace("INT_MIN","(-2147483647-1)")
    body = body.replace("atomicAdd(","ncc_ptx_atomic_add_u32(").replace("atomicOr(","ncc_ptx_atomic_or_u32(")
    body = re.sub(r"\bg15_cert\(s,", "ncc_dev_g15_cert("+SSA_ARGS+",",body)
    for field in FIELDS:
        body=re.sub(r"\bs\."+field+r"\b","s_"+field,body)
    body=body.replace("g15_width(","ncc_dev_g15_width(")
    return body

def neural_sources(root):
    g15=extract_g15_cert_probe.generate(root)
    g15_helpers=g15[:g15.index("__global__")]
    branch=(root/"compiler/optimizer/g4b15_branch/branch.cu").read_text(encoding="utf-8-sig")
    b15=extract_neural_probe.generate(root)
    b15_helpers=b15[:b15.index("__global__")]
    result={"g15":g15}
    pieces=[g15_helpers,b15_helpers]
    for name in ("g15b_infer","g15b_imm_infer"):
        sig,body=source_kernel(branch,name)
        # The validated model executes once per window on thread zero.
        body="{if(threadIdx.x)return;"+body[1:]
        body=body.replace("int p[7][5];b15b_model(h,o,j,w,p,(model_debug&&j==78)?model_debug:nullptr);",
                          "int p[35];ncc_dev_b15b_model_nodes(h,o,(int)j,w,p,(model_debug&&j==78)?model_debug:0,7);")
        body=body.replace("int p[7][5]={};b15b_model_nodes(ih,io,0,w,p,nullptr,2);",
                          "int p[35];ncc_dev_b15b_model_nodes(ih,io,0,w,p,0,2);")
        body=body.replace("g15_cert(s,","g15_cert(s,")
        body=re.sub(r"\bp\[([^\]]+)\]\[([^\]]+)\]",lambda m:f"p[({m[1]})*5+({m[2]})]",body)
        body=body.replace("GI ih[7*16]={},io[7*14]={};","GI ih[32];GI io[28];")
        # Only two nodes are read by the immediate model.
        body=lower_body(body)
        pieces.append("__global__ void ncc_native_"+name+"("+SSA_NATIVE+","+
                      lower_body(sig.split("(",1)[1].rsplit(")",1)[0].split(",",1)[1])+")"+body)
    result["b15b"]="\n\n".join(pieces)+"\n"
    address=extract_address_probe.generate(root)
    helpers=address[:address.index("__global__")]
    source=(root/"compiler/optimizer/address_weights/g4b16c_core.cu").read_text(encoding="utf-8-sig")
    sig,body=source_kernel(source,"ncc_g4b16c_kernel")
    body=body.replace("int pred[S][7];model(q+11*j,w,pred);",
                      "int pred[56];float work[5137];ncc_dev_addr_model(q+11*j,w,pred,work);")
    body=re.sub(r"\bpred\[([^\]]+)\]\[([^\]]+)\]",lambda m:f"pred[({m[1]})*7+({m[2]})]",body)
    body=body.replace("s<S","s<8").replace("lit(imm)","ncc_dev_addr_lit(imm)")
    body=lower_body(body)
    result["address"]=helpers+"\n__global__ void ncc_native_ncc_g4b16c_kernel("+sig.split("(",1)[1].rsplit(")",1)[0].replace("I ","long long ").replace("I*","long long*")+")"+body+"\n"
    return result

def wrapper(name, original, ssa):
    sig,_=source_kernel(original,name)
    params=[p.strip() for p in sig.split("(",1)[1].rsplit(")",1)[0].split(",")]
    params=[re.sub(r"\b(?:GI|I)\b","long long",p) for p in params]
    templates=[]; args=[]
    for i,p in enumerate(params):
        if p=="E2SSA s":
            templates.append("typename T")
            params[i]="T s"
            args.extend("&s."+f for f in FIELDS)
        else:
            m=re.search(r"(\w+)$",p)
            if not m: raise ValueError(p)
            args.append("&"+m[1])
    prefix="template<typename T>\n" if templates else ""
    return prefix+"inline int ncc_launch_"+name+"(unsigned grid,unsigned block,"+",".join(params)+"){void* args[]={"+",".join("(void*)"+a for a in args)+"};return ncc_native_launch(\"ncc_native_"+name+"\",grid,block,args);}\n"

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--root",type=Path,required=True)
    p.add_argument("--out",type=Path,required=True)
    a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
    sources=neural_sources(a.root)
    for name,src in sources.items(): (a.out/(name+".cu")).write_text(src,encoding="ascii")
    branch=(a.root/"compiler/optimizer/g4b15_branch/branch.cu").read_text(encoding="utf-8-sig")
    addr=(a.root/"compiler/optimizer/address_weights/g4b16c_core.cu").read_text(encoding="utf-8-sig")
    wrappers="".join(wrapper(n,branch,True) for n in ("g15_infer","g15b_infer","g15b_imm_infer"))
    wrappers+=wrapper("ncc_g4b16c_kernel",addr,False)
    (a.out/"neural_wrappers.cuh").write_text(wrappers,encoding="ascii")

if __name__=="__main__": main()
