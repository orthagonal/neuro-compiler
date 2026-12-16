"""Restricted GCC GIMPLE validator: unsigned 32/64-bit scalar, sequential blocks,
SSA copies, unconditional jumps and rotations. Unsupported memory/calls/loops fail closed.
"""
import re
from semantic import *
NAME=r'[A-Za-z_][\w.]*'; VALUE=r'(?:'+NAME+r'(?:\(D\))?|-?\d+)'; LABEL=r'<(?:bb \d+|D\.\d+)>'
OPS={'+':'bvadd','-':'bvsub','*':'bvmul','&':'bvand','|':'bvor','^':'bvxor','<<':'bvshl','>>':'bvlshr'}

def parse_gcc(lines,widths):
    tpat='(?:'+'|'.join(re.escape(k) for k in sorted(widths,key=len,reverse=True))+')'
    m=re.fullmatch(r'('+tpat+r')\s+('+NAME+r')\s*\((.*)\)',lines[0].strip());need(m,'unsupported GIMPLE signature')
    ret,name,args=m.groups();aa=[]
    for a in args.split(',') if args.strip() and args.strip()!='void' else []:
        x=re.fullmatch(r'('+tpat+r')\s+('+NAME+r')',a.strip());need(x,'unsupported GIMPLE parameter');aa.append((widths[x[1]],x[2]))
    need(lines[1].strip()=='{' and lines[-1].strip()=='}','incomplete GIMPLE body')
    need(len(set(n for _,n in aa))==len(aa),'duplicate parameters');decl={n:w for w,n in aa};code=[];labels={}
    for raw in lines[2:-1]:
        s=raw.strip()
        if not s:continue
        if (x:=re.fullmatch(r'('+tpat+r')\s+('+NAME+r');',s)):
            need(not code and x[2] not in decl,'late or duplicate declaration');decl[x[2]]=widths[x[1]];continue
        if (x:=re.fullmatch(r'('+LABEL+r')(?:\s+\[[^\]]+\])?\s*:',s)):
            need(x[1] not in labels,'duplicate label');labels[x[1]]=len(code);continue
        if re.fullmatch(r'goto '+LABEL+r';|return '+VALUE+r';|'+NAME+r' = .+;',s):code.append(s)
        else:raise Unsupported('unsupported GIMPLE statement:'+s[:100])
    return name,widths[ret],aa,decl,code,labels

def run_gcc(c,f,inputs):
    name,w,aa,decl,code,labels=f;env={n:v for (_,n),v in zip(aa,inputs)};params=dict(env);seen=set();i=0;ops=0
    def base(n):return re.sub(r'_\d+$','',n)
    def get(x,expected=None):
        if re.fullmatch(r'-?\d+',x):
            need(expected in (32,64),'untyped constant');return Val('i'+str(expected),bv(int(x),expected))
        if x.endswith('(D)'):
            n=base(x[:-3]);need(n in params,'unbound default SSA definition');v=params[n]
        else:need(x in env,'undefined GIMPLE value:'+x);v=env[x]
        need(expected is None or width(v.t)==expected,'GIMPLE type mismatch');return v
    while i<len(code):
        need(i not in seen,'GIMPLE loop requires induction');seen.add(i);s=code[i];i+=1
        if (m:=re.fullmatch(r'goto ('+LABEL+r');',s)):
            need(m[1] in labels,'unknown GIMPLE label');i=labels[m[1]];continue
        if (m:=re.fullmatch(r'return ('+VALUE+r');',s)):
            need(i==len(code),'unvalidated trailing GIMPLE statements');return get(m[1],w),ops
        m=re.fullmatch(r'('+NAME+r') = (.+);',s);need(m,'unsupported GIMPLE instruction');dst,rhs=m.groups();dw=decl.get(dst,decl.get(base(dst)));need(dw in (32,64),'untyped GIMPLE destination')
        if (b:=re.fullmatch(r'('+VALUE+r') (r<<|r>>|<<|>>|[+*\-&|^]) ('+VALUE+r')',rhs)):
            x,o,y=b.groups();need(dw is not None or not re.fullmatch(r'-?\d+',x) or not re.fullmatch(r'-?\d+',y),'unknown arithmetic width');known=dw or width(get(x if not re.fullmatch(r'-?\d+',x) else y).t);a=get(x,known)
            if o in ('<<','>>','r<<','r>>'):
                need(re.fullmatch(r'-?\d+',y) and 0<=int(y)<known,'unsupported shift');v=bv(int(y),known);expr=f'((_ rotate_{"left" if o=="r<<" else "right"} {int(y)}) {a.e})' if o.startswith('r') else op(OPS[o],a.e,v)
            else:expr=op(OPS[o],a.e,get(y,known).e)
            val=c.val('i'+str(known),expr);ops+=1
        elif re.fullmatch(VALUE,rhs):val=get(rhs,dw)
        else:raise Unsupported('unsupported GIMPLE expression:'+rhs[:100])
        need(dw is None or width(val.t)==dw,'GIMPLE assignment width');env[dst]=val
    raise Unsupported('missing GIMPLE return')

def prove_gcc(before,after,widths):
    a,b=parse_gcc(before,widths),parse_gcc(after,widths);need(a[:3]==b[:3],'GIMPLE signature changed');c=SMT();ins=[Val('i'+str(w),c.declare('arg'+str(i),f'(_ BitVec {w})')) for i,(w,_) in enumerate(a[2])];x,ac=run_gcc(c,a,ins);y,bc=run_gcc(c,b,ins);return c.check(neg(eq(x.e,y.e))),ac,bc,c.check('true')
