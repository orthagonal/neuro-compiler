"""Offline teacher-derived literal-branch proposal and native CFG reachability audit.
This tool never mutates SSA or a production compiler. One CFG branch in each of
our two research networks. Conditions are normalized only for representation;
semantic proof and dependency checks are separate from the neural proposal.
"""
import argparse,collections,hashlib,json,re,sys,zipfile
from pathlib import Path
import numpy as np
import torch
from torch import nn
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from cfg_trace_verify import verify as verify_cfg
from extract import digest
from verify import solve

def need(x,msg):
    if not x:raise ValueError(msg)
def sha(x):return hashlib.sha256(x).hexdigest()
def feature(c):return [float(c==0),float(c==1),float(c is None)]
def reach(entry,edges):
    done=set();todo=[entry]
    while todo:
        b=todo.pop()
        if b in done:continue
        need(b in edges,'edge to missing block');done.add(b);todo.extend(edges[b])
    return done

def extract(trace,proofs):
    raw=trace/'raw';bank={};rows=[];certs=[]
    def span(ev):
        p=(raw/ev['path']).resolve();need(p.is_relative_to(raw.resolve()),'path traversal');data=p.read_bytes();need(sha(data)==ev['sha256'],'raw sha mismatch');ls=[s.rstrip() for s in data.decode('utf-8',errors='replace').splitlines()[ev['start_line']-1:ev['end_line']]];need(digest(ls)==ev['content_sha256'],'span mismatch');return ls
    for line in (proofs/'structural-ledger.jsonl').open():
        row=json.loads(line);h=row['proof_sha256'];cert=json.loads((proofs/'structural-proofs'/f'{h}.json').read_text());need(digest(cert)==h,'certificate hash mismatch')
        if not cert['certificate']['literal_branches']:continue
        rec=verify_cfg(span(cert['before']),span(cert['after']));need(digest(rec)==digest(cert['certificate']),'certificate replay mismatch')
        # Only removed literal decisions, not unchanged branches on both sides.
        if any(x[0]==1 for x in rec['literal_branches']):continue
        for side,site,pred,take in rec['literal_branches']:
            if side!=0:continue
            c=int(take);recipe={'encoding':'literal-branch-v1','source':{'kind':'conditional_branch','condition':c},'target':{'kind':'unconditional_branch','target_port':0 if c else 1},'guards':['same live branch, typed nonpoison literal condition','first target is nonzero edge, second target zero edge','valid CFG and PHI dependencies']};id=digest(recipe)
            # General local edge semantics proof; independent of the GIMPLE function body.
            q=f'(set-logic QF_BV)\n(declare-fun true_edge () (_ BitVec 64))\n(declare-fun false_edge () (_ BitVec 64))\n(assert (not (= (ite (= (_ bv{c} 1) (_ bv1 1)) true_edge false_edge) {"true_edge" if c else "false_edge"})))\n(check-sat)\n';need(solve(q)[0]=='unsat','local edge proof')
            v=bank.setdefault(c,dict(candidate_id=id,recipe=recipe,proof=q,proof_sha256=sha(q.encode()),observations=[]));v['observations'].append(dict(record_id=row['record_id'],symbol=row['symbol'],source_site=site,predicate=pred,certificate=h));rows.append((c,row['symbol']));certs.append(h)
        for i,j,kind,s in rec['matched_pairs']:
            if kind=='if':rows.append((None,row['symbol']))
    need(set(bank)=={0,1},'both branch outcomes required');return [bank[k] for k in (0,1)],rows,certs

def native(z,stage,loc,sel,bank):
    p='optimizer_trace/unit0_'+stage+'_';read=lambda k,t='<i8':np.frombuffer(z.read(p+k),t);r=read('rows.i64').reshape(-1,7);a=read('args.i64').reshape(-1,32);l=read('live.u8','u1');t=read('targets.i64').reshape(-1,2);b=read('blocks.i64').reshape(-1,4);mem=read('mem.i64');call=read('call.i64');counts=read('counts.i64');phi=read('phi.i64').reshape(-1,3)[:counts[4]];order=read('order.i64');n=int(counts[0]);N=int(counts[2]);rank={int(v):i for i,v in enumerate(list(range(int(counts[1])))+list(order[:counts[3]]))};need(len(rank)==n,'bad native order')
    def raw_condition(i):
        if not(0<=i<n and l[i] and int(r[i,1]) in (2,3,4,5,6,7,8,9) and mem[i]==-1 and call[i]==-1 and np.all(t[i]==-1)):return None
        op,ty=int(r[i,0]),int(r[i,1]);w=8<<((ty-2)//2)
        if op==3 and np.all(a[i]==-1):return int(r[i,5])%(1<<w),w,[i]
        if op==32 and a[i,0]>=0 and np.all(a[i,1:]==-1):
            j=int(a[i,0]);v=raw_condition_const(j)
            if v is None or r[j,3]!=r[i,3] or r[j,2]!=r[i,2] or rank[j]>=rank[i]:return None
            return int(v[0]==0),w,[j,i]
        return None
    def raw_condition_const(i):
        if 0<=i<n and l[i] and r[i,0]==3:return raw_condition(i)
        return None
    # CPU only: exact native feature/guard audit. No change to the archived tensors.
    proposals=[];all_branches=0;positive=0;falsepos=0
    for i in range(n):
        if not l[i] or r[i,0]!=41:continue
        all_branches+=1;j=int(a[i,0]);v=raw_condition(j);c=None
        if v is not None and np.all(a[i,1:]==-1) and r[j,3]==r[i,3] and r[j,2]==r[i,2] and rank[j]<rank[i] and v[0] in (0,1):c=v[0];positive+=1
        x=torch.tensor(feature(c),dtype=torch.float32);proposal=bool(loc(x).item()>0);choice=int(sel(x).argmax().item())
        if proposal and c!=choice:falsepos+=1;continue
        if not proposal or c is None:continue
        # Independently prove the normalized branch value from its exact native row contract.
        if len(v[2])==2:
            k=v[2][0];literal,ww,_=raw_condition_const(k);expr=f'(ite (= (_ bv{literal} {ww}) (_ bv0 {ww})) (_ bv1 1) (_ bv0 1))'
        else:expr=f'(_ bv{c} 1)'
        q=f'(set-logic QF_BV)\n(assert (not (= {expr} (_ bv{choice} 1))))\n(check-sat)\n';need(solve(q)[0]=='unsat','native condition proof failed')
        f,bl=int(r[i,3]),int(r[i,2]);ports=list(map(int,t[i]));need(all(0<=k<N and b[k,0]==f for k in ports) and ports[0]!=ports[1],'invalid branch targets')
        proposals.append(dict(function_id=f,branch_row=i,block=bl,condition_rows=v[2],condition_value=c,selector_candidate_id=bank[choice]['candidate_id'],keep_target=ports[bank[choice]['recipe']['target']['target_port']],drop_target=ports[1-bank[choice]['recipe']['target']['target_port']],condition_proof=q))
    # Audit each accepted proposal independently. This is not a native edit transaction.
    audits=[]
    for p in proposals:
        fn=p['function_id'];rs={i for i in range(n) if l[i] and r[i,3]==fn};bs={int(r[i,2]) for i in rs};entries=[i for i in bs if b[i,2]]
        if len(entries)!=1:continue
        term=collections.defaultdict(list)
        for i in rs:
            if r[i,0] in (40,41,42,82):term[int(r[i,2])].append(i)
        if set(term)!=bs or any(len(v)!=1 for v in term.values()):continue
        edges={bl:tuple(int(k) for k in t[v[0]] if k>=0) for bl,v in term.items()}
        if any(q not in bs for v in edges.values() for q in v):continue
        if any(len(edges[bl])!=({40:1,41:2,42:0,82:0}[int(r[v[0],0])]) for bl,v in term.items()):continue
        old=reach(entries[0],edges);new_edges=dict(edges);new_edges[p['block']]=(p['keep_target'],);new=reach(entries[0],new_edges);dead=old-new;deadrows={i for i in rs if int(r[i,2]) in dead};kept=rs-deadrows
        direct=[(int(i),int(j)) for i in kept for j in (*a[i],mem[i]) if j in deadrows]
        drop_phi=[];phi_conflicts=[]
        for k,(x,pred,v) in enumerate(phi):
            x,pred,v=map(int,(x,pred,v))
            if x not in rs:continue
            if x in deadrows or pred in dead or (pred==p['block'] and r[x,2]==p['drop_target']):drop_phi.append(k)
            elif v in deadrows:phi_conflicts.append((x,pred,v))
        audits.append(dict(**p,old_reachable_blocks=len(old),new_reachable_blocks=len(new),newly_unreachable_blocks=len(dead),newly_unreachable_rows=len(deadrows),newly_unreachable_calls=sum(int(r[i,0]) in (39,62,64) for i in deadrows),phi_records_to_remove=len(drop_phi),direct_live_use_conflicts=direct,phi_live_use_conflicts=phi_conflicts,dead_blocks=sorted(dead),dead_rows=sorted(deadrows),phi_record_indices=drop_phi,scope='reachability and explicit live use audit, independent proposal; native edges/PHI compaction, dominance and backend requalification still required'))
    return dict(branches=all_branches,constant_roots=positive,certified_proposals=len(proposals),wrong_or_unsupported_proposals=falsepos,audits=audits)

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--teacher-trace',type=Path,required=True);p.add_argument('--proofs',type=Path,required=True);p.add_argument('--native-trace',type=Path,required=True);p.add_argument('--scalar',type=Path,required=True);p.add_argument('--r3',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False);torch.manual_seed(73);torch.set_num_threads(1)
    bank,rows,certs=extract(a.teacher_trace,a.proofs);x=torch.tensor([feature(c) for c,_ in rows]);y=torch.tensor([-1 if c is None else c for c,_ in rows]);pos=y>=0;need(pos.any() and (~pos).any(),'positive and negative examples required');loc=nn.Linear(3,1);sel=nn.Linear(3,2);opt=torch.optim.AdamW([*loc.parameters(),*sel.parameters()],lr=.03)
    for i in range(300):
        opt.zero_grad();loss=nn.functional.softplus(-loc(x[pos])).mean()+nn.functional.softplus(loc(x[~pos])).mean()+nn.functional.cross_entropy(sel(x[pos]),y[pos]);loss.backward();opt.step()
    z=zipfile.ZipFile(a.native_trace);result={stage:native(z,stage,loc,sel,bank) for stage in ('before','after')};report=dict(scope='offline neural proposal + native archived reachability audit; no SSA or production mutation; no binary performance claim',teacher_certificates=len(set(certs)),teacher_examples=len(rows),teacher_positive=int(pos.sum()),teacher_negative=int((~pos).sum()),teacher_locator_correct=int(((loc(x).flatten()>0)==pos).sum()),teacher_selector_correct=int((sel(x[pos]).argmax(1)==y[pos]).sum()),native=result)
    old=torch.load(a.r3,map_location='cpu',weights_only=True);scalar=torch.load(a.scalar,map_location='cpu',weights_only=True);old['scalar_r2']=scalar;old['locator_cfg']=loc.state_dict();old['selector_cfg']=sel.state_dict();old['cfg_id_order']=[x['candidate_id'] for x in bank];old['architecture']='Research locator and selector with phase-specific scalar, backend and CFG branches; separate deterministic verified lookup/transaction gate; no production export'
    torch.save(old,a.out/'all-phase-two-network-research.pt');(a.out/'cfg-bank.json').write_text(json.dumps(bank,indent=2));(a.out/'report.json').write_text(json.dumps(report,indent=2));print(json.dumps({**{k:v for k,v in report.items() if k!='native'},'native':{k:{**{n:m for n,m in v.items() if n!='audits'},'largest':[{n:m for n,m in r.items() if n not in ('dead_rows','dead_blocks','phi_record_indices','condition_proof')} for r in sorted(v['audits'],key=lambda x:-x['newly_unreachable_rows'])[:3]]} for k,v in result.items()}},indent=2))
if __name__=='__main__':main()
