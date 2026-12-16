"""Offline source-compatibility and rollback checks for archived versions."""
import argparse, importlib.util, json, shutil, subprocess,tempfile,zipfile
from pathlib import Path
import apply

def main():
 p=argparse.ArgumentParser();p.add_argument('--export',type=Path,required=True);p.add_argument('--r4',type=Path,required=True);p.add_argument('--overlay',type=Path);a=p.parse_args();spec=importlib.util.spec_from_file_location('old',a.r4);old=importlib.util.module_from_spec(spec);spec.loader.exec_module(old)
 with tempfile.TemporaryDirectory() as td:
  root=Path(td);base=zipfile.ZipFile(a.export);rel=[apply.PIPE,apply.CLI,apply.LED,'selfhost/legacy/e17_history/native_e2/pipeline.h','selfhost/legacy/e17_history/native_e2/mir.c','selfhost/b3/ops.h'];
  for ver in (['base','overlay'] if a.overlay else ['base']):
   for k in rel:
    path=root/k;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(base.read(k))
   if ver=='overlay':
    ov=zipfile.ZipFile(a.overlay)
    for k in [apply.PIPE,apply.CLI]:
     n='payload/'+k
     if n in ov.namelist():(root/k).write_bytes(ov.read(n))
   for k,fn in [(apply.PIPE,old.patch_pipe),(apply.CLI,old.patch_cli)]:
    path=root/k;path.write_text(fn(path.read_text()))
   fake=root/'selfhost/assets/ptx_cubin/native_xr4/device.sm75.cubin';fake.parent.mkdir(parents=True,exist_ok=True);fake.write_bytes(b'only an offline path placeholder, not a CUDA module')
   changes=apply.preflight(root);assert len(changes)==3
   assert changes[apply.PIPE][1].count(b'xr5_run(rt,&c->final)')==2 and changes[apply.CLI][1].count(b'modules[nm++]=XR5_MODULE')==1
   # No modification from preflight; bad anchor fails closed.
   assert all((root/k).read_bytes()==v[0] for k,v in changes.items())
   try:apply.patch_pipe((root/apply.PIPE).read_text().replace('/* NCC_XR4_END */','/* lost */',1))
   except ValueError:pass
   else:raise AssertionError('missing hook accepted')
   print('PASS',ver,'two lowering anchors + CLI registration + no preflight writes')
   # Test C17 launcher against native ABI in isolation.
   c=root/'test.c';c.write_text('#include "'+str((Path(__file__).parent/'launcher.h').resolve())+'"\nint test(const E2Runtime*r,E2FinalSSA*f){return xr5_run(r,f);}\n');subprocess.run(['cc','-std=c17','-fsyntax-only','-I'+str(root/'selfhost'),str(c)],check=True)
  print('PASS C17 launcher syntax')
if __name__=='__main__':main()
