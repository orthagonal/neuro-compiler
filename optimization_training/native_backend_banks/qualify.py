"""Exact CPU/GPU kernel replay. CPU mode is offline qualification only."""
import argparse,ctypes as ct,sys
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent
I=ct.c_longlong
class CPU:
 def __init__(self,p):self.dll=ct.CDLL(str(p.resolve()))
 def buf(self,x):return x.copy()
 def run(self,name,n,*args):
  f=getattr(self.dll,name)
  for j in range(n):self.dll.r16_lane(I(j));f(*[ct.c_void_p(a.ctypes.data) if isinstance(a,np.ndarray) else a for a in args])
 def get(self,d,like):return d.copy()
 def clear(self):pass
 def close(self):pass

def launch(d,name,n,x,*fields):
 g={k:d.buf(v) for k,v in x.items()};d.run('ncc_r16_'+name,n,*[g[k] if isinstance(k,str) else I(k) for k in fields]);o={k:d.get(g[k],v) for k,v in x.items()};d.clear();return o

def rotate(d,f,prefix):
 x={k:f[prefix+k].copy() for k in ('counts','rows','args','live','mem','call','targets','phi','producer')};C=len(x['rows']);h=f['headers'];a=f['operands'];O=len(h);x.update(h=h,a=a,ms=np.zeros(1,np.uint32),mc=np.array([O],np.int64),stats=np.zeros(3,np.int64));x.update({k:np.full(C,-1,np.int64) for k in ('root','left','right','input','imm')});p=launch(d,'rotate_plan',C,x,C,O,len(x['phi']),'counts','rows','args','live','mem','call','targets','phi','producer','ms','mc','h','a','root','left','right','input','imm','stats');q=launch(d,'rotate_commit',C,p,C,'root','left','right','input','imm','h','a','stats');assert np.array_equal(q['stats'],f[prefix+'expected_stats']);assert np.array_equal(q['h'],f[prefix+'expected_h']);assert np.array_equal(q['a'],f[prefix+'expected_a']);print('PASS rotate replay',prefix,q['stats'].tolist(),flush=True)
 # Additional users invalidate the selected shift's single-use certificate.
 i=np.flatnonzero(p['root']>=0)[0];bad={k:v.copy() for k,v in x.items()};j=p['left'][i];use=p['root'][i];bad['a'][use,6:8]=[1,bad['h'][j,11]];p2=launch(d,'rotate_plan',C,bad,C,O,len(x['phi']),'counts','rows','args','live','mem','call','targets','phi','producer','ms','mc','h','a','root','left','right','input','imm','stats');assert p2['root'][i]==-1;print('PASS rotate conflicting use rejected',flush=True)

def bridge(d):
 # Exact descriptor form of the archived frozen IMUL carrier.
 cases=[(w,k,r) for w in (32,64) for k in range(1,w) for r in range(16) if r!=4];N=len(cases);ph=np.zeros((N,16),np.int64);pa=np.zeros((N,14),np.int64);h=np.zeros((N,8),np.int64);a=np.zeros((N,21),np.int64);want=np.zeros((N,15),np.uint8);lens=np.zeros(N,np.int64)
 for j,(w,k,r) in enumerate(cases):
  ph[j,[0,1,13]]=[139,w,-1];pa[j,:6]=[2,r,2,r,4,k];h[j]=[42,0,j,0,-1,0,-1,j];a[j]=[1,r,w,-1,1,0,-1,1,r,w,-1,1,0,-1,2,0,0,-1,1,k,-1];b=([0x48|(r>>3)] if w==64 or r>=8 else []);b=([0x41] if w==32 and r>=8 else b);b+=[0xc1,0xc0|(r&7),k];want[j,:len(b)]=b;lens[j]=len(b)
 x=dict(pc=np.array([N],np.int64),ph=ph,pa=pa,valid=np.ones(1,np.uint8),err=np.zeros(1,np.uint32),nc=np.array([N],np.int64),rowmap=np.arange(N+1,dtype=np.int64),h=h,a=a,wide=np.zeros((N,15),np.uint8),shorter=np.zeros((N,15),np.uint8),ll=np.zeros(N,np.int64),sl=np.zeros(N,np.int64),cursor=np.zeros(N,np.int32));x=launch(d,'lower_mask',N,x,N,N,'pc','ph','pa','valid','err');assert not x['err'][0] and np.all(x['ph'][:,0]==np.where(ph[:,1]==32,56,69));x=launch(d,'lower_restore',N,x,N,N,N,'pc','ph','pa','rowmap','nc','h','a','valid','err');assert not x['err'][0] and np.array_equal(x['ph'],ph) and np.all(x['h'][:,0]==139);x=launch(d,'encode_mask',N,x,N,'nc','h','valid');assert np.all(x['h'][:,0]==-1);x=launch(d,'encode_restore',N,x,N,'nc','h','a','valid','wide','shorter','ll','sl','err','cursor');assert not x['err'][0] and np.array_equal(x['wide'],want) and np.array_equal(x['shorter'],want) and np.array_equal(x['ll'],lens) and np.array_equal(x['sl'],lens);print('PASS carrier/rotate encoding descriptors',N,flush=True)
 # RSP is not an admitted carrier. Wrong register tie is rejected.
 bad=dict(pc=np.array([1],np.int64),ph=ph[:1].copy(),pa=pa[:1].copy(),valid=np.ones(1,np.uint8),err=np.zeros(1,np.uint32));bad['pa'][0,[1,3]]=4;y=launch(d,'lower_mask',1,bad,1,1,'pc','ph','pa','valid','err');assert y['err'][0] and y['ph'][0,0]==139;print('PASS invalid physical carrier rejected',flush=True)

def schedule(d,f):
 compat=np.eye(18,dtype=np.int64)[1:];S=len(compat);x=dict(cnt=np.full(S,2,np.int64),compat=compat,cert=compat.copy(),bad=np.zeros(S,np.uint32),proposal=np.zeros(S,np.int64),flags=np.zeros(S,np.int64),stats=np.zeros(3,np.int64));y=launch(d,'mir_select',S,x,S,2,'cnt','compat','cert','bad','proposal','flags','stats');assert np.array_equal(y['proposal'],f['mir_expected']);assert np.array_equal(y['stats'],f['mir_stats']);print('PASS exact MIR scheduling shape replay',y['stats'].tolist(),flush=True)
 x['cert'][:]=0;x['proposal'][:]=0;y=launch(d,'mir_select',S,x,S,2,'cnt','compat','cert','bad','proposal','flags','stats');assert not np.any(y['proposal']);print('PASS uncertified MIR schedules rejected',flush=True)

def ra(d,f):
 x={k:f['ra_'+k] for k in ('h','a','owner','bank','width','begin','end','home')};O=len(x['h']);V=len(x['owner']);x.update(count=np.array([O],np.int64),ms=np.zeros(1,np.uint32),rs=np.zeros(1,np.uint32),prod=np.zeros(1,np.uint32),stats=np.zeros(3,np.int64));y=launch(d,'ra_probe',O,x,O,V,'count','h','a','owner','bank','width','begin','end','home','ms','rs','prod','stats');assert np.array_equal(y['stats'],f['ra_stats']);assert np.array_equal(y['home'],x['home']);print('PASS RA diagnostic (no home mutation)',y['stats'].tolist(),flush=True)

def main():
 p=argparse.ArgumentParser();g=p.add_mutually_exclusive_group(required=True);g.add_argument('--cubin',type=Path);g.add_argument('--cpu',type=Path);a=p.parse_args();f=np.load(HERE/'fixture.npz',allow_pickle=False)
 if a.cpu:d=CPU(a.cpu)
 else:
  sys.path.insert(0,str(HERE.parent/'native_phase_banks'));from gpu_check import Driver;d=Driver(0,a.cubin)
 try:
  for prefix in ('pre_','post_'):rotate(d,f,prefix)
  bridge(d);schedule(d,f);ra(d,f)
 finally:d.close()
 print('PASS R16 '+('CPU' if a.cpu else 'CUDA')+' qualification')
if __name__=='__main__':main()
