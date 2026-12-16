"""GCC 14 x86-64 single-basic-block RTL validation, integer and flat memory.
GCC hard register numbering is version/target specific. ABI signature supplied
by caller; cross-teacher signature use is always conditional in the ledger.
No calls, arbitrary parallel effects, flags consumers, physical frame or jumps
other than simple_return. Debug and RTL analysis annotations are not executed.
"""
from semantic import *
HARD={0:'ax',1:'dx',2:'cx',4:'si',5:'di',36:'r8',37:'r9',38:'r10',39:'r11'}
MODES={'SI':32,'DI':64}

def forms(lines):
    text='\n'.join(s for s in lines if not s.lstrip().startswith(';;'))
    # Brackets are RTL annotations on reg/mem or block notes in this admitted
    # subset, never parallel executable patterns (parallel is rejected below).
    tokens=re.findall(r'"(?:\\.|[^"\\])*"|[()\[\]]|[^\s()\[\]"]+',text)
    def read(i):
        t=tokens[i]
        if t not in ('(','['):need(t not in (')',']'),'unbalanced RTL');return t,i+1
        end=')' if t=='(' else ']';out=[];i+=1
        while i<len(tokens) and tokens[i]!=end:
            v,i=read(i);out.append(v)
        need(i<len(tokens),'unterminated RTL');return (out if t=='(' else None),i+1
    out=[];i=0
    while i<len(tokens):
        need(tokens[i]=='(','unexpected RTL text');v,i=read(i);out.append(v)
    return out

def run(c,lines,inputs,ret,mem,valid,target):
    win='mingw' in target or 'windows' in target;argregs=[2,1,36,37] if win else [5,4,1,2,36,37]
    need(len(inputs)<=len(argregs),'RTL stack arguments unsupported');reg={};pseudo={};path='true';count=0;returned=False;blocks=0;used=False
    for k,v in zip(argregs,inputs):
        if width(v.t)==64:reg[k]=v.e
        else:
            c.i+=1;reg[k]=op('concat',c.declare('rtl_hi_'+str(c.i),'(_ BitVec 32)'),v.e)
    def mode(node):
        need(isinstance(node,list) and node and isinstance(node[0],str),'invalid RTL expression');m=re.fullmatch(r'[\w]+(?:/[\w]+)*:(SI|DI)',node[0]);need(m,'unsupported RTL mode');return MODES[m[1]]
    def rinfo(node):
        w=mode(node);need(re.fullmatch(r'reg(?:/[vif]+)*:(SI|DI)',node[0]) and len(node)>=2 and isinstance(node[1],str) and node[1].isdigit(),'unsupported RTL register');k=int(node[1]);p=k>=92
        if not p:
            need(k in HARD and (not win or k not in (4,5)),'unsupported RTL hard register');names=[x for x in node[2:] if x is not None];need(not names or names==[HARD[k]],'RTL hard register name mismatch')
        else:need(all(x is None for x in node[2:]),'unexpected pseudo register annotation')
        return k,w,p
    def address(n,w):
        nonlocal path
        a=expr(n,64);bytes_=w//8;path=conj(path,neg(eq(a,bv(0,64))),op('bvule',a,bv((1<<64)-bytes_,64)))
        aa=[a if i==0 else op('bvadd',a,bv(i,64)) for i in range(bytes_)];path=conj(path,*[op('select',valid,x) for x in aa]);return aa
    def expr(n,w):
        need(isinstance(n,list) and n,'unsupported RTL expression');o=n[0]
        if o=='const_int':need(len(n)>=2 and re.fullmatch(r'-?\d+',n[1]) and all(x is None for x in n[2:]),'invalid RTL integer');return bv(int(n[1]),w)
        need(mode(n)==w,'RTL width mismatch')
        if o.startswith('reg'):
            k,z,p=rinfo(n)
            if p:need(k in pseudo and pseudo[k][1]==w,'uninitialized RTL pseudo');return pseudo[k][0]
            need(k in reg,'uninitialized RTL hard register');return reg[k] if w==64 else extract(reg[k],31,0)
        if o in ('mem:SI','mem:DI'):
            need(len(n)>=2 and all(x is None for x in n[2:]),'unsupported RTL memory');return op('concat',*[op('select',mem,x) for x in reversed(address(n[1],w))])
        o=o.split(':')[0];ops={'plus':'bvadd','minus':'bvsub','mult':'bvmul','and':'bvand','ior':'bvor','xor':'bvxor','ashift':'bvshl','lshiftrt':'bvlshr','ashiftrt':'bvashr'}
        if o=='bswap':need(len(n)==2,'RTL bswap arity');a=expr(n[1],w);return op('concat',*[extract(a,i+7,i) for i in range(0,w,8)])
        if o in ('neg','not'):need(len(n)==2,'RTL unary arity');return op('bvneg' if o=='neg' else 'bvnot',expr(n[1],w))
        if o in ('rotate','rotatert','ashift','lshiftrt','ashiftrt'):
            need(len(n)==3 and isinstance(n[2],list) and n[2][0]=='const_int','RTL variable shift unsupported');nshift=int(n[2][1]);need(0<=nshift<w,'RTL shift range');a=expr(n[1],w)
            if o in ('rotate','rotatert'):return f'((_ rotate_{"left" if o=="rotate" else "right"} {nshift}) {a})'
        need(o in ops and len(n)==3,'unsupported RTL operation:'+o);return op(ops[o],expr(n[1],w),expr(n[2],w))
    for f in forms(lines):
        need(f and isinstance(f[0],str),'invalid RTL form');k=f[0].split(':')[0]
        if k=='note':
            if 'NOTE_INSN_BASIC_BLOCK' in f:blocks+=1;need(blocks==1,'multiple RTL blocks')
            continue
        if k=='barrier':need(returned,'RTL barrier before return');continue
        need(not returned and k in ('insn','jump_insn'),'unsupported RTL instruction:'+k)
        # uid, previous uid, next uid, block index then executable pattern.
        need(len(f)>=6 and all(isinstance(x,str) and x.isdigit() for x in f[1:5]) and isinstance(f[5],list),'unsupported RTL instruction layout');pat=f[5];need(pat,'missing RTL pattern')
        if k=='jump_insn':need(pat==['simple_return'],'unsupported RTL jump');returned=True;continue
        if pat[0]=='use':
            need(ret!='void' and len(pat)==2 and rinfo(pat[1])==(0,width(ret),False),'unsupported RTL use');expr(pat[1],width(ret));used=True;continue
        need(pat[0]=='set' and len(pat)==3 and not used,'unsupported RTL effect');dst,src=pat[1:];w=mode(dst);v=c.define(f'(_ BitVec {w})',expr(src,w));count+=1
        if dst[0].startswith('reg'):
            k,z,p=rinfo(dst)
            if p:pseudo[k]=(v,w)
            else:reg[k]=v if w==64 else ext(v,32)
        elif dst[0] in ('mem:SI','mem:DI'):
            need(len(dst)>=2 and all(x is None for x in dst[2:]),'unsupported RTL store');aa=address(dst[1],w)
            for i,x in enumerate(aa):mem=c.define(MEM,op('store',mem,x,extract(v,i*8+7,i*8)))
        else:raise Unsupported('unsupported RTL destination')
    need(blocks==1 and (ret=='void' or used),'RTL incomplete return contract');result=None if ret=='void' else Val(ret,expr(['reg:'+('SI' if ret=='i32' else 'DI'),'0','ax'],width(ret)));return Exit(path,result,mem),count

def prove_rtl(before,after,signature,target):
    f=parse(signature);need(not f.internal and f.cc=='ccc' and f.ret in ('i32','i64','void') and all(t in ('i32','i64','ptr') for t,_ in f.args),'unsupported RTL ABI signature')
    c=SMT();ins=[Val(t,c.declare('arg'+str(i),typ(t))) for i,(t,_) in enumerate(f.args)];mem=c.declare('memory0',MEM);valid=c.declare('valid0',VALID)
    x,ac=run(c,before,ins,f.ret,mem,valid,target);y,bc=run(c,after,ins,f.ret,mem,valid,target);return c.check(mismatch([x],[y])),ac,bc,c.check(x.path)
