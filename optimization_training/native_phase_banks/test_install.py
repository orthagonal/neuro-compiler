"""Source anchor and C17 launcher checks; fake modules never installed or executed."""
import argparse,importlib.util,json,tempfile,zipfile,subprocess
from pathlib import Path
import apply as new

def load(name,source,tmp):
 p=tmp/(name+'.py');p.write_bytes(source);spec=importlib.util.spec_from_file_location(name,p);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m

def main():
 p=argparse.ArgumentParser();p.add_argument('--export',type=Path,required=True);p.add_argument('--r4',type=Path,required=True);p.add_argument('--r5',type=Path,required=True);a=p.parse_args()
 with tempfile.TemporaryDirectory() as t:
  r=Path(t);z=zipfile.ZipFile(a.export);r4=zipfile.ZipFile(a.r4);r5=zipfile.ZipFile(a.r5);m4=load('r4',r4.read('optimization_training/native_xxhash_r4/apply.py'),r);m5=load('r5',r5.read('optimization_training/native_xxhash_r5/apply.py'),r)
  for rel in [new.PIPE,new.CLI,new.LED,'selfhost/legacy/e17_history/native_e2/pipeline.h','selfhost/legacy/e17_history/native_e2/mir.c','selfhost/b3/ops.h']:
   new.atomic(r/rel,z.read(rel))
  for rel,fn4,fn5 in [(new.PIPE,m4.patch_pipe,m5.patch_pipe),(new.CLI,m4.patch_cli,m5.patch_cli)]:
   x=(r/rel).read_bytes();new.atomic(r/rel,new.edit(new.edit(x,fn4),fn5))
  for rel,tag in [(new.R4,'XR4'),(new.R5,'XR5')]:
   asset=f'selfhost/assets/ptx_cubin/native_{tag.lower()}/device.sm75.cubin';b=('fixture only '+tag).encode();new.atomic(r/asset,b);new.atomic(r/rel,(f'#define {tag}_MODULE "{asset[9:]}"\n#define {tag}_SHA "{new.sha(b)}"\n').encode())
  new.atomic(r/new.LAUNCH,r5.read('optimization_training/native_xxhash_r5/launcher.h'))
  led={x:{'after':new.sha((r/x).read_bytes())} for x in (new.PIPE,new.CLI,new.R5,new.LAUNCH,'selfhost/assets/ptx_cubin/native_xr5/device.sm75.cubin')};new.atomic(r/'optimization_training/native_xxhash_r5/backup/install.json',json.dumps(led).encode())
  changes=new.preflight(r);assert len(changes)==3 and all((r/k).read_bytes()==v[0] for k,v in changes.items());assert changes[new.CLI][1].count(b'ncc_r15_isel"')==1
  # compile patched host launcher against actual ABI
  h=r/'r15_launcher.h';h.write_bytes(changes[new.LAUNCH][1]);c=r/'check.c';c.write_text('#include "r15_launcher.h"\nint test(const E2Runtime*r,E2FinalSSA*f){return xr5_run(r,f);}\n');subprocess.run(['cc','-std=c17','-fsyntax-only','-I'+str(r/'selfhost'),str(c)],check=True)
  print('PASS archived source anchors, installed-R5 ledger, C17 launcher syntax and read-only preflight')
  # corruption and rollback controls
  src=r/new.CLI;before=src.read_bytes();src.write_bytes(before+b'\n');
  try:new.preflight(r)
  except ValueError:pass
  else:raise AssertionError('changed baseline accepted')
  src.write_bytes(before);bak=r/'backup-test';ledger={}
  for rel,(old,b) in changes.items():new.atomic(bak/rel,old);new.atomic(r/rel,b);ledger[rel]={'before':new.sha(old),'after':new.sha(b)}
  new.atomic(bak/'install.json',json.dumps(ledger).encode());new.rollback(r,bak);assert all((r/k).read_bytes()==v[0] for k,v in changes.items());print('PASS changed-baseline refusal and byte-exact rollback')
if __name__=='__main__':main()
