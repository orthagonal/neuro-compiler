"""CPU qualification only; uses same native device code with lane simulation."""
import argparse,ctypes as ct,json,sys
from pathlib import Path
import numpy as np
FIELDS=['counts','rows','args','targets','live','active','reach','edges','phi','mem','call','order','blocks','producer']
ptr=lambda x:ct.c_void_p(x.ctypes.data)
I=ct.c_longlong
from replay import cpu

def scalar(x,lib):
 x={k:v.copy() for k,v in x.items()};C=len(x['rows']);E=len(x['order']);P=len(x['phi']);rank=np.zeros(C,np.int64);uses=rank.copy();owner=rank.copy();plan=np.zeros((C,7),np.int64);stats=np.zeros(5,np.int64)
 lib.xr4_cpu.argtypes=[I]*3+[ct.c_void_p]*15;lib.xr4_cpu(C,E,P,*map(ptr,[x['counts'],x['order'],x['rows'],x['args'],x['mem'],x['call'],x['targets'],x['phi'],x['live'],x['producer'],rank,uses,owner,plan,stats]));return x,stats

def isel(x,lib):
 C=len(x['rows']);ids=np.full(C,-1,np.int32);lib.r15_isel_cpu.argtypes=[I]+[ct.c_void_p]*6;lib.r15_isel_cpu(C,*map(ptr,[x['counts'],x['rows'],x['args'],x['live'],x['producer'],ids]));return ids

def main():
 p=argparse.ArgumentParser();p.add_argument('--scalar',required=True);p.add_argument('--cfg',required=True);p.add_argument('--fixture',required=True);p.add_argument('--reference',type=Path,required=True);p.add_argument('--banks',type=Path);p.add_argument('--r14-python',type=Path);p.add_argument('--out',type=Path,required=True);a=p.parse_args();lib=ct.CDLL(a.scalar);cfg=ct.CDLL(a.cfg);z=np.load(a.fixture);report={};out={}
 for case,name in [('in','archived_pre_R5'),('out','legacy_R5_replayed')]:
  x={k:z['0_'+case+'_'+k] for k in FIELDS};s,ss=scalar(x,lib);y=cpu(s,cfg);expected=np.load(a.reference/(name+'_ssa_result.npz'));parity={k:bool(np.array_equal(y[k],expected[k])) for k in FIELDS};ids=isel(y,lib);origids=isel(x,lib);r=dict(scalar_stats=ss.tolist(),cfg_stats=y['stats'].tolist(),cfg_bad=int(y['bad'][0]),parity=parity,isel_before=int((origids>=0).sum()),isel_after=int((ids>=0).sum()),isel_roots=np.flatnonzero(ids>=0).tolist(),live=int(y['live'].sum()));report[name]=r;print(name,json.dumps(r),flush=True);assert all(parity.values()),parity;assert not y['bad'][0];assert (ids>=0).sum()==7;out.update({name+'_'+k:y[k] for k in FIELDS});out[name+'_isel_ids']=ids;out[name+'_scalar_stats']=ss;out[name+'_cfg_stats']=y['stats'];
 # Compare exact feature vectors and selector decisions on every valid native crop against original Python.
 if a.banks and a.r14_python:
  sys.path.insert(0,str(a.r14_python));from replay_xxhash import crops,Bank;from train_four import pack,digest
  import torch;torch.set_num_threads(2);bank=Bank(a.banks/'ssa');d={k:z['0_in_'+k] for k in FIELDS};py=crops(d);by={}
  for i,g in py:by.setdefault(i,[]).append(pack(g))
  lib.r15_crop.argtypes=[I,I]+[ct.c_void_p]*3+[ct.c_int,ct.c_void_p];lib.r15_crop.restype=ct.c_int;lib.r15_select.argtypes=[ct.c_void_p]*2;lib.r15_select.restype=ct.c_int
  features=[];native=[];logits=[]
  for i,gs in by.items():
   seen=[]
   for dep in (1,2,3):
    f=np.zeros(1024,np.float32);ok=lib.r15_crop(i,int(d['counts'][0]),*map(ptr,[d['rows'],d['args'],d['live']]),dep,ptr(f))
    if not ok or any(np.array_equal(f,g) for g in seen):continue
    seen.append(f)
   assert len(seen)==len(gs),(i,len(seen),len(gs))
   for f,g in zip(seen,gs):
    assert np.allclose(f,g,rtol=1e-6,atol=1e-7),(i,np.max(np.abs(f-g)))
    t=np.zeros(1,np.float32);j=lib.r15_select(ptr(f),ptr(t));native.append(j);logits.append(t[0]);features.append(g)
  with torch.no_grad():
   t=torch.from_numpy(np.stack(features));l=bank.loc(t).flatten().numpy();s=bank.sel(t).argmax(1).numpy()
  report['feature_parity']=dict(crops=len(features),selector_exact=int((np.array(native)==s).sum()),locator_sign_exact=int(((np.array(logits)>0)==(l>0)).sum()),max_logit_error=float(np.max(np.abs(np.array(logits)-l))));print(report['feature_parity'],flush=True);assert np.array_equal(native,s);assert np.array_equal(np.array(logits)>0,l>0)
 # Original CFG negative controls must preserve all transaction fields. New model same 3 decisions.
 for j in range(int(z['cases'])):
  x={k:z[f'{j}_in_'+k] for k in FIELDS};y=cpu(x,cfg);expected=int(z[f'{j}_bad'][0]);got=int(y['bad'][0]);assert (not got)==(not expected) and (not expected or got&expected),(j,got,expected)
  assert all(np.array_equal(y[k],z[f'{j}_out_'+k]) for k in FIELDS),j
 report['cfg_fixture_cases']=int(z['cases']);report['physical_gpu']=False;a.out.mkdir(parents=True,exist_ok=True);(a.out/'report.json').write_text(json.dumps(report,indent=2)+'\n');np.savez_compressed(a.out/'expected.npz',**out)
if __name__=='__main__':main()
