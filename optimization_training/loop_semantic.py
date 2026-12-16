"""Loop translation validation. Exhaustive finite unrolling with an UNSAT cutoff;
lockstep induction for pure four-block loops with identical typed carried state.
No unproved invariants, no silent bounded testing, no general loop equivalence.
"""
from semantic import *
from dataclasses import replace

# Only well-formed SSA from compiler traces; verify uniqueness and use dominance
# for this conservative subset. Phi operands are checked on predecessor edges.
def validate_ssa(f):
    pred={b:set() for b in f.blocks}; defs={n:(f.entry,-1) for _,n in f.args}
    for b,ls in f.blocks.items():
        need(ls,'empty block')
        tail=ls[-1]; targets=re.findall(r'label (%[-\w.$]+)',tail)
        need(tail.startswith(('br ','ret ')),'unsupported terminator')
        for t in targets:need(t in pred,'bad target');pred[t].add(b)
        for i,s in enumerate(ls):
            m=re.match(r'(%[-\w.$]+) = ',s)
            if m:need(m[1] not in defs,'duplicate SSA definition');defs[m[1]]=(b,i)
    need(not pred[f.entry],'entry backedge unsupported')
    dom={b:({b} if b==f.entry else set(f.blocks)) for b in f.blocks}
    for _ in range(len(dom)+1):
        nxt={b:({b} if b==f.entry else {b}|(set.intersection(*(dom[x] for x in pred[b])) if pred[b] else set())) for b in dom}
        if nxt==dom:break
        dom=nxt
    for b,ls in f.blocks.items():
        for i,s in enumerate(ls):
            m=re.match(r'(%[-\w.$]+) = (.*)',s); body=m[2] if m else s
            if body.startswith('phi '):
                incoming=re.findall(r'\[\s*('+V+r')\s*,\s*(%[-\w.$]+)\s*\]',body)
                need(set(p for _,p in incoming)==pred[b] and len(incoming)==len(pred[b]),'phi predecessor mismatch')
                uses=[(x,p,len(f.blocks[p])) for x,p in incoming if x.startswith('%')]
            else:
                body=re.sub(r'label %[-\w.$]+','',body)
                uses=[(x,b,i) for x in re.findall(r'%[-\w.$]+',body)]
            for x,p,j in uses:
                need(x in defs,'undefined SSA operand');d,k=defs[x];need(d in dom[p] and (d!=p or k<j),'non-dominating SSA operand')

def setup(a,b):
    need(a.name==b.name and a.ret==b.ret and a.cc==b.cc and [t for t,_ in a.args]==[t for t,_ in b.args],'function interface changed')
    validate_ssa(a);validate_ssa(b)
    c=SMT();inputs=[Val(t,c.declare('arg'+str(i),typ(t))) for i,(t,_) in enumerate(a.args)];mem=c.declare('memory0',MEM);valid=c.declare('valid0',VALID);return c,inputs,mem,valid

def bounded(before,after,limit=5):
    a,b=parse(before),parse(after);c,inputs,mem,valid=setup(a,b)
    x,y=Engine(c,valid,visit_limit=limit),Engine(c,valid,visit_limit=limit)
    aa=x.run(a,inputs,mem);bb=y.run(b,inputs,mem)
    # Both cutoffs must be unreachable for ALL modeled inputs, not only sampled inputs.
    cutoff=c.check(disj(*(x.cutoffs+y.cutoffs)))
    return c.check(mismatch(aa,bb)),c.check(disj(*[z.path for z in aa])),cutoff

def parts(f):
    need(len(f.blocks)==4,'induction: requires canonical four-block loop')
    e=f.blocks[f.entry];m=re.fullmatch(r'br label (%[-\w.$]+)',e[-1]);need(m,'induction: preheader');h=m[1];hs=f.blocks[h]
    m=re.fullmatch(r'br i1 ('+V+r'), label (%[-\w.$]+), label (%[-\w.$]+)',hs[-1]);need(m,'induction: conditional header');q,t,z=m.groups()
    if f.blocks[t][-1]==f'br label {h}':body,exit=t,z;flip=False
    elif f.blocks[z][-1]==f'br label {h}':body,exit=z,t;flip=True
    else:raise Unsupported('induction: latch')
    need(len({f.entry,h,body,exit})==4 and f.blocks[exit][-1].startswith('ret '),'induction: exit')
    ph=[];i=0
    while i<len(hs)-1:
        m=re.fullmatch(r'(%[-\w.$]+) = phi ('+T+r') (.+)',hs[i])
        if not m:break
        n,ty,raw=m.groups();p=dict((b,v) for v,b in re.findall(r'\[\s*('+V+r')\s*,\s*(%[-\w.$]+)\s*\]',raw));need(set(p)=={f.entry,body} and ty!='ptr','induction: phi');ph.append((n,ty,p[f.entry],p[body]));i+=1
    need(ph,'induction: missing state')
    # Total pure subset, no hidden state or poison-sensitive operations.
    pure=re.compile(r'%[-\w.$]+ = (?:add|sub|mul|and|or|xor|shl|lshr|ashr|icmp|zext|sext|trunc|select) ')
    pre=e[:-1];hdr=hs[i:-1];step=f.blocks[body][:-1];ex=f.blocks[exit][:-1]
    need(all(pure.match(s) for s in pre+hdr+step+ex),'induction: impure or unsupported operation')
    return pre,hdr,step,ex,ph,q,flip,f.blocks[exit][-1]

def induction(before,after):
    a,b=parse(before),parse(after);c,inputs,mem,valid=setup(a,b);pa,pb=parts(a),parts(b)
    need([x[1] for x in pa[4]]==[x[1] for x in pb[4]],'induction: carried state mismatch')
    state=[Val(x[1],c.declare('state'+str(i),typ(x[1]))) for i,x in enumerate(pa[4])]
    obligations=[]
    def evaluate(f,lines,ret,args,vals):
        # One synthetic straight-line block; original preheader and current state
        # are supplied explicitly. Engine rejects undefined uses/unsupported ops.
        f=replace(f,args=args,ret=ret,blocks={'%synthetic':lines},entry='%synthetic')
        result=Engine(c,valid).run(f,vals,mem);need(len(result)==1 and result[0].path=='true','induction: partial domain');return result[0]
    def sides(f,p):
        pre,hdr,step,ex,ph,q,flip,ret=p
        init=[evaluate(f,pre+[f'ret {ty} {iv}'],ty,f.args,inputs).value.e for n,ty,iv,nv in ph]
        args=f.args+[(ty,n) for n,ty,iv,nv in ph];vals=inputs+state
        g=evaluate(f,pre+hdr+[f'ret i1 {q}'],'i1',args,vals).value.e;guard=eq(g,bv(0 if flip else 1,1))
        update=[evaluate(f,pre+hdr+step+[f'ret {ty} {nv}'],ty,args,vals).value.e for n,ty,iv,nv in ph]
        result=evaluate(f,pre+hdr+ex+[ret],f.ret,args,vals).value
        return init,guard,update,result
    x,y=sides(a,pa),sides(b,pb)
    obligations.extend(neg(eq(i,j)) for i,j in zip(x[0],y[0]));obligations.append(neg(eq(x[1],y[1])))
    obligations.extend(conj(x[1],neg(eq(i,j))) for i,j in zip(x[2],y[2]))
    if x[3] is not None:obligations.append(conj(neg(x[1]),neg(eq(x[3].e,y[3].e))))
    return c.check(disj(*obligations)),c.check('true')
