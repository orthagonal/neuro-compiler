"""Install the R13 SSA pair behind existing scalar and CFG GPU executors.
Build and exact hardware qualification happen before any compiler files change.
The R13 ISEL pair is diagnostic only. The original R4/R5 cubins remain intact.
"""
import argparse,hashlib,json,os,subprocess,sys,tempfile
from pathlib import Path
HERE=Path(__file__).resolve().parent
CLI='selfhost/compiler/cli/native_e17aw/preview.c';PIPE='selfhost/compiler/middleend/native_e15/pipeline_e15.c';LED='selfhost/path-mapping.json';R4='selfhost/compiler/optimizer/native_xr4/module.h';R5='selfhost/compiler/optimizer/native_xr5/module.h';LAUNCH='selfhost/compiler/optimizer/native_xr5/launcher.h';ASSET='selfhost/assets/ptx_cubin/native_r15/';MAN='selfhost/assets/manifests/native_r15/manifest.json'
sha=lambda x:hashlib.sha256(x).hexdigest()
def one(s,a,b):
 if s.count(a)!=1:raise ValueError('unexpected source anchor: '+a)
 return s.replace(a,b,1)
def edit(b,fn):
 nl='\r\n' if b'\r\n' in b else '\n';return fn(b.decode().replace('\r\n','\n')).replace('\n',nl).encode()
def preflight(root):
 old=root/'optimization_training/native_xxhash_r5/backup/install.json';ledger=json.loads(old.read_text());changes={}
 # Require the installed R5 baseline; never overwrite its frozen modules.
 for rel in (PIPE,CLI,R5,LAUNCH,'selfhost/assets/ptx_cubin/native_xr5/device.sm75.cubin'):
  p=root/rel
  if sha(p.read_bytes())!=ledger[rel]['after']:raise ValueError('R5 baseline changed: '+rel)
 pipe=(root/PIPE).read_text()
 if pipe.count('xr4_run(rt,&c->final)')!=2 or pipe.count('xr5_run(rt,&c->final)')!=2:raise ValueError('unexpected pipeline call chain')
 def patch_cli(s):
  a='if((rc=e16_cuda_resolve(x->cuda,"ncc_xr5_report")))return rc;';return one(s,a,a+'\n if((rc=e16_cuda_resolve(x->cuda,"ncc_r15_isel")))return rc;\n if((rc=e16_cuda_resolve(x->cuda,"ncc_r15_isel_report")))return rc;')
 def patch_launch(s):
  s=one(s,'void*owned[16]','void*owned[17]');s=one(s,'XR5_ALLOC(p2,3*P,E2I);','XR5_ALLOC(p2,3*P,E2I);\n int*isel_ids=0;XR5_ALLOC(isel_ids,C,int);');a='XR5_RUN(ncc_xr5_report,1,&bad,&stats);';return one(s,a,a+'\n XR5_RUN(ncc_r15_isel,C,&C,&s->counts,&s->rows,&s->args,&s->live,&s->producer,&isel_ids);\n XR5_RUN(ncc_r15_isel_report,1,&C,&isel_ids);')
 for rel,fn in ((CLI,patch_cli),(LAUNCH,patch_launch)):
  b=(root/rel).read_bytes();changes[rel]=(b,edit(b,fn))
 # R4 must also be the expected qualified module (from its own install ledger).
 # Check its header against its actual cubin even if the R4 ledger was replaced by a hotfix.
 import re
 for rel,tag in ((R4,'XR4'),(R5,'XR5')):
  txt=(root/rel).read_text();m=re.search(r'#define '+tag+r'_MODULE "([^"]+)"',txt);h=re.search(r'#define '+tag+r'_SHA "([0-9a-f]{64})"',txt)
  if not m or not h or sha((root/'selfhost'/m[1]).read_bytes())!=h[1]:raise ValueError('existing module integrity failure: '+rel)
 for rel in (ASSET+'scalar.sm75.cubin',ASSET+'cfg.sm75.cubin',MAN):
  if (root/rel).exists():raise ValueError('R15 asset already exists: '+rel)
 b=(root/LED).read_bytes();data=json.loads(b);n=0
 for e in data['files']:
  if e['new_path'].replace('\\','/')==CLI:
   new=changes[CLI][1];e.update(sha256=sha(new),size=len(new));n+=1
 if n!=1:raise ValueError('missing or duplicate CLI mapping')
 changes[LED]=(b,(json.dumps(data,indent=2,ensure_ascii=False)+'\n').encode());return changes

def atomic(p,b):
 p.parent.mkdir(parents=True,exist_ok=True)
 with tempfile.NamedTemporaryFile(dir=p.parent,delete=False) as f:f.write(b);name=f.name
 try:os.replace(name,p)
 finally:Path(name).unlink(missing_ok=True)
def rollback(root,bak):
 ledger=json.loads((bak/'install.json').read_text())
 for rel,e in ledger.items():
  if not (root/rel).is_file() or sha((root/rel).read_bytes())!=e['after']:raise ValueError('changed after R15 install: '+rel)
 for rel,e in ledger.items():
  if e['before'] is None:(root/rel).unlink()
  else:atomic(root/rel,(bak/rel).read_bytes())
 print('R5 source and modules restored; use a fresh build directory.')
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--root',type=Path,required=True);p.add_argument('--check',action='store_true');p.add_argument('--rollback',action='store_true');p.add_argument('--nvcc',default='nvcc');a=p.parse_args();root=a.root.resolve();bak=root/'optimization_training/native_phase_banks/backup'
 try:
  if a.rollback:rollback(root,bak);return 0
  for rel,h in json.loads((HERE/'payload.sha256.json').read_text()).items():
   if sha((HERE/rel).read_bytes())!=h:raise ValueError('package integrity failure: '+rel)
  if bak.exists():raise ValueError('backup exists; preserve it and use clean checkout')
  changes=preflight(root);print('R15 source and R5 integrity preflight passed.',flush=True)
  if a.check:return 0
  with tempfile.TemporaryDirectory(prefix='r15-') as t:
   paths={x:Path(t)/(x+'.sm75.cubin') for x in ('scalar','cfg')}
   for name,src in [('scalar','scalar.cu'),('cfg','cfg/device.cu')]:
    subprocess.run([a.nvcc,'-cubin','-arch=sm_75','-std=c++17','-O3','--fmad=false',str(HERE/src),'-o',str(paths[name])],check=True)
    b=paths[name].read_bytes()
    if b[:6]!=b'\x7fELF\x02\x01' or int.from_bytes(b[18:20],'little')!=190:raise ValueError('not a CUDA ELF cubin: '+name)
   digests={k:sha(v.read_bytes()) for k,v in paths.items()}
   subprocess.run([sys.executable,str(HERE/'gpu_check.py'),'--scalar',str(paths['scalar']),'--cfg',str(paths['cfg'])],check=True)
   manifest=dict(schema='native-phase-bank-r15',target='sm_75',ssa='R13 exact FP32 locator/selector; bounded R9 and R5 transactions only',isel='R13 exact FP32 pair; diagnostic only',modules={},gpu_gate='passed on local device before installation')
   for name,rel,tag in [('scalar',R4,'XR4'),('cfg',R5,'XR5')]:
    b=paths[name].read_bytes();digest=sha(b)
    if digest!=digests[name]:raise ValueError('module changed during GPU gate')
    asset=ASSET+paths[name].name;changes[asset]=(None,b);manifest['modules'][name]={'path':asset,'sha256':digest};old=(root/rel).read_bytes();new=('#ifndef NCC_'+tag+'_MODULE_H\n#define NCC_'+tag+'_MODULE_H\n#define '+tag+'_MODULE "'+asset.removeprefix('selfhost/')+'"\n#define '+tag+'_SHA "'+digest+'"\n#endif\n').encode();changes[rel]=(old,new)
   changes[MAN]=(None,(json.dumps(manifest,indent=2)+'\n').encode())
   # Detect concurrent source edits before making any changes.
   for rel,(old,new) in changes.items():
    path=root/rel
    if old is None and path.exists() or old is not None and path.read_bytes()!=old:raise ValueError('source changed during qualification: '+rel)
   bak.mkdir(parents=True);ledger={}
   for rel,(old,new) in changes.items():
    if old is not None:atomic(bak/rel,old)
    ledger[rel]={'before':sha(old) if old is not None else None,'after':sha(new)}
   atomic(bak/'install.json',(json.dumps(ledger,indent=2)+'\n').encode());done=[]
   try:
    for rel,(old,new) in changes.items():atomic(root/rel,new);done.append(rel)
   except BaseException:
    for rel in reversed(done):
     old=changes[rel][0]
     if old is None:(root/rel).unlink()
     else:atomic(root/rel,old)
    raise
   print('R15 GPU gate passed and candidate installed. Previous cubins retained. Rebuild in build_r15.',flush=True)
  return 0
 except (OSError,ValueError,KeyError,AssertionError,subprocess.CalledProcessError) as e:print('R15 refused:',e,file=sys.stderr);return 1
if __name__=='__main__':raise SystemExit(main())
