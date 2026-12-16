"""Offline two-network backend experiment. Requires optimization_training v5.1.
Teacher snapshot replay only; not a native compiler pass or a runtime benchmark.
"""
import argparse, collections, hashlib, json, re, sys, zipfile
from pathlib import Path
import numpy as np
import torch
from torch import nn
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from semantic import parse, prove, Unsupported
from machine_semantic import prove_mir_cfg
from rtl_semantic import prove_rtl, forms
from extract import digest

def sha(x):return hashlib.sha256(x).hexdigest()
def readrows(z,n):return [json.loads(s) for s in z.read(n).splitlines()]
def sigkey(lines):
 f=parse(lines);return [f.ret,[t for t,_ in f.args],f.cc,f.internal]
def mirtext(lines):
 out=[];v={}
 for raw in lines:
  s=re.sub(r'^\s*\d+[A-Z]\s+','',raw).strip()
  if not s or s.startswith(('#','Function Live Ins:','liveins:')):continue
  s=re.split(r',\s*debug-location !\d+|\s+::\s+|;',s,maxsplit=1)[0].strip()
  s=re.sub(r'\b(?:killed|renamable|dead)\s+','',s)
  s=re.sub(r'bb\.(\d+)(?:\s*\([^)]*\))?:',r'bb.\1:',s)
  s=re.sub(r'%\d+',lambda m:'%v'+str(v.setdefault(m[0],len(v))),s)
  out.append(s)
 return out

def rtltext(lines):
 v={}
 def expr(n):
  if not isinstance(n,list):return n
  if n[0].startswith('reg'):
   k=int(n[1]);return [n[0].split(':')[-1], 'h'+str(k) if k<92 else 'v'+str(v.setdefault(k,len(v)))]
  return [expr(x) for x in n if x is not None]
 out=[]
 for f in forms(lines):
  if f[0].split(':')[0] in ('insn','jump_insn','call_insn'):
   if len(f)<6:raise ValueError('short RTL form')
   out.append(json.dumps(expr(f[5]),separators=(',',':')))
 return out

def irtext(lines):
 f=parse(lines);v={n:'%v'+str(i) for i,(_,n) in enumerate(f.args)}
 out=[]
 for block,ins in f.blocks.items():
  out.append('block')
  for s in ins:
   out.append(re.sub(r'%[-\w.$]+',lambda m:v.setdefault(m[0],'%v'+str(len(v))),s))
 return out

def normalize(lines,kind):
 return {'mir':mirtext,'rtl':rtltext,'isel':irtext}[kind](lines)

def shape(text):
 # Width abstraction is used only for grouping label families and neural features;
 # exact typed variants are independently proved, never instantiated by this function.
 s='\n'.join(text)
 s=re.sub(r'\b(?:gr32|gr64)\b','grW',s)
 s=re.sub(r'\b([A-Z]+)(?:32|64)(?=[a-zA-Z0-9]|\b)',r'\1W',s)
 s=re.sub(r'\bRET64\b','RET',s)
 s=re.sub(r'\bi(?:32|64)\b','iW',s)
 s=re.sub(r'\b(?:SI|DI)\b','WI',s)
 s=re.sub(r'(?<=\.)i(?:32|64)\b','iW',s)
 s=re.sub(r'\$(?:eax|rax)\b','$a',s);s=re.sub(r'\$(?:esi|rsi)\b','$s',s)
 return s

def feature(kind,text,sig,dim=1024):
 # Deterministic hashed token n-grams; no teacher function name, pass name, target output or ID.
 tokens=re.findall(r'[\w%$.-]+|[^\s\w]',shape(text))
 x=np.zeros(dim,np.float32)
 for n in (1,2,3):
  for i in range(len(tokens)-n+1):
   k=kind+'|'+str(n)+'|'+' '.join(tokens[i:i+n]);h=int.from_bytes(hashlib.sha256(k.encode()).digest()[:8],'little');x[h%(dim-8)]+=1 if h>>63 else -1
 x[:dim-8]/=max(float(np.linalg.norm(x[:dim-8])),1.)
 x[-8+('mir','rtl','isel').index(kind)]=1
 x[-5]=min(len(text),64)/64.;x[-4]=len(sig[1])/6.;x[-3]=float(sig[0]=='void');x[-2]=float('ptr' in sig[1]);x[-1]=1
 return x

def read_signature(ledger,lines):
 e=ledger.get('abi_signature_evidence') or next((e for e in ledger.get('conditional_context',[]) if e.get('kind')=='cross_teacher_abi_signature'),None)
 if not e:raise ValueError('missing ABI evidence')
 s=lines[e['start_line']-1:e['end_line']]
 if digest(s)!=e['content_sha256']:raise ValueError('ABI evidence digest mismatch')
 return s

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--proofs',type=Path,required=True);p.add_argument('--trace',type=Path,required=True);p.add_argument('--r2',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False);torch.manual_seed(42);torch.set_num_threads(2)
 z=zipfile.ZipFile(a.proofs);t=zipfile.ZipFile(a.trace);ledger=readrows(z,'semantic-ledger.jsonl');cands={r['candidate_id']:r for r in readrows(z,'semantic-candidates.jsonl')};raw=t.read('raw/llvm/trace.stderr');lines=raw.decode(errors='replace').splitlines();obs={r['record_id']:r for r in readrows(t,'trace-observations.jsonl')};bank={};rows=[];rejected=collections.Counter();proof_cache={}
 for r in ledger:
  if not r['status'].startswith('proved') or r['stage'] not in ('mir','rtl') or not r.get('candidate_id'):continue
  c=cands[r['candidate_id']];kind='isel' if r['kind']=='representation_boundary' else r['stage'];target=obs[r['record_id']]['provenance']['target']
  try:
   sig=read_signature(r,lines);skey=sigkey(sig);before=normalize(c['before'],kind);after=normalize(c['after'],'mir' if kind=='isel' else kind)
   positive=bool(r.get('instruction_count_reduced') or r.get('rtl_set_count_reduced') or kind=='isel')
   if not before or not after:raise ValueError('empty normalized graph')
   if positive:
    # Replay exact source-domain and equivalence obligations; regenerate independently below at application.
    for field,expected in [('proof_sha256','proved'),('source_domain_sha256','disproved')]:
     h=r[field];blob=z.read('proofs/'+h+'.smt2');assert sha(blob)==h
     if h not in proof_cache:proof_cache[h]=prove(blob.decode())[0]
     if proof_cache[h]!=expected:raise ValueError('proof replay failed:'+field)
    family=sha(json.dumps([kind,shape(before),shape(after),len(skey[1]),skey[0]=='void'],sort_keys=True).encode())[:24]
    entry=bank.setdefault(family,{'id':'backend-'+family,'kind':kind,'variants':[]})
    v={'symbol':r['symbol'],'target':target,'signature':sig,'signature_key':skey,'before':c['before'],'after':c['after'],'normalized_before':before,'normalized_after':after,'proof_sha256':r['proof_sha256'],'domain_sha256':r['source_domain_sha256'],'scope':r['status'],'candidate_id':r['candidate_id'],'record_id':r['record_id'],'cost':r['cost'],'context':r['conditional_context']}
    if not any(x['record_id']==v['record_id'] for x in entry['variants']):entry['variants'].append(v)
   else:family=None
   rows.append(dict(kind=kind,symbol=r['symbol'],target=target,sig=sig,sigkey=skey,text=before,raw=c['before'],family=family,record_id=r['record_id'],positive=positive))
   if positive and kind!='isel':rows.append(dict(kind=kind,symbol=r['symbol'],target=target,sig=sig,sigkey=skey,text=after,raw=c['after'],family=None,record_id=r['record_id']+':after',positive=False))
  except (ValueError,KeyError,AssertionError,IndexError) as e:rejected[str(e)]+=1
 # Collapse duplicate source snapshots. A negative means no matching admitted bank entry,
 # not that the function has no further optimizations.
 def key(r):return json.dumps([r['kind'],r['symbol'],r['target'],r['sigkey'],r['text']],sort_keys=True)
 merged={}
 for r in rows:
  k=key(r)
  if k not in merged:merged[k]=dict(r,labels=set())
  if r['family']:merged[k]['labels'].add(r['family'])
 rows=list(merged.values());ids=sorted(bank);index={k:i for i,k in enumerate(ids)}
 # Hold out the complete 64-bit canonical conversion functions (not merely random snapshots).
 held={'XXH64_canonicalFromHash','XXH64_hashFromCanonical'}
 train=[r for r in rows if r['symbol'] not in held];test=[r for r in rows if r['symbol'] in held]
 seen=set().union(*(r['labels'] for r in train));print('BANK',[(bank[k]['kind'],[v['symbol'] for v in bank[k]['variants']]) for k in ids],flush=True)
 def tensors(rr):
  x=torch.from_numpy(np.stack([feature(r['kind'],r['text'],r['sigkey']) for r in rr]));y=torch.zeros(len(rr),len(ids),dtype=torch.bool)
  for i,r in enumerate(rr):
   for k in r['labels']:y[i,index[k]]=True
  return x,y
 x,y=tensors(train);xt,yt=tensors(test);pos=y.any(1)
 class Head(nn.Sequential):
  def __init__(self,n):super().__init__(nn.Linear(1024,64),nn.GELU(),nn.Linear(64,n))
 locator=Head(1);selector=Head(len(ids));opt=torch.optim.AdamW([*locator.parameters(),*selector.parameters()],lr=.005,weight_decay=.003)
 def metrics(x,y):
  with torch.no_grad():
   p=y.any(1);l=locator(x).flatten()>0;s=selector(x).argmax(1);ok=y[torch.arange(len(y)),s]
   return dict(rows=len(y),positives=int(p.sum()),negatives=int((~p).sum()),locator_tp=int((l&p).sum()),locator_fp=int((l&~p).sum()),selector_correct=int((ok&p).sum()),joint_correct=int((l&ok).sum()))
 initial={'train':metrics(x,y),'held':metrics(xt,yt)}
 for epoch in range(350):
  opt.zero_grad();ll=locator(x).flatten();sl=selector(x[pos]);yy=y[pos]
  loss=(nn.functional.softplus(-ll[pos]).mean()+nn.functional.softplus(ll[~pos]).mean())/2+(torch.logsumexp(sl,1)-torch.logsumexp(sl.masked_fill(~yy,-1e9),1)).mean();loss.backward();opt.step()
 final={'train':metrics(x,y),'held':metrics(xt,yt)}
 # Apply only after neural proposal. Require normalized captured typed source and ABI context; reprove raw source.
 # Reprove the entire pair on the observed source; no replacement on mismatch or unknown.
 replay=[];cache={}
 with torch.no_grad():
  for split,rr in [('train',train),('held',test)]:
   xx,yy=tensors(rr);ll=locator(xx).flatten();ss=selector(xx).argmax(1)
   for i,r in enumerate(rr):
    if ll[i]<=0:continue
    k=ids[int(ss[i])];entry=bank[k];v=next((v for v in entry['variants'] if v['symbol']==r['symbol'] and v['target']==r['target'] and v['signature_key']==r['sigkey'] and v['normalized_before']==r['text']),None)
    row={'split':split,'symbol':r['symbol'],'kind':r['kind'],'selected_id':entry['id'],'record_id':r['record_id'],'status':'rejected_source_contract'}
    if v and entry['kind']==r['kind']:
     try:
      if r['kind']=='rtl':q,b,c,d=prove_rtl(r['raw'],v['after'],r['sig'],r['target']);slots=False
      else:q,b,c,d,slots=prove_mir_cfg(r['raw'],v['after'],r['sig'],r['kind']=='isel',r['target'])
      if prove(q)[0]=='proved' and prove(d)[2]=='sat' and not slots:
       row.update(status='conditional_replay' if v['scope']=='proved_conditional' else 'verified_replay',before_count=b,after_count=c,proof_sha256=sha(q.encode()),domain_sha256=sha(d.encode()),variant_record_id=v['record_id'])
       for query in (q,d): (a.out/(sha(query.encode())+'.smt2')).write_bytes(query.encode())
      else:row['status']='rejected_reproof'
     except (Unsupported,ValueError,KeyError,IndexError) as e:row.update(status='rejected_reproof',reason=str(e))
    replay.append(row)
 r2=torch.load(a.r2,map_location='cpu',weights_only=True)
 # One locator and one selector role; scalar branch exactly preserved, experimental
 # backend branch added to each. These are research weights, not native K5 exports.
 torch.save({'scalar_r2':r2,'locator_backend':locator.state_dict(),'selector_backend':selector.state_dict(),'backend_id_order':[bank[k]['id'] for k in ids],'architecture':'phase-dispatched locator and selector; immutable R2 scalar branch'},a.out/'r3-two-network-research.pt')
 (a.out/'backend-bank.json').write_text(json.dumps([bank[k] for k in ids],indent=2));(a.out/'replay.json').write_text(json.dumps(replay,indent=2));
 report={'scope':'teacher snapshot replay, not native training or executable integration; same-library heldout functions; bank includes independently verified heldout variants; no native bytes/runtime claims','bank_families':len(ids),'bank_variants':sum(len(v['variants']) for v in bank.values()),'variants_by_kind':dict(collections.Counter(e['kind'] for e in bank.values() for v in e['variants'])),'proof_obligations_replayed':len(proof_cache),'excluded':dict(rejected),'train_seen_ids':len(seen),'held_unseen_positive_ids':sorted(set().union(*(r['labels'] for r in test))-seen),'held_symbols':sorted(held),'initial':initial,'trained':final,'replay_counts':dict(collections.Counter(r['split']+':'+r['status'] for r in replay)),'r2_checkpoint_sha256':sha(a.r2.read_bytes()),'native_weights_changed':False,'native_bank_additions':0}
 (a.out/'report.json').write_text(json.dumps(report,indent=2));print(json.dumps(report,indent=2))
if __name__=='__main__':main()
