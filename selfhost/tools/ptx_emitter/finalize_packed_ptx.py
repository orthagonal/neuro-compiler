#!/usr/bin/env python3
"""Lower packed-feature lookup helpers to PTX constant-memory loads.

The native frontend emits portable switch implementations. Keeping the lookup
 tables in constant memory avoids large switch control-flow graphs in ptxas.
Only these five pure lookup functions are replaced. Kernel code is unchanged.
"""
import argparse
from pathlib import Path
import re
from extract_packed_features import WORDS, OPS


def tables(root):
    feature=(root/"compiler/middleend/r20_live/feature.h").read_text(encoding="utf-8-sig")
    ops=(root/"b3/ops.h").read_text(encoding="utf-8-sig")
    constants=dict(re.findall(r"(?m)^#define\s+(OP_\w+)\s+(\d+)\s*$",ops))
    words=list(dict.fromkeys(WORDS+tuple(OPS.values())))
    lo=[0]+[int.from_bytes(w.encode("ascii")[:8],"little") for w in words]
    hi=[0]+[int.from_bytes(w.encode("ascii")[8:16],"little") for w in words]
    if any(len(w)>16 for w in words): raise ValueError("Packed word exceeds 16 bytes")
    iv=[int(x.removesuffix("ULL"),0) for x in re.search(r"iv\[8\]=\{([^}]+)\}",feature)[1].split(",")]
    sig=[int(x) for x in re.findall(r"\d+",re.search(r"sig\[10\]\[16\]=\{(.*?)\};",feature)[1])]
    if len(iv)!=8 or len(sig)!=160: raise ValueError("Unexpected hash tables")
    optext=[0]*(max(int(constants["OP_"+op]) for op in OPS)+1)
    for op,word in OPS.items(): optext[int(constants["OP_"+op])]=words.index(word)+1
    return {"ncc_dev_word_lo":(64,lo),"ncc_dev_word_hi":(64,hi),
            "ncc_dev_iv":(64,iv),"ncc_dev_sig":(32,sig),"ncc_dev_optext":(32,optext)}


def finalize(source, root):
    if not source.startswith(".version 7.0\n.target sm_75\n.address_size 64\n"):
        raise ValueError("Unexpected PTX header")
    data=tables(root)
    declarations=[]
    for name,(bits,values) in data.items():
        typ=f"u{bits}"; symbol="ncc_packed_table_"+name.removeprefix("ncc_dev_")
        values_text=",".join(hex(v) for v in values)
        declarations.append(f".const .align {bits//8} .{typ} {symbol}[{len(values)}] = {{{values_text}}};")
        pattern=(r"(?ms)^\.func \(\.param \."+typ+r" retval\) "+name+
                 r"\(\n    \.param \.u32 arg0\n\)\n\{\n.*?^\}")
        reg="%rd2" if bits==64 else "%r1"
        body=f""".func (.param .{typ} retval) {name}(
    .param .u32 arg0
)
{{
    .reg .pred %p;
    .reg .b32 %r<2>;
    .reg .b64 %rd<3>;
    ld.param.u32 %r0, [arg0];
    setp.ge.u32 %p, %r0, {len(values)};
    @%p bra ZERO_{symbol};
    mul.wide.u32 %rd0, %r0, {bits//8};
    mov.u64 %rd1, {symbol};
    add.u64 %rd1, %rd1, %rd0;
    ld.const.{typ} {reg}, [%rd1];
    st.param.{typ} [retval], {reg};
    ret;
ZERO_{symbol}:
    mov.{typ} {reg}, 0;
    st.param.{typ} [retval], {reg};
    ret;
}}"""
        source,count=re.subn(pattern,lambda _:body,source)
        if count!=1: raise ValueError(f"Expected one {name} definition, found {count}")
    header=".version 7.0\n.target sm_75\n.address_size 64\n"
    return source.replace(header,header+'\n.pragma "nounroll";\n'+"\n".join(declarations)+"\n",1)


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root",type=Path,required=True)
    p.add_argument("--ptx",type=Path,required=True)
    a=p.parse_args()
    result=finalize(a.ptx.read_text(encoding="ascii"),a.root)
    a.ptx.write_bytes(result.encode("ascii"))  # PTX must use LF on Windows too.
