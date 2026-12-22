"""Offline R17 training: recorded positive R6 decisions + explicit ineligible controls.
Rehearse previous R13 labels. No native compiler uses Python.
"""
import argparse,collections,copy,json,re,zipfile,hashlib
from pathlib import Path
import numpy as np, torch
from torch import nn
HERE=Path(__file__).resolve().parent

def feature(r):
 x=np.zeros(1024,np.float32)
 def t(*a,weight=1):
  h=hashlib.blake2b(json.dumps(a,separators=(',',':')).encode(),digest_size=8,person=b'NCCgraph').digest();x[int.from_bytes(h[:4],'little')%1024]+=weight if h[4]&1 else -weight
 w=r['width'];op='native_tied';t('abi','win64');t('substage','pre_ra');t('size',3);t('root',op,w,weight=2);t('node',op,w,True);t('position',0,op,w);t('attr',op,'native_opcode',r['opcode'],True);t('positionattr',0,'native_opcode',r['opcode']);base=min(r['src_begin'],r['dst_begin'])
 for k,p in enumerate(('src','dst')):
  j=k+1;t('node','register',w,False);t('position',j,'register',w)
  for key,value in [('port',k),('physical',False),('first',r[p+'_begin']-base),('last',r[p+'_end']-base),('home',r[p+'_home'] if r[p+'_home']>=0 else 'spill')]:t('attr','register',key,value,False);t('positionattr',j,key,value)
 t('edge','register',op,'read',0,False,True);t('edge-position',1,0,'read',0);t('edge',op,'register','write',0,True,False);t('edge-position',0,2,'write',0);t('rootpath',(('read',0,'register',w),),weight=2);return x* (8/max(1,np.linalg.norm(x)))
def load(z):
 with zipfile.ZipFile(z) as f:
  logs=[n for n in f.namelist() if n.startswith('logs/neurocc_xxhash_configured_') and n.endswith('.log')];assert len(logs)==1
  out=[{k:int(v) for k,v in re.findall(r'(\w+)=(-?\d+)',s)} for s in f.read(logs[0]).decode().splitlines() if s.startswith('R16 RA_TEACHER ')]
 assert out and len({(r['round'],r['fn']) for r in out})==len(out)
 return out
def controls(r):
 for change in [{'dst_home':r['src_home']},{'src_home':-1},{'src_end':r['row']+1}]:yield dict(r,**change)
def model(n):return nn.Sequential(nn.Linear(1024,128),nn.ReLU(),nn.Linear(128,n))
def emit(path,loc,sel,ids,bindings):
 s='';names=[]
 for pre,net in [('l',loc),('s',sel)]:
  for key,suf in [('0.weight','w'),('0.bias','b'),('2.weight','o'),('2.bias','ob')]:
   n='r17_'+pre+suf;names.append(n);v=net.state_dict()[key].numpy().ravel();s+=f'PG_DATA float {n}[{len(v)}]={{\n'+',\n'.join(','.join(float(q).hex()+'f' for q in v[i:i+12]) for i in range(0,len(v),12))+'};\n'
 s+='PG_FN int r17_predict(const float*x,float*score){return pg::predict(x,'+','.join(names)+','+str(len(ids))+',score);}\n';s+='PG_DATA int r17_map[%d]={%s};\n'%(len(ids),','.join(str(bindings.get(i,-1)) for i in ids));path.write_text(s)
def main():
 p=argparse.ArgumentParser();p.add_argument('--archive',type=Path,required=True);p.add_argument('--bank',type=Path,required=True);p.add_argument('--out',type=Path,default=HERE);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True);torch.set_num_threads(2);torch.manual_seed(17)
 rs=load(a.archive);cat=json.loads((a.bank/'bank.json').read_text());bind={e['id']:e['origin']['local_id'] for e in cat['entries'] if e['origin']['namespace']=='frozen/R6'}
 bswap_bind={i:15 for i in (12,13,15,17,21,22,24,26)};bind.update(bswap_bind)
 by={v:k for k,v in bind.items() if v<15};ops={e['id']:e['payload']['row'][0] for e in cat['entries'] if e['id'] in bind and e['id']<15};oldl=torch.load(a.bank/'locator.pt',weights_only=True);olds=torch.load(a.bank/'selector.pt',weights_only=True);oldids=olds['selector_ids'];ids=oldids+sorted({by[r['bank_id']] for r in rs});assert len(set(ids))==len(ids)
 for r in rs:assert ops[by[r['bank_id']]]==r['opcode'] and r['src_end']==r['row']==r['dst_begin'] and r['src_begin']<r['row'] and r['dst_end']>=r['row'] and r['src_home']!=r['dst_home'] and r['new_dst_home']==r['src_home'] and r['gain']>0
 X=torch.tensor(np.stack([feature(r) for r in rs]));Y=torch.tensor([ids.index(by[r['bank_id']]) for r in rs]);N=torch.tensor(np.stack([feature(q) for r in rs for q in controls(r)]));old=np.load(a.bank/'training_features.npz');ox=torch.tensor(old['features']);oy=torch.tensor(old['positive']);ot=torch.tensor(np.unpackbits(old['selector_targets'],axis=1)[:,:len(oldids)].astype(bool));assert len(ox)==len(oy)
 def train(mask):
  torch.manual_seed(17);l=model(1);l.load_state_dict(oldl['state_dict']);s=model(len(ids));st=s.state_dict();o=olds['state_dict'];st['0.weight']=o['0.weight'].clone();st['0.bias']=o['0.bias'].clone();st['2.weight'][:len(oldids)]=o['2.weight'];st['2.bias'][:len(oldids)]=o['2.bias'];s.load_state_dict(st)
  opt=torch.optim.AdamW(list(l.parameters())+list(s.parameters()),lr=.002);nx=N[mask.repeat_interleave(3)];px=X[mask];py=Y[mask]
  for i in range(240):
   opt.zero_grad();loss=nn.functional.softplus(-l(px)).mean()+nn.functional.softplus(l(nx)).mean()+nn.functional.cross_entropy(s(px),py)+.7*nn.functional.binary_cross_entropy_with_logits(l(ox).flatten(),oy.float())-.7*torch.logsumexp(nn.functional.log_softmax(s(ox[oy]),dim=-1)[:,:len(oldids)].masked_fill(~ot[oy],-torch.inf),1).mean();loss.backward();opt.step()
  return l,s
 def eval(l,s,mask):
  with torch.no_grad():
   loc=l(X[mask]).flatten()>0;sel=s(X[mask]).argmax(1)==Y[mask];return dict(positive=int(mask.sum()),locator=int(loc.sum()),selector=int(sel.sum()),joint=int((loc&sel).sum()),synthetic_negative=int(mask.sum())*3,synthetic_false=int((l(N[mask.repeat_interleave(3)])>0).sum()),old_locator_correct=int(((l(ox).flatten()>0)==oy).sum()),old_selector_correct=int((ot[oy, s(ox[oy]).argmax(1).clamp(max=len(oldids)-1)]&(s(ox[oy]).argmax(1)<len(oldids))).sum()))
 # Function-group split (not random examples).
 hold=torch.tensor([r['fn']%4==1 for r in rs]);assert hold.any() and (~hold).any();l,s=train(~hold);report={'heldout':eval(l,s,hold)};l,s=train(torch.ones(len(rs),dtype=torch.bool));report['full']=eval(l,s,torch.ones(len(rs),dtype=torch.bool));report.update(records=len(rs),functions=len({r['fn'] for r in rs}),native_ids=sorted(set(r['bank_id'] for r in rs)),phase_ids=ids,scope='positive-only capture; synthetic negatives are explicit ineligible controls, not live negatives',archive_sha256=hashlib.sha256(a.archive.read_bytes()).hexdigest());print(json.dumps(report,indent=2));(a.out/'report.json').write_text(json.dumps(report,indent=2)+'\n');(a.out/'records.json').write_text(json.dumps(rs,indent=2)+'\n');(a.out/'bank.json').write_text(json.dumps(dict(cat,selector_slot_to_phase_id=ids,trained_selector_ids=ids,native_bindings={str(i):bind[i] for i in ids if i in bind},bswap_bindings={str(i):{'native_opcode':97,'width':32 if i<20 else 64,'executor':'tied_dead_input_coalesce'} for i in bswap_bind if i in ids},production_ready=False),indent=2)+'\n');
 for n,net,oldck in [('locator',l,oldl),('selector',s,olds)]:torch.save(dict(oldck,state_dict=net.state_dict(),selector_ids=ids if n=='selector' else None,production_ready=False),a.out/(n+'.pt'))
 emit(a.out/'weights.inc',l,s,ids,bind);np.savez_compressed(a.out/'features.npz',positive=X.numpy(),negative=N.numpy(),ids=Y.numpy())
if __name__=='__main__':main()
