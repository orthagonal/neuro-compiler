"""Restricted x86-64 LLVM MIR integer register translation validation.
Restricted integer and 128-bit move semantics; acyclic paths, supported condition flags and conditional abstract private spill objects via prove_mir_cfg. SysV and restricted Win64 ABI contracts; no calls, cyclic MIR, physical frame or encoding proof.
"""
import re
from semantic import *
REGS={'rax':'eax','rcx':'ecx','rdx':'edx','rsi':'esi','rdi':'edi','r8':'r8d','r9':'r9d','r10':'r10d','r11':'r11d'}
PHYS={**{k:(k,64) for k in REGS},**{v:(k,32) for k,v in REGS.items()}}
PHYS.update({f'xmm{i}':(f'xmm{i}',128) for i in range(16)})
ARGREGS=['rdi','rsi','rdx','rcx','r8','r9']
R=r'(?:%\d+(?::gr(?:32|64)(?:_[\w]+)?)?|\$[a-z0-9]+)'

def ir_signature(f):
    need(f.cc=='ccc' and f.ret in ('i32','i64','void') and len(f.args)<=6 and all(t in ('i32','i64','ptr') for t,_ in f.args),'unsupported SysV signature');return [t for t,_ in f.args],f.ret

def mir(c,lines,inputs,ret,mem,valid,argregs=ARGREGS,slots=None):
    regs={};vir={};nblocks=0;result=None;count=0;path='true';returned=False;flags=None;slotmem={};slots=slots or {}
    for key,v in zip(argregs,inputs):
        # High half of an incoming i32 register is unspecified, not zero.
        regs[key]=v.e if width(v.t)==64 else op('concat',c.declare('hi_'+key+'_'+str(c.i), '(_ BitVec 32)'),v.e)
        # Avoid duplicate names even when both variants have identical operation counts.
        c.i+=1
    def norm(x):return re.sub(r'\(tied-def 0\)$','',re.sub(r'\b(?:killed|renamable|dead)\s+','',x.strip()))
    def info(x):
        x=norm(x);m=re.fullmatch(r'%([0-9]+)(?::(?:gr(32|64)(?:_[\w]+)?|(vr128)))?',x)
        if m:return '%'+m[1],int(m[2]) if m[2] else 128 if m[3] else vir.get('%'+m[1],(None,0))[1],False
        need(x.startswith('$') and x[1:] in PHYS,'unsupported physical register:'+x);k,w=PHYS[x[1:]];return k,w,True
    def read(x,w):
        x=norm(x)
        if re.fullmatch(r'-?\d+',x):return bv(int(x),w)
        k,z,p=info(x);need(w==z,'register width mismatch')
        if p:need(k in regs,'uninitialized physical register');return regs[k] if w in (64,128) else extract(regs[k],31,0)
        need(k in vir and vir[k][1]==w,'uninitialized virtual register');return vir[k][0]
    def write(x,w,e):
        k,z,p=info(x);need(z in (0,w),'destination width mismatch');e=c.define(f'(_ BitVec {w})',e)
        if p:regs[k]=e if w in (64,128) else ext(e,32)
        else:vir[k]=(e,w)
    def access(a,w):
        nonlocal path
        need(len(a)==5 and a[1]=='1' and a[2]=='$noreg' and a[4]=='$noreg' and re.fullmatch(r'-?\d+',a[3]),'unsupported addressing mode')
        base=read(a[0],64);off=int(a[3]);need(-(1<<31)<=off<(1<<31),'displacement range');addr=op('bvadd',base,bv(off,64)) if off else base
        n=w//8;path=conj(path,neg(eq(addr,bv(0,64))),op('bvule',addr,bv((1<<64)-n,64)))
        addresses=[op('bvadd',addr,bv(i,64)) if i else addr for i in range(n)]
        path=conj(path,*[op('select',valid,x) for x in addresses]);return addresses
    def slotaddr(a,w):
        if not a or not re.fullmatch(r'(?:%stack\.|fi#)\d+',a[0]):return None
        need(len(a)==5 and a[1]=='1' and a[2]=='$noreg' and a[4]=='$noreg' and re.fullmatch(r'-?\d+',a[3]),'unsupported spill address')
        k=int(re.search(r'\d+',a[0])[0]);off=int(a[3]);n=w//8
        need(k in slots and 0<=off and off+n<=slots[k][0],'spill bounds')
        return [(k,off+i) for i in range(n)]
    def flagcond(code):
        need(flags is not None,'unknown flags');z,cf,sf,of=flags
        q={2:cf,3:neg(cf),4:z,5:neg(z),6:disj(cf,z),7:neg(disj(cf,z)),8:sf,9:neg(sf),12:neg(eq(sf,of)),13:eq(sf,of),14:disj(z,neg(eq(sf,of))),15:conj(neg(z),eq(sf,of))}
        need(code in q,'unsupported condition code');return q[code]
    def setflags(o,a,b,w):
        r=op({'SUB':'bvsub','CMP':'bvsub','ADD':'bvadd','TEST':'bvand','AND':'bvand','OR':'bvor','XOR':'bvxor'}[o],a,b);z=eq(r,bv(0,w));sf=eq(extract(r,w-1,w-1),bv(1,1));sa=eq(extract(a,w-1,w-1),bv(1,1));sb=eq(extract(b,w-1,w-1),bv(1,1))
        if o in ('SUB','CMP'):cf=op('bvult',a,b);of=conj(neg(eq(sa,sb)),neg(eq(sa,sf)))
        elif o=='ADD':cf=op('bvult',r,a);of=conj(eq(sa,sb),neg(eq(sa,sf)))
        else:cf=of='false'
        return z,cf,sf,of
    for raw in lines:
        need(not re.search(r'\b(?:volatile|atomic|seq_cst|acquire|release)\b',raw),'unsupported memory effect')
        s=re.sub(r'^\s*\d+[A-Z]\s+','',raw).strip()
        if not s or s.startswith(('# Machine code for function','# End machine code for function','Function Live Ins:','liveins:')):continue
        s=re.split(r',\s*debug-location !\d+|\s+::\s+',s,maxsplit=1)[0].strip()
        if re.fullmatch(r'bb\.\d+(?:\s*\([^)]*\))?:',s):nblocks+=1;need(nblocks==1,'multi-block MIR');continue
        # Some dumps print physical->virtual live-in maps; explicit COPY required.
        need(nblocks==1 and not returned,'unexpected MIR layout')
        if (g:=re.fullmatch(r'__guard (\d+) ([01])',s)):
            q=flagcond(int(g[1]));path=conj(path,q if g[2]=='1' else neg(q));continue
        if s.startswith('__phi '):
            xs=[]
            for entry in s[6:].split(';'):
                dst,src=entry.split('=');_,w,_=info(dst);need(w in (32,64),'phi type');xs.append((dst,w,read(src,w)))
            for dst,w,v in xs:write(dst,w,v)
            continue
        if ret=='void'  and re.fullmatch(r'RET(?:64)? 0',s):returned=True;continue
        if (m:=re.fullmatch(r'RET(?:64)? 0, (.+)',s)):
            need(norm(m[1])==('$eax' if ret=='i32' else '$rax'),'unexpected return register');result=Val(ret,read(m[1],width(ret)));returned=True;continue
        # Flag definitions with explicit dead marker are permitted; no flags reads supported.
        defines_flags=bool(re.search(r',\s*implicit-def (?:dead )?\$eflags$',s));s=re.sub(r',\s*implicit-def (?:dead )?\$eflags$','',s)
        if (q:=re.fullmatch(r'(CMP|TEST)(32|64)(rr|ri|ri8|ri32) (.+)',s)):
            o,w,form,rawargs=q.groups();w=int(w);a=[norm(x) for x in rawargs.split(',')];need(defines_flags and len(a)==2,'comparison arity/flags');v=read(a[0],w)
            if form=='rr':b=read(a[1],w)
            else:
                need(re.fullmatch(r'-?\d+',a[1]),'comparison immediate');iw=8 if form=='ri8' else 32;b=ext(bv(int(a[1]),iw),w-iw,True)
            flags=setflags(o,v,b,w);count+=1;continue
        if (st:=re.fullmatch(r'MOV(32|64|16|8|UPS|DQU)mr (.+)',s)):
            w=128 if st[1] in ('UPS','DQU') else int(st[1]);a=[norm(x) for x in st[2].split(',')];need(len(a)==6,'store arity');v=read(a[-1],w);sa=slotaddr(a[:5],w)
            if sa is not None:
                for i,ad in enumerate(sa):slotmem[ad]=extract(v,i*8+7,i*8)
            else:
                for i,ad in enumerate(access(a[:5],w)):mem=c.define(MEM,op('store',mem,ad,extract(v,i*8+7,i*8)))
            count+=1;continue
        m=re.fullmatch(r'(.+?) = (\w+)\s*(.*)',s);need(m,'unsupported MIR instruction:'+s[:100]);dst,ins,args=m.groups();dst=norm(dst);rawargs=args.split(',') if args else [];a=[norm(x) for x in rawargs];k,w,p=info(dst);need(w in (32,64,128),'unknown destination class');count+=1
        for original,cleaned in zip(rawargs,a):
            if '(tied-def 0)' in original and p and cleaned.startswith('$'):need(info(cleaned)[0]==k,'physical tied register mismatch')
        if (q:=re.fullmatch(r'MOV(32|64|UPS|DQU)rm',ins)):
            need((128 if q[1] in ('UPS','DQU') else int(q[1]))==w,'load width');sa=slotaddr(a,w)
            if sa is not None:
                need(all(ad in slotmem for ad in sa),'uninitialized spill load');bs=[slotmem[ad] for ad in reversed(sa)]
            else:bs=[op('select',mem,ad) for ad in reversed(access(a,w))]
            e=op('concat',*bs)
        elif ins in ('V_SET0','MOV32r0','MOV64r0'):
            need(not a and w=={'V_SET0':128,'MOV32r0':32,'MOV64r0':64}[ins],'zeroing pseudo');e=bv(0,w)
            if ins!='V_SET0':flags=setflags('XOR',e,e,w)
        elif ins in ('MOVAPSrr','MOVUPSrr','MOVDQArr','MOVDQUrr'):
            need(w==128 and len(a)==1,'vector copy');e=read(a[0],128)
        elif ins=='COPY':need(len(a)==1,'copy arity');e=read(a[0],w)
        elif re.fullmatch(r'MOV(?:32|64)(?:ri|rr)',ins):need(len(a)==1 and int(ins[3:5])==w,'mov width/arity');e=read(a[0],w)
        elif ins=='MOV32ri64':need(w==64 and len(a)==1 and re.fullmatch(r'-?\d+',a[0]),'mov32ri64');e=ext(bv(int(a[0]),32),32,True)
        elif (q:=re.fullmatch(r'(ADD|SUB|AND|OR|XOR|IMUL)(32|64)(rr|ri8|ri32|ri)',ins)):
            o,z,form=q.groups();need(int(z)==w and len(a)==2,'binary arity/width');v=read(a[0],w)
            if form=='rr':b=read(a[1],w)
            else:
                need(re.fullmatch(r'-?\d+',a[1]),'immediate');iw=8 if form=='ri8' else 32 if w==64 or form=='ri32' else w;b=ext(bv(int(a[1]),iw),w-iw,True)
            flags=setflags(o,v,b,w) if o!='IMUL' else None
            e=op({'ADD':'bvadd','SUB':'bvsub','AND':'bvand','OR':'bvor','XOR':'bvxor','IMUL':'bvmul'}[o],v,b)
        elif (q:=re.fullmatch(r'(SHL|SHR|SAR|ROL|ROR)(32|64)ri',ins)):
            flags=None;o,z=q.groups();need(int(z)==w and len(a)==2 and re.fullmatch(r'-?\d+',a[1]),'shift arity');v=read(a[0],w);n=int(a[1])%w;e=f'((_ rotate_{"left" if o=="ROL" else "right"} {n}) {v})' if o in ('ROL','ROR') else op({'SHL':'bvshl','SHR':'bvlshr','SAR':'bvashr'}[o],v,bv(n,w))
        elif (q:=re.fullmatch(r'BSWAP(32|64)r',ins)):
            need(int(q[1])==w and len(a)==1,'bswap width');v=read(a[0],w);e=op('concat',*[extract(v,i+7,i) for i in range(0,w,8)])
        else:raise Unsupported('unsupported MIR opcode:'+ins)
        if defines_flags and not re.match(r'(ADD|SUB|AND|OR|XOR)',ins) and ins not in ('MOV32r0','MOV64r0'):flags=None
        write(dst,w,e)
    need(returned and nblocks==1,'missing MIR return');return Exit(path,result,mem),count

def prove_mir(before,after,ir_lines,bridge=False):
    f=parse(ir_lines);at,ret=ir_signature(f);c=SMT();inputs=[Val(t,c.declare('arg'+str(i),typ(t))) for i,t in enumerate(at)];m=c.declare('memory0',MEM);valid=c.declare('valid0',VALID)
    if bridge:
        eng=Engine(c,valid);aa=eng.run(f,inputs,m);ac=None
    else:a,ac=mir(c,before,inputs,ret,m,valid);aa=[a]
    b,bc=mir(c,after,inputs,ret,m,valid);return c.check(mismatch(aa,[b])),ac,bc,c.check(disj(*[z.path for z in aa]))


def prove_mir_cfg(before,after,ir_lines,bridge=False,target='x86_64-linux-gnu'):
    from mir_cfg import paths
    f=parse(ir_lines);at,ret=ir_signature(f);win='windows' in target or 'mingw' in target or 'win32' in target
    argregs=['rcx','rdx','r8','r9'] if win else ARGREGS
    need(len(at)<=len(argregs),'stack arguments unsupported');c=SMT();inputs=[Val(t,c.declare('arg'+str(i),typ(t))) for i,t in enumerate(at)];m=c.declare('memory0',MEM);valid=c.declare('valid0',VALID)
    # On Win64 RSI/RDI are nonvolatile; reject their use conservatively.
    def run(ls):
        if win:need(not re.search(r'\$(?:rsi|esi|rdi|edi|xmm(?:[6-9]|1[0-5]))\b','\n'.join(ls)),'Win64 nonvolatile register unsupported')
        pp,slots=paths(ls);ex=[];counts=[]
        for p in pp:
            a,n=mir(c,['bb.0:',*p],inputs,ret,m,valid,argregs,slots);ex.append(a);counts.append(n)
        return ex,max(counts),bool(slots)
    if bridge:aa=Engine(c,valid).run(f,inputs,m);ac=None;sa=False
    else:aa,ac,sa=run(before)
    bb,bc,sb=run(after)
    return c.check(mismatch(aa,bb)),ac,bc,c.check(disj(*[z.path for z in aa])),sa or sb
