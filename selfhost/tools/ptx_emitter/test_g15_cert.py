#!/usr/bin/env python3
"""Compare flattened G15 legality checks with the original on host fixtures."""
import argparse
import ctypes as c
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from extract_g15_cert_probe import generate
from extract_device_batch import end_brace

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root",required=True,type=Path)
    p.add_argument("--fixture",type=Path,help="Write the legal fixture for the GPU comparison")
    options=p.parse_args()
    root=options.root.resolve()
    generated=generate(root)
    helpers=[]
    for name in ("g15_width","g15_cc","g15_live","g15_empty","g15_op","g15_cert"):
        m=re.search(r"int ncc_dev_"+name+r"\s*\(",generated)
        if not m: raise ValueError(name)
        helpers.append(generated[m.start():end_brace(generated,generated.index("{",m.end()))])
    wrapper=r"""
extern "C" EXPORT int compare(const long long *counts,const long long *rows,
 const long long *args,const long long *targets,const long long *mem,const long long *call,
 const unsigned char *live,const unsigned *producer,const long long*h,const long long*o,
 const unsigned *su,const unsigned *mu,const unsigned *prot,const unsigned *defs,int native) {
 E2SSA s={};s.B=1;s.C=16;s.E=16;s.K=4;s.counts=counts;s.rows=rows;s.args=args;
 s.targets=targets;s.mem=mem;s.call=call;s.live=live;s.producer=producer;
 if(native)return ncc_dev_g15_cert(s.C,s.E,s.K,counts,rows,args,targets,mem,call,live,producer,
  7,7,h,o,0,su,mu,prot,defs);
 return g15_cert(s,7,7,h,o,0,su,mu,prot,defs);
}
"""
    compiler=shutil.which("cl" if os.name=="nt" else "c++")
    if not compiler: raise SystemExit("C++ compiler required")
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        d=Path(tmp); src=d/"compare.cpp"; lib=d/("compare.dll" if os.name=="nt" else "compare.so")
        src.write_text('#include "compiler/optimizer/g4b15_branch/branch_core.h"\n'
          + ('#define EXPORT __declspec(dllexport)\n' if os.name=="nt" else '#define EXPORT\n')
          + "\n".join(helpers)+"\n"+wrapper,encoding="ascii")
        cmd=([compiler,"/nologo","/LD","/O2","/std:c++17","/I"+str(root),str(src),"/link","/OUT:"+str(lib)]
             if os.name=="nt" else [compiler,"-shared","-fPIC","-O2","-std=c++17","-I",str(root),str(src),"-o",str(lib)])
        subprocess.run(cmd,cwd=d,check=True)
        dll=c.CDLL(str(lib))
        L,U,B=c.c_longlong,c.c_uint,c.c_ubyte
        dll.compare.argtypes=[c.POINTER(t) for t in (L,L,L,L,L,L,B,U,L,L,U,U,U,U)]+[c.c_int]
        dll.compare.restype=c.c_int
        counts=(L*8)();rows=(L*(16*7))();args=(L*(16*32))();targets=(L*32)()
        mem=(L*16)(*([-1]*16));call=(L*16)(*([-1]*16));live=(B*16)()
        producer=(U*1)();h=(L*(7*16))();o=(L*(7*14))()
        su=(U*48)();mu=(U*48)();prot=(U*48)();defs=(U*48)()
        counts[0]=8
        for i in range(5):live[i]=1
        for i in range(5):
            rows[7*i+1]=6; rows[7*i+3]=1
            for k in range(32):args[32*i+k]=-1
        rows[7*3]=20;rows[7*4]=1  # branch opcode is set below from ops.h
        ops=(root/"b3/ops.h").read_text()
        cbr=int(re.search(r"#define\s+OP_cbr\s+(\d+)",ops)[1])
        rows[7*4]=cbr
        args[32*3]=0;args[32*3+1]=1;args[32*4]=3
        targets[8]=0;targets[9]=1
        su[3]=mu[3]=defs[3]=1
        mu[14]=mu[15]=defs[14]=defs[15]=1
        codes=(47,47,24+13*2,89,51,11,10)
        for k,op in enumerate(codes):
            h[16*k]=op;h[16*k+1]=32;h[16*k+2]=3 if k<4 else 4
            h[16*k+3]=k if k<4 else k-4;h[16*k+4]=0;h[16*k+5]=1
            h[16*k+11]=-1
        for k in range(2):
            o[14*k]=1;o[14*k+1]=14+k;o[14*k+2]=4;o[14*k+3]=k
        o[28]=1;o[29]=0;o[30]=1;o[31]=1
        h[11]=14;h[16+11]=15
        h[32+15]=1<<32
        h[48+11]=3;h[48+10]=64;h[48+13]=4;h[48+14]=1<<32
        o[42]=1;o[43]=3;o[44]=1;o[45]=14;o[46]=1;o[47]=15
        h[64+15]=1<<32;o[56]=1;o[57]=3;o[58]=4;o[59]=0
        h[80+13]=5;h[80+14]=1<<32;h[80+10]=h[96+10]=4
        o[70]=3;o[71]=0;o[84]=3;o[85]=1
        arrays=(counts,rows,args,targets,mem,call,live,producer,h,o,su,mu,prot,defs)
        if options.fixture:
            options.fixture.write_bytes(b"".join(bytes(a) for a in arrays))
        def check():
            a=dll.compare(*arrays,0);b=dll.compare(*arrays,1)
            if a!=b: raise AssertionError((a,b))
            return a
        if check()!=4: raise AssertionError("Fixture did not produce a legal branch")
        total=1
        for arr in arrays:
            for i in range(len(arr)):
                old=arr[i]
                arr[i]=0 if old else 1
                check();total+=1
                arr[i]=old
    print(f"PASS: {total} G15 certificate comparisons")
if __name__=="__main__":
    main()
