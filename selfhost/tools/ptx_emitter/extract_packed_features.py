#!/usr/bin/env python3
"""Lower the bounded R20 graph feature serializer to native device functions."""
import argparse
from pathlib import Path
import re

WORDS=("true","false","callee_return","operand","abi","win64","substage","unknown",
       "size","root","node","position","port","value","attr","positionattr",
       "constant-byte","edge","edge-position","rootpath")
OPS={"arg":"input","const":"const","add":"add","sub":"sub","mul":"mul","and":"and",
     "or":"or","xor":"xor","shl":"shl","lshr":"lshr","ashr":"ashr","cast":"cast",
     "copy":"copy","call":"call"}

def generate(root, template):
    feature=(root/"compiler/middleend/r20_live/feature.h").read_text(encoding="utf-8-sig")
    ops=(root/"b3/ops.h").read_text(encoding="utf-8-sig")
    constants=dict(re.findall(r"(?m)^#define\s+(OP_\w+)\s+(\d+)\s*$",ops))
    words=list(dict.fromkeys(WORDS+tuple(OPS.values())))
    ids={word:i+1 for i,word in enumerate(words)}
    text=template.read_text(encoding="ascii")
    for word,index in ids.items():
        key=word.upper().replace("-","_")
        text=text.replace("@"+key+"@",str(index))
    text=text.replace("@TEXT@","switch(id){\n"+"\n".join(
        "case "+str(index)+":"+"".join(f"ncc_dev_tc(t,{ord(c)});" for c in word)+"return;"
        for word,index in ids.items())+"\n}")
    iv=re.search(r"iv\[8\]=\{([^}]+)\}",feature)[1].split(",")
    text=text.replace("@IV@","switch(i){"+"".join(f"case {i}:return {v};" for i,v in enumerate(iv))+"}return 0;")
    sig=re.search(r"sig\[10\]\[16\]=\{(.*?)\};",feature)[1]
    sigma=[int(v) for v in re.findall(r"\d+",sig)]
    if len(sigma)!=160: raise ValueError("Unexpected BLAKE2 sigma table")
    text=text.replace("@SIG@","switch(i){"+"".join(f"case {i}:return {v};" for i,v in enumerate(sigma))+"}return 0;")
    text=text.replace("@OPS@","switch(op){"+"".join(
        f"case {constants['OP_'+op]}:return {ids[word]};" for op,word in OPS.items())+"}return 0;")
    for name,value in constants.items(): text=text.replace("@"+name+"@",value)
    if "@" in text: raise ValueError("Unresolved template marker")
    return text

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--root",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    a=p.parse_args()
    a.output.parent.mkdir(parents=True,exist_ok=True)
    a.output.write_text(generate(a.root,Path(__file__).with_name("packed_features_native.cu.in")),encoding="ascii")
