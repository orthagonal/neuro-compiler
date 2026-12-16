"""Extract independent 2->1 local rules from already verified larger trees.
Every extracted pair is independently proved; no transformation is hand-authored.
"""
import argparse,hashlib,json,sys,collections
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from verify import solve,smt
from match import check_graph
from extract import digest
from graphs import Graph
import r2_reference as r2

def tup(t):return tuple(tup(x) if isinstance(x,list) else x for x in t)
def count(t):return 0 if t[0] in ('v','c') else 1+sum(count(x) for x in t[1:])
def aligned(a,b):
    if a==b:return
    yield a,b
    if a[0]==b[0] and a[0] not in ('v','c'):
        for x,y in zip(a[1:],b[1:]):yield from aligned(x,y)
def abstract(a,b):
    # Maximal shared nonconstant subtrees become independent input ports.
    common=set(r2.walk(a))&set(r2.walk(b));ports={}
    def rewrite(t,create):
        if t[0]=='v' or (t in common and t[0]!='c'):
            if t not in ports:
                if not create:raise ValueError('target-only port')
                ports[t]=len(ports)
            return ('v',ports[t])
        if t[0]=='c':return t
        return t[0],*(rewrite(x,create) for x in t[1:])
    return rewrite(a,True),rewrite(b,False),len(ports)
def graph(t,w,n):
    g=Graph(w,[f'arg{i}' for i in range(n)]);memo={}
    def visit(x):
        if x in memo:return memo[x]
        if x[0]=='v':v=g.inputs[x[1]]
        elif x[0]=='c':v=g.val(str(x[1]))
        else:v=g.add(x[0],[visit(y) for y in x[1:]])
        memo[x]=v;return v
    g.output=visit(t);return g.finish()
def main():
    p=argparse.ArgumentParser();p.add_argument('--bank',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False);(a.out/'proofs').mkdir();bank=json.loads(a.bank.read_text());existing={(r['width'],tup(r['src']),tup(r['dst'])) for r in bank};records={};counts=collections.Counter()
    for r in bank:
        w=r['width']
        for x,y in aligned(tup(r['src']),tup(r['dst'])):
            try:src,dst,n=abstract(x,y)
            except ValueError:continue
            if count(src)!=2 or count(dst)!=1 or not all(t[0] in ('v','c') for t in dst[1:]):continue
            k=(w,src,dst);counts['eligible']+=1
            if k in existing:counts['already_present']+=1;continue
            g,h=graph(src,w,n),graph(dst,w,n)
            try:check_graph(g);check_graph(h);q=smt(g,h)
            except ValueError:counts['unsupported']+=1;continue
            id=digest({'contract':'pure-total-bv-v1','before':g,'after':h})
            if id in records:
                records[id]['derived_from'].append(r['candidate_id']);records[id]['observations'].extend(r['observations']);continue
            ans,ver=solve(q);counts[ans]+=1
            if ans!='unsat':continue
            ph=hashlib.sha256(q.encode()).hexdigest();(a.out/'proofs'/f'{ph}.smt2').write_bytes(q.encode());records[id]=dict(candidate_id=id,before=g,after=h,verification=dict(status='proved',proof_sha256=ph,solver=ver,method='independent_local_abstraction_smt'),objective=dict(before_ops=2,after_ops=1),observations=list(r['observations']),derived_from=[r['candidate_id']],width=w,src=src,dst=dst)
    (a.out/'bank.jsonl').write_text(''.join(json.dumps(r,sort_keys=True)+'\n' for r in records.values()));(a.out/'summary.json').write_text(json.dumps(dict(counts=counts,new_patterns=len(records)),indent=2));print((a.out/'summary.json').read_text());print([(r['width'],r['src'],r['dst']) for r in records.values()])
if __name__=='__main__':main()
