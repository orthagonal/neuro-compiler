"""Train and replay the unified RegAlloc locator/selector on fixed tensors."""
from __future__ import annotations
import argparse, hashlib, json, random, time
from pathlib import Path
import numpy as np
import torch
from torch import nn

ROOT=Path(__file__).resolve().parents[2]
HERE=Path(__file__).resolve().parent
DEFAULT=ROOT/'optimization_training/banks/regalloc/training_features.npz'
SEED=43117

def dump(p,x): p.write_text(json.dumps(x,indent=2)+'\n',encoding='utf-8')
def net(n): return nn.Sequential(nn.Linear(1024,128),nn.ReLU(),nn.Linear(128,n))
def metrics(loc,sel,X,Y,T,mask,seen):
    with torch.no_grad():
        lp=loc(X).flatten()>0; pred=sel(X).argmax(1)
        right=T[torch.arange(len(X)),pred]
        pos=mask&Y; neg=mask&~Y; covered=pos&(T&seen).any(1)
        return {'groups':int(mask.sum()),'positive':int(pos.sum()),'negative':int(neg.sum()),
          'locator_hits':int((lp&pos).sum()),'locator_false':int((lp&neg).sum()),
          'selector_hits':int((right&pos).sum()),'joint_hits':int((lp&right&pos).sum()),
          'seen_class_positive':int(covered.sum()),'seen_class_joint':int((lp&right&covered).sum())}

def train(X,Y,T,mask,epochs,threads,device):
    torch.manual_seed(SEED); np.random.seed(SEED); random.seed(SEED)
    torch.set_num_threads(threads)
    X=torch.tensor(X,dtype=torch.float32,device=device); Y=torch.tensor(Y,dtype=torch.bool,device=device)
    T=torch.tensor(T,dtype=torch.bool,device=device); mask=torch.tensor(mask,dtype=torch.bool,device=device)
    loc=net(1).to(device); sel=net(T.shape[1]).to(device)
    ol=torch.optim.AdamW(loc.parameters(),lr=.003); os=torch.optim.AdamW(sel.parameters(),lr=.003)
    ix=torch.where(mask)[0]; ip=torch.where(mask&Y)[0]
    if not len(ix) or not len(ip): raise ValueError('training split needs positive and negative rows')
    pw=torch.tensor(max(.1,float((~Y[ix]).sum()/Y[ix].sum())),device=device)
    for _ in range(epochs):
        for b in ix[torch.randperm(len(ix),device=device)].split(256):
            ol.zero_grad(); loss=nn.functional.binary_cross_entropy_with_logits(loc(X[b]).flatten(),Y[b].float(),pos_weight=pw)
            loss.backward(); ol.step()
        for b in ip[torch.randperm(len(ip),device=device)].split(256):
            os.zero_grad(); logp=nn.functional.log_softmax(sel(X[b]),dim=-1)
            loss=-torch.logsumexp(logp.masked_fill(~T[b],-torch.inf),dim=1).mean()
            loss.backward(); os.step()
    return loc,sel,X,Y,T,mask

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('--data',type=Path,default=DEFAULT); ap.add_argument('--out',type=Path,default=HERE/'experimental_bank'); ap.add_argument('--epochs',type=int,default=25); ap.add_argument('--threads',type=int,default=2); ap.add_argument('--device',default='cpu'); a=ap.parse_args()
    z=np.load(a.data,allow_pickle=False); X=z['features'].astype(np.float32); positive=z['positive'].astype(bool); hold=z['holdout'].astype(bool); ids=z['selector_ids'].astype(np.int64)
    packed=z['selector_targets']; T=np.unpackbits(packed,axis=1)[:,:len(ids)].astype(bool)
    if X.shape!=(len(positive),1024) or len(hold)!=len(X) or T.shape!=(len(X),len(ids)): raise ValueError('tensor dimensions do not match source bank')
    # Features and targets come from the existing 39-row tensor contract.
    # The hash-defined holdout is retained so baseline comparisons are exact.
    trainmask=~hold; start=time.time()
    loc,sel,TX,TY,TT,TM=train(X,positive,T,trainmask,a.epochs,a.threads,a.device)
    seen=TT[TM].any(0); holdout=metrics(loc,sel,TX,TY,TT,~TM,seen)
    holdout_observed=metrics(loc,sel,TX,TY,TT,(~TM)&TY,seen)
    # Refit on every row for production-style training replay diagnostics.
    fl,fs,FX,FY,FT,FM=train(X,positive,T,np.ones(len(X),bool),a.epochs,a.threads,a.device)
    full=metrics(fl,fs,FX,FY,FT,FM,FT.any(0)); full_obs=metrics(fl,fs,FX,FY,FT,FM&FY,FT.any(0))
    a.out.mkdir(parents=True,exist_ok=True)
    selector_map=[int(x) for x in ids]
    for name,model in [('locator',fl),('selector',fs)]:
        torch.save({'schema':'regalloc-deterministic-tensor-v1','phase':'regalloc','network':name,'feature_dim':1024,
          'selector_ids':selector_map if name=='selector' else None,'state_dict':{k:v.cpu() for k,v in model.state_dict().items()},'production_ready':False},a.out/f'{name}.pt')
    # Stable lower-ID tie breaking is explicit in this inference contract.
    report={'schema':'regalloc-unified-training-report-v1','device':a.device,'epochs':a.epochs,'seed':SEED,
      'input':str(a.data.relative_to(ROOT) if a.data.is_relative_to(ROOT) else a.data),'rows':len(X),'positive_rows':int(positive.sum()),
      'negative_rows':int((~positive).sum()),'trained_ids':selector_map,'baseline_report':str((ROOT/'optimization_training/banks/regalloc/model_report.json').relative_to(ROOT)),
      'holdout':holdout,'holdout_observed':holdout_observed,'full_replay':full,'full_observed_replay':full_obs,
      'seconds':round(time.time()-start,3),'production_ready':False,
      'selector_contract':'fixed deterministic feature tensors; sigmoid locator; selector logits mapped by stable selector_ids; argmax ties resolve to lowest slot'}
    dump(a.out/'training_report.json',report)
    tensor_path=a.out/'training_tensors.npz'; np.savez_compressed(tensor_path,features=X,positive=positive,selector_targets=np.packbits(T,axis=1),selector_ids=ids,holdout=hold,graph_sha256=z['graph_sha256'])
    config={'schema':'regalloc-deterministic-tensor-v1','feature_dim':1024,'hidden':128,'seed':SEED,'epochs':a.epochs,'selector_ids':selector_map,'source_tensor_sha256':hashlib.sha256(a.data.read_bytes()).hexdigest(),'production_ready':False}
    dump(a.out/'training_config.json',config)
    source_bank=json.loads((HERE/'bank.json').read_text(encoding='utf-8'))
    source_bank['selector_contract']=report['selector_contract']
    source_bank['selector_slots']=[{'slot':i,'phase_id':int(pid)} for i,pid in enumerate(selector_map)]
    source_bank['checkpoint_files']={'locator':'locator.pt','selector':'selector.pt'}
    source_bank['training_report']='training_report.json'
    source_bank['production_ready']=False
    dump(a.out/'bank.json',source_bank)
    print(json.dumps(report,indent=2))
if __name__=='__main__': main()
