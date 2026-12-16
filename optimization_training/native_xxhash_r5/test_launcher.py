"""Exercise the actual C17 launcher with CPU test callbacks, not production.
The callbacks invoke the shared kernel bodies for every submitted lane. This
checks argument order, allocation sizes and release behavior independently of
replay.py's schedule. Requires Linux C/C++ compilers and an exported tree.
"""
import argparse,ctypes as ct,re,subprocess,tempfile
from pathlib import Path
import numpy as np
from qualify import FIELDS
HERE=Path(__file__).resolve().parent
P=ct.c_void_p;I=ct.c_longlong;U=ct.c_uint;Z=ct.c_size_t
ALLOC=ct.CFUNCTYPE(ct.c_int,P,ct.POINTER(P),Z);RELEASE=ct.CFUNCTYPE(ct.c_int,P,P);COPY=ct.CFUNCTYPE(ct.c_int,P,P,P,Z);LAUNCH=ct.CFUNCTYPE(ct.c_int,P,ct.c_char_p,U,U,ct.POINTER(P));SYNC=ct.CFUNCTYPE(ct.c_int,P)
class Runtime(ct.Structure):_fields_=[('user',P),('alloc',ALLOC),('release',RELEASE),('copy',COPY),('launch',LAUNCH),('sync',SYNC),('cooperative',ct.c_int),('chain_ssa',ct.c_int)]

def main():
 p=argparse.ArgumentParser();p.add_argument('--selfhost',type=Path,required=True);a=p.parse_args();root=a.selfhost.resolve();f=np.load(HERE/'fixture.npz',allow_pickle=False)
 sig={}
 for name,args in re.findall(r'K void (ncc_xr5_\w+)\(([^)]*)\)',(HERE/'device.cu').read_text()):sig[name]=[P if '*' in x else I for x in args.split(',')]
 with tempfile.TemporaryDirectory() as td:
  t=Path(td);wrapper=t/'wrapper.c';wrapper.write_text('#include "launcher.h"\nint test_launch(const E2Runtime*rt,E2I C,E2I E,E2I N,E2I F,E2I G,E2I P,E2I*counts,E2I*rows,E2I*args,E2I*targets,unsigned char*live,unsigned char*active,unsigned char*reach,E2I*edges,E2I*phi,E2I*mem,E2I*call,E2I*order,E2I*blocks,unsigned*producer){E2FinalSSA f={0};E2SSA*s=&f.ssa;s->B=1;s->C=C;s->E=E;s->K=N;s->F=F;s->G=G;s->P=P;s->counts=counts;s->rows=rows;s->args=args;s->targets=targets;s->live=live;f.active=active;f.reach=reach;s->edges=edges;s->phi=phi;s->mem=mem;s->call=call;s->order=order;s->blocks=blocks;s->producer=producer;return xr5_run(rt,&f);}\n')
  subprocess.run(['cc','-std=c17','-O2','-fPIC','-I'+str(root),'-I'+str(HERE),'-c',str(wrapper),'-o',str(t/'wrapper.o')],check=True)
  subprocess.run(['g++','-x','c++','-DXR5_CPU','-std=c++17','-O2','-fPIC','-c',str(HERE/'device.cu'),'-o',str(t/'device.o')],check=True)
  subprocess.run(['g++','-shared',str(t/'wrapper.o'),str(t/'device.o'),'-o',str(t/'test.so')],check=True);lib=ct.CDLL(str(t/'test.so'));lib.xr5_set_lane.argtypes=[ct.c_int];lib.xr5_set_lane.restype=None;lib.test_launch.argtypes=[ct.POINTER(Runtime)]+[I]*6+[P]*len(FIELDS);lib.test_launch.restype=ct.c_int
  for j in range(int(f['cases'])):
   x={k:f[f'{j}_in_{k}'].copy() for k in FIELDS};owned={};errors=[];calls=[]
   @ALLOC
   def alloc(_,out,n):
    z=ct.create_string_buffer(n);ptr=ct.addressof(z);owned[ptr]=z;out[0]=ptr;return 0
   @RELEASE
   def release(_,ptr):
    if ptr not in owned:return 1
    del owned[ptr];return 0
   @COPY
   def copy(_,dst,src,n):ct.memmove(dst,src,n);return 0
   @SYNC
   def sync(_):return 0
   @LAUNCH
   def launch(_,raw,n,b,ptr):
    try:
     name=raw.decode();types=sig[name];fn=getattr(lib,name);fn.argtypes=types;fn.restype=None;args=[ct.cast(ptr[k],ct.POINTER(ty))[0] for k,ty in enumerate(types)];assert b==1;calls.append(name)
     for i in range(n//128 if name=='ncc_xr5_reach' else n):lib.xr5_set_lane(i);fn(*args)
     return 0
    except Exception as e:errors.append(str(e));return 1
   rt=Runtime(None,alloc,release,copy,launch,sync,0,0);C=len(x['rows']);E=len(x['order']);N=len(x['blocks']);F=int(x['counts'][7])+3;G=len(x['edges']);Pc=len(x['phi'])
   rc=lib.test_launch(ct.byref(rt),C,E,N,F,G,Pc,*[P(x[k].ctypes.data) for k in FIELDS]);assert rc==0 and not errors and not owned,(j,rc,errors,len(owned))
   for k in FIELDS:assert np.array_equal(x[k],f[f'{j}_out_{k}']),(j,k)
   print('PASS native C17 launcher case',j,'launches',len(calls),flush=True)
if __name__=='__main__':main()
