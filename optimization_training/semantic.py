"""Conservative translation validator for a restricted LLVM integer/CFG/memory subset.
Only concrete defined inputs; flat little-endian external memory with valid initialized
byte predicate; private scalar stack objects with no escape. No general LLVM poison,
object provenance, concurrency, or native deployment proof. Optional finite loop exploration requires an independent cutoff proof (loop_semantic.py).
"""
import re, hashlib
from dataclasses import dataclass
from verify import solve

class Unsupported(ValueError): pass

def need(x, why):
    if not x: raise Unsupported(why)
def bv(n,w): return f'(_ bv{int(n)%(1<<w)} {w})'
def op(name,*a): return '('+name+' '+' '.join(a)+')'
def conj(*xs):
    xs=[x for x in xs if x!='true']; return 'true' if not xs else xs[0] if len(xs)==1 else op('and',*xs)
def disj(*xs): return 'false' if not xs else xs[0] if len(xs)==1 else op('or',*xs)
def eq(a,b): return op('=',a,b)
def neg(a): return op('not',a)
def extract(a,h,l): return f'((_ extract {h} {l}) {a})'
def ext(a,n,signed=False): return f'((_ {"sign" if signed else "zero"}_extend {n}) {a})' if n else a
T=r'(?:i(?:1|8|16|32|64)|ptr)'; V=r'(?:%[-\w.$]+|-?\d+|true|false|null)'
def width(t): return 64 if t=='ptr' else int(t[1:])
def typ(t): return f'(_ BitVec {width(t)})'
@dataclass(frozen=True)
class Val:
    t:str
    e:str
    local:bool=False
@dataclass
class Fn:
    name:str; ret:str; args:list; blocks:dict; entry:str; internal:bool; cc:str

def clean(s):
    s=s.strip().split(';',1)[0].strip()
    # Debug and alias metadata can be ignored conservatively. Other metadata unknown.
    s=re.sub(r',\s*!(?:dbg|tbaa|alias.scope|noalias|llvm.loop|prof|access.group)\s*!\d+','',s)
    need(not re.search(r',\s*!\w',s),'unsupported metadata')
    return s

def arg(s):
    m=re.fullmatch(r'('+T+r')\s+(.+)',s.strip());need(m,'unsupported typed operand')
    parts=m[2].split();v=parts[-1];attrs=parts[:-1]
    need(re.fullmatch(V,v),'unsupported operand')
    # These attributes restrict valid inputs but do not alter value representation.
    need(all(x in ('noundef','nocapture','readonly','readnone','noalias','nonnull','returned','writeonly') for x in attrs),'unsupported argument attributes')
    return m[1],v

def parse(lines):
    h=lines[0].strip();m=re.fullmatch(r'define\s+(.+?)\s+@([-\w.$]+)\(([^()]*)\)\s*([^{}]*)\{',h)
    need(m,'unsupported function header');pre,name,args,tail=m.groups();p=pre.split();ret=p[-1]
    need(re.fullmatch(T+'|void',ret),'unsupported return type')
    need(all(x in ('internal','private','dso_local','fastcc','noundef','noalias','nonnull','local_unnamed_addr','hidden') for x in p[:-1]),'unsupported function linkage/ABI')
    need(re.fullmatch(r'(?:\s*(?:unnamed_addr|local_unnamed_addr|#\d+|!dbg\s+!\d+))*\s*',tail),'unsupported function attributes')
    aa=[arg(s) for s in args.split(',')] if args.strip() else []
    need(all(v.startswith('%') for _,v in aa),'unnamed argument');need(len(set(v for _,v in aa))==len(aa),'duplicate arguments')
    entry=str(sum(v[1:].isdigit() for _,v in aa))
    blocks={'%'+entry:[]};cur='%'+entry
    for raw in lines[1:]:
        s=clean(raw)
        if not s or s=='}':continue
        label=re.fullmatch(r'([-\w.$]+):',s)
        if label:
            k='%'+label[1]
            if not blocks[cur] and len(blocks)==1:blocks={k:[]};entry=label[1]
            else:need(k not in blocks,'duplicate block');blocks[k]=[]
            cur=k
        else:blocks[cur].append(s)
    need(lines[-1].strip()=='}','incomplete body')
    return Fn(name,ret,aa,blocks,'%'+entry,'internal' in p or 'private' in p,'fastcc' if 'fastcc' in p else 'ccc')

class SMT:
    def __init__(self):self.lines=['(set-logic QF_AUFBV)','(set-option :timeout 5000)'];self.i=0
    def declare(self,n,t):self.lines.append(f'(declare-fun {n} () {t})');return n
    def define(self,t,e):
        self.i+=1;n='v'+str(self.i);self.lines.append(f'(define-fun {n} () {t} {e})');return n
    def val(self,t,e):return Val(t,self.define(typ(t),e))
    def check(self,expr):return '\n'.join(self.lines+[f'(assert {expr})','(check-sat)'])+'\n'
MEM='(Array (_ BitVec 64) (_ BitVec 8))'; VALID='(Array (_ BitVec 64) Bool)'
BIN={'add':'bvadd','sub':'bvsub','mul':'bvmul','and':'bvand','or':'bvor','xor':'bvxor','shl':'bvshl','lshr':'bvlshr','ashr':'bvashr'}
CMP={'eq':'=','ult':'bvult','ule':'bvule','ugt':'bvugt','uge':'bvuge','slt':'bvslt','sle':'bvsle','sgt':'bvsgt','sge':'bvsge'}
@dataclass
class Exit:
    path:str; value:Val|None; mem:str
class Engine:
    def __init__(self,ctx,valid,callees=None,visit_limit=1,extended=False):self.extended=extended;self.c=ctx;self.valid=valid;self.callees=callees or {};self.used=set();self.steps=0;self.features=set();self.visit_limit=visit_limit;self.cutoffs=[]
    def run(self,f,inputs,mem,stack=(),initial_path='true'):
        need(f.name not in stack and len(stack)<8,'recursion/depth limit');need(len(inputs)==len(f.args),'call arity')
        env={n:v for (t,n),v in zip(f.args,inputs) if t==v.t};need(len(env)==len(f.args),'call argument type mismatch')
        pending=[(f.entry,None,env,{},mem,initial_path,())];out=[]
        while pending:
            block,prev,e,local,m,path,seen=pending.pop();
            if seen.count(block)>=self.visit_limit:
                if self.visit_limit==1:raise Unsupported('loop requires induction')
                self.cutoffs.append(path);continue
            need(block in f.blocks,'missing branch target');revisit=block in seen;seen=seen+(block,);e=e.copy();local=local.copy();old=e.copy();phi=True;terminated=False
            def get(t,x,source=None):
                d=e if source is None else source
                if x.startswith('%'):
                    need(x in d and d[x].t==t,'undefined or mistyped SSA value');return d[x]
                need(re.fullmatch(V,x),'unsupported literal');need((x=='null')==(t=='ptr') or t!='ptr' and x!='null','pointer literal')
                need(x not in ('true','false') or t=='i1','boolean type')
                return Val(t,bv({'true':1,'false':0,'null':0}.get(x,x),width(t)))
            def scalar(v):need(not v.local,'escaping local pointer');return v.e
            def condition(v):return eq(scalar(v),bv(1,1))
            def assume(q):
                nonlocal path
                path=conj(path,q)
            def address(p,i):return p.e if i==0 else op('bvadd',p.e,bv(i,64))
            def access(p,t,align):
                n=width(t)//8;need(n in (1,2,4,8) and align>0 and align&(align-1)==0,'unsupported memory width/alignment')
                if p.local:
                    need(p.e in local and local[p.e][0]==t and local[p.e][2]>=align,'local type/alignment mismatch');return []
                need(t!='ptr','external pointer-valued memory unsupported');self.features.add('external_memory')
                assume(neg(eq(p.e,bv(0,64))))
                if align>1:assume(eq(op('bvand',p.e,bv(align-1,64)),bv(0,64)))
                if n>1:assume(op('bvule',p.e,bv((1<<64)-n,64)))
                addrs=[address(p,i) for i in range(n)]
                for a in addrs:assume(op('select',self.valid,a))
                return addrs
            for s in f.blocks[block]:
                self.steps+=1;need(self.steps<5000 and len(pending)+len(out)<128,'execution/path budget')
                need(not terminated,'instruction after terminator');mt=re.fullmatch(r'(%[-\w.$]+) = (.+)',s);dst,body=mt.groups() if mt else (None,s);v=None
                if dst:
                    if revisit:e.pop(dst,None)
                    else:need(dst not in e,'duplicate SSA definition')
                if (x:=re.fullmatch(r'phi ('+T+r') (.+)',body)):
                    need(phi and dst,'invalid phi');self.features.add('cfg');parts=re.findall(r'\[\s*('+V+r')\s*,\s*(%[-\w.$]+)\s*\]',x[2]);need(parts and re.fullmatch(r'\s*\[[^\]]+\](?:\s*,\s*\[[^\]]+\])*',x[2]),'invalid phi incoming');incoming=[a for a,b in parts if b==prev];need(len(incoming)==1,'missing/duplicate phi incoming');v=get(x[1],incoming[0],old)
                else:
                    phi=False
                    if (x:=re.fullmatch(r'('+'|'.join(BIN)+r') (i(?:1|8|16|32|64)) ('+V+r'), ('+V+r')',body)):
                        o,t,a,b=x.groups();a,b=get(t,a),get(t,b)
                        if o in ('shl','lshr','ashr'):need(re.fullmatch(r'-?\d+',x[4]) and 0<=int(x[4])<width(t),'partial shift/poison')
                        v=self.c.val(t,op(BIN[o],scalar(a),scalar(b)))
                    elif self.extended and (x:=re.fullmatch(r'getelementptr (inbounds )?(i(?:8|16|32|64)), ptr ('+V+r'), (i(?:8|16|32|64)) ('+V+r')',body)):
                        flag,ty,p,ity,i=x.groups();base=scalar(get('ptr',p));ix=ext(scalar(get(ity,i)),64-width(ity),True);scale=width(ty)//8
                        self.features.add('conditional_flat_gep_nonpoison');v=self.c.val('ptr',op('bvadd',base,op('bvmul',ix,bv(scale,64))))
                    elif self.extended and (x:=re.fullmatch(r'trunc ((?:(?:nuw|nsw) )+)(i\d+) ('+V+r') to (i\d+)',body)):
                        flags,t,a,u=x.groups();need(re.fullmatch(T,t) and re.fullmatch(T,u) and width(u)<width(t),'unsupported flagged trunc');a=scalar(get(t,a));lo=extract(a,width(u)-1,0)
                        for fl in flags.split():assume(eq(a,ext(lo,width(t)-width(u),fl=='nsw')))
                        self.features.add('conditional_eager_poison');v=self.c.val(u,lo)
                    elif (x:=re.fullmatch(r'icmp (\w+) ('+T+r') ('+V+r'), ('+V+r')',body)):
                        o,t,a,b=x.groups();need(o in CMP or o=='ne','unsupported predicate');need(t!='ptr' or o in ('eq','ne'),'ordered pointer comparison');a,b=scalar(get(t,a)),scalar(get(t,b));q=neg(eq(a,b)) if o=='ne' else op(CMP[o],a,b);v=self.c.val('i1',op('ite',q,bv(1,1),bv(0,1)))
                    elif (x:=re.fullmatch(r'(zext|sext|trunc) (i\d+) ('+V+r') to (i\d+)',body)):
                        o,t,a,u=x.groups();need(re.fullmatch(T,t) and re.fullmatch(T,u),'unsupported cast width');a=scalar(get(t,a));w,z=width(t),width(u);need((o=='trunc' and z<w) or (o!='trunc' and z>w),'invalid cast');v=self.c.val(u,extract(a,z-1,0) if o=='trunc' else ext(a,z-w,o=='sext'))
                    elif (x:=re.fullmatch(r'select i1 ('+V+r'), ('+T+r') ('+V+r'), ('+T+r') ('+V+r')',body)):
                        q,t,a,u,b=x.groups();need(t==u,'select type mismatch');v=self.c.val(t,op('ite',condition(get('i1',q)),scalar(get(t,a)),scalar(get(t,b))))
                    elif (x:=re.fullmatch(r'alloca ('+T+r'), align (\d+)',body)):
                        need(dst and not revisit,'dynamic alloca unsupported');t,align=x.groups();local[dst]=(t,None,int(align));v=Val('ptr',dst,True);self.features.add('private_memory')
                    elif (x:=re.fullmatch(r'load ('+T+r'), ptr ('+V+r'), align (\d+)',body)):
                        t,p,al=x.groups();p=get('ptr',p);addrs=access(p,t,int(al))
                        if p.local:
                            v=local[p.e][1];need(v is not None,'uninitialized local load')
                        else:
                            bs=[op('select',m,a) for a in reversed(addrs)];v=self.c.val(t,bs[0] if len(bs)==1 else op('concat',*bs))
                    elif (x:=re.fullmatch(r'store ('+T+r') ('+V+r'), ptr ('+V+r'), align (\d+)',body)):
                        need(not dst,'store with result');t,a,p,al=x.groups();a=get(t,a);scalar(a);p=get('ptr',p);addrs=access(p,t,int(al))
                        if p.local:local[p.e]=(t,a,local[p.e][2])
                        else:
                            for i,ad in enumerate(addrs):m=self.c.define(MEM,op('store',m,ad,extract(a.e,8*i+7,8*i)))
                    elif (x:=re.fullmatch(r'(?:tail )?call\s+(?:fastcc\s+)?(?:noundef\s+)?('+T+r'|void)\s+@([-\w.$]+)\(([^()]*)\)(?: #\d+)?',body)):
                        t,name,aa=x.groups();av=[get(*arg(z)) for z in aa.split(',')] if aa.strip() else []
                        if name in ('llvm.lifetime.start.p0','llvm.lifetime.end.p0'):
                            need(t=='void' and len(av)==2 and av[1].local and av[1].e in local,'unsupported lifetime');k=av[1].e;lt,_,al=local[k];need(av[0].e==bv(width(lt)//8,64),'lifetime size mismatch');local[k]=(lt,None,al)
                        elif (intr:=re.fullmatch(r'llvm\.(bswap|fshl|fshr)\.(i(?:16|32|64))',name)):
                            kind,u=intr.groups();need(t==u and all(z.t==t and not z.local for z in av),'intrinsic type');w=width(t);need(len(av)==(1 if kind=='bswap' else 3),'intrinsic arity')
                            if kind=='bswap':v=self.c.val(t,op('concat',*[extract(av[0].e,i+7,i) for i in range(0,w,8)]))
                            else:
                                a,b,c=[z.e for z in av];sh=op('bvurem',c,bv(w,w));both=op('concat',a,b);sh2=ext(sh,w);expr=extract(op('bvshl' if kind=='fshl' else 'bvlshr',both,sh2),2*w-1,w) if kind=='fshl' else extract(op('bvlshr',both,sh2),w-1,0);v=self.c.val(t,expr)
                        elif name=='llvm.assume':need(t=='void' and len(av)==1 and av[0].t=='i1','invalid assume');assume(condition(av[0]))
                        else:
                            need(self.visit_limit==1,'calls in loop verifier unsupported');need(name in self.callees,'callee body unavailable:'+name);cf=self.callees[name];need(cf.internal and cf.ret==t and cf.cc==('fastcc' if re.search(r'\bcall fastcc\b',body) else 'ccc'),'callee linkage/ABI mismatch');need(all(not a.local for a in av),'local pointer passed to call');self.used.add(name);self.features.add('direct_call');ex=self.run(cf,av,m,stack+(f.name,),path);need(len(ex)==1,'multi-exit callee unsupported');path=ex[0].path;v=ex[0].value;m=ex[0].mem
                    elif (x:=re.fullmatch(r'br label (%[-\w.$]+)',body)):
                        need(not dst,'branch with result');self.features.add('cfg');pending.append((x[1],block,e,local,m,path,seen));terminated=True
                    elif (x:=re.fullmatch(r'br i1 ('+V+r'), label (%[-\w.$]+), label (%[-\w.$]+)',body)):
                        need(not dst,'branch with result');self.features.add('cfg');q=condition(get('i1',x[1]));pending.extend([(x[2],block,e,local,m,conj(path,q),seen),(x[3],block,e,local,m,conj(path,neg(q)),seen)]);terminated=True
                    elif body=='ret void' or (x:=re.fullmatch(r'ret ('+T+r') ('+V+r')',body)):
                        need(not dst,'return with result');rv=None if body=='ret void' else get(x[1],x[2]);need((rv.t if rv else 'void')==f.ret,'return type mismatch');need(rv is None or not rv.local,'return of local pointer');out.append(Exit(path,rv,m));terminated=True
                    else:raise Unsupported('unsupported instruction:'+body[:100])
                if dst:need(v is not None,'missing value');e[dst]=v
                else:need(v is None,'discarded result unsupported')
            need(terminated,'unterminated block')
        need(out,'no return');return out

def mismatch(a,b):
    # Source-defined domain must be covered by a matching target return.
    terms=[]
    for x in a:
        matches=[]
        for y in b:
            same=eq(x.mem,y.mem)
            if x.value is not None and y.value is not None:same=conj(same,eq(x.value.e,y.value.e))
            elif (x.value is None)!=(y.value is None):raise Unsupported('return shape mismatch')
            matches.append(conj(y.path,same))
        terms.append(conj(x.path,neg(disj(*matches))))
    return disj(*terms)

def prove_pair(before,after,callees_before=None,callees_after=None,extended=False):
    a,b=parse(before),parse(after);need(a.name==b.name and a.ret==b.ret and a.cc==b.cc and [t for t,_ in a.args]==[t for t,_ in b.args],'function interface changed');c=SMT();inputs=[Val(t,c.declare('arg'+str(i),typ(t))) for i,(t,_) in enumerate(a.args)];mem=c.declare('memory0',MEM);valid=c.declare('valid0',VALID)
    x,y=Engine(c,valid,callees_before,extended=extended),Engine(c,valid,callees_after,extended=extended);aa=x.run(a,inputs,mem);bb=y.run(b,inputs,mem);return c.check(mismatch(aa,bb)),sorted(x.features|y.features),sorted(x.used|y.used),c.check(disj(*[z.path for z in aa]))

def prove(query):
    ans,version=solve(query);return {'unsat':'proved','sat':'disproved'}.get(ans,'unknown'),version,ans
