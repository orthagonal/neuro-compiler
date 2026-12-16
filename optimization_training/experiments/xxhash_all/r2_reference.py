"""Offline two-network experiment. No production export or rewrite."""
import argparse, collections, hashlib, json, zipfile, math
from pathlib import Path
import numpy as np
import torch
from torch import nn
OP={'v':1,'c':2,'add':3,'sub':4,'mul':5,'and':6,'or':7,'xor':8,'shl':9,'lshr':10,'ashr':11}
B3={7:'add',8:'sub',9:'mul',14:'and',15:'or',16:'xor',17:'shl',18:'ashr',19:'lshr'}
COMM={'add','mul','and','or','xor'}
def sha(b):return hashlib.sha256(b).hexdigest()
def graph(g,i):
 n=g['nodes'][i];o=n['op'];a=n['attrs'];return ('v',a['position']) if o=='input' else ('c',int(a['value'])) if o=='const' else (o,*(graph(g,j) for j in n['operands']))
def walk(t):
 yield t
 if t[0] not in ('v','c'):
  for a in t[1:]:yield from walk(a)
def variants(t):
 yield t
 if t[0] in COMM and t[1]!=t[2]:yield (t[0],t[2],t[1])
def match(p,t,bind=None):
 # Exact ordered typed tree, with input placeholders. Commuted root is handled by caller.
 if bind is None:bind={}
 if p[0]=='v':
  if p[1] in bind:return bind[p[1]]==t
  bind[p[1]]=t;return True
 if p[0]!=t[0] or len(p)!=len(t):return False
 if p[0]=='c':return p==t
 return all(match(x,y,bind) for x,y in zip(p[1:],t[1:]))
def feature(t,w):
 # K5-style unfolded 31-position representation. Crop output flag is always 1.
 x=np.zeros(3350,np.float32);seen={}
 for p in range(31):
  v=t
  for b in bin(p+1)[3:]:
   if v is None or v[0] in ('v','c'):v=None;break
   v=v[1+int(b)]
  k=OP[v[0]] if v is not None and t[0] not in ('v','c') else 0
  q=x[p*108:(p+1)*108];q[k]=1
  first=seen.setdefault(v,p) if k else 31;q[12+first]=1
  if k==2:q[44:44+w]=[(v[1]>>i)&1 for i in range(w)]
 x[-2]=w/64;x[-1]=1;return x

def load_bank(z):
 proofs={Path(n).stem:n for n in z.namelist() if n.endswith('.smt2')}
 rows=[json.loads(l) for l in z.read('bank/bank-candidates.jsonl').splitlines()];bank=[];rejected=collections.Counter()
 for r in rows:
  if r['objective']['after_ops']>=r['objective']['before_ops']:rejected['no_abstract_op_reduction']+=1;continue
  v=r['verification'];h=v['proof_sha256']
  if v['status']!='proved' or h not in proofs or sha(z.read(proofs[h]))!=h:rejected['proof_missing_or_mismatch']+=1;continue
  g,hg=r['before'],r['after'];w=g['nodes'][0]['type']['bits'];p=graph(g,g['outputs'][0]);q=graph(hg,hg['outputs'][0])
  if not all(n[0] in OP for t in (p,q) for n in walk(t)):rejected['outside_k5_opcode_subset']+=1;continue
  if any(n['type']['bits']!=w for G in (g,hg) for n in G['nodes']):rejected['mixed_width']+=1;continue
  bank.append(dict(r,experiment_index=len(bank),width=w,src=p,dst=q))
 return rows,bank,dict(rejected)
def labels(t,w,bank):
 return [e['experiment_index'] for e in bank if w==e['width'] and any(match(e['src'],v) for v in variants(t))]
def collect_teacher(bank):
 # Retain repeated teacher observations as weights, but cap the effect. Subroots provide candidate negatives.
 out=[]
 for e in bank:
  for t in sorted(set(walk(e['src'])),key=repr):
   if t[0] in ('v','c'):continue
   for v in variants(t):out.append((feature(v,e['width']),labels(v,e['width'],bank),min(4,len(e['observations'])),e['candidate_id']))
 return out

def native(z,stage,bank):
 p='optimizer_trace/unit0_'+stage+'_';rows=np.frombuffer(z.read(p+'rows.i64'),'<i8').reshape(-1,7);args=np.frombuffer(z.read(p+'args.i64'),'<i8').reshape(-1,32);live=np.frombuffer(z.read(p+'live.u8'),'u1');n=len(rows)
 def width(i):
  t=int(rows[i,1]);return 8<<((t-2)//2) if 2<=t<=9 else 0
 def lit(i,fn):
  if not (0<=i<n and live[i] and rows[i,3]==fn and width(i)):return None
  r=rows[i];w=width(i)
  if r[0]==3:return int(r[5])%(1<<w)
  if r[0]==34 and np.all(args[i,1:]==-1):
   j=int(args[i,0]);sw=width(j) if 0<=j<n else 0
   if sw and live[j] and rows[j,0]==3 and rows[j,3]==fn:
    v=int(rows[j,5])%(1<<sw)
    if w>sw and not rows[j,1]&1 and v>>(sw-1):v-=1<<sw
    return v%(1<<w)
  return None
 def tree(i,w,fn,depth,seen):
  if not (0<=i<n and live[i] and rows[i,3]==fn and width(i)==w):return None
  v=lit(i,fn)
  if v is not None:return ('c',v)
  op=B3.get(int(rows[i,0]))
  if depth==0 or i in seen or not op or not np.all(args[i,2:]==-1):return ('v',i)
  a,b=(tree(int(j),w,fn,depth-1,seen|{i}) for j in args[i,:2])
  if a is None or b is None:return ('v',i)
  if op in ('shl','lshr','ashr') and (b[0]!='c' or b[1]>=w):return ('v',i)
  return (op,a,b)
 out=[];meta=[]
 # Research structural matches, not native transaction proof: dominance, definedness, live-outs remain unverified.
 for i in range(n):
  w=width(i);fn=int(rows[i,3]);o=int(rows[i,0])
  if not live[i] or not w or o not in B3:continue
  t=tree(i,w,fn,16,set())
  if t is None or t[0] in ('v','c'):continue
  ids=labels(t,w,bank);out.append((feature(t,w),ids,1,str(fn)));meta.append({'row':i,'function_id':fn,'width':w,'matches':ids})
 return out,meta

def load_trunk(z):
 manifest=json.loads(z.read('selfhost/assets/manifests/native_e8/assets/manifest.json'))['root_model']['parameters'];m=nn.Sequential(nn.Linear(3350,128),nn.LayerNorm(128),nn.GELU(),nn.Linear(128,128),nn.GELU(),nn.Linear(128,643));sd={}
 for k,v in manifest.items():
  raw=z.read('selfhost/assets/weights/native_e8/assets/root_'+k+'.f32');assert sha(raw)==v['sha256'];sd[k.removeprefix('net.')]=torch.from_numpy(np.frombuffer(raw,dtype='<f4').copy().reshape(v['shape']))
 m.load_state_dict(sd);m.eval();return m,manifest

def tensors(rows,K,enc):
 x=torch.from_numpy(np.stack([r[0] for r in rows]));y=torch.zeros(len(rows),K,dtype=torch.bool)
 for i,r in enumerate(rows):y[i,r[1]]=True
 with torch.no_grad():h=enc(x)
 return h,y,torch.tensor([r[2] for r in rows],dtype=torch.float32)
def metrics(l,s,ds):
 h,y,_=ds;pos=y.any(1)
 with torch.no_grad():
  lp=l(h).flatten()>0; scores=s(h);pred=scores.argmax(1);sel=y[torch.arange(len(y)),pred];joint=lp&sel;top=y.gather(1,scores.topk(min(4,y.shape[1]),dim=1).indices).any(1)
 return {'roots':len(y),'positive_roots':int(pos.sum()),'locator_true_positive':int((lp&pos).sum()),'locator_false_positive':int((lp&~pos).sum()),'selector_top1_on_positive':int((sel&pos).sum()),'selector_top4_on_positive':int((top&pos).sum()),'joint_top1_valid':int(joint.sum()),'joint_rejected_proposals':int((lp&~sel).sum())}
def main():
 p=argparse.ArgumentParser();p.add_argument('--export',required=True);p.add_argument('--mined',required=True);p.add_argument('--trace',required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True);torch.manual_seed(71);torch.set_num_threads(2)
 rows,bank,rej=load_bank(zipfile.ZipFile(a.mined));assert bank;K=len(bank);orig,manifest=load_trunk(zipfile.ZipFile(a.export));enc=orig[:-1];before,mb=native(zipfile.ZipFile(a.trace),'before',bank);after,ma=native(zipfile.ZipFile(a.trace),'after',bank);teacher=collect_teacher(bank);datasets={k:tensors(v,K,enc) for k,v in [('teacher_train',teacher),('native_before',before),('native_after',after)]};l=nn.Linear(128,1);s=nn.Linear(128,K);initial={k:metrics(l,s,v) for k,v in datasets.items()};h,y,w=datasets['teacher_train'];pos=y.any(1);optimizer=torch.optim.AdamW([*l.parameters(),*s.parameters()],lr=.01,weight_decay=.002)
 # Separate locator and selector heads. Shared frozen original representation is a research feature extractor, not a third optimizer.
 for i in range(300):
  optimizer.zero_grad();ll=nn.functional.binary_cross_entropy_with_logits(l(h).flatten(),pos.float(),reduction='none');weights=w*torch.where(pos,1./pos.sum(),1./(~pos).sum().clamp_min(1));loss=(ll*weights).sum()/weights.sum();log=s(h[pos]);valid=y[pos];sel=(torch.logsumexp(log,1)-torch.logsumexp(log.masked_fill(~valid,-1e9),1));loss=loss+(sel*w[pos]).sum()/w[pos].sum();loss.backward();optimizer.step()
 final={k:metrics(l,s,v) for k,v in datasets.items()}
 # Calibrate locator on native nonmatching roots from disjoint functions. No native positive labels used for training.
 positive_fns={r[3] for r in before+after if r[1]}; all_fns=sorted({r[3] for r in before+after},key=int)
 neg_fns={f for f in all_fns if f not in positive_fns and int(f)%3!=0}
 calibration=[r for r in before if r[3] in neg_fns and not r[1]]
 held_before=[r for r in before if r[3] not in neg_fns];held_after=[r for r in after if r[3] not in neg_fns]
 held={'held_native_before':tensors(held_before,K,enc),'held_native_after':tensors(held_after,K,enc)}
 prior={k:metrics(l,s,v) for k,v in held.items()}
 ch,cy,cw=tensors(calibration,K,enc); opt=torch.optim.AdamW(l.parameters(),lr=.003,weight_decay=.002)
 for i in range(250):
  opt.zero_grad(); posloss=nn.functional.softplus(-l(h[pos])).mean(); negloss=nn.functional.softplus(l(h[~pos])).mean(); native_loss=nn.functional.softplus(l(ch)).mean();loss=posloss+negloss+3*native_loss;loss.backward();opt.step()
 calibrated={k:metrics(l,s,v) for k,v in held.items()};calibrated['teacher_train']=metrics(l,s,datasets['teacher_train'])
 report={'scope':'offline research: teacher graph training, native archived structural root evaluation, not compiler execution; same library, not independent holdout','candidate_counts':{'verified_scalar_patterns':len(rows),'admitted':K,'rejected':rej},'train_observations':sum(len(e['observations']) for e in bank),'initial':initial,'trained':final,'original_weights_sha256':{k:v['sha256'] for k,v in manifest.items()},'calibration':{'training_negative_roots':len(calibration),'training_function_ids':sorted(neg_fns,key=int),'held_out_function_ids':sorted(set(all_fns)-neg_fns,key=int),'before_calibration':prior,'after_calibration':calibrated},'native_bank_additions':0,'native_weights_changed':False,'machine_code_benchmarked':False,'native_feature_parity_proved':False,'native_legality_proved':False,'native_matches':{'before':[m for m in mb if m['matches']],'after':[m for m in ma if m['matches']]}}
 (a.out/'report.json').write_text(json.dumps(report,indent=2));(a.out/'research-bank.json').write_text(json.dumps(bank,indent=2));torch.save({'frozen_k5_trunk':enc.state_dict(),'locator_head':l.state_dict(),'selector_head':s.state_dict(),'selector_index_to_candidate_id':[e['candidate_id'] for e in bank]},a.out/'two_network_research.pt');print(json.dumps({k:v for k,v in report.items() if k not in ('original_weights_sha256','native_matches')},indent=2))
if __name__=='__main__':main()
