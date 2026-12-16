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
   for name in ('init','header','rank','index','edges','propose','reach','validate','flags','scan','clear_output','pack','commit_rows','commit_meta','report'):
    f=P();self.check(self.function(ct.byref(f),self.mod,('ncc_xr5_'+name).encode()),'resolve '+name)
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
def main():
 p=argparse.ArgumentParser();p.add_argument('--module',type=Path,required=True);p.add_argument('--device',type=int,default=0);a=p.parse_args();f=np.load(HERE/'fixture.npz',allow_pickle=False);d=Driver(a.device,a.module)
 try:
  for j in range(int(f['cases'])):
   x=workspace({k:f[f'{j}_in_{k}'] for k in FIELDS});g={k:d.buf(v) for k,v in x.items()}
   def run(name,n,*fields):d.run(name,n,*[g[k] if isinstance(k,str) else I(k) for k in fields])
   schedule(x,run);d.check(d.sync(),'sync');bad=int(d.get(g['bad'],x['bad'])[0]);expected=int(f[f'{j}_bad'][0]);assert (bad==0)==(expected==0) and (not expected or (bad&expected)!=0),(j,bad,expected)
   for k in FIELDS:
    got=d.get(g[k],x[k]);assert np.array_equal(got,f[f'{j}_out_{k}']),(j,k,int(np.count_nonzero(got!=f[f'{j}_out_{k}'])))
   stats=d.get(g['stats'],x['stats']);assert bad or np.array_equal(stats,f[f'{j}_stats']),(j,stats)
   print('PASS GPU case',j,'status',bad,'stats',stats.tolist(),flush=True);d.clear()
 finally:d.close()
 print('PASS XR5 device transaction replay (positive tensors and negative rollback controls)',flush=True)
if __name__=='__main__':main()
