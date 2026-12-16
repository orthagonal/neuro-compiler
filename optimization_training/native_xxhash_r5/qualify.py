"""CPU qualification of CUDA kernel bodies against an independent graph oracle."""
import argparse,collections,ctypes,hashlib,json,subprocess,tempfile,zipfile
from pathlib import Path
import numpy as np
from replay import cpu
HERE=Path(__file__).resolve().parent
FIELDS=['counts','rows','args','targets','live','active','reach','edges','phi','mem','call','order','blocks','producer']

def original(path):
 z=zipfile.ZipFile(path);p='optimizer_trace/unit0_after_';read=lambda n,d='<i8':np.frombuffer(z.read(p+n),dtype=d).copy();r=read('rows.i64').reshape(-1,7);l=read('live.u8','u1');c=read('counts.i64');t=read('targets.i64').reshape(-1,2);b=read('blocks.i64').reshape(-1,4)
 # The archive lacks the original packed edges/active/reach; reconstruct
 # edges from terminators and compare count; active/reach are surrogates.
 e=np.array([(r[i,2],q) for i in range(c[0]) if l[i] and r[i,0] in (40,41) for q in t[i] if q>=0],np.int64);assert len(e)==c[5] and len(set(map(tuple,e)))==len(e)
 reach=np.zeros(len(b),np.uint8);reach[r[:c[0]][l[:c[0]]!=0,2]]=1
 active=l.copy();active[:c[0]]=reach[r[:c[0],2]] # test clearing nonlive active rows too
 return dict(counts=c,rows=r,args=read('args.i64').reshape(-1,32),targets=t,live=l,active=active,reach=reach,edges=e,phi=read('phi.i64').reshape(-1,3),mem=read('mem.i64'),call=read('call.i64'),order=read('order.i64'),blocks=b,producer=np.zeros(1,np.uint32))

def oracle(a,report):
 a={k:v.copy() for k,v in a.items()};r,t,l,b,c=a['rows'],a['targets'],a['live'],a['blocks'],a['counts'];proposals={x['branch_row']:x for x in report['native']['after']['audits']};term={r[i,2]:i for i in range(c[0]) if l[i] and r[i,0] in (40,41,42,82)};new_edges={k:tuple(int(q) for q in t[i] if q>=0) if i not in proposals else (proposals[i]['keep_target'],) for k,i in term.items()};seen=set();todo=[k for k in term if b[k,2]]
 while todo:
  k=todo.pop()
  if k in seen:continue
  seen.add(k);todo.extend(new_edges[k])
 dead=set(term)-seen;commits=0;drows=0
 for i in range(c[0]):
  k=r[i,2]
  if k in dead:drows+=int(l[i]);l[i]=a['active'][i]=0
  elif i in proposals and l[i]:r[i,0]=40;t[i]=[proposals[i]['keep_target'],-1];a['args'][i,:]=-1;commits+=1
 a['reach'][list(dead)]=0
 edges=[(x,y) for x,y in a['edges'][:c[5]] if x in seen and y in new_edges[x]];assert all(y in seen for x,y in edges);phi=[(x,p,v) for x,p,v in a['phi'][:c[4]] if r[x,2] in seen and p in seen and r[x,2] in new_edges[p]];eg,ph=int(c[5])-len(edges),int(c[4])-len(phi);c[5],c[4]=len(edges),len(phi);a['edges'][:]=-1;a['phi'][:]=-1;a['edges'][:len(edges)]=edges;a['phi'][:len(phi)]=phi
 # independent dominance and retained dependency check (all functions).
 preds=collections.defaultdict(set)
 for x,y in edges:preds[y].add(x)
 rank=np.full(len(r),-1);rank[:c[1]]=np.arange(c[1]);rank[a['order'][:c[3]]]=np.arange(c[1],c[0]);dom={}
 for f in set(int(b[k,0]) for k in seen):
  ss={k for k in seen if b[k,0]==f};entry=next(k for k in ss if b[k,2]);d={k:({k} if k==entry else set(ss)) for k in ss}
  while True:
   d2={k:({k} if k==entry else {k}|set.intersection(*(d[p] for p in preds[k]))) for k in ss}
   if d2==d:break
   d=d2
  dom.update(d)
 for i in np.flatnonzero(l):
  k=r[i,2]
  for v in (*a['args'][i],a['mem'][i]):
   if v>=0:assert l[v] and r[v,2] in dom[k] and (r[v,2]!=k or rank[v]<rank[i]),('ordinary',i,v)
  if r[i,0]==6:
   ps=[(p,v) for x,p,v in phi if x==i];assert len(ps)==len(preds[k]) and {p for p,v in ps}==preds[k]
   for p,v in ps:assert l[v] and r[v,2] in dom[p] and (r[v,2]!=p or rank[v]<rank[term[p]]),('phi',i,p,v)
 return a,dict(commits=commits,dead_blocks=len(dead),dead_rows=drows,edges_removed=eg,phi_removed=ph)

def main():
 p=argparse.ArgumentParser();p.add_argument('--trace',type=Path,required=True);p.add_argument('--report',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--cxx',default='g++');args=p.parse_args();a=original(args.trace);rep=json.loads(args.report.read_text());expected,stats=oracle(a,rep)
 def padded(d):
  out={k:v.copy() for k,v in d.items()}
  for k in ['rows','args','targets','mem','call','order','blocks','edges','phi','live','active','reach']:
   v=out[k];fill=0 if v.dtype==np.uint8 else -1
   out[k]=np.concatenate([v,np.full((17,)+v.shape[1:],fill,dtype=v.dtype)])
  return out
 cases=[('archived',a,expected,0),('padded',padded(a),padded(expected),0),('repeat_noop',expected,expected,0)]
 for name in ('duplicate_edge','missing_edge','duplicate_phi','invalid_order','dead_live_use','producer_error','wrong_reach'):
  x={k:v.copy() for k,v in a.items()}
  if name=='duplicate_edge':x['edges'][1]=x['edges'][0]
  elif name=='missing_edge':x['counts'][5]-=1
  elif name=='duplicate_phi':
   ids=collections.defaultdict(list)
   for k,(row,pr,v) in enumerate(x['phi'][:x['counts'][4]]):
    if expected['live'][row] and expected['reach'][pr]:ids[row].append(k)
   ks=next(v for v in ids.values() if len(v)>=2);x['phi'][ks[1]]=x['phi'][ks[0]]
  elif name=='invalid_order':x['order'][1]=x['order'][0]
  elif name=='dead_live_use':
   plan=max(rep['native']['after']['audits'],key=lambda r:r['newly_unreachable_rows']);dead=set(plan['dead_rows']);i=next(i for i in range(x['counts'][0]) if x['live'][i] and x['rows'][i,3]==14 and i not in dead and x['rows'][i,0]==42);x['args'][i,0]=next(iter(dead))
  elif name=='producer_error':x['producer'][0]=1
  else:x['reach'][47]=0
  cases.append((name,x,x,None))
 # no production install unless the identical kernel replay passes on GPU.
 data={'cases':np.array(len(cases))};results=[]
 with tempfile.TemporaryDirectory() as td:
  so=Path(td)/'replay.so';subprocess.run([args.cxx,'-x','c++','-DXR5_CPU','-std=c++17','-O2','-shared','-fPIC',str(HERE/'device.cu'),'-o',str(so)],check=True);lib=ctypes.CDLL(str(so))
  for j,(name,x,want,bad) in enumerate(cases):
   got=cpu(x,lib);status=int(got['bad'][0]);assert (status==0)==(bad==0),(name,status,got['stats'].tolist())
   for k in FIELDS:assert np.array_equal(got[k],want[k]),(name,k,int(np.count_nonzero(got[k]!=want[k])))
   if not status:assert got['stats'][3:].tolist()==([0]*5 if name=='repeat_noop' else list(stats.values())),(got['stats'],stats)
   results.append(dict(case=name,status=status,stats=got['stats'].tolist()));print(name,status,got['stats'].tolist(),flush=True)
   for k in FIELDS:data[f'{j}_in_{k}']=x[k];data[f'{j}_out_{k}']=want[k]
   data[f'{j}_bad']=got['bad'];data[f'{j}_stats']=got['stats']
 args.out.mkdir(parents=True,exist_ok=True);np.savez_compressed(args.out/'fixture.npz',**data);summary={'scope':'CPU kernel-body replay; original edges, active and reach reconstructed, no GPU/real compiler execution','trace_sha256':hashlib.sha256(args.trace.read_bytes()).hexdigest(),'cases':results,'oracle':stats,'dominance':'pass','fn14_live_before':int(np.count_nonzero((a['rows'][:,3]==14)&a['live'].astype(bool))),'fn14_live_after':int(np.count_nonzero((expected['rows'][:,3]==14)&expected['live'].astype(bool)))};(args.out/'qualification.json').write_text(json.dumps(summary,indent=2)+'\n');print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
