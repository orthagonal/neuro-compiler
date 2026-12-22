"""Same tests for CPU qualification and CUDA fixture gate. Not a full unit replay."""
import argparse,ctypes as ct,json,sys
from pathlib import Path
import numpy as np
H=Path(__file__).resolve().parent
I=ct.c_longlong
F=np.load(H/'features.npz');R=json.loads((H/'records.json').read_text());T=np.array([54,55,56,57,58,59,67,68,69,70,71,72,94,95,96],np.int64)
fields=['opcode','width','src_begin','src_end','dst_begin','dst_end','src_home','dst_home']
rows=R+[dict(r,**c) for r in R for c in [{'dst_home':r['src_home']},{'src_home':-1},{'src_end':r['row']+1}]]
records=np.array([[r[k] for k in fields] for r in rows],np.int64)
expected=np.array([r['bank_id'] for r in R]+[-1]*(3*len(R)),np.int64)
def fixtures(r):
 # Normalized minimal legal function, not a recovered entire function.
 base=r['src_begin'];j=r['row']-base;O=r['dst_end']-base+1;V=3;h=np.zeros((O,16),np.int64);a=np.zeros((O,14),np.int64);h[:,11]=-1;h[j,[0,1,10,11]]=[r['opcode'],r['width'],64,1];a[j,:4]=[1,1,1,0];owner=np.zeros(V,np.int64);bank=np.zeros(V,np.int64);w=np.full(V,r['width'],np.int64);begin=np.array([0,j,0],np.int64);end=np.array([j,O-1,0],np.int64);home=np.array([r['src_home'],r['dst_home'],-1],np.int64);lo=np.zeros(1,np.uint32);mp=np.full(((O+63)//64)*64,-1,np.int64);mp[:O]=np.arange(O);inverse=np.arange(O,dtype=np.int64);status=np.zeros(1,np.uint32);d=dict(map=mp,length=np.array([O],np.int64),base=np.zeros(1,np.int64),inverse=inverse,prod=status.copy(),ms=status.copy(),rs=status.copy(),count=np.array([O],np.int64),h=h,a=a,owner=owner,bank=bank,width=w,begin=begin,end=end,lo=lo,home=home,table=T.copy(),gain=np.zeros(O,np.int64));
 for case in ['good','liveout','interference','bad_table','same_home','invalid_status','bad_map']:
  q={k:v.copy() for k,v in d.items()}
  if case=='liveout':q['lo'][0]=1
  if case=='interference':q['home'][2]=home[0];q['begin'][2]=j;q['end'][2]=j
  if case=='bad_table':
   if r['opcode']==97:q['h'][j,0]=999
   else:q['table'][r['bank_id']]=-1
  if case=='same_home':q['home'][1]=home[0]
  if case=='invalid_status':q['ms'][0]=1
  if case=='bad_map':q['inverse'][j]=-1
  want=np.zeros(O,np.int64);want[j]=case=='good';yield O,V,q,want,case

def bswap_records():
 # These are the eight archived R10 rule IDs, normalized to the native tied
 # operation adapter. IDs 12/13/15/17 bind BSWAP32; 21/22/24/26 bind BSWAP64.
 for rid,w,op in [(12,32,97),(13,32,97),(15,32,97),(17,32,97),
                  (21,64,97),(22,64,97),(24,64,97),(26,64,97)]:
  yield dict(bank_id=rid,opcode=op,width=w,src_begin=0,src_end=2,
             dst_begin=2,dst_end=3,src_home=3,dst_home=12,row=2)

def main():
 p=argparse.ArgumentParser();g=p.add_mutually_exclusive_group(required=True);g.add_argument('--cpu');g.add_argument('--cubin',type=Path);p.add_argument('--device',type=int,default=0);p.add_argument('--bswap-only',action='store_true');z=p.parse_args();d=None
 if z.cpu:
  lib=ct.CDLL(z.cpu);lib.r17_lane.argtypes=[I]
  def run(name,n,scalars,arrays,outputs):
   fn=getattr(lib,name);fn.argtypes=[I]*len(scalars)+[ct.c_void_p]*len(arrays)
   for j in range(n):lib.r17_lane(j);fn(*scalars,*[ct.c_void_p(x.ctypes.data) for x in arrays])
   return [arrays[i] for i in outputs]
 else:
  sys.path.insert(0,str(H.parent/'native_phase_banks'));from gpu_check import Driver
  d=Driver(z.device,z.cubin)
  def run(name,n,scalars,arrays,outputs):
   b=[d.buf(x) for x in arrays];d.run(name,n,*[I(x) for x in scalars],*b);d.check(d.sync(),'R17 sync');r=[d.get(b[i],arrays[i]) for i in outputs];d.clear();return r
 try:
  if not z.bswap_only:
   y,x=run('ncc_r17_ra_replay',len(records),[len(records)],[records,np.zeros(len(records),np.int64),np.zeros((len(records),1024),np.float32)],[1,2]);assert np.array_equal(y,expected),(y,expected);assert np.allclose(x,np.vstack([F['positive'],F['negative']]),atol=1e-6);print('PASS native feature and inference replay',len(records),flush=True)
  br=list(bswap_records());brs=np.array([[r[k] for k in fields] for r in br],np.int64);by=np.full(len(br),15,np.int64)
  bout,=run('ncc_r17_ra_replay',len(br),[len(br)],[brs,np.zeros(len(br),np.int64),np.zeros((len(br),1024),np.float32)],[1]);assert np.array_equal(bout,by),(bout,by);print('PASS BSWAP selector replay',len(br),flush=True)
  n=0
  if not z.bswap_only:
   for r in R:
    for O,V,q,want,case in fixtures(r):
     out,=run('ncc_r17_ra_propose',O,[O,V,1,1,1,1],list(q.values()),[len(q)-1]);assert np.array_equal(out,want),(r,case,out,want);n+=1
  bswap_n=0
  for r in bswap_records():
   for O,V,q,want,case in fixtures(r):
    out,=run('ncc_r17_ra_propose',O,[O,V,1,1,1,1],list(q.values()),[len(q)-1]);assert np.array_equal(out,want),(r,case,out,want);bswap_n+=1
  if not z.bswap_only:print('PASS proposal legality fixtures',n,flush=True)
  print('PASS BSWAP32/64 rule bindings and guard fixtures',bswap_n,flush=True)
 finally:
  if d:d.close()
if __name__=='__main__':main()
