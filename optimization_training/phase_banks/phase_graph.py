"""Offline canonical source graph adapters, not a production optimization pass.
No target graph, teacher name, recipe ID or proof hash is an input feature.
Symbolic templates retain unknown attributes explicitly; no invented ABI binding.
"""
import re,json,hashlib
from collections import defaultdict
class Deferred(ValueError): pass
def require(ok,why):
    if not ok: raise Deferred(why)
def canonical(x): return json.dumps(x,sort_keys=True,separators=(',',':'))
class Graph:
    def __init__(self,abi='unknown',substage='unknown'):
        self.nodes=[];self.edges=[];self.abi=abi;self.substage=substage
    def node(self,op,width=0,**attrs):
        i=len(self.nodes);self.nodes.append(dict(op=op,width=int(width),attrs=attrs));return i
    def edge(self,a,b,kind='operand',port=0): self.edges.append([a,b,kind,port])
    def finish(self,anchor):
        require(0<=anchor<len(self.nodes)<=96,'graph size or anchor outside supported window')
        require(all(0<=a<len(self.nodes) and 0<=b<len(self.nodes) for a,b,*_ in self.edges),'dangling graph edge')
        return dict(nodes=self.nodes,edges=sorted(self.edges),anchor=anchor,abi=self.abi,substage=self.substage)

def expression(tree,w,abi='unknown'):
    g=Graph(abi); leaves={}
    def walk(t):
        require(isinstance(t,list) and len(t)>1,'unsupported expression')
        op=t[0]
        if op in ('v','c'):
            k=(op,t[1]);
            if k not in leaves:leaves[k]=g.node('input' if op=='v' else 'const',w,**({'port':int(t[1])} if op=='v' else {'value':int(t[1])&((1<<w)-1)}))
            return leaves[k]
        a=[walk(x) for x in t[1:]];n=g.node(op,w)
        for j,x in enumerate(a):g.edge(x,n,port=j)
        return n
    return g.finish(walk(tree))
def scalar(x):
    require(x['encoding']=='scalar-bv-v1' and len(x['outputs'])==1 and not x['effects'] and not x['constraints'],'non-pure scalar graph')
    g=Graph();mapping={}
    for n in x['nodes']:
        a=n['attrs'].copy(); w=n['type']['bits'];require(n['type']['kind']=='bitvector','non-bitvector scalar')
        if 'value' in a:a['value']=int(a['value'])&((1<<w)-1)
        if 'position' in a:a['port']=a.pop('position')
        mapping[n['id']]=g.node(n['op'],w,**a)
    for n in x['nodes']:
        for j,p in enumerate(n['operands']):g.edge(mapping[p],mapping[n['id']],port=j)
    return g.finish(mapping[x['outputs'][0]])
def branch(cond):
    g=Graph();c=g.node('const',1,value=cond) if cond in (0,1) else g.node('input',1,port=0);a=g.node('br_cond');g.edge(c,a);t=g.node('block');f=g.node('block');g.edge(a,t,'cfg',0);g.edge(a,f,'cfg',1);return g.finish(a)

# K5 numeric graph opcodes from native_e8/banks.c (not B3 SSA IDs).
KOPS=['pad','input','const','add','sub','mul','and','or','xor','shl','lshr','ashr']
def k5_root(kind,lit,same,w):
    g=Graph();seen={};ports=0
    def walk(p):
        nonlocal ports
        k=int(kind[p]);require(k!=0,'root pattern missing operand')
        s=int(same[p]);
        if s>=0 and s!=p:
            require(s in seen,'unsupported forward equality in K5 tree');return seen[s]
        if k in (-1,-2,1,2):
            if k in (-1,1):i=g.node('input',w,port=ports,symbolic=(k==-1));ports+=1
            elif k==-2:i=g.node('const',w,unknown_value=True)
            else:i=g.node('const',w,value=int(lit[p])&((1<<w)-1))
        else:
            require(3<=k<12 and 2*p+2<31,'unsupported K5 tree node');a=walk(2*p+1);b=walk(2*p+2);i=g.node(KOPS[k],w);g.edge(a,i,port=0);g.edge(b,i,port=1)
        seen[p]=i;return i
    return g.finish(walk(0))
def k5_region(op,ref,fixed,val,out,w):
    g=Graph();m={};port=0
    for i,k in enumerate(op):
        k=int(k)
        if k==0:continue
        require(1<=k<12,'unsupported K5 region operation')
        a={'output':bool(out[i])}
        if k==1:a['port']=port;port+=1
        elif k==2:a.update({'value':int(val[i])&((1<<w)-1)} if fixed[i] else {'unknown_value':True})
        m[i]=g.node(KOPS[k],w,**a)
    for i,j in m.items():
        if op[i]>=3:
            for port,r in enumerate(ref[i]):require(int(r) in m and int(r)<i,'unsupported K5 region reference');g.edge(m[int(r)],j,port=port)
    anchor=g.node('region');
    for i,j in m.items():
        if out[i]:g.edge(j,anchor,'output')
    require(any(out[i] for i in m),'region has no output');return g.finish(anchor)

REG=r'(?:%v?\d+(?:\.sub_\d+bit)?(?::(?:gr\d+|vr\d+|#))?|\$[a-zA-Z][a-zA-Z0-9]*)'
RR=re.compile(REG)
def regname(x):return x.split(':')[0].split('.sub_')[0]
def regwidth(x):
    m=re.search(r'(?:gr|vr|sub_)(\d+)',x)
    if m:return int(m[1])
    x=regname(x)
    if x.startswith('$xmm'):return 128
    if x.startswith('$e') and x!='$eflags':return 32
    if re.fullmatch(r'\$r\d+d',x):return 32
    if x.startswith('$r') and x!='$rip':return 64
    return 0
def home(x):
    x=regname(x).lstrip('$');m=re.fullmatch(r'r(\d+)(?:d|w|b)?',x)
    if m:return 'r'+m[1]
    for a,b in [('rax','eax'),('rbx','ebx'),('rcx','ecx'),('rdx','edx'),('rsi','esi'),('rdi','edi'),('rsp','esp'),('rbp','ebp')]:
        if x in (a,b):return a
    return x

def machine(lines,abi='sysv',substage='unknown',symbolic=False):
    """Single-block explicit register graph with RAW/WAR/WAW, order, conservative memory dependencies.
    Incomplete frame/CFG/implicit semantics are deliberately deferred. For scheduling templates
    widths and immediate placeholders remain unknown. Register interval hulls are observations,
    not legal allocator interference proofs.
    """
    g=Graph(abi,substage);inst=[];regs={};lastwrite={};reads=defaultdict(list);uses=defaultdict(list);mem=None;blocks=0
    def rg(token):
        k=regname(token); physical=k.startswith('$'); k=home(k) if physical else k
        if k not in regs:
            a={'physical':physical};a.update({'home':k} if physical else {'port':sum(not g.nodes[i]['attrs']['physical'] for i in regs.values())});regs[k]=g.node('register',regwidth(token),**a)
        return k,regs[k]
    for line in lines:
        s=line.strip();s=re.split(r',?\s*debug-location !\d+|\s+::\s+|;',s,maxsplit=1)[0].strip()
        if not s or s.startswith(('# Machine','# End','mode:','Function Live Ins:','liveins:')):continue
        if re.fullmatch(r'bb\.\d+(?:\s*\([^)]*\))?:',s):blocks+=1;require(blocks<=1,'multi-block MIR requires CFG/liveness adapter');continue
        require(not s.startswith(('Frame Objects:','fi#','successors:')) and not re.search(r'%stack|%fixed-stack|%bb\.|\b(?:volatile|atomic|CALL|JMP|JCC|PHI)\w*',s),'frame/control/call/volatile context')
        # Liveness annotations are not executable; tied and implicit operand flags remain.
        s=re.sub(r'\b(?:killed|dead|renamable)\s+','',s)
        d,sep,rhs=s.partition(' = '); dst=d if sep else '';rhs=rhs if sep else d
        m=re.match(r'([A-Z][A-Za-z0-9_]*)(?:\s+(.*))?$',rhs);require(m is not None,'unsupported MIR instruction syntax: '+s[:80]);op=m[1];args=m[2] or ''
        require(not dst or RR.fullmatch(dst),'unsupported multiple/qualified def')
        width=regwidth(dst) or (int(q[1]) if (q:=re.search(r'(8|16|32|64|128)',op)) else 0)
        n=g.node(op,width,flags=('implicit-def' in args),tied=('tied-def' in args),memory=op.endswith(('rm','mr','mi','m')))
        if inst:g.edge(inst[-1],n,'order')
        inst.append(n); pos=len(inst)-1
        writes=[]; rr=[]
        if dst:writes.append(dst)
        # Match register and immediate operands, retaining order and operand roles.
        for j,t in enumerate(re.split(r',\s*(?![^()]*\))',args) if args else []):
            match=RR.search(t)
            if match:
                token=match[0];k,v=rg(token)
                if 'implicit-def' in t:writes.append(token);continue
                rr.append(k);g.edge(v,n,'read',j);uses[k].append(pos)
                if k in lastwrite:g.edge(lastwrite[k],n,'raw',j)
                reads[k].append(n)
            else:
                t=t.strip()
                if re.fullmatch(r'-?\d+',t):v=g.node('const',0,value=int(t)&((1<<64)-1));g.edge(v,n,port=j)
                elif t=='#' and symbolic:v=g.node('const',0,unknown_value=True);g.edge(v,n,port=j)
                elif t:raise Deferred('unsupported machine operand: '+t[:60])
        for token in writes:
            k,v=rg(token);g.edge(n,v,'write');uses[k].append(pos)
            if k in lastwrite:g.edge(lastwrite[k],n,'waw')
            for a in reads[k]:
                if a!=n:g.edge(a,n,'war')
            reads[k]=[];lastwrite[k]=n
        if g.nodes[n]['attrs']['memory']:
            if mem is not None:g.edge(mem,n,'memory_order')
            mem=n
    require(inst,'no executable instructions')
    for k,v in regs.items():
        if uses[k]:g.nodes[v]['attrs'].update(first=min(uses[k]),last=max(uses[k]))
    # Conservative overlap graph on virtual-register interval hulls.
    vs=[(k,v) for k,v in regs.items() if not g.nodes[v]['attrs']['physical'] and uses[k]]
    for i,(k,v) in enumerate(vs):
        for l,u in vs[i+1:]:
            if max(min(uses[k]),min(uses[l]))<=min(max(uses[k]),max(uses[l])):g.edge(v,u,'interval_overlap')
    a=g.node('region');g.edge(inst[0],a,'entry');g.edge(inst[-1],a,'exit');return g.finish(a)

def ir_source(src,abi='sysv'):
    """Restricted single-block LLVM IR; exact pointer/ABI guards live in original recipe."""
    require(isinstance(src,dict) and len(src['blocks'])==1,'multi-block or unparsed SSA snapshot')
    g=Graph(abi); values={};last=None;mem=None
    for i,t in enumerate(src['signature']['args']):
        w=64 if t=='ptr' else int(t[1:]) if re.fullmatch('i\d+',t) else 0;require(w,'unsupported arg type');values[f'%a{i}']=g.node('input',w,port=i,pointer=t=='ptr')
    for line in src['blocks'][0][1]:
        dst,sep,body=line.partition(' = '); body=body if sep else dst;dst=dst if sep else None
        body=re.sub(r'^(tail |musttail )','',body);op=body.split()[0];require(op in ('add','sub','mul','and','or','xor','shl','lshr','ashr','load','store','ret','call','getelementptr','icmp','trunc','zext','sext','alloca','bitcast'),'unsupported SSA snapshot operation '+op)
        if op=='call':
            m=re.search(r'@(llvm\.(?:bswap|fshl|fshr)\.i\d+)\b',body);require(m is not None,'non-intrinsic call');op=m[1].split('.')[1]
        require(not re.search(r'\b(?:volatile|atomic|nuw|nsw|exact|inbounds)\b',body),'conditional IR flags need additional adapter')
        types=re.findall(r'\bi(\d+)\b',body);w=int(types[0]) if types else 64 if 'ptr' in body else 0
        n=g.node(op,w,pointer='ptr' in body)
        if last is not None:g.edge(last,n,'order')
        last=n
        for j,t in enumerate(re.findall(r'%[-\w.$]+|(?<![\w.%])[-]?\d+\b',body)):
            if t.startswith('%'):require(t in values,'unresolved SSA operand');v=values[t]
            else:v=g.node('const',w,value=int(t)&((1<<max(w,1))-1))
            g.edge(v,n,port=j)
        if op in ('load','store'):
            if mem is not None:g.edge(mem,n,'memory_order')
            mem=n
        if dst:values[dst]=n
    require(last is not None,'empty IR');a=g.node('region');g.edge(last,a,'exit');return g.finish(a)
