"""Qualification only: replay native SSA fixtures on the actual CUDA driver.
Production compilation never imports this module or downloads these tensors.
"""
import argparse, ctypes as ct, os, json
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent
I=ct.c_longlong; DP=ct.c_uint64; U=ct.c_uint; P=ct.c_void_p; S=ct.c_size_t
class Driver:
 def __init__(self,device,module):
  self.lib=ct.WinDLL('nvcuda.dll') if os.name=='nt' else ct.CDLL('libcuda.so.1');self.mem=[];self.ctx=P();self.mod=P()
  def fn(name,types):
   f=getattr(self.lib,name);f.argtypes=types;f.restype=ct.c_int;return f
  for k,name,ts in [('init','cuInit',[U]),('device','cuDeviceGet',[ct.POINTER(ct.c_int),ct.c_int]),('create','cuCtxCreate_v2',[ct.POINTER(P),U,ct.c_int]),('destroy','cuCtxDestroy_v2',[P]),('load','cuModuleLoad',[ct.POINTER(P),ct.c_char_p]),('unload','cuModuleUnload',[P]),('function','cuModuleGetFunction',[ct.POINTER(P),P,ct.c_char_p]),('alloc','cuMemAlloc_v2',[ct.POINTER(DP),S]),('free','cuMemFree_v2',[DP]),('upload','cuMemcpyHtoD_v2',[DP,P,S]),('download','cuMemcpyDtoH_v2',[P,DP,S]),('launch','cuLaunchKernel',[P,U,U,U,U,U,U,U,P,ct.POINTER(P),ct.POINTER(P)]),('sync','cuCtxSynchronize',[])]:setattr(self,k,fn(name,ts))
  self.check(self.init(0),'cuInit');d=ct.c_int();self.check(self.device(ct.byref(d),device),'cuDeviceGet');self.check(self.create(ct.byref(self.ctx),0,d),'cuCtxCreate_v2')
  try:
   self.check(self.load(ct.byref(self.mod),os.fsencode(module.resolve())),'cuModuleLoad')
  except BaseException:
   if self.mod:self.unload(self.mod)
   if self.ctx:self.destroy(self.ctx)
   raise
 def check(self,rc,where):
  if rc:raise RuntimeError(f'{where} failed CUDA status {rc}')
 def buf(self,x):
  x=np.ascontiguousarray(x);d=DP();self.check(self.alloc(ct.byref(d),max(x.nbytes,1)),'alloc');self.mem.append(d)
  if x.nbytes:self.check(self.upload(d,P(x.ctypes.data),x.nbytes),'upload')
  return d
 def run(self,name,lanes,*args):
  f=P();self.check(self.function(ct.byref(f),self.mod,name.encode()),name);v=(P*len(args))(*[ct.cast(ct.byref(x),P) for x in args]);self.check(self.launch(f,(lanes+127)//128,1,1,128,1,1,0,None,v,None),name)
 def get(self,d,like):
  x=np.empty_like(like);self.check(self.download(P(x.ctypes.data),d,x.nbytes),'download');return x
 def clear(self):
  self.check(self.sync(),'sync')
  while self.mem:self.check(self.free(self.mem.pop()),'free')
 def close(self):
  try:self.clear()
  finally:
   if self.mod:self.unload(self.mod)
   if self.ctx:self.destroy(self.ctx)
from replay import workspace,schedule
FIELDS=['counts','rows','args','targets','live','active','reach','edges','phi','mem','call','order','blocks','producer']
def scalar_run(d,x):
 C=len(x['rows']);E=len(x['order']);P0=len(x['phi']);x={k:v.copy() for k,v in x.items()};x.update(rank=np.zeros(C,np.int64),uses=np.zeros(C,np.int64),owner=np.zeros(C,np.int64),plan=np.zeros((C,7),np.int64),stats=np.zeros(5,np.int64));g={k:d.buf(v) for k,v in x.items()}
 def run(n,lanes,*fields):d.run('ncc_xr4_'+n,lanes,*[g[k] if isinstance(k,str) else I(k) for k in fields])
 run('init',max(C,5),C,'rank','uses','owner','plan','stats');run('context',max(C,P0),C,E,P0,'counts','order','args','mem','phi','live','producer','rank','uses');run('propose',C,C,E,P0,'counts','rows','args','mem','call','targets','live','producer','rank','uses','plan','owner','stats');run('commit',C,C,'rows','args','live','plan','owner','stats');d.check(d.sync(),'scalar sync');o={k:d.get(g[k],x[k]) for k in FIELDS};st=d.get(g['stats'],x['stats']);d.clear();return o,st

def cfg_run(d,x):
 x=workspace(x);g={k:d.buf(v) for k,v in x.items()}
 def run(name,n,*fields):d.run(name,n,*[g[k] if isinstance(k,str) else I(k) for k in fields])
 schedule(x,run);d.check(d.sync(),'CFG sync');o={k:d.get(g[k],x[k]) for k in FIELDS+['bad','stats']};d.clear();return o

def isel_run(d,x):
 C=len(x['rows']);x={k:x[k] for k in ('counts','rows','args','live','producer')};x['ids']=np.full(C,-1,np.int32);g={k:d.buf(v) for k,v in x.items()};d.run('ncc_r15_isel',C,I(C),*[g[k] for k in ('counts','rows','args','live','producer','ids')]);d.check(d.sync(),'ISEL sync');ids=d.get(g['ids'],x['ids']);d.clear();return ids

def main():
 p=argparse.ArgumentParser();p.add_argument('--scalar',type=Path,required=True);p.add_argument('--cfg',type=Path,required=True);p.add_argument('--device',type=int,default=0);a=p.parse_args();f=np.load(HERE/'fixture.npz',allow_pickle=False);e=np.load(HERE/'results/expected.npz',allow_pickle=False);mid={};final={}
 d=Driver(a.device,a.scalar)
 try:
  for case,name in [('in','archived_pre_R5'),('out','legacy_R5_replayed')]:
   x={k:f['0_'+case+'_'+k] for k in FIELDS};mid[name],st=scalar_run(d,x);assert np.array_equal(st,e[name+'_scalar_stats']),(name,st);print('PASS GPU scalar',name,st.tolist(),flush=True)
 finally:d.close()
 d=Driver(a.device,a.cfg)
 try:
  for name,x in mid.items():
   y=cfg_run(d,x);assert not y['bad'][0];assert np.array_equal(y['stats'],e[name+'_cfg_stats']);assert all(np.array_equal(y[k],e[name+'_'+k]) for k in FIELDS),name;final[name]=y;print('PASS GPU complete SSA',name,flush=True)
  for j in range(int(f['cases'])):
   y=cfg_run(d,{k:f[f'{j}_in_{k}'] for k in FIELDS});expected=int(f[f'{j}_bad'][0]);got=int(y['bad'][0]);assert (not got)==(not expected) and (not expected or got&expected),(j,got,expected);assert all(np.array_equal(y[k],f[f'{j}_out_'+k]) for k in FIELDS),j;print('PASS GPU CFG fixture',j,got,flush=True)
 finally:d.close()
 d=Driver(a.device,a.scalar)
 try:
  for name,x in final.items():
   ids=isel_run(d,x);assert np.array_equal(ids,e[name+'_isel_ids']),name;print('PASS GPU ISEL proposals',name,int((ids>=0).sum()),flush=True)
 finally:d.close()
 print('PASS R15 CUDA qualification')
if __name__=='__main__':main()
