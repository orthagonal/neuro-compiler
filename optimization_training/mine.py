"""Offline pass evidence -> reusable proved scalar subgraph candidates. No native IDs assigned."""
import argparse, collections, functools, json, pathlib, re, random
from graphs import Graph, GCC_OPS, LLVM_BIN
from verify import verify
from extract import canon, digest, filehash, save
P=pathlib.Path
SHIFT={'shl','lshr','ashr','rotl','rotr'}
def operand(w,s):
    if re.fullmatch(r'-?\d+',s):return ('const',w,int(s)%(1<<w))
    if re.fullmatch(r'%[-\w.$]+|[\w.]+(?:\(D\))?',s) and s not in ('undef','poison','true','false'):return ('input',w,s)
    raise ValueError('unsupported operand')
def binary(op,w,a,b):
    if op in SHIFT and (b[0]!='const' or b[2]>=w):raise ValueError('partial shift')
    return op,w,a,b

def llvm_defs(lines):
    roots={};ambiguous=set()
    for i,raw in enumerate(lines):
        s=re.sub(r',\s*!dbg\s*!\d+','',raw.strip())
        m=re.fullmatch(r'(%[-\w.$]+) = ('+'|'.join(LLVM_BIN)+r') i(32|64) ([^,]+), ([^,]+)',s)
        f=re.fullmatch(r'(%[-\w.$]+) = (?:tail )?call i(32|64) @llvm\.fsh([lr])\.i\2\(i\2 ([^,]+), i\2 ([^,]+), i\2 ([^,)]+)\)(?: #\d+)?',s)
        r=re.fullmatch(r'ret i(32|64) (\S+)',s)
        try:
            if m:
                k,op,w,a,b=m.groups();w=int(w);e=binary(op,w,operand(w,a),operand(w,b))
            elif f and f[4]==f[5]:
                k=f[1];w=int(f[2]);e=binary('rotl' if f[3]=='l' else 'rotr',w,operand(w,f[4]),operand(w,f[6]))
            elif r:k='return';e=operand(int(r[1]),r[2])
            else:continue
            if k in roots:ambiguous.add(k)
            roots[k]=(i,e)
        except ValueError:continue
    return {k:v for k,v in roots.items() if k not in ambiguous}

def gcc_defs(lines,widths):
    types={};roots={};ambiguous=set();ssa=False;ret_width=None
    if not widths:return roots
    typ=r'('+'|'.join(re.escape(k) for k in sorted(widths,key=len,reverse=True))+r')'
    for i,raw in enumerate(lines):
        s=raw.strip()
        if i==0:
            m=re.fullmatch(typ+r'\s+[-\w.$]+\s*\(([^()]*)\)',s)
            if m:
                ret_width=widths[m[1]]
                for a in m[2].split(','):
                    v=re.fullmatch(typ+r'\s+(\w+)',a.strip())
                    if v:types[v[2]]=widths[v[1]]
        m=re.fullmatch(typ+r'\s+([\w.]+);',s)
        if m:types[m[2]]=widths[m[1]]
        if re.fullmatch(r'<bb \d+>(?: \[.*\])?\s*:',s):ssa=True
        if not ssa:continue
        m=re.fullmatch(r'([\w.]+) = (.+);',s);r=re.fullmatch(r'return (\S+);',s)
        def width(k):
            k=k.removesuffix('(D)');return types.get(k,types.get(re.sub(r'_\d+$','',k)))
        def val(w,s):
            if not re.fullmatch(r'-?\d+',s) and (width(s)!=w or not re.fullmatch(r'[\w.]*_\d+(?:\(D\))?',s)):raise ValueError('not typed SSA')
            return operand(w,s)
        try:
            if m:
                k,rhs=m.groups();w=width(k)
                if w is None or not re.search(r'_\d+$',k):continue
                b=re.fullmatch(r'(\S+) (r<<|r>>|<<|>>|[+*\-&|^]) (\S+)',rhs)
                e=binary(GCC_OPS[b[2]],w,val(w,b[1]),val(w,b[3])) if b else val(w,rhs)
            elif r and ret_width:k='return';e=val(ret_width,r[1])
            else:continue
            if k in roots:ambiguous.add(k)
            roots[k]=(i,e)
        except ValueError:continue
    return {k:v for k,v in roots.items() if k not in ambiguous}

def expand(e,defs,line,depth):
    if e[0]=='input' and depth and e[2] in defs:
        i,v=defs[e[2]]
        if i<line and v[1]==e[1]:return expand(v,defs,i,depth-1)
    if len(e)==4:return e[:2]+tuple(expand(x,defs,line,depth) for x in e[2:])
    return e
def walk(e):
    yield e
    if len(e)==4:
        for x in e[2:]:yield from walk(x)
def ports(e):return list(dict.fromkeys(x for x in walk(e) if x[0]=='input'))
def size(e):return sum(1 for _ in walk(e))
def cost(e):return len({x for x in walk(e) if len(x)==4})
def evaluate(e,env):
    op,w=e[:2];mask=(1<<w)-1
    if op=='input':return env[e]
    if op=='const':return e[2]
    a,b=(evaluate(x,env) for x in e[2:])
    if op=='add':v=a+b
    elif op=='sub':v=a-b
    elif op=='mul':v=a*b
    elif op=='and':v=a&b
    elif op=='or':v=a|b
    elif op=='xor':v=a^b
    elif op=='shl':v=a<<b
    elif op=='lshr':v=a>>b
    elif op=='ashr':v=(a-(1<<w) if a>>(w-1) else a)>>b
    elif op=='rotl':v=(a<<b)|(a>>(w-b))
    elif op=='rotr':v=(a>>b)|(a<<(w-b))
    else:raise ValueError(op)
    return v&mask

def counterexample(a,b):
    # Screening only. All admitted candidates still need an UNSAT SMT proof.
    ps=ports(a);w=a[1];rng=random.Random(937)
    for t in range(12):
        env={p:(rng.getrandbits(w) if t>=4 else [0,1,(1<<w)-1,1<<(w-1)][t]) for p in ps}
        if evaluate(a,env)!=evaluate(b,env):return True
    return False

def graph_pair(a,b):
    order=ports(a)
    if a[1]!=b[1] or not set(ports(b))<=set(order):raise ValueError('unbound output ports')
    if size(a)>32 or size(b)>32:raise ValueError('region too large')
    def build(e):
        g=Graph(a[1],["port"+str(i) for i in range(len(order))]);memo={p:g.inputs[i] for i,p in enumerate(order)}
        def rec(x):
            if x in memo:return memo[x]
            k=g.val(str(x[2])) if x[0]=='const' else g.add(x[0],[rec(t) for t in x[2:]])
            memo[x]=k;return k
        g.output=rec(e);return g.finish()
    return build(a),build(b),[x[2] for x in order]
@functools.lru_cache(maxsize=4)
def file_lines(p):return p.read_text(encoding='utf-8',errors='replace').splitlines()
def span(root,ev):
    p=(root/ev['path']).resolve()
    if not p.is_relative_to(root) or filehash(p)!=ev['sha256']:raise ValueError('raw evidence hash mismatch')
    ls=file_lines(p);a,b=ev['start_line']-1,ev['end_line']
    if not 0<=a<b<=len(ls):raise ValueError('invalid evidence span')
    out=[x.rstrip() for x in ls[a:b]]
    if digest(out)!=ev['content_sha256']:raise ValueError('content hash mismatch')
    return out

def typedef_widths(raw,target):
    if not re.fullmatch(r'x86_64-.*(?:linux.*|mingw.*|windows.*)',target):return {}
    l=32 if 'mingw' in target or 'windows' in target else 64
    w={'unsigned int':32,'unsigned':32,'long long unsigned int':64,'unsigned long long':64,'unsigned long long int':64,'unsigned long':l,'long unsigned int':l,'unsigned long int':l}
    t=(raw/'gcc/preprocessed.i').read_text(errors='replace')
    for _ in range(8):
        for m in re.finditer(r'\btypedef\s+([\w ]+)\s+(\w+)\s*;',t):
            a=' '.join(m[1].split());b=m[2]
            if a in w:w[b]=w[a]
    return w

def candidates(a,b,parse,edits,limit=192):
    ad=parse(a);bd=parse(b);right=[];changed={i for h in edits for i in range(*h['before'])}
    for k,(i,e) in bd.items():
        for depth in (0,2,5):
            x=expand(e,bd,i,depth)
            if size(x)<=32:right.append((k,i,x,set(ports(x)),cost(x)))
    seen=set();attempts=0;changed_b={n for h in edits for n in range(*h['after'])}
    for k,(i,e) in ad.items():
        for depth in (0,2,5):
            x=expand(e,ad,i,depth)
            if len(x)!=4 or size(x)>32:continue
            if k in bd and x==expand(bd[k][1],bd,bd[k][0],depth):continue
            free=set(ports(x));c=cost(x)
            for j,l,y,yp,yc in sorted(right,key=lambda t:(t[0]!=k,t[4])):
                if x==y or x[1]!=y[1] or yc>c or not yp<=free:continue
                if k!=j and (i not in changed or (k in bd and bd[k][0] not in changed_b)):continue
                key=(i,l,x,y)
                if key in seen:continue
                seen.add(key);attempts+=1
                if attempts>limit:return
                yield i,l,x,y,k,j

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('trace',type=P);ap.add_argument('--out',type=P,required=True);ap.add_argument('--limit',type=int,default=96);args=ap.parse_args();raw=(args.trace/'raw').resolve();out=args.out.resolve();out.mkdir(parents=True,exist_ok=False);proof=out/'proofs';proof.mkdir()
    meta=json.loads((raw/'provenance.json').read_text());widths=typedef_widths(raw,meta['gcc']['target']);counts=collections.Counter();family=collections.Counter();bank={};cache={};ledger=[];labels=[]
    for line in (args.trace/'trace-observations.jsonl').open(encoding='utf-8'):
        r=json.loads(line);counts['observations']+=1;entry={'record_id':r['record_id'],'teacher':r['teacher'],'stage':r['stage'],'family':r['family'],'symbol':r['symbol'],'pass':r['pass'],'kind':r['kind'],'candidate_ids':[],'attempts':0,'search_limit':args.limit}
        stage=r['stage'];kind=r['kind']
        if kind!='changed':entry['status']='evidence_only:'+kind
        elif stage not in ('gimple','llvm_ir'):entry['status']='unsupported_stage:'+stage
        else:
            a,b=span(raw,r['before']),span(raw,r['after']);parse=llvm_defs if stage=='llvm_ir' else lambda lines:gcc_defs(lines,widths)
            ids=set()
            for i,j,x,y,kr,ks in candidates(a,b,parse,r['edits'] or [],args.limit):
                try:g,h,bindings=graph_pair(x,y)
                except ValueError:continue
                key=digest({'contract':'pure-total-bv-v1','before':g,'after':h})
                if g==h:continue
                entry['attempts']+=1
                if key not in cache:
                    if counterexample(x,y):cache[key]=dict(status='screened_counterexample',method='concrete-bv-evaluation',proof_sha256=None);counts['screened_counterexamples']+=1
                    else:cache[key]=verify(g,h,proof);counts['unique_proof_attempts']+=1;counts['proof:'+cache[key]['status']]+=1
                v=cache[key]
                if v['status']!='proved':continue
                if key not in bank:
                    bank[key]=dict(schema_version='3.0',candidate_id=key,before=g,after=h,verification=v,guards=['same bit width','all input ports defined and stable','exact typed pure graph match','constant in-range shifts','replace root uses only; preserve effects and live interior definitions'],objective={'before_ops':cost(x),'after_ops':cost(y),'runtime_ns':None,'machine_bytes':None},native_bank_id=None,native_manifest_sha256=None,observations=[])
                if key not in ids:
                    ids.add(key);evidence=dict(record_id=r['record_id'],teacher=r['teacher'],stage=stage,symbol=r['symbol'],before_line=r['before']['start_line']+i,after_line=r['after']['start_line']+j,before_root=kr,after_root=ks,bindings=bindings,alignment='same_name' if kr==ks else 'equivalence_search',split_group=r['split_group'])
                    bank[key]['observations'].append(evidence)
                    labels.append(dict(candidate_id=key,teacher_locator={'root':kr,'line':evidence['before_line'],'ports':bindings},teacher_selector=key,native_locator=None,native_selector=None,native_bank_id=None,record_id=r['record_id'],split_group=r['split_group'],target_kind='teacher_candidate_only'))
            entry['candidate_ids']=sorted(ids);entry['status']='proved_local_candidate' if ids else 'no_proved_local_candidate'
        counts[entry['status']]+=1;family[r['family']+':'+entry['status']]+=1;ledger.append(entry)
    for name,rows in [('bank-candidates.jsonl',bank.values()),('teacher-labels.jsonl',labels),('coverage-ledger.jsonl',ledger),('proof-results.jsonl',[dict(candidate_id=k,**v) for k,v in cache.items()])]:
        with (out/name).open('wb') as f:
            for row in rows:f.write(canon(row)+b'\n')
    counts['bank_candidates']=len(bank);counts['reducing_candidates']=sum(x['objective']['after_ops']<x['objective']['before_ops'] for x in bank.values());counts['teacher_labels']=len(labels);counts['native_labels']=0
    save(out/'summary.json',{'counts':counts,'families':family,'source_trace_sha256':filehash(args.trace/'trace-observations.jsonl'),'scope':'bounded scalar subgraph miner; no native replay or backend proof; no measured benefit'});print(json.dumps(counts,indent=2))
if __name__=='__main__':main()
