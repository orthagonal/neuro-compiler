"""Install R17 on verified R16; default Win64 R6 placement uses consolidated bank."""
import argparse,hashlib,importlib.util,json,subprocess,sys,tempfile
from pathlib import Path
H=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('r16_install',H.parent/'native_backend_banks/apply.py');r16=importlib.util.module_from_spec(spec);spec.loader.exec_module(r16)
atomic,edit,one,sha=r16.atomic,r16.edit,r16.one,r16.sha
CLI,RA,PIPE,LED=r16.CLI,r16.RA,r16.PIPE,r16.LED
MOD='selfhost/assets/ptx_cubin/native_r17/regalloc.sm75.cubin';HDR='selfhost/compiler/optimizer/native_r17/module.h';MAN='selfhost/assets/manifests/native_r17/manifest.json'
BASE='optimization_training/native_backend_banks/backup/install.json'

def patch_cli(s):
 s=one(s,'#include "compiler/optimizer/native_r16/module.h"','#include "compiler/optimizer/native_r16/module.h"\n#include "compiler/optimizer/native_r17/module.h"')
 a='static int verify(void){if(xr4_verify_module()||xr5_verify_module()||r16_verify_module())return 1;'
 s=one(s,a,'static int r17_verify_module(void){char got[65];if(ak_sha256_file(R17_MODULE,got)||strcmp(got,R17_SHA)){fprintf(stderr,"missing or changed R17 module: %s\\n",R17_MODULE);return 1;}return 0;}\n'+a.replace('r16_verify_module())','r16_verify_module()||r17_verify_module())'))
 import re
 s,n=re.subn(r'(static int open_cuda\([^\n]*?\)\{const char\*modules\[)([^\]]+)(\];)',lambda m:m[1]+m[2]+'+1'+m[3],s)
 if n!=1:raise ValueError('unrecognized module array')
 s=one(s,'modules[nm++]=R16_MODULE;','modules[nm++]=R16_MODULE;if(r17_verify_module())return 1;modules[nm++]=R17_MODULE;')
 a='if((rc=e16_cuda_resolve(x->cuda,"ncc_r16_ra_teacher_capture")))return rc;'
 return one(s,a,a+'if((rc=e16_cuda_resolve(x->cuda,"ncc_r17_ra_propose")))return rc;if((rc=e16_cuda_resolve(x->cuda,"ncc_r17_ra_report")))return rc;')
def patch_ra(s):
 a='  for(I offset=0;offset<tiles&&!w.error;offset+=chunk){I n=tiles-offset<chunk?tiles-offset:chunk,B=n,R=B*cap;'
 s=one(s,a,'''  if(win64){
   RUN(ncc_r17_ra_propose,O,1,&O,&V,&F,&K,&W,&win,&map,&length,&base,&inverse,&s->producer,&r->mir_status,&r->ra_status,&r->count,&r->headers,&r->operands,&r->owner,&r->bank,&r->width,&r->begin,&r->end,&r->live_out,&r->home,&m->bank,&gain);
   if(getenv("NCC_R16_RA_CAPTURE"))RUN(ncc_r17_ra_report,1,1,&O,&gain);
  }else for(I offset=0;offset<tiles&&!w.error;offset+=chunk){I n=tiles-offset<chunk?tiles-offset:chunk,B=n,R=B*cap;''')
 return s

def patch_pipe(s):
 a=""" /* R16 native RA feature/inference diagnostic. No unbound transaction executes. */
 if(win64&&B==1&&asset&&!r->error){fill(rt,r,1,3,0,scanout);RUN(ncc_r16_ra_probe,O,1,&O,&V,&total,&headers,&operands,&owner,&bank,&width,&begin,&end,&home,&ms,&status,&producer,&scanout);RUN(ncc_r16_ra_report,1,1,&scanout);}
"""
 return one(s,a,' /* R17 consolidated RegAlloc runs at the R6 transaction boundary. */\n')

def preflight(root):
 ledger=r16.check_ledger(root,BASE)
 for rel in (CLI,RA,PIPE,LED):
  if rel not in ledger:raise ValueError('R16 ledger missing '+rel)
 for rel in (MOD,HDR,MAN):
  if (root/rel).exists():raise ValueError('R17 file already exists: '+rel)
 changes={}
 for rel,fn in [(CLI,patch_cli),(RA,patch_ra),(PIPE,patch_pipe)]:
  old=(root/rel).read_bytes();changes[rel]=(old,edit(old,fn))
 old=(root/LED).read_bytes();d=json.loads(old);seen=set()
 for e in d['files']:
  rel=e['new_path'].replace('\\','/')
  if rel in changes:
   if rel in seen:raise ValueError('duplicate path '+rel)
   seen.add(rel);v=changes[rel][1];e.update(sha256=sha(v),size=len(v))
 if seen!=set(changes):raise ValueError('missing mappings')
 changes[LED]=(old,(json.dumps(d,indent=2,ensure_ascii=False)+'\n').encode());return changes

def main():
 p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);p.add_argument('--check',action='store_true');p.add_argument('--rollback',action='store_true');p.add_argument('--nvcc',default='nvcc');a=p.parse_args();root=a.root.resolve();bak=H/'backup'
 try:
  if a.rollback:
   ledger=r16.check_ledger(root,str((bak/'install.json').relative_to(root)));old={rel:(bak/rel).read_bytes() for rel,e in ledger.items() if e['before'] is not None}
   for rel,b in old.items():
    if sha(b)!=ledger[rel]['before']:raise ValueError('corrupt backup '+rel)
   for rel,e in ledger.items():
    if e['before'] is None:(root/rel).unlink()
    else:atomic(root/rel,old[rel])
   print('R16 restored; use build_r16');return 0
  for rel,d in json.loads((H/'payload.sha256.json').read_text()).items():
   if sha((H/rel).read_bytes())!=d:raise ValueError('changed payload '+rel)
  if bak.exists():raise ValueError('R17 backup already exists')
  changes=preflight(root);print('R17 preflight passed',flush=True)
  if a.check:return 0
  with tempfile.TemporaryDirectory(prefix='r17-') as t:
   cub=Path(t)/'regalloc.sm75.cubin';subprocess.run([a.nvcc,'-cubin','-arch=sm_75','-std=c++17','-O3','--fmad=false',str(H/'regalloc.cu'),'-o',str(cub)],check=True);data=cub.read_bytes();digest=sha(data)
   if data[:6]!=b'\x7fELF\x02\x01' or int.from_bytes(data[18:20],'little')!=190:raise ValueError('not CUDA cubin')
   subprocess.run([sys.executable,str(H/'qualify.py'),'--cubin',str(cub)],check=True)
   if sha(cub.read_bytes())!=digest:raise ValueError('cubin changed during gate')
   changes[MOD]=(None,data);changes[HDR]=(None,(f'#ifndef NCC_R17_MODULE_H\n#define NCC_R17_MODULE_H\n#define R17_MODULE "{MOD.removeprefix("selfhost/")}"\n#define R17_SHA "{digest}"\n#endif\n').encode());changes[MAN]=(None,(json.dumps(dict(schema='native-regalloc-r17',sha256=digest,scope='Win64 tied register coalescing only',qualification='synthetic legal/illegal fixtures and captured positive feature replay'),indent=2)+'\n').encode())
   for rel,(old,new) in changes.items():
    path=root/rel
    if (old is None and path.exists()) or (old is not None and path.read_bytes()!=old):raise ValueError('source changed during gate '+rel)
   bak.mkdir(parents=True);ledger={};done=[]
   for rel,(old,new) in changes.items():
    if old is not None:atomic(bak/rel,old)
    ledger[rel]={'before':None if old is None else sha(old),'after':sha(new)}
   atomic(bak/'install.json',(json.dumps(ledger,indent=2)+'\n').encode())
   try:
    for rel,(old,new) in changes.items():atomic(root/rel,new);done.append(rel)
   except BaseException:
    for rel in reversed(done):
     old=changes[rel][0]
     if old is None:(root/rel).unlink()
     else:atomic(root/rel,old)
    raise
  print('R17 installed after CUDA fixture replay; rebuild into build_r17');return 0
 except (OSError,ValueError,KeyError,AssertionError,subprocess.CalledProcessError) as e:print('R17 refused:',e,file=sys.stderr);return 1
if __name__=='__main__':raise SystemExit(main())
