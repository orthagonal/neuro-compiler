"""Run the existing exact xxHash workload, using the separately built XR4 compiler."""
import argparse, datetime, os, subprocess, sys, json, zipfile, hashlib, re
from pathlib import Path
P=Path(__file__).resolve().parent
p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);p.add_argument('--benchmark',type=Path,required=True);p.add_argument('--build',type=Path);p.add_argument('--timeout',type=int,default=900);p.add_argument('--baseline',type=Path,help='Optional old compiler executable for fresh paired baseline.');a=p.parse_args();root=a.root.resolve();runner=a.benchmark.resolve();exe=(a.build or root/'build_xr4').resolve()/'neurocc.exe';assert runner.is_file() and exe.is_file(),(runner,exe)
# Refuse to benchmark an uninstalled or stale compiler as XR4.
def gate():
 ledger=root/'optimization_training/native_xxhash_r4/backup/install.json'
 if not ledger.is_file():raise SystemExit('XR4 benchmark refused: installation ledger missing; run apply.py first')
 entries=json.loads(ledger.read_text())
 required=['selfhost/compiler/middleend/native_e15/pipeline_e15.c','selfhost/compiler/cli/native_e17aw/preview.c','selfhost/assets/ptx_cubin/native_xr4/device.sm75.cubin']
 for rel in required:
  path=root/rel
  if not path.is_file() or rel not in entries or hashlib.sha256(path.read_bytes()).hexdigest()!=entries[rel]['after']:raise SystemExit('XR4 benchmark refused: missing/changed installed file '+rel)
 if b'ncc_xr4_propose' not in exe.read_bytes():raise SystemExit('XR4 benchmark refused: stale executable; rebuild build_xr4')
 print('XR4 installation and executable preflight passed.',flush=True)
gate()
stamp=datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f');base=runner.parent/('xxhash-xr4-'+stamp)
def run(cc,name,report):
 out=base.with_name(base.name+'-'+name);env=os.environ.copy();env.pop('NCC_XXHASH_TRACE_DIR',None);env.pop('NCC_XR4_REPORT',None)
 if report:env['NCC_XR4_REPORT']='1'
 cmd=[sys.executable,str(runner),'--root',str(root),'--compiler',str(cc),'--case','xxhash','--engines','neurocc','--out',str(out),'--timeout',str(a.timeout)];print('Running:',subprocess.list2cmdline(cmd),flush=True);r=subprocess.run(cmd,cwd=runner.parent,env=env);z=Path(str(out)+'.zip');print('Evidence:',z,flush=True)
 if z.is_file():
  with zipfile.ZipFile(z) as f:
   for n in ('compile.csv','execution.csv','timed_workloads.csv'):
    if n in f.namelist():print(n+'\n'+f.read(n).decode(errors='replace'),flush=True)
 if report and r.returncode==0:
  if not z.is_file():raise SystemExit('XR4 benchmark refused: candidate evidence ZIP missing')
  with zipfile.ZipFile(z) as f:
   logs=[n for n in f.namelist() if n.startswith('logs/neurocc_xxhash_configured_') and n.endswith('.log')]
   if not logs or not all(re.search(rb'XR4 scalar eligible=\d+ locator=\d+ certified=\d+ committed=\d+ removed=\d+',f.read(n)) for n in logs):raise SystemExit('XR4 benchmark INVALID: live optimizer report missing; preserve evidence for diagnosis')
  print('XR4 live optimizer report confirmed.',flush=True)
 return r.returncode
r=run(exe,'candidate',True)
if not r and a.baseline:
 assert a.baseline.is_file();r=run(a.baseline.resolve(),'baseline',False)
sys.exit(r)
