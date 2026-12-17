"""Offline generation of full-unit GPU parity cases from verified capture.
Approval comes from the prior scalar semantic audit; not a production dispatch."""
import ctypes as C, hashlib, json, pathlib, struct, sys
import numpy as np
P=pathlib.Path(sys.argv[1]); R=pathlib.Path(sys.argv[2]); OUT=pathlib.Path(sys.argv[3]); here=pathlib.Path(__file__).resolve().parent
I=C.c_longlong; ptr=C.c_void_p
N=8192; E=4096; K=512; G=1024; PH=8192; F=47
fields=[('counts',8),('rows',N*7),('args',N*32),('targets',N*2),('mem',N),('call',N),('order',E),('edges',G*2),('blocks',K*4),('phi',PH*3)]
dtype=np.dtype([(k,'<i8',(n,)) for k,n in fields]+[('live','u1',(N,)),('producer','<u4')],align=True)
class SSA(C.Structure): _fields_=[(x,I) for x in 'B C E K F G P O'.split()]+[(x,ptr) for x in 'counts rows args targets mem call order edges blocks phi live producer'.split()]
lib=C.CDLL(str(here/'audit_cfg.so')); lib.audit_cfg_write.argtypes=[C.POINTER(SSA),C.POINTER(SSA),I,C.c_int];lib.audit_cfg_write.restype=C.c_int
def view(a):return SSA(1,N,E,K,F,G,PH,0,*[a.ctypes.data+dtype.fields[k][1] for k in dtype.names])
def src(stage):
 a=np.zeros(1,dtype);a.view('u1')[:]=255;a['live'][:]=0;a['producer'][:]=0
 for k,n in fields:
  x=np.fromfile(P/'trace'/('unit0_'+stage+'_'+k+'.i64'),dtype='<i8');assert len(x)<=n;a[k][0,:len(x)]=x
 x=np.fromfile(P/'trace'/('unit0_'+stage+'_live.u8'),dtype='u1');a['live'][0,:len(x)]=x
 assert (P/'trace'/('unit0_'+stage+'_producer.u32')).read_bytes()==b'\0'*4
 return a
cases=[]
with OUT.open('wb') as f:
 f.write(struct.pack('<4q',0x5232304833,dtype.itemsize,2,42))
 for stage in ['before','after']:
  a=src(stage);a_sha=hashlib.sha256(a.tobytes()).hexdigest();s=view(a)
  rows=json.loads((R/(stage+'_scalar_sites.json')).read_text());assert all(x['semantic_status']==1 and x['full_unit_cfg_plan_accepted'] for x in rows)
  # One no-approval rejection at each stage. All 40 actual plans tested separately.
  tests=[(x['site'],1,x['bank_id']) for x in rows]+[(rows[0]['site'],0,rows[0]['bank_id'])]
  f.write(struct.pack('<q',len(tests)));f.write(a.tobytes())
  for site,approval,bank in tests:
   d=np.zeros(1,dtype);d.view('u1')[:]=0xa5;v=view(d);ok=lib.audit_cfg_write(C.byref(s),C.byref(v),site,approval);assert ok==approval
   assert hashlib.sha256(a.tobytes()).hexdigest()==a_sha
   if ok:
    n,nl,b,e,p,g,u,nf=map(int,d['counts'][0]);assert n<=N and b<=K and e<=E and p<=PH and g<=G and n==nl+e and nf==F
    rr=d['rows'][0].reshape(-1,7)[:n];bb=d['blocks'][0].reshape(-1,4)[:b];order=d['order'][0,:e];assert np.array_equal(np.sort(order),np.arange(nl,n));assert np.all((rr[:,2]>=0)&(rr[:,2]<b));assert np.array_equal(bb[rr[:,2],0],rr[:,3]);
    assert np.all((d['args'][0,:32*n]>=-1)&(d['args'][0,:32*n]<n));assert np.all((d['mem'][0,:n]>=-1)&(d['mem'][0,:n]<n))
    assert np.count_nonzero(d['live'][0,:n])>0
   else:assert np.all(d.view('u1')==0xa5)
   f.write(struct.pack('<3q',site,approval,ok));f.write(d.tobytes());cases.append(dict(stage=stage,site=site,bank_id=bank,approval=approval,expected=ok,counts=list(map(int,d['counts'][0])) if ok else None))
assert len(cases)==42
(OUT.parent/'native_cases.json').write_text(json.dumps(dict(unit_bytes=dtype.itemsize,case_count=len(cases),cases=cases),indent=2)+'\n');print('generated',len(cases),'cases, unit bytes',dtype.itemsize)
