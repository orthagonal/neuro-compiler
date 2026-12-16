"""Integrity-checked additive local installation; no old asset/weight edits."""
import argparse, hashlib, json, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
HERE=Path(__file__).resolve().parent
sha=lambda b:hashlib.sha256(b).hexdigest()
PIPE='selfhost/compiler/middleend/native_e15/pipeline_e15.c';CLI='selfhost/compiler/cli/native_e17aw/preview.c';LED='selfhost/path-mapping.json'
HEADER='selfhost/compiler/optimizer/native_xr4/launcher.h';MODHDR='selfhost/compiler/optimizer/native_xr4/module.h';MOD='selfhost/assets/ptx_cubin/native_xr4/device.sm75.cubin';MAN='selfhost/assets/manifests/native_xr4/manifest.json'
ENTRY=['ncc_xr4_init','ncc_xr4_context','ncc_xr4_propose','ncc_xr4_commit','ncc_xr4_report']
def edit_one(s,old,new):
 if s.count(old)!=1:raise ValueError('unexpected source anchor: '+old[:140])
 return s.replace(old,new,1)
def patch_pipe(s):
 if 'NCC_XR4_BEGIN' in s:raise ValueError('XR4 already present: use the installed copy or rollback first')
 s=edit_one(s,'#include "compiler/middleend/native_e6/runtime.h"','#include "compiler/middleend/native_e6/runtime.h"\n#include "compiler/optimizer/native_xr4/launcher.h"')
 # Accept the two exact archived K5 forms: the library-recovery Win64
 # path prepends a diagnostic stage on the same line. Check ownership by
 # lowering function, not just the number of global text matches.
 pat=(r'(?m)^[ \t]*(?:stage="K5 live";if\(\(rc=diagnostic_stage\(rt,stage\)\)\)goto fail;)?'
      r'if\(a->recovery&&a->recovery->k5&&a->recovery->k5_live_stats\)\{rc=e17bp_live\(rt,&c->final,a->recovery->k5,a->recovery->k5_live_stats\);if\(rc\)goto fail;\}[ \t]*$')
 sites=[]
 for name in ('e15_lower_ready','ba_lower_ready'):
  starts=list(re.finditer(r'(?m)^static int '+name+r'\(',s))
  if len(starts)!=1:raise ValueError(f'expected unique lowering function {name}')
  begin=starts[0].start()
  endmatch=re.search(r'(?m)^}',s[begin:])
  if not endmatch:raise ValueError(f'cannot locate end of {name}')
  end=begin+endmatch.end()
  body=s[begin:end];matches=list(re.finditer(pat,body))
  if len(matches)!=1 or body.count('e17bp_live(')!=1:raise ValueError(f'{name}: expected one recognized live K5 site, found {len(matches)}; capture source for audit')
  m=matches[0]
  if 'e6_ssa_run(' not in body[:m.start()] or 'e6_run_internal(' not in body[m.end():]:raise ValueError(f'{name}: unexpected SSA/ISEL stage order')
  if 'e11_discover(' in body[:m.start()] or 'e6_run_internal(' in body[:m.start()]:raise ValueError(f'{name}: region discovery or allocation already performed')
  sites.append(begin+m.end())
 for pos in sorted(sites,reverse=True):
  s=s[:pos]+'\n /* NCC_XR4_BEGIN: root-preserving learned SSA transaction. */\n rc=xr4_run(rt,&c->final);if(rc)goto fail;\n /* NCC_XR4_END */'+s[pos:]

 return s
def patch_cli(s):
 if 'NCC_XR4_BEGIN' in s:raise ValueError('XR4 already present in CLI')
 s=edit_one(s,'#include "frozen.h"','#include "frozen.h"\n#include "compiler/optimizer/native_xr4/module.h"')
 s=edit_one(s,'static int verify(void){','/* NCC_XR4_BEGIN */\nstatic int xr4_verify_module(void){char got[65];if(ak_sha256_file(XR4_MODULE,got)||strcmp(got,XR4_SHA)){fprintf(stderr,"missing or changed XR4 module: %s\\n",XR4_MODULE);return 1;}return 0;}\nstatic int verify(void){if(xr4_verify_module())return 1;')
 # Keep the original array expression and increase capacity by one.
 pat=r'(static int open_cuda\([^\n]*?\)\{const char\*modules\[)([^\]]+)(\];)'
 s,n=re.subn(pat,lambda m:m[1]+m[2]+'+1'+m[3],s)
 if n!=1:raise ValueError('unrecognized CLI module array')
 anchor='int rc=e16_cuda_open(&x->cuda,modules,nm,override,0);'
 s=edit_one(s,anchor,'if(xr4_verify_module())return 1;modules[nm++]=XR4_MODULE;\n '+anchor)
 anchor='x->rt=e16_cuda_runtime(x->cuda);'
 # open_cuda has this anchor exactly once in supported exports.
 s=edit_one(s,anchor,anchor+'\n '+''.join(f'if((rc=e16_cuda_resolve(x->cuda,"{e}")))return rc;' for e in ENTRY)+'\n /* NCC_XR4_END */')
 return s

def read_edit(root,rel,fn):
 b=(root/rel).read_bytes();nl='\r\n' if b'\r\n' in b else '\n';return b,fn(b.decode().replace('\r\n','\n')).replace('\n',nl).encode()
def validate_sources(root):
 # Version-sensitive contract: header ABI, integer op map, old live K5 and MIR paths.
 for rel,required in {
  'selfhost/legacy/e17_history/native_e2/pipeline.h':['typedef long long E2I;','*counts,*rows,*args,*targets,*mem,*call,*order,*edges,*blocks,*phi','const unsigned char *live;const unsigned *producer;'],
  'selfhost/b3/ops.h':['#define OP_const 3','#define OP_add 7','#define OP_and 14','#define OP_shl 17','#define OP_lshr 19','#define OP_cast 34'],
  'selfhost/legacy/e17_history/native_e2/mir.c':['rows+=b*C*7;args+=b*C*32','rows[7*i+5]'],
 }.items():
  txt=(root/rel).read_text();missing=[x for x in required if x not in txt]
  if missing:raise ValueError(f'unsupported native ABI {rel}: {missing}')

def preflight(root):
 validate_sources(root);changes={PIPE:read_edit(root,PIPE,patch_pipe),CLI:read_edit(root,CLI,patch_cli)}
 for rel in [HEADER,MODHDR,MOD,MAN,MOD.replace("device.sm75.cubin","device.ptx")]:
  if (root/rel).exists():raise ValueError(f'existing experimental file: {rel}')
 data=json.loads((root/LED).read_bytes());seen=set()
 for e in data['files']:
  rel=e['new_path'].replace('\\','/')
  if rel in changes:
   if rel in seen:raise ValueError(f'duplicate mapping {rel}')
   seen.add(rel);new=changes[rel][1];e.update(sha256=sha(new),size=len(new))
 if seen!=set(changes):raise ValueError('missing source path mappings')
 changes[LED]=((root/LED).read_bytes(),(json.dumps(data,indent=2,ensure_ascii=False)+'\n').encode());return changes

def verify_payload():
 m=json.loads((HERE/'payload.sha256.json').read_text())
 for rel,digest in m.items():
  if sha((HERE/rel).read_bytes())!=digest:raise ValueError('changed package payload: '+rel)

def write_atomic(path,b):
 path.parent.mkdir(parents=True,exist_ok=True)
 with tempfile.NamedTemporaryFile(dir=path.parent,prefix='.xr4-',delete=False) as f:f.write(b);name=f.name
 try:os.replace(name,path)
 finally:Path(name).unlink(missing_ok=True)
def rollback(root,backup):
 m=json.loads((backup/'install.json').read_text())
 for rel,e in m.items():
  if not (root/rel).is_file() or sha((root/rel).read_bytes())!=e['after']:raise ValueError('rollback refused; file changed since installation: '+rel)
 for rel,e in m.items():
  if e['before'] is None:(root/rel).unlink()
  else:write_atomic(root/rel,(backup/rel).read_bytes())
 print('Restored previous sources and removed XR4 assets. Rebuild your baseline in its own build directory.')

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--root',type=Path,required=True);p.add_argument('--check',action='store_true');p.add_argument('--rollback',action='store_true');p.add_argument('--nvcc',default='nvcc');a=p.parse_args();root=a.root.resolve();backup=root/'optimization_training/native_xxhash_r4/backup';
 try:
  if a.rollback:rollback(root,backup);return 0
  verify_payload();changes=preflight(root)
  if backup.exists():raise ValueError('backup already exists; preserve it and use a clean experimental checkout')
  print('XR4 preflight passed. Existing frozen weights/banks will not be changed.',flush=True)
  if a.check:return 0
  with tempfile.TemporaryDirectory(prefix='xr4-') as td:
   # Compile native Turing machine code. Avoid driver-side PTX JIT (CUDA 222
   # when a newer toolkit generates a PTX ISA the installed driver rejects).
   module=Path(td)/'device.sm75.cubin'
   subprocess.run([a.nvcc,'-cubin','-arch=sm_75','-std=c++17','-O3','--fmad=false',str(HERE/'device.cu'),'-o',str(module)],check=True)
   b=module.read_bytes()
   if len(b)<64 or b[:6]!=b'\x7fELF\x02\x01' or int.from_bytes(b[18:20],'little')!=190:raise ValueError('nvcc did not produce a 64-bit little-endian CUDA ELF cubin')
   digest=sha(b)
   print('XR4 native SM75 cubin generated; testing with cuModuleLoad.',flush=True)
   # Same binary, same file-loading API as production. Resolve all entries and
   # compare exact archived tensors on hardware before changing any source.
   subprocess.run([sys.executable,str(HERE/'gpu_check.py'),'--module',str(module)],check=True)
   if sha(module.read_bytes())!=digest:raise ValueError('module changed during qualification')
   manifest=json.loads((HERE/'generated/export_manifest.json').read_text());manifest.update(module_path=MOD.removeprefix('selfhost/'),module_sha256=digest,entry_points=ENTRY,architecture='sm_75',module_format='cubin',gpu_gate='passed locally before install')
   changes.update({HEADER:(None,(HERE/'launcher.h').read_bytes()),MODHDR:(None,('#ifndef NCC_XR4_MODULE_H\n#define NCC_XR4_MODULE_H\n#define XR4_MODULE "'+MOD.removeprefix('selfhost/')+'"\n#define XR4_SHA "'+digest+'"\n#endif\n').encode()),MOD:(None,b),MAN:(None,(json.dumps(manifest,indent=2)+'\n').encode())})
   # Back up each original before committing. Roll back partial edits on errors.
   backup.mkdir(parents=True);ledger={}
   for rel,(old,new) in changes.items():
    if old is not None:write_atomic(backup/rel,old)
    ledger[rel]={'before':sha(old) if old is not None else None,'after':sha(new)}
   write_atomic(backup/'install.json',(json.dumps(ledger,indent=2)+'\n').encode());done=[]
   try:
    for rel,(old,new) in changes.items():
     write_atomic(root/rel,new);done.append(rel)
   except BaseException:
    for rel in reversed(done):
     old=changes[rel][0]
     if old is None:(root/rel).unlink(missing_ok=True)
     else:write_atomic(root/rel,old)
    raise
   print('GPU gate passed; XR4 installed. Rebuild into build_xr4, not build_cuda.')
  return 0
 except (OSError,ValueError,AssertionError,subprocess.CalledProcessError,KeyError) as e:print('XR4 installation refused:',e,file=sys.stderr);return 1
if __name__=='__main__':raise SystemExit(main())
