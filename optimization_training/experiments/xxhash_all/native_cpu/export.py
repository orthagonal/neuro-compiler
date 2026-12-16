"""Offline export only. Exact expanded research scalar tensors, unchanged IDs, proof-linked rows."""
import json, hashlib, pathlib, struct, sys, ctypes, ctypes.util
from pathlib import Path
import torch
import numpy as np
OP={'v':1,'c':2,'add':3,'sub':4,'mul':5,'and':6,'or':7,'xor':8,'shl':9,'lshr':10,'ashr':11}
BOP={'add':'bvadd','sub':'bvsub','mul':'bvmul','and':'bvand','or':'bvor','xor':'bvxor','shl':'bvshl','lshr':'bvlshr','ashr':'bvashr'}
sha=lambda b:hashlib.sha256(b).hexdigest()
def count(t):return 0 if t[0] in ('v','c') else 1+sum(count(x) for x in t[1:])
def emit(t,w):
 if t[0]=='v':return f'v{t[1]}'
 if t[0]=='c':return f'(_ bv{t[1]%(1<<w)} {w})'
 return f'({BOP[t[0]]} {emit(t[1],w)} {emit(t[2],w)})'
def vars(t):return {t[1]} if t[0]=='v' else set() if t[0]=='c' else vars(t[1])|vars(t[2])
def proof(t,u,w):return '\n'.join(['(set-logic QF_BV)',*[f'(declare-fun v{i} () (_ BitVec {w}))' for i in sorted(vars(t)|vars(u))],f'(assert (not (= {emit(t,w)} {emit(u,w)})))','(check-sat)'])+'\n'
def solve(p):
 try:
  import z3
  s=z3.Solver();s.from_string(p.replace('(check-sat)',''));return str(s.check())
 except ImportError:
  lib=ctypes.CDLL(ctypes.util.find_library('z3'));lib.Z3_mk_config.restype=ctypes.c_void_p;lib.Z3_mk_context.argtypes=[ctypes.c_void_p];lib.Z3_mk_context.restype=ctypes.c_void_p;lib.Z3_eval_smtlib2_string.argtypes=[ctypes.c_void_p,ctypes.c_char_p];lib.Z3_eval_smtlib2_string.restype=ctypes.c_char_p;lib.Z3_del_context.argtypes=[ctypes.c_void_p];lib.Z3_del_config.argtypes=[ctypes.c_void_p];cfg=lib.Z3_mk_config();ctx=lib.Z3_mk_context(cfg);result=lib.Z3_eval_smtlib2_string(ctx,p.encode()).decode().strip();lib.Z3_del_context(ctx);lib.Z3_del_config(cfg);return result

def main():
 import argparse
 p=argparse.ArgumentParser();p.add_argument('--r3',type=Path,required=True);p.add_argument('--bank',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
 m=torch.load(a.r3,map_location='cpu',weights_only=True);bank=json.loads(a.bank.read_text());K=len(bank);assert m['selector_index_to_candidate_id']==[e['candidate_id'] for e in bank]
 names=[('w0','frozen_k5_trunk','0.weight',(128,3350)),('b0','frozen_k5_trunk','0.bias',(128,)),('nw','frozen_k5_trunk','1.weight',(128,)),('nb','frozen_k5_trunk','1.bias',(128,)),('w1','frozen_k5_trunk','3.weight',(128,128)),('b1','frozen_k5_trunk','3.bias',(128,)),('lw','locator_head','weight',(1,128)),('lb','locator_head','bias',(1,)),('sw','selector_head','weight',(K,128)),('sb','selector_head','bias',(K,))]
 lines=['// Generated exact FP32 bits from the expanded research scalar checkpoint.','// XR_DATA is __device__ const in CUDA and static const in CPU qualification.'];digests={}
 for name,part,key,shape in names:
  t=m[part][key];assert tuple(t.shape)==shape and t.dtype==torch.float32;v=t.detach().numpy().astype('<f4');assert np.isfinite(v).all();digests[name]=sha(v.tobytes());flat=v.ravel();lines.append(f'XR_DATA float {name}[{len(flat)}] = {{');lines.extend(','.join(float(x).hex()+'f' for x in flat[i:i+12])+',' for i in range(0,len(flat),12));lines.append('};')
 (a.out/'weights.inc').write_text('\n'.join(lines)+'\n');entries=[];report=[]
 for i,e in enumerate(bank):
  assert e['experiment_index']==i;src,dst=e['src'],e['dst'];w=e['width'];enable=e['reducing'] and count(src)==2 and count(dst)==1 and w in (32,64) and all(x[0] in ('v','c') for x in dst[1:]);heap=[(0,0)]*7
  if enable:
   assert e['verification']['status']=='proved';ob=proof(src,dst,w);assert solve(ob)=='unsat',(i,ob);(a.out/f'bank_{i}.smt2').write_text(ob)
   def fill(t,pos):
    assert pos<7;heap[pos]=(OP[t[0]],t[1] if t[0] in ('v','c') else 0)
    if t[0] not in ('v','c'):fill(t[1],2*pos+1);fill(t[2],2*pos+2)
   fill(src,0)
  def tok(o,v):return '{%d,0x%016xULL}'%(o,int(v)%(1<<64))
  entries.append('{%d,%d,{%s},%d,{%s}}'%(int(enable),w,','.join(tok(*t) for t in heap),OP[dst[0]] if enable else 0,','.join(tok(OP[x[0]],x[1]) for x in dst[1:]) if enable else '{0,0},{0,0}'))
  report.append(dict(index=i,candidate_id=e['candidate_id'],enabled=enable,width=w,proof='unsat' if enable else 'not admitted',source=src,destination=dst))
 (a.out/'bank.inc').write_text(f'#define XR_BANK_COUNT {K}\nXR_DATA Entry bank[{K}] = {{\n'+',\n'.join(entries)+'\n};\n');(a.out/'export_manifest.json').write_text(json.dumps(dict(checkpoint_sha256=sha(a.r3.read_bytes()),source_bank_sha256=sha(a.bank.read_bytes()),tensors=digests,entries=report,scope='expanded scalar research only; original native IDs untouched; private research indices'),indent=2)+'\n')
 print('exported exact expanded scalar tensors; proved',sum(x['enabled'] for x in report),'bank entries')
if __name__=='__main__':main()
