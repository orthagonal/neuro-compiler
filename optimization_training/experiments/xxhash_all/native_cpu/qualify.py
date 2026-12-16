"""CPU qualification only: compile same kernel body, execute one lane at a time."""
import argparse, ctypes as ct, json, subprocess, tempfile, zipfile, importlib.util
from pathlib import Path
import numpy as np
import torch
HERE=Path(__file__).resolve().parent

def load(p):
 s=importlib.util.spec_from_file_location('r2run',p);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m

def build(lib,cxx):
 subprocess.run([cxx,'-x','c++','-std=c++17','-O2','-shared','-fPIC',str(HERE/'device.cu'),'-o',str(lib)],check=True)

def main():
 p=argparse.ArgumentParser();p.add_argument('--trace',type=Path,required=True);p.add_argument('--bank',type=Path,required=True);p.add_argument('--r3',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--cxx',default='c++');p.add_argument('--library',type=Path);a=p.parse_args();torch.set_num_threads(1)
 m=load(HERE.parent/'r2_reference.py'); ck=torch.load(a.r3,map_location='cpu',weights_only=True);enc=torch.nn.Sequential(torch.nn.Linear(3350,128),torch.nn.LayerNorm(128),torch.nn.GELU(),torch.nn.Linear(128,128),torch.nn.GELU());enc.load_state_dict(ck['frozen_k5_trunk']);loc=torch.nn.Linear(128,1);loc.load_state_dict(ck['locator_head']);sel=torch.nn.Linear(128,len(ck['selector_index_to_candidate_id']));sel.load_state_dict(ck['selector_head']);bank=json.loads(a.bank.read_text());z=zipfile.ZipFile(a.trace)
 with tempfile.TemporaryDirectory() as td:
  path=a.library or Path(td)/'xr4.so'
  if not a.library:build(path,a.cxx)
  dll=ct.CDLL(str(path));ptr=lambda a:ct.c_void_p(a.ctypes.data);dll.xr4_features.argtypes=[ct.c_longlong]*2+[ct.c_void_p]*5
  # 15 device buffer pointers, identical to the CUDA launcher ABI.
  dll.xr4_cpu.argtypes=[ct.c_longlong]*3+[ct.c_void_p]*15
  def stage(name):
   pre='optimizer_trace/unit0_'+name+'_'; read=lambda n,t='<i8':np.frombuffer(z.read(pre+n),t).copy();r=read('rows.i64').reshape(-1,7);args=read('args.i64').reshape(-1,32);live=read('live.u8','u1');counts=read('counts.i64');order=read('order.i64');mem=read('mem.i64');call=read('call.i64');targets=read('targets.i64');phi=read('phi.i64');C=len(r);P=len(phi)//3;E=len(order);status=np.zeros(1,np.uint32);rank=np.zeros(C,np.int64);uses=rank.copy();owner=rank.copy();plan=np.full((C,7),-1,np.int64);stats=np.zeros(5,np.int64);before=(r.copy(),args.copy(),live.copy())
   rows,meta=m.native(z,name,bank);n_checked=0;max_delta=0.;npred=0;locdiff=0
   for (feat,ids,_,_),entry in zip(rows,meta):
    i=entry['row'];x=np.empty(3350,np.float32);q=np.empty(1+len(bank),np.float32);valid=dll.xr4_features(i,C,ptr(r),ptr(args),ptr(live),ptr(x),ptr(q))
    if not valid:continue
    assert np.array_equal(x,feat),(name,i,np.where(x!=feat)[0][:10]);h=enc(torch.from_numpy(x).unsqueeze(0));want=torch.cat([loc(h),sel(h)],dim=1).detach().numpy()[0];max_delta=max(max_delta,float(np.max(np.abs(q-want))));n_checked+=1;npred+=int(np.argmax(q[1:])==np.argmax(want[1:]));locdiff+=int((q[0]>0)!=(want[0]>0))
   assert n_checked==npred and locdiff==0 and max_delta<0.005,(n_checked,npred,locdiff,max_delta)
   def apply(rr,aa,ll,pp=phi):
    dll.xr4_cpu(C,E,P,*map(ptr,[counts,order,rr,aa,mem,call,targets,pp,ll,status,rank,uses,owner,plan,stats]));return stats.copy(),plan.copy(),owner.copy()
   # Assert that no valid proposal can modify a row with an extra live consumer.
   st,pl,ow=apply(r,args,live);edits=[];changed=set(np.flatnonzero(np.any(r!=before[0],axis=1)|np.any(args!=before[1],axis=1)|(live!=before[2])).tolist());expected=set()
   for i in np.flatnonzero(pl[:,0]>=0):
    q=int(pl[i,0]);
    if ow[i]!=i or ow[q]!=i:continue
    expected|={int(i),q};edits.append(dict(root=int(i),inner=q,index=int(pl[i,6]),old_op=int(before[0][i,0]),new_op=int(r[i,0]),new_const=bool(pl[i,4]),rows_removed=int(not pl[i,4])))
    assert before[0][i,1]==r[i,1] and before[0][i,2]==r[i,2] and before[0][i,3]==r[i,3] and live[i]
   assert changed<=expected and len(edits)==st[3];assert not any(not live[v] for rr in np.flatnonzero(live) for v in args[rr] if v>=0)
   negatives=[]
   # Inject one extra use through a phi slot, or change a literal, in an otherwise exact archived packet.
   for e in edits:
    rr,aa,ll=[x.copy() for x in before];pp=phi.copy();assert counts[4]>0;pp[2]=e['inner'];_,p2,_=apply(rr,aa,ll,pp);assert p2[e['root'],0]==-1;negatives.append({'root':e['root'],'case':'extra phi use rejected'})
   return dict(eligible=int(st[0]),locator=int(st[1]),certified=int(st[2]),committed=int(st[3]),removed_rows=int(st[4]),feature_rows=n_checked,selector_exact=npred,locator_decision_mismatches=locdiff,max_abs_logit_error=max_delta,edits=edits,negative_controls=negatives)
  result={name:stage(name) for name in ['before','after']}
 a.out.write_text(json.dumps({'scope':'CPU execution of the same CUDA kernel bodies; archived SSA only; no CUDA/binary benchmark',**result},indent=2)+'\n');print(a.out.read_text())
if __name__=='__main__':main()
