#!/usr/bin/env python3
"""Generate a native G15 inference and legality probe with flattened SSA fields."""
import argparse
from pathlib import Path
import re
from extract_device_batch import end_brace, device_types, AGGREGATES
from extract_g15_probe import generate as model_source

def generate(root):
    folder=root/"compiler/optimizer/g4b15_branch"
    source=(folder/"branch_core.h").read_text(encoding="utf-8-sig")
    ops=(root/"b3/ops.h").read_text(encoding="utf-8-sig")
    constants=dict(re.findall(r"(?m)^#define\s+(OP_\w+)\s+(\d+)\s*$",ops))
    names=("g15_width","g15_cc","g15_live","g15_empty","g15_op","g15_cert")
    parts=[]
    fields=("C","E","K","counts","rows","args","targets","mem","call","live","producer")
    def args(var):
        return ",".join(var+"_"+f for f in fields)
    for name in names:
        m=re.search(r"G15_FN\s+(?:int|bool)\s+"+name+r"\s*\(",source)
        if not m: raise ValueError(name)
        brace=source.index("{",m.end())
        body=source[m.start():end_brace(source,brace)].replace("G15_FN ","",1)
        if name=="g15_cc":
            body=re.sub(r"const int c\[\]=\{([^}]+)\};",lambda m:
                "int c[10];"+"".join(f"c[{i}]={x};" for i,x in enumerate(m[1].split(","))),body)
        if name=="g15_cert":
            body=re.sub(r"int codes\[\]=\{([^}]+)\};",lambda m:
                "int codes[7];"+"".join(f"codes[{i}]={x};" for i,x in enumerate(m[1].split(","))),body)
            body=body.replace("E2SSA s,",",".join(AGGREGATES["E2SSA"][f]+" s_"+f for f in fields)+",")
            # const pointer fields keep their original types.
            for f in fields: body=re.sub(r"\bs\."+f+r"\b","s_"+f,body)
        body=body.replace("g15_live(s,", "ncc_dev_g15_live("+args("s")+",")
        if name=="g15_live":
            body=body.replace("E2SSA s,",",".join(AGGREGATES["E2SSA"][f]+" s_"+f for f in fields)+",")
            for f in fields: body=re.sub(r"\bs\."+f+r"\b","s_"+f,body)
        for n in names:
            body=re.sub(r"\b"+n+r"\b","ncc_dev_"+n,body) if n!="g15_live" else body
        # g15_live has already been renamed in calls.
        if name=="g15_live": body=body.replace("g15_live","ncc_dev_g15_live",1)
        body=re.sub(r"\bGI\b","long long",body)
        body=device_types(body).replace("G15_FLAGS","4294967296LL")
        for k,v in constants.items(): body=re.sub(r"\b"+k+r"\b",v,body)
        parts.append(body)
    model=model_source(root)
    start=model.index("__global__ void ncc_native_g15_probe")
    parts.insert(0,model[:start])
    native_fields=",".join(AGGREGATES["E2SSA"][f]+" s_"+f for f in fields)
    parts.append("""__global__ void ncc_native_g15_infer("""+native_fields+""",
long long O,const long long*n,const unsigned*status,const long long*h,const long long*o,
const float*w,const unsigned*su,const unsigned*mu,const unsigned*prot,const unsigned*defs,
int*take,unsigned*stats){
 long long j=blockIdx.x;
 if(threadIdx.x)return;
 take[j]=-1;
 if(*status||*s_producer||s_counts[0]<0||s_counts[0]>s_C||*n<0||*n>O||j+6>=*n||h[16*j]!=47)return;
 ncc_ptx_atomic_add_u32(stats,1u);
 float in[238],local[168],hidden[48],logit[80];long long cat[6];unsigned char links[5];
 for(int p=0;p<238;p++){ncc_dev_g15_features(h,o,j,p/34,cat,links);in[p]=ncc_dev_g15_input(w,cat,links,p%34);}
 for(int p=0;p<168;p++)local[p]=ncc_dev_g15_gelu(ncc_dev_g15_dense(w+2070,w+2886,in+(p/24)*34,34,p%24));
 for(int t=0;t<48;t++)hidden[t]=ncc_dev_g15_gelu(ncc_dev_g15_dense(w+2910,w+10974,local,168,t));
 for(int t=0;t<80;t++)logit[t]=t<17?ncc_dev_g15_dense(w+11022,w+11838,hidden,48,t):ncc_dev_g15_dense(w+11855,w+14879,hidden,48,t-17);
 int legal=ncc_dev_g15_cert("""+",".join("s_"+f for f in fields)+""",O,*n,h,o,j,su,mu,prot,defs);
 if(legal>=0)ncc_ptx_atomic_add_u32(stats+1,1u);
 int finite=1;
 for(int k=0;k<80;k++)if((ncc_ptx_as_u32(logit[k])&0x7f800000u)==0x7f800000u)finite=0;
 int cls=0;for(int k=1;k<17;k++)if(logit[k]>logit[cls])cls=k;
 int expected[7];expected[0]=0;expected[1]=0;expected[2]=0;expected[3]=0;expected[4]=4;expected[5]=1;expected[6]=1;
 int ok=finite&&cls>0;
 for(int k=0;k<7;k++){int best=0;for(int t=1;t<9;t++)if(logit[17+9*k+t]>logit[17+9*k+best])best=t;if(best!=expected[k])ok=0;}
 if(ok){ncc_ptx_atomic_add_u32(stats+2,1u);if(cls-1==legal){take[j]=cls-1;ncc_ptx_atomic_add_u32(stats+3,1u);}}
}""")
    return "\n\n".join(parts)+"\n"

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--root",required=True,type=Path)
    p.add_argument("--output",required=True,type=Path)
    a=p.parse_args()
    a.output.write_text(generate(a.root),encoding="ascii")
