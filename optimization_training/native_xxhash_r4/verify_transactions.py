"""Independent concrete evaluation of actual before/after transaction roots."""
import json
from pathlib import Path
import numpy as np
P=Path(__file__).resolve().parent;f=np.load(P/'fixture.npz',allow_pickle=False);plan=f['plan_0'];rng=np.random.default_rng(3419);results=[]
for i in np.flatnonzero(plan[:,0]>=0):
 q=int(plan[i,0]);w=32 if f['rows'][i,1]==7 else 64;dt=np.uint32 if w==32 else np.uint64;mask=(1<<w)-1;N=65536;env={}
 def evaluate(j,rows,args,live,memo):
  if j in memo:return memo[j]
  assert live[j];op=int(rows[j,0]);t=int(rows[j,1]);sw=8<<((t-2)//2) if 2<=t<=9 else 0
  if op==3:v=np.full(N,int(rows[j,5])&((1<<sw)-1),dtype=dt)
  elif op==34:
   x=int(args[j,0]);assert rows[x,0]==3;st=int(rows[x,1]);ow=8<<((st-2)//2);n=int(rows[x,5])&((1<<ow)-1)
   if sw>ow and st%2==0 and n>>(ow-1):n-=1<<ow
   v=np.full(N,n&((1<<sw)-1),dtype=dt)
  elif op in (7,8,9,14,15,16,17,18,19):
   a,b=[evaluate(int(x),rows,args,live,memo) for x in args[j,:2]]
   if op==7:v=a+b
   elif op==8:v=a-b
   elif op==9:v=a*b
   elif op==14:v=a&b
   elif op==15:v=a|b
   elif op==16:v=a^b
   elif op==17:v=a<<b
   elif op==19:v=a>>b
   else:raise AssertionError('unexpected signed shift in this fixture')
  else:
   if j not in env:
    env[j]=rng.integers(0,np.iinfo(dt).max,size=N,dtype=dt,endpoint=True);env[j][:4]=[0,1,mask,1<<(w-1)]
   v=env[j]
  memo[j]=v;return v
 a=evaluate(int(i),f['rows'],f['args'],f['live'],{});b=evaluate(int(i),f['rows_0'],f['args_0'],f['live_0'],{});assert np.array_equal(a,b);results.append(dict(root=int(i),width=w,comparisons=N,exact=N,index=int(plan[i,6])))
report={'scope':'concrete value comparison of committed roots from archived native SSA; independent of model feature parity; not full-library executable validation','results':results,'comparisons':sum(x['comparisons'] for x in results)};(P/'transaction_check.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
