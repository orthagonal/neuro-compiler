"""Offline expansion of the R2 locator/selector. No production model or native bank changes."""
import argparse,collections,hashlib,json,sys,zipfile,time
from pathlib import Path
import numpy as np
import torch
from torch import nn
import r2_reference as r2
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from verify import solve,smt
from match import check_graph
from extract import digest

def rotate_expand(t,w):
    if t[0] in ('v','c'):return t
    o,a,b=t[0],rotate_expand(t[1],w),rotate_expand(t[2],w)
    if o not in ('rotl','rotr'):return o,a,b
    assert b[0]=='c' and 0<=b[1]<w
    k=b[1] if o=='rotl' else (-b[1])%w
    return a if not k else ('or',('shl',a,('c',k)),('lshr',a,('c',w-k)))

def query_tree(a,b,w,n):
    ops={'add':'bvadd','sub':'bvsub','mul':'bvmul','and':'bvand','or':'bvor','xor':'bvxor','shl':'bvshl','lshr':'bvlshr','ashr':'bvashr'}
    def ex(t):
        if t[0]=='v':return 'x'+str(t[1])
        if t[0]=='c':return f'(_ bv{t[1]%(1<<w)} {w})'
        return f'({ops[t[0]]} {ex(t[1])} {ex(t[2])})'
    return '(set-logic QF_BV)\n(set-option :timeout 5000)\n'+''.join(f'(declare-fun x{i} () (_ BitVec {w}))\n' for i in range(n))+f'(assert (not (= {ex(a)} {ex(b)})))\n(check-sat)\n'

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--mined',type=Path,required=True);p.add_argument('--trace',type=Path,required=True);p.add_argument('--r2',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--extra',type=Path,help='Independently mined local candidate JSONL');a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False);t0=time.perf_counter();torch.manual_seed(72);torch.set_num_threads(2)
    old=torch.load(a.r2,map_location='cpu',weights_only=True);oldids=old['selector_index_to_candidate_id'];z=zipfile.ZipFile(a.mined);rows=[json.loads(s) for s in z.read('bank/bank-candidates.jsonl').splitlines()];rows+=list(map(json.loads,a.extra.open())) if a.extra else [];lookup={r['candidate_id']:r for r in rows};assert len(lookup)==len(rows) and set(oldids)<=set(lookup)
    ids=oldids+sorted(set(lookup)-set(oldids));bank=[];reject={};proofdir=a.out/'proofs';proofdir.mkdir();cache={}
    def prove(q):
        h=hashlib.sha256(q.encode()).hexdigest()
        if h not in cache:
            ans,ver=solve(q);cache[h]=ans;(proofdir/(h+'.smt2')).write_bytes(q.encode())
        return cache[h],h
    for id in ids:
        r=lookup[id];g,h=r['before'],r['after'];check_graph(g);check_graph(h);assert digest({'contract':'pure-total-bv-v1','before':g,'after':h})==id
        q=smt(g,h);assert hashlib.sha256(q.encode()).hexdigest()==r['verification']['proof_sha256'];ans,orig_proof=prove(q)
        if ans!='unsat':reject[id]='original_'+ans;continue
        w=g['nodes'][g['outputs'][0]]['type']['bits'];assert all(n['type']['bits']==w for x in (g,h) for n in x['nodes'])
        src=rotate_expand(r2.graph(g,g['outputs'][0]),w);dst=rotate_expand(r2.graph(h,h['outputs'][0]),w)
        ans,expanded_proof=prove(query_tree(src,dst,w,len(g['inputs'])))
        if ans!='unsat':reject[id]='expanded_'+ans;continue
        bank.append(dict(r,experiment_index=len(bank),width=w,src=src,dst=dst,expanded_proof_sha256=expanded_proof,reducing=r['objective']['before_ops']>r['objective']['after_ops']))
    assert [b['candidate_id'] for b in bank[:len(oldids)]]==oldids,'old research IDs changed';K=len(bank);print('bank',K,'reject',len(reject),flush=True)
    # Exact structural labels with all equivalent IDs. Each original candidate contributes a balanced example.
    teacher=r2.collect_teacher(bank);print('teacher roots',len(teacher),flush=True)
    before,mb=r2.native(zipfile.ZipFile(a.trace),'before',bank);after,ma=r2.native(zipfile.ZipFile(a.trace),'after',bank)
    enc=nn.Sequential(nn.Linear(3350,128),nn.LayerNorm(128),nn.GELU(),nn.Linear(128,128),nn.GELU());enc.load_state_dict(old['frozen_k5_trunk']);enc.eval()
    ds={k:r2.tensors(v,K,enc) for k,v in [('teacher',teacher),('native_before',before),('native_after',after)]}
    l=nn.Linear(128,1);l.load_state_dict(old['locator_head']);s=nn.Linear(128,K)
    with torch.no_grad():s.weight[:len(oldids)].copy_(old['selector_head']['weight']);s.bias[:len(oldids)].copy_(old['selector_head']['bias'])
    # Compare against exact old checkpoint with old IDs (new outputs disabled for baseline).
    class OldSelector(nn.Module):
        def forward(self,h):
            scores=nn.functional.linear(h,old['selector_head']['weight'],old['selector_head']['bias']);return torch.cat([scores,torch.full((len(h),K-len(oldids)),-1e9)],1)
    initial={k:r2.metrics(l,OldSelector(),v) for k,v in ds.items()};h,y,w=ds['teacher'];pos=y.any(1);reducing=torch.tensor([e['reducing'] for e in bank]);costpos=(y&reducing).any(1)
    # Train locator on every proved structural opportunity. Train selector on all valid IDs,
    # using a soft target distribution rather than conflicting single-class labels.
    target=y[pos].float();target=target/target.sum(1,keepdim=True);opt=torch.optim.AdamW([*l.parameters(),*s.parameters()],lr=.008,weight_decay=.002)
    for step in range(450):
        opt.zero_grad();ll=nn.functional.binary_cross_entropy_with_logits(l(h).flatten(),pos.float(),reduction='none');ww=w*torch.where(pos,1./pos.sum(),1./(~pos).sum().clamp_min(1));loss=(ll*ww).sum()/ww.sum();ce=-(target*nn.functional.log_softmax(s(h[pos]),dim=1)).sum(1);loss=loss+(ce*w[pos]).sum()/w[pos].sum();loss.backward();opt.step()
    trained={k:r2.metrics(l,s,v) for k,v in ds.items()}
    def detail(data):
        h,y,_=data;pred=s(h).argmax(1);lp=l(h).flatten()>0;valid=y[torch.arange(len(y)),pred];red=y&reducing;rp=red.any(1);top=s(h).topk(min(8,K),dim=1).indices;return dict(reducing_roots=int(rp.sum()),selected_reducing=int((lp&valid&reducing[pred]).sum()),reducing_top8=int(red.gather(1,top).any(1).sum()),candidate_ids_seen=int(y.any(0).sum()))
    details={k:detail(v) for k,v in ds.items()}
    # Keep exact R2 assets untouched, and use append-only research IDs. Not a native export.
    model={'frozen_k5_trunk':enc.state_dict(),'locator_head':l.state_dict(),'selector_head':s.state_dict(),'selector_index_to_candidate_id':[r['candidate_id'] for r in bank]}
    torch.save(model,a.out/'all-scalar-two-network-research.pt');(a.out/'research-bank.json').write_text(json.dumps(bank,indent=2));(a.out/'native-matches.json').write_text(json.dumps({'before':[m for m in mb if m['matches']],'after':[m for m in ma if m['matches']]},indent=2))
    report=dict(scope='offline scalar training; rotate expansions separately SMT-proved; archived native structural evaluation only; same library, no independent holdout; no native transaction or speed claim',bank=len(bank),reducing=sum(e['reducing'] for e in bank),neutral=sum(not e['reducing'] for e in bank),rejected=reject,proof_queries=len(cache),teacher_roots=len(teacher),old_research_ids_preserved=len(oldids),initial=initial,trained=trained,details=details,seconds=time.perf_counter()-t0)
    (a.out/'report.json').write_text(json.dumps(report,indent=2));print(json.dumps(report,indent=2))
if __name__=='__main__':main()
