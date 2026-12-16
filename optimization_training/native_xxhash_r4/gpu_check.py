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
   for name in ('init','context','propose','commit','report'):
    f=P();self.check(self.function(ct.byref(f),self.mod,('ncc_xr4_'+name).encode()),'resolve '+name)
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
def main():
 p=argparse.ArgumentParser();p.add_argument('--module','--ptx',dest='module',type=Path,required=True);p.add_argument('--device',type=int,default=0);a=p.parse_args();f=np.load(HERE/'fixture.npz',allow_pickle=False);d=Driver(a.device,a.module)
 try:
  C=len(f['rows']);E=len(f['order']);Pc=len(f['phi'])//3;ci,ei,pi=I(C),I(E),I(Pc)
  for k in range(int(f['cases'])):
   # each case starts from identical native snapshot with distinct phi use mutations
   phi=f[f'phi_{k}'];arrays={n:f[n] for n in ['counts','order','rows','args','mem','call','targets','live','status']};arrays['phi']=phi
   arrays.update(rank=np.zeros(C,np.int64),uses=np.zeros(C,np.int64),owner=np.zeros(C,np.int64),plan=np.zeros((C,7),np.int64),stats=np.zeros(5,np.int64));g={n:d.buf(x) for n,x in arrays.items()}
   def run(n,lanes,*fields):d.run('ncc_xr4_'+n,lanes,*[g[x] if isinstance(x,str) else x for x in fields])
   run('init',max(C,5),ci,'rank','uses','owner','plan','stats')
   run('context',max(C,Pc),ci,ei,pi,'counts','order','args','mem','phi','live','status','rank','uses')
   run('propose',C,ci,ei,pi,'counts','rows','args','mem','call','targets','live','status','rank','uses','plan','owner','stats')
   run('commit',C,ci,'rows','args','live','plan','owner','stats');d.check(d.sync(),'sync')
   for field in ('rows','args','live','stats','rank','uses','owner'):
    got=d.get(g[field],arrays[field]);expected=f[f'{field}_{k}'];assert np.array_equal(got,expected),f'case {k} {field} mismatch: {int(np.count_nonzero(got!=expected))} fields'
   # Plans have unused payload fields; compare only accepted proposal rows.
   plan=d.get(g['plan'],arrays['plan']);expected=f[f'plan_{k}'];assert np.array_equal(plan[:,0],expected[:,0]);ok=expected[:,0]>=0;assert np.array_equal(plan[ok],expected[ok]);print('PASS GPU case',k,'stats',f[f'stats_{k}'].tolist(),flush=True);d.clear()
 finally:d.close()
 print('PASS actual CUDA kernel replay and extra-use rejection controls')
if __name__=='__main__':main()
