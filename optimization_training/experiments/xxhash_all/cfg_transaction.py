"""CPU-only replay of a learned, proved CFG proposal on a copied native SSA packet.
Reconstruct edges from archived live terminators and check original edge count.
No claim about missing active/rep buffers or native GPU commit ABI.
"""
import argparse,collections,json,zipfile,sys
from pathlib import Path
import numpy as np
from cfg_research import reach,need,sha
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from verify import solve

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--trace',type=Path,required=True);p.add_argument('--cfg-report',type=Path,required=True);p.add_argument('--bank',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False)
    bank={e['candidate_id']:e for e in json.loads(a.bank.read_text())};report=json.loads(a.cfg_report.read_text());plan=max(report['native']['after']['audits'],key=lambda e:e['newly_unreachable_rows']);e=bank[plan['selector_candidate_id']];need(sha(e['proof'].encode())==e['proof_sha256'] and solve(e['proof'])[0]=='unsat','invalid table proof')
    z=zipfile.ZipFile(a.trace);prefix='optimizer_trace/unit0_after_';read=lambda k,t='<i8':np.frombuffer(z.read(prefix+k),t).copy();r=read('rows.i64').reshape(-1,7);args=read('args.i64').reshape(-1,32);live=read('live.u8','u1');target=read('targets.i64').reshape(-1,2);blocks=read('blocks.i64').reshape(-1,4);mem=read('mem.i64');call=read('call.i64');counts=read('counts.i64');phi=read('phi.i64').reshape(-1,3);order=read('order.i64');n=int(counts[0]);nb=int(counts[2]);rank={int(v):i for i,v in enumerate(list(range(int(counts[1])))+list(order[:counts[3]]))};need(len(rank)==n,'bad native order')
    def apply(rr,aa,ll,tt,pp,cc):
        # Rebind and reprove the *actual* selected condition, not the report's asserted value.
        j=int(plan['branch_row']);f=int(plan['function_id']);bb=int(rr[j,2]);need(ll[j] and rr[j,0]==41 and rr[j,3]==f and bb==plan['block'] and np.all(aa[j,1:]==-1),'branch changed')
        k=int(aa[j,0]);need(0<=k<n and ll[k] and rr[k,3]==f and rr[k,2]==bb and rank[k]<rank[j] and mem[k]==-1 and call[k]==-1 and np.all(tt[k]==-1),'condition not available');need(2<=rr[k,1]<=9,'condition type')
        def literal(v):
            need(0<=v<n and ll[v] and rr[v,0]==3 and rr[v,3]==f and rr[v,2]==bb and 2<=rr[v,1]<=9 and np.all(aa[v]==-1) and np.all(tt[v]==-1) and mem[v]==-1 and call[v]==-1,'literal binding invalid');w=8<<((int(rr[v,1])-2)//2);return int(rr[v,5])%(1<<w),w
        if rr[k,0]==3:val,w=literal(k);expr=f'(_ bv{int(val!=0)} 1)'
        elif rr[k,0]==32:
            need(np.all(aa[k,1:]==-1),'lnot arity');v=int(aa[k,0]);val,w=literal(v);need(rank[v]<rank[k],'lnot dominance');expr=f'(ite (= (_ bv{val} {w}) (_ bv0 {w})) (_ bv1 1) (_ bv0 1))'
        else:raise ValueError('unsupported condition binding')
        c=e['recipe']['source']['condition'];q=f'(set-logic QF_BV)\n(assert (not (= {expr} (_ bv{c} 1))))\n(check-sat)\n';need(solve(q)[0]=='unsat','condition proof refuted');port=e['recipe']['target']['target_port'];keep,drop=int(tt[j,port]),int(tt[j,1-port]);need(keep==plan['keep_target'] and drop==plan['drop_target'],'target changed')
        all_edges=[(int(rr[i,2]),int(v)) for i in range(n) if ll[i] and rr[i,0] in (40,41) for v in tt[i] if v>=0];need(len(all_edges)==cc[5] and len(set(all_edges))==len(all_edges),'archived edge count or uniqueness mismatch')
        rs={i for i in range(n) if ll[i] and rr[i,3]==f};bs={int(rr[i,2]) for i in rs};entries=[k for k in bs if blocks[k,2]];need(len(entries)==1,'entry')
        terms=collections.defaultdict(list)
        for i in rs:
            if rr[i,0] in (40,41,42,82):terms[int(rr[i,2])].append(i)
        need(set(terms)==bs and all(len(v)==1 for v in terms.values()),'bad terminators');edges={bl:tuple(int(v) for v in tt[ls[0]] if v>=0) for bl,ls in terms.items()};old=reach(entries[0],edges);need(old==bs,'source active block reachability');edges[bb]=(keep,);new=reach(entries[0],edges);dead=old-new;dr={i for i in rs if int(rr[i,2]) in dead};need(dr==set(plan['dead_rows']) and dead==set(plan['dead_blocks']),'reachability proposal mismatch')
        # Rebuild stable IDs, liveness, phi records and edges in fresh storage; do not alter source.
        rr=rr.copy();aa=aa.copy();ll=ll.copy();tt=tt.copy();cc=cc.copy();rr[j,0]=40;aa[j,:]=-1;tt[j]=[keep,-1];ll[list(dr)]=0
        new_edges=[(x,y) for x,y in all_edges if not (blocks[x,0]==f and (x in dead or y in dead or (x==bb and y==drop)))];cc[5]=len(new_edges);need(set((x,y) for x,y in new_edges if blocks[x,0]==f)=={(x,y) for x in new for y in edges[x]},'edge rebuild mismatch')
        out_phi=[];old_phi=pp[:int(cc[4])]
        for x,pred,v in old_phi:
            need(0<=x<n and 0<=pred<nb and 0<=v<n,'invalid phi record');dest=int(rr[x,2]);
            if rr[x,3]==f and (dest in dead or pred in dead or (pred==bb and dest==drop)):continue
            out_phi.append((int(x),int(pred),int(v)))
        cc[4]=len(out_phi);kept=rs-dr;need(all(ll[v] and rr[v,3]==f for i in kept for v in (*aa[i],mem[i]) if v>=0),'surviving dead/mismatched operand')
        pred=collections.defaultdict(set)
        for x,y in new_edges:pred[y].add(x)
        phi_live=collections.defaultdict(list)
        for x,pr,v in out_phi:
            if x in kept:
                need(rr[x,0]==6 and ll[v] and rr[v,3]==f and (rr[x,1]==1 or rr[x,1]==rr[v,1]),'live phi type/value mismatch');phi_live[x].append((pr,v))
        # Memory PHIs (type 1) may refer to typed loads/calls: original E2 finalizer explicitly permits this.
        for x in kept:
            if rr[x,0]==6:
                prs=[pr for pr,v in phi_live[x]];need(set(prs)==pred[int(rr[x,2])] and len(prs)==len(set(prs)),'live phi predecessor coverage mismatch')
        # Dominance check on all live dependencies and incoming phi edges, including memory tokens.
        dom={b:({b} if b==entries[0] else set(new)) for b in new}
        for _ in range(len(new)+1):
            nxt={b:({b} if b==entries[0] else {b}|set.intersection(*(dom[v] for v in pred[b]))) for b in new}
            if nxt==dom:break
            dom=nxt
        def dominates(v,block,at):
            db=int(rr[v,2]);return db in dom[block] and (db!=block or rank[v]<at)
        for x in kept:
            d=int(rr[x,2]);need(all(dominates(v,d,rank[x]) for v in (*aa[x],mem[x]) if v>=0),'non-dominating live ordinary operand')
            for pr,v in phi_live[x]:need(dominates(v,pr,rank[terms[pr][0]]+1),'non-dominating phi incoming')
        return dict(rows=rr,args=aa,live=ll,targets=tt,phi=np.array(out_phi,dtype=np.int64),edges=np.array(new_edges,dtype=np.int64),counts=cc),dict(function_id=f,branch=j,removed_live_rows=len(dr),removed_blocks=len(dead),removed_edge_records=int(counts[5]-cc[5]),removed_phi_records=int(counts[4]-cc[4]),remaining_live_phi_rows=sum(int(rr[x,0])==6 for x in kept),dominance='pass',live_use_check='pass')
    packet,res=apply(r,args,live,target,phi,counts);np.savez_compressed(a.out/'candidate-packet.npz',**packet)
    negative=[]
    # Deliberately invert the literal in the real branch and corrupt the branch target.
    altered=r.copy();k=int(plan['condition_rows'][0]);altered[k,5]=1 if r[k,5]==0 else 0
    for name,rr,tt in [('changed_literal',altered,target),('changed_target',r,target.copy())]:
        if name=='changed_target':tt[plan['branch_row']]=tt[plan['branch_row']][::-1]
        try:apply(rr,args,live,tt,phi,counts)
        except ValueError as ex:negative.append({'test':name,'status':'rejected','reason':str(ex)})
        else:raise RuntimeError('negative control unexpectedly accepted: '+name)
    res.update(scope='CPU-only copied packet; native edge records reconstructed from live terminators and matched count; no original edge/active/rep buffers in archive; no GPU commit or binary benchmark',negative_controls=negative);(a.out/'report.json').write_text(json.dumps(res,indent=2));print(json.dumps(res,indent=2))
if __name__=='__main__':main()
