"""Regression and checkpoint preservation checks for R3."""
import argparse,json,sys,hashlib
from pathlib import Path
import torch
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from machine_semantic import prove_mir_cfg
from semantic import prove,Unsupported

def main():
 p=argparse.ArgumentParser();p.add_argument('--r2',type=Path,required=True);p.add_argument('--output',type=Path,default=Path(__file__).parent/'output');a=p.parse_args();out=a.output
 r2=torch.load(a.r2,map_location='cpu',weights_only=True);r3=torch.load(out/'r3-two-network-research.pt',map_location='cpu',weights_only=True)
 def equal(x,y):
  if isinstance(x,dict):return x.keys()==y.keys() and all(equal(x[k],y[k]) for k in x)
  if isinstance(x,torch.Tensor):return x.dtype==y.dtype and x.shape==y.shape and torch.equal(x,y)
  return x==y
 assert equal(r2,r3['scalar_r2']);print('PASS: every R2 tensor and scalar ID preserved exactly')
 entries=json.loads((out/'backend-bank.json').read_text());v=next(v for e in entries if e['kind']=='mir' for v in e['variants'] if v['symbol']=='XXH_versionNumber');after=[s.replace('MOV32ri 803','MOV32ri 804') for s in v['after']];assert after!=v['after'];q,b,c,d,s=prove_mir_cfg(v['before'],after,v['signature'],False,v['target']);assert prove(q)[0]=='disproved';print('PASS: wrong constant replacement rejected')
 v=next(v for e in entries if e['kind']=='mir' for v in e['variants'] if v['symbol']=='XXH32_canonicalFromHash');
 try:prove_mir_cfg(v['before'],v['after'],v['signature'],False,'x86_64-pc-windows-msvc')
 except Unsupported:print('PASS: SysV register recipe rejected under Win64 ABI')
 else:raise AssertionError('cross ABI recipe accepted')
 replay=json.loads((out/'replay.json').read_text());assert len(replay)==20
 for row in replay:
  assert row['status'] in ('verified_replay','conditional_replay')
  for field,expected in [('proof_sha256','proved'),('domain_sha256','disproved')]:
   h=row[field];b=(out/(h+'.smt2')).read_bytes();assert hashlib.sha256(b).hexdigest()==h and prove(b.decode())[0]==expected
 print('PASS: all 20 replay proof/domain pairs rechecked')
if __name__=='__main__':main()
