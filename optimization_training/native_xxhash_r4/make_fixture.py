"""Offline CPU qualification archive generation; never used by production."""
import argparse, ctypes as ct, zipfile
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent
p=argparse.ArgumentParser();p.add_argument('--trace',type=Path,required=True);p.add_argument('--library',type=Path,required=True);p.add_argument('--out',type=Path,default=HERE/'fixture.npz');a=p.parse_args();z=zipfile.ZipFile(a.trace);prefix='optimizer_trace/unit0_after_'
read=lambda n,t='<i8':np.frombuffer(z.read(prefix+n),t).copy();d={n:read(n+'.i64') for n in ('counts','order','rows','args','mem','call','targets','phi')};d['rows']=d['rows'].reshape(-1,7);d['args']=d['args'].reshape(-1,32);d['live']=read('live.u8','u1');d['status']=np.zeros(1,np.uint32);C=len(d['rows']);E=len(d['order']);P=len(d['phi'])//3;lib=ct.CDLL(str(a.library));lib.xr4_cpu.argtypes=[ct.c_longlong]*3+[ct.c_void_p]*15;ptr=lambda x:ct.c_void_p(x.ctypes.data)
def case(k,phi):
 arr={n:v.copy() for n,v in d.items() if n in ('counts','order','rows','args','mem','call','targets','live','status')};arr['phi']=phi.copy();arr.update(rank=np.zeros(C,np.int64),uses=np.zeros(C,np.int64),owner=np.zeros(C,np.int64),plan=np.zeros((C,7),np.int64),stats=np.zeros(5,np.int64));lib.xr4_cpu(C,E,P,*map(ptr,[arr[n] for n in ('counts','order','rows','args','mem','call','targets','phi','live','status','rank','uses','owner','plan','stats')]))
 for n in ('rows','args','live','stats','rank','uses','owner','plan','phi'):d[f'{n}_{k}']=arr[n]
 return arr
base=case(0,d['phi']);roots=np.flatnonzero(base['plan'][:,0]>=0);assert len(roots)==3
for k,r in enumerate(roots,1):
 phi=d['phi'].copy();phi[2]=base['plan'][r,0];q=case(k,phi);assert q['plan'][r,0]==-1
# Add a near-match with a changed mask constant; fixture shares all other inputs, but
# cases above already isolate the extra-use safety gate without changing source rows.
d['cases']=np.array(len(roots)+1,np.int64);np.savez_compressed(a.out,**d);print('wrote',a.out)
