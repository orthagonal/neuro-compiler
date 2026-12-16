"""Run the existing exact xxHash workload, using the separately built R17 compiler."""
import argparse, datetime, os, subprocess, sys, json, zipfile, hashlib, re, csv, io
from pathlib import Path
P=Path(__file__).resolve().parent
p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);p.add_argument('--benchmark',type=Path,required=True);p.add_argument('--build',type=Path);p.add_argument('--timeout',type=int,default=900);p.add_argument('--baseline',type=Path,help='Optional old compiler executable for fresh paired baseline.');a=p.parse_args();root=a.root.resolve();runner=a.benchmark.resolve();exe=(a.build or root/'build_r17').resolve()/'neurocc.exe';assert runner.is_file() and exe.is_file(),(runner,exe)
# Refuse to benchmark an uninstalled or stale compiler as R17.
def gate():
 ledger=root/'optimization_training/native_regalloc_bank/backup/install.json'
 if not ledger.is_file():raise SystemExit('R17 benchmark refused: installation ledger missing; run apply.py first')
 entries=json.loads(ledger.read_text())
 for rel,e in entries.items():
  path=root/rel
  if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest()!=e['after']:raise SystemExit('R17 benchmark refused: missing/changed installed file '+rel)
 for ledger in ('native_backend_banks','native_phase_banks'):
  old=json.loads((root/'optimization_training'/ledger/'backup/install.json').read_text())
  for rel,e in old.items():
   if rel in entries:continue
   if not (root/rel).is_file() or hashlib.sha256((root/rel).read_bytes()).hexdigest()!=e['after']:raise SystemExit('Retained asset mismatch: '+rel)
  entries.update({k:v for k,v in old.items() if k not in entries})
 if b'ncc_r17_ra_propose' not in exe.read_bytes():raise SystemExit('R17 benchmark refused: stale executable; rebuild build_r17')
 print('R17 installation and executable preflight passed.',flush=True)
gate()
stamp=datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f');base=runner.parent/('xxhash-r17-'+stamp)
def run(cc,name,report):
 out=base.with_name(base.name+'-'+name);env=os.environ.copy();env.pop('NCC_XXHASH_TRACE_DIR',None);env.pop('NCC_XR4_REPORT',None)
 if report:env['NCC_XR4_REPORT']='1';env['NCC_R16_RA_CAPTURE']='1'
 else:env.pop('NCC_R16_RA_CAPTURE',None)
 cmd=[sys.executable,str(runner),'--root',str(root),'--compiler',str(cc),'--case','xxhash','--engines','neurocc','--out',str(out),'--timeout',str(a.timeout)];print('Running:',subprocess.list2cmdline(cmd),flush=True);r=subprocess.run(cmd,cwd=runner.parent,env=env);z=Path(str(out)+'.zip');print('Evidence:',z,flush=True)
 if z.is_file():
  with zipfile.ZipFile(z) as f:
   for n in ('compile.csv','execution.csv','timed_workloads.csv'):
    if n in f.namelist():print(n+'\n'+f.read(n).decode(errors='replace'),flush=True)
 if report and r.returncode==0:
  if not z.is_file():raise SystemExit('R17 benchmark refused: candidate evidence ZIP missing')
  with zipfile.ZipFile(z) as f:
   logs=[n for n in f.namelist() if n.startswith('logs/neurocc_xxhash_configured_') and n.endswith('.log')]
   if not logs:raise SystemExit('R17 benchmark INVALID: compilation log missing')
   for n in logs:
    reports=re.findall(rb'XR5 CFG: status=(\d+) eligible=(\d+) neural=(\d+) rejected_id=(\d+) committed=(\d+) dead_blocks=(\d+) dead_rows=(\d+) edges_removed=(\d+) phi_removed=(\d+)',f.read(n))
    if not reports or any(int(x[0]) for x in reports) or not any(int(x[4])>0 for x in reports):raise SystemExit('R17 benchmark INVALID: missing successful live CFG commit; preserve evidence for diagnosis')
    data=f.read(n);isel=re.findall(rb'R16 ISEL proposed=(\d+) certified=(\d+) committed=(\d+)',data);enc=re.findall(rb'R16 encoded_rotates=(\d+) status=(\d+)',data);mir=re.findall(rb'R16 MIR exact_shapes=(\d+) selected=(\d+) picked=(\d+)',data);ra=re.findall(rb'R16 RegAlloc diagnostic_sites=(\d+) positive=(\d+) unbound=(\d+) committed=0',data);teacher=re.findall(rb'R16 RA_TEACHER [^\r\n]+',data)
    if not isel or not enc or not mir or any(int(x[1]) for x in enc):raise SystemExit('R17 benchmark INVALID: missing bank reports or encoder status failure')
    new=re.findall(rb'R17 RegAlloc certified_proposals=(\d+)',data)
    if not new:raise SystemExit('R17 benchmark INVALID: missing new bank reports')
    print('R17 certified proposals per round:',new,'R17 committed transactions:',len(teacher),flush=True)
    print('Retained R16 reports:',reports,'ISEL:',isel,'encoded:',enc,'MIR:',mir,'RA capture (R17 decisions):',len(teacher),flush=True)
   def read_csv(name):return list(csv.DictReader(io.StringIO(f.read(name).decode('utf-8-sig'))))
   compile_rows=read_csv('compile.csv');exec_rows=read_csv('execution.csv');timed=read_csv('timed_workloads.csv')
   if len(compile_rows)!=1 or compile_rows[0].get('passed','').lower()!='true' or len(exec_rows)!=2 or any(x.get('passed','').lower()!='true' for x in exec_rows):raise SystemExit('R17 benchmark INVALID: compilation or correctness failed')
   expected={('xx32',64):4139401875,('xx32',1024):2373484365,('xx32',65536):3405426795,('xx64',64):6659884567597957398,('xx64',1024):6627749376238189872,('xx64',65536):10400877111093425646}
   got={(x['workload'],int(x['bytes'])):int(x['checksum']) for x in timed}
   if compile_rows[0].get('source_sha256')=='737498be5e5c8b5ad621de477dc506741577258095ba7fac17921286ef2ec05a':
    if len(timed)!=6 or got!=expected:raise SystemExit('R17 benchmark INVALID: same-source timed checksum mismatch')
    print('All six R4 reference timed checksums match.',flush=True)
   else:raise SystemExit('R17 benchmark not comparable: configured source SHA differs from R4; preserve evidence')
  print('R17 live optimizer report confirmed.',flush=True)
 return r.returncode
r=run(exe,'candidate',True)
if not r and a.baseline:
 assert a.baseline.is_file();r=run(a.baseline.resolve(),'baseline',False)
sys.exit(r)
