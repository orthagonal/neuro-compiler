"""Try replacing fixed literals by typed input ports, accepting only fresh SMT proofs."""
import argparse,copy,json,pathlib,collections
from graphs import Graph
from mine import SHIFT
from extract import canon,digest,save
from verify import verify
from match import check_graph
P=pathlib.Path

def eligible(a,b):
    vals={int(n['attrs']['value']) for n in a['nodes'] if n['op']=='const'}
    for g in (a,b):
        for n in g['nodes']:
            if n['op'] in SHIFT:
                v=g['nodes'][n['operands'][1]]
                if v['op']=='const':vals.discard(int(v['attrs']['value']))
    return sorted(vals)
def abstract(g,values):
    check_graph(g);w=g['nodes'][g['outputs'][0]]['type']['bits'];base=len(g['inputs']);out=Graph(w,["port"+str(i) for i in range(base+len(values))]);memo={}
    for n in g['nodes']:
        op=n['op'];attrs=n['attrs'];i=n['id']
        if op=='input':j=out.inputs[attrs['position']]
        elif op=='const':
            v=int(attrs['value']);j=out.inputs[base+values.index(v)] if v in values else out.val(str(v))
        else:j=out.add(op,[memo[k] for k in n['operands']])
        memo[i]=j
    out.output=memo[g['outputs'][0]];return out.finish()
def derive(row,proof):
    a,b=row['before'],row['after'];accepted=[]
    for v in eligible(a,b):
        values=accepted+[v];g,h=abstract(a,values),abstract(b,values);r=verify(g,h,proof)
        if r['status']=='proved':accepted=values
    if not accepted:return None
    g,h=abstract(a,accepted),abstract(b,accepted);v=verify(g,h,proof)
    if v['status']!='proved':return None
    return dict(row,before=g,after=h,candidate_id=digest({'contract':'pure-total-bv-v1','before':g,'after':h}),verification=v,observations=[dict(x,bindings=x['bindings']+[str(n) for n in accepted],generalized_from=row['candidate_id'],literal_port_values=accepted) for x in row['observations']])
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('mined',type=P);p.add_argument('--out',type=P,required=True);p.add_argument('--reducing-only',action='store_true');args=p.parse_args();args.out.mkdir(parents=True,exist_ok=False);proof=args.out/'proofs';proof.mkdir();bank={};new=set();derived=0
    for line in (args.mined/'bank-candidates.jsonl').read_text().splitlines():
        row=json.loads(line);bank[row['candidate_id']]=row
    for row in list(bank.values()):
        if args.reducing_only and row['objective']['after_ops']>=row['objective']['before_ops']:continue
        d=derive(row,proof)
        if d is None:continue
        derived+=1;k=d['candidate_id']
        if k in bank:bank[k]['observations'].extend(d['observations'])
        else:bank[k]=d;new.add(k)
    # Exact candidates continue referencing proofs in the input run. Copy them so the merged bank is self-contained.
    import shutil
    for row in bank.values():
        name=row['verification']['proof_sha256']+'.smt2';dst=proof/name
        if not dst.exists():shutil.copyfile(args.mined/'proofs'/name,dst)
    for name,rows in [('bank-candidates.jsonl',bank.values()),('generalized-only.jsonl',[bank[k] for k in sorted(new)])]:
        (args.out/name).write_bytes(b''.join(canon(r)+b'\n' for r in rows))
    save(args.out/'summary.json',{'exact_candidates':len(bank)-len(new),'successful_generalizations':derived,'new_generalized_candidates':len(new),'total_candidates':len(bank),'native_labels':0})
    print((args.out/'summary.json').read_text())
if __name__=='__main__':main()
