#!/usr/bin/env python3
"""Compile the generated neural launch adapters with a host compiler."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

p=argparse.ArgumentParser()
p.add_argument("header",type=Path)
a=p.parse_args()
header=a.header.resolve()
compiler=shutil.which("cl" if os.name=="nt" else "c++")
if not compiler: raise SystemExit("C++ compiler missing")
text=header.read_text(encoding="ascii")
fields=sorted(set(re.findall(r"&s\.(\w+)",text)))
calls=[]
for name,params in re.findall(r"inline int (ncc_launch_\w+)\((.*?)\)\s*\{",text):
    args=["MockSSA{}" if x.strip()=="T s" else "0" for x in params.split(",")]
    calls.append(name+"("+",".join(args)+");")
if len(calls)!=4: raise SystemExit("Unexpected neural wrapper inventory")
with tempfile.TemporaryDirectory() as tmp:
    src=Path(tmp)/"check.cpp"
    src.write_text('int ncc_native_launch(const char*,unsigned,unsigned,void**);\n'
        + '#include "'+header.name+'"\n'
        + "struct MockSSA{"+ "".join("long long "+f+";" for f in fields)+"};\n"
        + "void check(){\n"+"\n".join(calls)+"\n}\n",encoding="ascii")
    cmd=([compiler,"/nologo","/Zs","/TP","/std:c++17","/I"+str(header.parent),str(src)]
         if os.name=="nt" else [compiler,"-fsyntax-only","-std=c++17","-I",str(header.parent),str(src)])
    subprocess.run(cmd,cwd=tmp,check=True)
print("PASS: neural launch adapters compile")
