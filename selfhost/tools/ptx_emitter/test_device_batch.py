#!/usr/bin/env python3
"""Differential tests for extracted kernels using the bounded PTX model."""
import argparse
import struct
from pathlib import Path
from ptx_model import Memory, parse, run


class Case:
    def __init__(self, funcs):
        self.funcs = funcs
        self.mem = Memory()
        self.expected = {}
        self.calls = 0

    def array(self, values, fmt="q", expected=None):
        values = list(values)
        ptr = self.mem.add(struct.pack("<" + fmt * len(values), *values))
        self.expected[ptr] = (fmt, list(values if expected is None else expected))
        return ptr

    def expect(self, ptr, values):
        fmt, _ = self.expected[ptr]
        self.expected[ptr] = fmt, list(values)

    def execute(self, name, args, rows, block=8):
        for b in range((rows + block - 1) // block):
            run(self.funcs, "ncc_native_" + name, args, self.mem,
                block=b, nt=block, quantum=100)
        for ptr, (fmt, values) in self.expected.items():
            layout = "<" + fmt * len(values)
            raw = self.mem.read(ptr, struct.calcsize(layout))
            if fmt == "f":
                assert raw == struct.pack(layout, *values), (name, hex(ptr), "float bytes differ")
            else:
                actual = struct.unpack(layout, raw)
                assert list(actual) == values, (name, hex(ptr), actual[:20], values[:20])
        self.calls += 1


def test(funcs):
    total = 0

    def case():
        return Case(funcs)

    def check(c, name, args, rows, block=8):
        nonlocal total
        c.execute(name, args, rows, block)
        total += 1

    c = case(); owner = c.array([-1, 4, 0, -2, 2]); out = c.array([9]*5, expected=[0,1,1,0,1])
    check(c, "r9_compact_marks", [5, owner, out], 5)
    c = case(); owner = c.array([-1, 4, 0, -2, 2]); scan = c.array([0,0,1,2,2])
    out = c.array([9]*5, expected=[-1,0,1,-1,2])
    check(c, "r9_compact_finish", [5, owner, scan, out], 5)
    c = case(); packed = c.array([-1,0,1,-1,2]); owner = c.array([-1,4,0,-2,2])
    out = c.array([9]*4, expected=[1,2,4,9])
    check(c, "r9_compact_inverse", [5,4,packed,owner,out], 5)
    for name, fmt in [("r9_compact_i64","q"), ("r9_compact_u8","B")]:
        c = case(); inv = c.array([-1,2,0,5]); src = c.array([11,22,33],fmt)
        out = c.array([9]*4,fmt, [7,33,11,7])
        check(c, name, [4,3,inv,src,out,7], 4)
    c = case(); inv = c.array([-1,2,0,4,1]); src = c.array([0b10101,0b01010],"I")
    out = c.array([0,0],"I", [0b01110,0b10000])
    check(c, "r9_compact_bits", [2,5,1,1,inv,src,out], 10)
    c = case(); packed = c.array([1,-1,0]); counts = c.array([0,0,0,0,2])
    src = c.array([0,7,2, 1,8,0, 2,9,1]); out = c.array([9]*9, expected=[1,7,0,-1,8,1,9,9,9])
    check(c, "r9_compact_phi", [3,3,packed,counts,src,out], 3)
    c = case(); packed = c.array([1,-1,0]); owner = c.array([1,-1,1]); src = c.array([40,50,60])
    out = c.array([9]*3, expected=[50,9,40])
    check(c, "r9_compact_home", [3,3,packed,owner,src,out], 3)
    c = case(); key = c.array([0,1,4,4,8]); out = c.array([9]*3, expected=[0,2,4])
    check(c, "r9_bounds", [2,5,3,key,out], 3)
    c = case(); ids = c.array([2,0,1]); a = c.array([10,20,30]); b = c.array([4,5,6]); d = c.array([7,8,9])
    x = c.array([0]*3, expected=[30,10,20]); y = c.array([0]*3, expected=[6,4,5]); z = c.array([0]*3, expected=[9,7,8])
    check(c, "r9_base_order", [3,ids,a,b,d,x,y,z], 3)
    c = case(); ids = c.array([2,0,1]); ends = c.array([3,4,5]); cand = c.array([0,-1,0]); home = c.array([-1,0,-1])
    out = c.array([0]*3, expected=[3,2**63-1,2**63-1])
    check(c, "r9_base_filter_values", [3,ids,ends,cand,home,out], 3)
    c = case(); ids = c.array([2,0,1]); ends = c.array([5,4,3], expected=[0,4,3])
    ordered = c.array([0,0,0]); cand = c.array([0,0,0], expected=[0,0,-1]); suffix = c.array([4,4,4])
    check(c, "r9_base_filter_apply", [3,ids,ends,ordered,suffix,cand], 3)
    c = case(); ids = c.array([2,0,1]); src = c.array([40,50,60]); good = c.array([1,1],"B")
    out = c.array([9]*3, expected=[50,60,40])
    check(c, "r9_commit", [3,2,ids,src,good,out], 1, 1)
    c = case(); good = c.array([1]); bad = c.array([0],"I"); out = c.array([9], expected=[1])
    check(c, "r20_fixed_finish", [good,bad,out], 1, 1)
    c = case(); ids = c.array([2,0,1]); accepted = c.array([11,22,33]); out = c.array([0]*3, expected=[22,33,11])
    check(c, "r7_r13_unmap", [3,ids,accepted,out], 3)
    c = case(); n = c.array([5]); take = c.array([-1,-1,2,-1,-1,-1],"i")
    out = c.array([9]*6,"i", [1,1,0,0,0,0])
    check(c, "g15_keep", [6,n,take,out], 6)
    c = case(); take = c.array([1,0,1],"i"); defs = c.array([2,1,0]); out = c.array([0]*3,"i",[1,0,1])
    check(c, "g15b_imm_drop", [3,take,defs,out], 3)
    c = case(); n = c.array([2]); drop = c.array([0,1,0],"i"); out = c.array([9]*3,"i",[1,0,0])
    check(c, "g15b_imm_keep", [3,n,drop,out], 3)
    c = case(); take = c.array([0,1,0],"i"); defs = c.array([0,7,0]); keep = c.array([1,0,1],"i")
    prefix = c.array([0,1,1],"i"); stats = c.array([0,0,0,1],"I")
    h = list(range(48)); o = list(range(42))
    hp = c.array(h); op = c.array(o)
    dh = [-9]*48; do = [-9]*42
    for j, dest in enumerate([0,2,1]):
        dh[16*dest:16*dest+16] = h[16*j:16*j+16]
        do[14*dest:14*dest+14] = o[14*j:14*j+14]
        if j == 1:
            dh[16*dest] += 1
            do[14*dest+2:14*dest+4] = [4,7]
    dp = c.array([-9]*48, expected=dh); dq = c.array([-9]*42, expected=do)
    check(c, "g15b_imm_pack", [3,take,defs,keep,prefix,stats,hp,op,dp,dq], 3)
    c = case(); n = c.array([3]); drop = c.array([0,1,0,0],"I"); out = c.array([9]*4, expected=[1,0,1,0])
    check(c, "ncc_g4b16c_keep_kernel", [4,n,drop,out], 4)
    c = case(); phi = c.array([1,0,3, -1,0,9]); counts = c.array([0,0,0,0,2])
    mark = c.array([0]*5,"I",[0,1,0,1,0])
    check(c, "r9_mark_phi", [2,phi,counts,5,mark], 2)
    c = case(); flags = c.array([0,1,1,0,0,0,0,0]); prefix = c.array([0,1,2,2,2,2,2,2])
    out = c.array([-9]*2, expected=[5,6])
    check(c, "r7_region_free", [4,flags,prefix,out], 8)
    c = case(); owner = c.array([0,-1]); home = c.array([-1,-1]); live = c.array([1,1],"B")
    rows = [0]*14; rows[0:2] = [3,6]
    rp = c.array(rows); bank = c.array([0,0]); width = c.array([64,64])
    size = c.array([0,0]); obj = c.array([-1,-1]); mark = c.array([0,0],"I")
    out = c.array([9,9],"B",[1,0])
    check(c, "r9_exclude", [2,2,rp,live,owner,home,bank,width,size,obj,mark,out], 2)
    c = case(); owner = c.array([0,0,-1]); begin = c.array([0,2,0]); end = c.array([1,3,0])
    headers = c.array([0]*64); count = c.array([4]); bank = c.array([0,1,0]); home = c.array([3,-1,-1])
    key = c.array([0]*3, expected=[15,127,2**63-1])
    ids = c.array([0]*3, expected=[0,1,2]); endkey = c.array([0]*3, expected=[16,128,0])
    candidate = c.array([0]*3, expected=[3,25,-1]); existing = c.array([0]*3, expected=[15,2**63-1,2**63-1])
    check(c, "r9_base_prepare", [3,4,0,headers,count,owner,begin,end,bank,home,key,ids,endkey,candidate,existing], 3)
    c = case(); ids = c.array([0,1,2]); keys = c.array([0,7,18]); prefix = c.array([0,7,18])
    suffix = c.array([0,7,18]); ends = c.array([1,8,19]); begin = c.array([0,2,3])
    owner = c.array([0,0,-1]); candidate = c.array([3,6,-1]); home = c.array([-1,-1,-1], expected=[3,6,-2])
    check(c, "r9_base_choose", [4,3,ids,keys,prefix,suffix,ends,begin,owner,candidate,home], 3)
    c = case(); headers = [0]*48; headers[0] = 3; headers[16] = 3; headers[32] = 3
    hp = c.array(headers); operands = c.array([0]*42); count = c.array([3])
    owner = c.array([0,-1]); begin = c.array([0,0]); end = c.array([2,0])
    out = c.array([9,9],"B",[1,0])
    check(c, "r9_safe", [2,3,1,hp,operands,count,owner,begin,end,out], 2)
    c = case(); inv = c.array([0,1]); packed = c.array([1,2])
    end = c.array([2,3])
    start = c.array([0,0], expected=[1,2]); stop = c.array([0,0], expected=[2,3])
    up = c.array([0,0], expected=[1,1]); hs = c.array([2,3]); bs = c.array([0,0])
    local = c.array([1,1],"B"); safe = c.array([0,0],"B"); exc = c.array([0,0],"B")
    lower = c.array([0]); upper = c.array([2]); block = c.array([0,0]); home = c.array([2,3]); bank = c.array([0,0])
    # Gather input keys are sorted by block and instruction.
    check(c, "r9_gather", [2,3,inv,packed,block,end,home,bank,local,safe,exc,lower,upper,start,stop,up,hs,bs,local,safe,exc], 2)
    c = case(); sites = c.array([9,4,7,1]); valid = c.array([1,1,1,1],"i")
    loc = c.array([1,1,1,0],"i"); sel = c.array([4390,4391,4392,4393],"i")
    ids = c.array([0]*4390 + [5245,5246,5247,5249,0],"i")
    used = c.array([0]*4,"B",[0,1,0,0]); proposal = c.array([0,0],expected=[4,5246])
    check(c, "choose_next", [sites,4,valid,loc,sel,ids,used,proposal], 128, 128)
    c = case(); x = c.array([-3.,2.,0.,4.],"f",[0.,1.,1.,3.])
    bias = c.array([1.,-1.],"f")
    check(c, "biasrelu", [x,bias,2,2], 4)
    c = case(); x = c.array([-2.,0.,2.,float("inf")],"f"); bias = c.array([0.],"f")
    out = c.array([9]*4,"i",[0,0,1,-1])
    check(c, "locator_decision", [x,bias,out,4], 4)
    c = case(); x = [0.]*4395; x[32] = 4.; x[1] = 4.
    xp = c.array(x,"f"); bp = c.array([0.]*4395,"f"); out = c.array([9],"i",[1])
    check(c, "selector_decision", [xp,bp,out,1], 1, 128)
    c = case(); owner = c.array([0,0]); packed = c.array([0,1])
    li = c.array([1],"I"); lo = c.array([2],"I"); first = c.array([0]); last = c.array([9])
    begin = c.array([8,8],expected=[0,8]); end = c.array([0,0],expected=[0,9])
    check(c, "r9_compact_hulls", [2,1,1,1,owner,packed,li,lo,first,last,begin,end,2], 2)
    c = case(); owner = c.array([0,0]); block = c.array([0,0])
    begin = c.array([0,2]); end = c.array([1,3]); first = c.array([0]); last = c.array([3])
    home = c.array([-1,2]); li = c.array([0,0],"I"); lo = c.array([0,0],"I")
    use = c.array([1,0],"I"); defs = c.array([2,0],"I"); eu = c.array([4,0],"I"); mark = c.array([0,0],"I")
    key = c.array([0,0],expected=[0,2]); ids = c.array([0,0],expected=[0,1])
    original = c.array([0,0],expected=[-1,2]); local = c.array([0,0],"B",[1,1])
    safe = c.array([9,9],"B",[0,0]); exc = c.array([9,9],"B",[0,0]); active = c.array([0,0],"I",[7,0])
    check(c, "r9_prepare", [2,1,4,2,owner,block,begin,end,0,first,last,home,home,li,lo,use,defs,eu,mark,key,ids,original,local,safe,exc,active], 2)
    c = case(); n = c.array([2]); cand = [0]*52; cand[26] = -1
    cp = c.array(cand); tab = c.array([0]*36); flags = c.array([9,9],expected=[1,0])
    free = c.array([9]*4,expected=[1,1,1,1])
    check(c, "r7_region_flags", [2,2,n,cp,tab,flags,free], 4)
    c = case(); meta = [0]*48; meta[16] = 5; meta[32] = 3
    mp = c.array(meta); flags = c.array([9]*3,expected=[1,0,1])
    check(c, "r7_r13_flags", [3,mp,flags], 3)
    c = case(); prefix = c.array([1,1,2]); packed = c.array([-9]*32,expected=meta[:16]+meta[32:48])
    ids = c.array([-9]*2,expected=[0,2])
    check(c, "r7_r13_scatter", [3,mp := c.array(meta),prefix,packed,ids], 3)
    c = case(); meta = c.array([0,0,0,0,0,0,0, 0,1,0,0,0,0,0, 0,9,0,0,0,0,0])
    changed = c.array([0,1],"I"); bad = c.array([0],"I"); lengths = c.array([5,5,5],expected=[5,0,0])
    check(c, "r20_region_mask", [3,2,meta,changed,bad,lengths], 3)
    c = case(); n = c.array([2]); cand = [0]*52; cand[1] = cand[27] = 1
    cp = c.array(cand); rank = c.array([1,2]); free = c.array(range(40)); count = c.array([40])
    bad = c.array([0],"I"); mapping = c.array([-9]*42,expected=[0]+list(range(20))+[1]+list(range(20,40)))
    keep = c.array([-9,-9],expected=[1,1]); stats = c.array([0],"Q",[2])
    check(c, "r7_region_choose", [2,n,cp,rank,free,count,bad,mapping,keep,stats], 2)
    c = case(); bounds = c.array([0,2]); start = c.array([0,2]); stop = c.array([1,3])
    up = c.array([1,1]); home = c.array([-1,-1],expected=[8,8]); bank = c.array([0,0])
    safe = c.array([1,1],"B"); exc = c.array([0,0],"B"); orig = c.array([-1,-1])
    local = c.array([1,1],"B"); inverse = c.array([0,1]); active = c.array([0],"I")
    a = c.array([0,0],expected=[1,3]); b = c.array([0,0],expected=[1,3])
    cand = c.array([0,0],"B"); good = c.array([0],"B",[1]); scratch = c.array([0]*4,"I")
    # Workspace contents are unspecified after the cooperative scan.
    for ptr in (a,b,cand,scratch):
        del c.expected[ptr]
    check(c, "r9_run_block", [2,1,bounds,start,stop,up,home,bank,safe,exc,orig,local,inverse,active,a,b,cand,good,scratch], 1, 128)
    c = case(); producer = c.array([0],"I"); counts = c.array([3])
    live = c.array([1,1,0],"B"); rows = [0]*21; rows[0] = rows[14] = 39
    rp = c.array(rows); out = c.array([-1]*3,expected=[0,-1,-1]); num = c.array([0],"I",[1])
    check(c, "collect_calls", [producer,3,counts,live,rp,out,num], 3, 1)
    c = case(); counts = c.array([2,0,0,2]); plan = c.array([0,0,1])
    active = c.array([1,1],"B"); rep = c.array([0,1])
    check(c, "capacity_gate", [counts,3,3,plan,active,rep], 1, 1)
    c = case(); counts = c.array([2,0,0,2]); plan = c.array([0,0,2],expected=[-1,0,2])
    active = c.array([1,1],"B"); rep = c.array([0,1])
    check(c, "capacity_gate", [counts,3,3,plan,active,rep], 1, 1)
    c = case(); take = c.array([-1,-1]); keep = c.array([1,1],"i"); prefix = c.array([0,1],"i")
    stats = c.array([0,0,0,1],"I"); h = c.array(range(32)); o = c.array(range(28))
    dh = c.array([-1]*32,expected=range(32)); do = c.array([-1]*28,expected=range(28))
    check(c, "g15_pack", [2,take,keep,prefix,stats,h,o,dh,do], 2)
    c = case(); keep = c.array([1,0],"i"); prefix = c.array([0,1],"i")
    stats = c.array([0,0,0,1],"I"); dh = c.array(range(32)); do = c.array(range(28))
    h = c.array([-1]*32,expected=range(32)); o = c.array([-1]*28,expected=range(28))
    ro = c.array([0,1,2],expected=[0,1,1]); bo = c.array([0,2],expected=[0,1])
    n = c.array([2],expected=[1])
    check(c, "g15_commit", [2,2,1,keep,prefix,stats,dh,do,h,o,ro,bo,n], 3)
    c = case(); counts = c.array([3,0,0,0,0]); producer = c.array([0],"I")
    live = c.array([1,1,1],"B"); rows = [0]*21
    rows[7] = 44; rows[7+5] = 7; rows[14] = 38
    rp = c.array(rows); av = [-1]*96; av[32] = 0; av[64] = 1
    args = c.array(av); mem = c.array([-1]*3); bind = c.array([1,2,0,7,0,0])
    good = c.array([1]); bad = c.array([0],"I")
    check(c, "r20_fixed_check", [counts,producer,3,0,live,rp,args,mem,0,good,bind,bad], 1, 1)
    c = case(); counts = c.array([1]); producer = c.array([0],"I"); live = c.array([1],"B")
    rows = c.array([0]*7); mc = c.array([1]); status = c.array([0],"I")
    offsets = c.array([0,1]); order = c.array([0]); headers = c.array([1]*16)
    operands = c.array([0]*14); old_n = c.array([1]); old_order = c.array([0])
    old_ro = c.array([0,1]); old_h = c.array([0]*16); old_o = c.array([0]*14)
    changed = c.array([0],"I",[1]); bad = c.array([0],"I")
    check(c, "r20_region_diff", [1,counts,producer,live,rows,1,mc,status,1,offsets,order,headers,operands,
                                 old_n,old_order,old_ro,old_h,old_o,changed,bad], 1, 1)
    c = case(); sc = c.array([1,0,0,1,0,0,0,0]); sp = c.array([0],"I")
    row = [39,6,12,0,4,0,0]; sr = c.array(row); sa = c.array([-1]*32)
    st = c.array([-1]*2); sm = c.array([-1]); call = c.array([-1]); sl = c.array([1],"B")
    so = c.array([0]); dc = c.array([0]*8,expected=[2,0,0,2,0,0,0,0])
    dp = c.array([9],"I",[0]); dr = c.array([0]*14,expected=row*2)
    da = c.array([0]*64,expected=[-1]*64); dt = c.array([0]*4,expected=[-1]*4)
    dm = c.array([0]*2,expected=[-1]*2); dcall = c.array([0]*2,expected=[-1]*2)
    dl = c.array([0]*2,"B",[1,1]); do = c.array([0]*2,expected=[1,0])
    plan = [0,0,1,0,-1]+[-1]*51; plan[5] = plan[6] = 0
    pp = c.array(plan); active = c.array([1,0],"B",[1,1]); rep = c.array([0,-1],expected=[0,1])
    check(c, "stage_write", [sc,sp,1,sr,sa,st,sm,call,sl,0,0,1,so,
                              dc,dp,2,dr,da,dt,dm,dcall,dl,0,0,2,do,pp,active,rep], 8)
    c = case(); x[20] = float("nan")
    xp = c.array(x,"f"); bp = c.array([0.]*4395,"f"); out = c.array([9],"i",[-1])
    check(c, "selector_decision", [xp,bp,out,1], 1, 128)
    return total


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("ptx", type=Path)
    a = p.parse_args()
    funcs = parse(a.ptx.read_text(encoding="ascii"))
    print("PASS:", test(funcs), "modeled cases")
