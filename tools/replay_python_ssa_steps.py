import sys
from pathlib import Path
import torch
import numpy as np
sys.path.insert(0, r'C:\GitHub\neuro-compiler-integrated')
from windows_target.round10_ssa import run
from windows_target.g2_ssa import rewrite

src=Path(sys.argv[1]); out=Path(sys.argv[2]); out.mkdir(parents=True,exist_ok=True)
def load(name,dtype,shape): return torch.from_numpy(np.fromfile(src/name,dtype=dtype)).reshape(shape).cuda()
B=1; C=44352; P=29568; K=1852; E=14784; G=3696; F=7
rows=load('py11_rows.bin',np.int64,(B,C,7)); args=load('py11_args.bin',np.int64,(B,C,32)); live=load('py11_live.bin',np.uint8,(B,C))
def q(name,dt,w): return load('py11_'+name+'.bin',dt,(B,w))
meta={k:q(k,np.uint8 if k in ('active','reach') else np.int64,w) for k,w in [('rep',C),('active',C),('mem',C),('targets',C*2),('order',E),('reach',K),('origins',463),('lp',K+1)] if (src/('py11_'+k+'.bin')).exists()}
meta['edges']=load('py11_edges.bin',np.int64,(B,G,2)); meta['blocks']=load('py11_blocks.bin',np.int64,(B,K,4)); meta['order']=load('py11_order.bin',np.int64,(B,E)); meta['phi']=load('py11_phi.bin',np.int64,(B,P,3)); meta['call']=torch.full((B,C),-1,dtype=torch.int64,device='cuda')
counts={k:torch.tensor([v],device='cuda',dtype=torch.int64) for k,v in zip(('n','nl','nb','ne','nphi','nedge','nu','nf'),(11508,8689,465,2819,4056,556,1,7))}
desc={'rows':rows,'args':args,'live':live,'counts':counts,'metadata':meta,'producer_status':torch.zeros((B,),device='cuda',dtype=torch.uint32)}
allow=torch.ones((B,),device='cuda',dtype=torch.bool)
d,g2=rewrite(desc); d,r=run(d,allow); torch.cuda.synchronize()
for name,x in [('rows',d['rows']),('args',d['args']),('live',d['live']),('rep',d['metadata']['rep']),('phi',d['metadata']['phi']),('active',d['metadata']['active']),('mem',d['metadata']['mem'])]: x.detach().cpu().numpy().tofile(out/('step_'+name+'.bin'))
print('g2',g2.detach().cpu().tolist(),{k:(v.detach().cpu().tolist() if torch.is_tensor(v) else v) for k,v in r.items()})
