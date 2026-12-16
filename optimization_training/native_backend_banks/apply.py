"""Install R16 on qualified R15. No mutation until GPU replay passes."""
import argparse,hashlib,json,os,re,subprocess,sys,tempfile
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/'native_phase_banks'))
import importlib.util
_spec=importlib.util.spec_from_file_location("r15_install",HERE.parent/"native_phase_banks"/"apply.py");_r15=importlib.util.module_from_spec(_spec);_spec.loader.exec_module(_r15)
atomic,edit,one,sha=_r15.atomic,_r15.edit,_r15.one,_r15.sha
CLI='selfhost/compiler/cli/native_e17aw/preview.c';PIPE='selfhost/compiler/middleend/native_e15/pipeline_e15.c';SCHED='selfhost/compiler/middleend/native_e17bb/runtime.c';RA='selfhost/compiler/middleend/native_e17bw/runtime.c';LED='selfhost/path-mapping.json';MOD='selfhost/assets/ptx_cubin/native_r16/backend.sm75.cubin';HDR='selfhost/compiler/optimizer/native_r16/module.h';MAN='selfhost/assets/manifests/native_r16/manifest.json'
ENTRY=['rotate_plan','rotate_commit','rotate_report','lower_mask','lower_restore','encode_mask','encode_restore','rotate_changed','encoded_report','mir_select','mir_commits','mir_report','ra_probe','ra_report','ra_teacher_capture']
ENTRY=['ncc_r16_'+s for s in ENTRY]
def patch_cli(s):
 s=one(s,'#include "compiler/optimizer/native_xr5/module.h"','#include "compiler/optimizer/native_xr5/module.h"\n#include "compiler/optimizer/native_r16/module.h"')
 a='static int verify(void){if(xr4_verify_module()||xr5_verify_module())return 1;';s=one(s,a,'static int r16_verify_module(void){char got[65];if(ak_sha256_file(R16_MODULE,got)||strcmp(got,R16_SHA)){fprintf(stderr,"missing or changed R16 module: %s\\n",R16_MODULE);return 1;}return 0;}\n'+a.replace('xr5_verify_module())','xr5_verify_module()||r16_verify_module())'))
 s,n=re.subn(r'(static int open_cuda\([^\n]*?\)\{const char\*modules\[)([^\]]+)(\];)',lambda m:m[1]+m[2]+'+1'+m[3],s)
 if n!=1:raise ValueError('unrecognized CLI array')
 s=one(s,'modules[nm++]=XR5_MODULE;','modules[nm++]=XR5_MODULE;if(r16_verify_module())return 1;modules[nm++]=R16_MODULE;')
 a='if((rc=e16_cuda_resolve(x->cuda,"ncc_r15_isel_report")))return rc;';return one(s,a,a+'\n '+''.join(f'if((rc=e16_cuda_resolve(x->cuda,"{e}")))return rc;' for e in ENTRY))
def patch_pipe(s):
 a=' /* RA counts are copied from the existing device AoS counts. */';s=one(s,a,''' /* R16: learned ISEL proposals are certified and applied before liveness. */
 if(win64&&B==1&&asset&&!r->error){
  fill(rt,r,1,3,0,scanout);
  RUN(ncc_r16_rotate_plan,C,1,&C,&O,&P,&counts,&rows,&args,&live,&mem,&call,&targets,&phi,&producer,&ms,&total,&headers,&operands,&rank,&length,&keys,&perm,&tmp,&scanout);
  RUN(ncc_r16_rotate_commit,C,1,&C,&rank,&length,&keys,&perm,&tmp,&headers,&operands,&scanout);
  RUN(ncc_r16_rotate_report,1,1,&scanout);
 }
'''+a)
 a=' I *sizes=PTR(I,B*R),*offset=PTR(I,B*(R+1))';s=one(s,a,''' /* R16 native RA feature/inference diagnostic. No unbound transaction executes. */
 if(win64&&B==1&&asset&&!r->error){fill(rt,r,1,3,0,scanout);RUN(ncc_r16_ra_probe,O,1,&O,&V,&total,&headers,&operands,&owner,&bank,&width,&begin,&end,&home,&ms,&status,&producer,&scanout);RUN(ncc_r16_ra_report,1,1,&scanout);}
'''+a)
 a=' int probes=uw!=NULL;';s=one(s,a,''' I *mutable_ph=src->phys_headers;
 if(uw&&B==1)RUN(ncc_r16_lower_mask,N,B,&N,&H,&pc,&mutable_ph,&pa,&valid,&status);
'''+a)
 a=' RUN(ncc_e2_machine_sentinel,B,1,&B,&N,&pc,&n,&rowmap,&valid);';s=one(s,a,''' if(uw&&B==1)RUN(ncc_r16_lower_restore,N,B,&N,&H,&M,&pc,&mutable_ph,&pa,&rowmap,&n,&h,&a,&valid,&status);
'''+a)
 a=' RUN(ncc_e2_encode_rows,M,B,&M,&K,&N,&n,&h,&a,&blockmap,&labels,&valid,&wide,&shorter,&ll,&sl,&target,&sym,&reloc,&fix,&iswide,&flag,&status,&cursor);if(uw&&regional&&work&&!r->error){';s=one(s,a,''' if(uw&&B==1&&regional&&work&&!r->error){if(!changed){changed=PTR(I,F);fill(rt,r,B,F,0,changed);}RUN(ncc_r16_rotate_changed,M,1,&M,&F,&n,&h,&valid,&changed);}
 if(uw&&B==1)RUN(ncc_r16_encode_mask,M,B,&M,&n,&h,&valid);
 RUN(ncc_e2_encode_rows,M,B,&M,&K,&N,&n,&h,&a,&blockmap,&labels,&valid,&wide,&shorter,&ll,&sl,&target,&sym,&reloc,&fix,&iswide,&flag,&status,&cursor);
 if(uw&&B==1){RUN(ncc_r16_encode_restore,M,B,&M,&n,&h,&a,&valid,&wide,&shorter,&ll,&sl,&status,&cursor);RUN(ncc_r16_encoded_report,1,1,&M,&n,&h,&valid,&status);}
 if(uw&&regional&&work&&!r->error){''');return s
def patch_schedule(s):
 s=one(s,'void*owned[10]','void*owned[12]');s=one(s,'A(I,tmp,S);','A(I,tmp,S);A(I,r16flags,S);A(I,r16stats,4);');s=one(s,' RUN(ncc_bb_clear,4,1,&stats);',' RUN(ncc_bb_clear,4,1,&stats);RUN(ncc_bb_clear,4,1,&r16stats);');a=' RUN(ncc_bb_propose,O,s->B,&O,&N,&cnt,&y.compatible,&y.certified_ids,&y.status,&proposal,&stats);';s=one(s,a,a+'\n if(s->B==1)RUN(ncc_r16_mir_select,S,1,&S,&N,&cnt,&y.compatible,&cert,&y.status,&proposal,&r16flags,&r16stats);');a=' RUN(ncc_bb_pick,O,s->B,&O,&N,&proposal,&scan,&pick);';s=one(s,a,a+'\n if(s->B==1)RUN(ncc_r16_mir_commits,S,1,&S,&r16flags,&pick,&r16stats);');s=one(s,' done:{int x=t->sync(t->user);',' if(s->B==1)RUN(ncc_r16_mir_report,1,1,&r16stats);\n done:{int x=t->sync(t->user);');return s

def patch_ra(s):
 s=one(s,'#include <limits.h>','#include <limits.h>\n#include <stdlib.h>')
 a='  RUN(ncc_bw_r6_commit,F,1,&O,&V,&F,&r->count,&r->headers,&r->operands,&gain,&map,&length,&base,&r->home,&stats);'
 return one(s,a,'  if(win64&&getenv("NCC_R16_RA_CAPTURE")){I epoch=round;RUN(ncc_r16_ra_teacher_capture,F,1,&O,&V,&F,&epoch,&r->count,&r->headers,&r->operands,&gain,&map,&length,&base,&r->begin,&r->end,&r->home,&m->bank); }\n'+a)

def check_ledger(root,path):
 ledger=json.loads((root/path).read_text());
 for rel,e in ledger.items():
  if sha((root/rel).read_bytes())!=e['after']:raise ValueError('changed baseline: '+rel)
 return ledger

def preflight(root):
 r15=check_ledger(root,'optimization_training/native_phase_banks/backup/install.json');
 for rel in (CLI,LED):
  if rel not in r15:raise ValueError('R15 ledger missing '+rel)
 r5=json.loads((root/'optimization_training/native_xxhash_r5/backup/install.json').read_text());
 if sha((root/PIPE).read_bytes())!=r5[PIPE]['after']:raise ValueError('R5 pipeline changed')
 if sha((root/SCHED).read_bytes())!=json.loads((HERE/'baseline.json').read_text())['schedule_sha256']:raise ValueError('R11 scheduling source changed')
 if sha((root/RA).read_bytes())!=json.loads((HERE/'baseline.json').read_text())['ra_sha256']:raise ValueError('R6 allocation source changed')
 for rel in (MOD,HDR,MAN):
  if (root/rel).exists():raise ValueError('existing R16 asset: '+rel)
 changes={}
 for rel,fn in [(CLI,patch_cli),(PIPE,patch_pipe),(SCHED,patch_schedule),(RA,patch_ra)]:
  old=(root/rel).read_bytes();changes[rel]=(old,edit(old,fn))
 old=(root/LED).read_bytes();d=json.loads(old);seen=set()
 for e in d['files']:
  rel=e['new_path'].replace('\\','/')
  if rel in changes:
   if rel in seen:raise ValueError('duplicate mapping '+rel)
   seen.add(rel);new=changes[rel][1];e.update(sha256=sha(new),size=len(new))
 if seen!=set(changes):raise ValueError('missing path mappings '+str(set(changes)-seen))
 changes[LED]=(old,(json.dumps(d,indent=2,ensure_ascii=False)+'\n').encode());return changes

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--root',type=Path,required=True);p.add_argument('--check',action='store_true');p.add_argument('--rollback',action='store_true');p.add_argument('--nvcc',default='nvcc');a=p.parse_args();root=a.root.resolve();bak=HERE/'backup'
 try:
  if a.rollback:
   ledger=check_ledger(root,str(bak.relative_to(root)/'install.json'))
   for rel,e in ledger.items():
    if e['before'] is None:(root/rel).unlink()
    else:
     data=(bak/rel).read_bytes();assert sha(data)==e['before'];atomic(root/rel,data)
   print('R15 restored');return 0
  for rel,h in json.loads((HERE/'payload.sha256.json').read_text()).items():
   if sha((HERE/rel).read_bytes())!=h:raise ValueError('payload changed: '+rel)
  if bak.exists():raise ValueError('R16 backup exists; preserve it')
  changes=preflight(root);print('R16 preflight passed',flush=True)
  if a.check:return 0
  with tempfile.TemporaryDirectory(prefix='r16-') as t:
   cub=Path(t)/'backend.sm75.cubin';subprocess.run([a.nvcc,'-cubin','-arch=sm_75','-std=c++17','-O3','--fmad=false',str(HERE/'rotate.cu'),'-o',str(cub)],check=True);data=cub.read_bytes();digest=sha(data)
   if data[:6]!=b'\x7fELF\x02\x01' or int.from_bytes(data[18:20],'little')!=190:raise ValueError('not CUDA cubin')
   subprocess.run([sys.executable,str(HERE/'qualify.py'),'--cubin',str(cub)],check=True);assert sha(cub.read_bytes())==digest
   changes[MOD]=(None,data);changes[HDR]=(None,(f'#ifndef NCC_R16_MODULE_H\n#define NCC_R16_MODULE_H\n#define R16_MODULE "{MOD.removeprefix("selfhost/")}"\n#define R16_SHA "{digest}"\n#endif\n').encode());changes[MAN]=(None,(json.dumps(dict(schema='native-phase-bank-r16',sha256=digest,isel='bounded R13 rotate',mir='R13 exact source schedule',regalloc='diagnostic only',gpu_gate='passed before installation'),indent=2)+'\n').encode())
   for rel,(old,new) in changes.items():
    path=root/rel
    if (old is None and path.exists()) or (old is not None and path.read_bytes()!=old):raise ValueError('source changed during gate: '+rel)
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
  print('R16 installed after GPU replay; rebuild into build_r16');return 0
 except (OSError,ValueError,KeyError,AssertionError,subprocess.CalledProcessError) as e:print('R16 refused:',e,file=sys.stderr);return 1
if __name__=='__main__':raise SystemExit(main())
