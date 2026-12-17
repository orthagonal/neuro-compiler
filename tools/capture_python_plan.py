import json, sys
from pathlib import Path
import torch
sys.path.insert(0, r'C:\GitHub\neuro-compiler-integrated')
from bench_c17_llvm_quick import ROOT
from benchmark_hybrid_v2 import tokenize
from d5_frontend import Frontend
from d512_workspace import Workspace
from resident_integration import public
from resident_integration.capacity import from_shape
from semantic_e import analyze, layout, infer_expressions, lower_structured_plan
from windows_target.round11_driver import plan_only as plan11, initial as initial11

src=Path(sys.argv[1]); out=Path(sys.argv[2]); data=src.read_bytes()
vocab=json.loads((ROOT/'selfhost/assets/vocab.json').read_text())['terminals']
ts,sp,sn=tokenize(data,vocab); dev=torch.device('cuda:0'); f=Frontend(ROOT,dev); public.warmup(dev)
inputs=(torch.tensor(ts,device=dev),torch.tensor(sp,device=dev),torch.tensor(list(data),device=dev,dtype=torch.uint8),torch.tensor(sn,device=dev))
workspace=Workspace(dev,1<<30,growth=1); n=len(ts)
opts=dict(partition=dict(target=n,window=n,rows_per_token=4,entries_per_token=1024,edge_per_token=32,max_bytes=(1<<30)-4096,candidates=4096,chunk=64,forest_chunk=64),window_ast=True,workspace=workspace)
env=from_shape(n,len(data),formals=64,conservative=1); sem=env.semantic(); print('semantic_config', {k:sem[k] for k in ('local_capacity','phi_capacity','dependency_capacity','reach_rounds','undef_rounds','live_rounds') if k in sem}); s=public.prepare_tokens(f,*inputs,frontend_options=opts); e=analyze(s); lay=layout(s,e,rounds=sem['layout_rounds']); x=infer_expressions(s,e,lay,rounds=32,formal_capacity=64,**sem['literal_capacity'])
captured={}
def capture(frame,event,arg):
    if event=='return' and frame.f_code.co_name=='lower_structured_plan': captured.update(frame.f_locals)
sys.setprofile(capture)
try: p=lower_structured_plan(s,e,x,**sem['plan_capacity'])
finally: sys.setprofile(None)
torch.cuda.synchronize(); out.mkdir(parents=True,exist_ok=True)
try:
    d11=plan11(s,env); o11=initial11(d11,env.semantic()); torch.cuda.synchronize()
    for k in ('rows','args','live','rep','phi','active','mem','targets','edges','order','reach','blocks','origins','lp'):
        q=o11['metadata'][k] if k in o11['metadata'] else o11[k]
        q.detach().cpu().numpy().tofile(out/('py11_'+k+'.bin'))
    print('python11', {k:tuple((o11['metadata'][k] if k in o11['metadata'] else o11[k]).shape) for k in ('rows','args','live','rep','phi','active','mem','targets','edges','order','reach','blocks','origins','lp')})
except Exception as exc:
    print('python11_failed',type(exc).__name__,str(exc))
print('captured', [k for k in captured if isinstance(captured[k],torch.Tensor)][:120])
for k in ('br','bp','block_sort','block_mask','alloc_key'):
    if k in captured and isinstance(captured[k],torch.Tensor): captured[k].detach().cpu().numpy().tofile(out/(k+'.bin'))
for k in ('flags','is_if','is_for','is_while','is_do','expr_cf','label','slab','scase','sw','fn','control','alloc_rank','enter','leave','mr','mv','mi','sr','rank','block','perm','keys','allrank','allmask'):
    if k in captured and isinstance(captured[k],torch.Tensor): captured[k].detach().cpu().numpy().tofile(out/(k+'.bin'))
shapes={k:list(v.shape) for k,v in captured.items() if k in ('br','bp','block_sort','block_mask','alloc_key') and isinstance(v,torch.Tensor)}
shapes.update({k:list(v.shape) for k,v in p.items() if isinstance(v,torch.Tensor) and k in ('ev','args','blocks','origins','order','targets','mem')})
(out/'shapes.json').write_text(json.dumps(shapes))
for k in ('ev','args','rows','origins','order','targets','mem','blocks','vp','vt'):
    if k in p and isinstance(p[k],torch.Tensor): p[k].detach().cpu().numpy().tofile(out/(k+'.bin'))
(out/'counts.json').write_text(json.dumps({k:int(p[k]) for k in ('nf','nb','nv','ne','nedge','nu')}))
print({k:int(p[k]) for k in ('nf','nb','nv','ne','nedge','nu')})
