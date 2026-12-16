"""Common CPU and CUDA qualification launch sequence. No production host execution."""
import ctypes as ct
import numpy as np

def schedule(a,run):
 C=len(a['rows']);E=len(a['order']);N=len(a['blocks']);F=int(a['counts'][7]);G=len(a['edges']);P=len(a['phi']);M=G+P
 def go(name,lanes,*args):
  if lanes:run('ncc_xr5_'+name,lanes,*args)
 go('init',max(C,N,F,8),C,N,F,'rank','term','last','number','seen','choice','old','next','entry','bad','stats')
 go('header',1,C,E,N,F,G,P,'counts','producer','bad')
 go('rank',C,C,E,'counts','order','rank','bad')
 go('index',max(C,N),C,N,F,'counts','rows','blocks','live','reach','rank','term','last','number','entry','bad')
 go('edges',G,G,'counts','rows','targets','blocks','edges','term','seen','bad')
 go('propose',N,N,'counts','rows','args','targets','mem','call','blocks','live','rank','term','last','number','seen','entry','choice','bad','stats')
 go('reach',F*128,N,F,'counts','rows','targets','blocks','term','number','choice','entry','old','next','bad')
 go('validate',max(C,N),C,N,P,'counts','rows','args','targets','mem','phi','live','rank','term','number','choice','old','next','bad','stats')
 go('flags',M,G,P,'counts','rows','targets','edges','phi','term','choice','next','flags','bad')
 x,y='flags','scan0';step=1
 while step<M:
  go('scan',M,M,step,x,y);x,y=y,'scan1' if y=='scan0' else 'scan0';step*=2
 go('clear_output',max(G,P),G,P,'e2','p2')
 go('pack',M,G,P,'edges','phi','flags',x,'bad','e2','p2')
 go('commit_rows',max(C,N),C,N,'counts','rows','args','targets','live','active','reach','term','choice','old','next','bad','stats')
 go('commit_meta',max(G,P,1),G,P,'counts','edges','phi','e2','p2',x,'bad','stats')

def workspace(a):
 C=len(a['rows']);N=len(a['blocks']);F=int(a['counts'][7]);G=len(a['edges']);P=len(a['phi']);M=G+P
 a={k:np.ascontiguousarray(v).copy() for k,v in a.items()}
 for k,n in [('rank',C),('term',N),('last',N),('number',N),('seen',2*N),('choice',N),('old',N),('next',N),('entry',F),('bad',1),('stats',8),('flags',max(M,1)),('scan0',max(M,1)),('scan1',max(M,1))]:a[k]=np.zeros(n,np.int32)
 a['e2']=np.zeros((G,2),np.int64);a['p2']=np.zeros((P,3),np.int64)
 return a

def cpu(a,lib):
 a=workspace(a);lib.xr5_set_lane.argtypes=[ct.c_int];lib.xr5_set_lane.restype=None
 def run(name,n,*fields):
  f=getattr(lib,name);f.restype=None;f.argtypes=[ct.c_void_p if isinstance(k,str) else ct.c_longlong for k in fields];args=[ct.c_void_p(a[k].ctypes.data) if isinstance(k,str) else ct.c_longlong(k) for k in fields]
  for i in range(n//128 if name=='ncc_xr5_reach' else n):lib.xr5_set_lane(i);f(*args)
 schedule(a,run);return a
