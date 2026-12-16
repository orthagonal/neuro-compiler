"""One command from a C translation unit to teacher evidence and verified candidate data.
No production edits, native labels, checkpoint changes or compiler-performance claims.
"""
import argparse, pathlib, subprocess, sys, os, json, time
from extract import save
P=pathlib.Path;ROOT=P(__file__).resolve().parent

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('source',type=P);p.add_argument('--project',required=True);p.add_argument('--out',type=P,required=True)
    p.add_argument('--gcc',default='gcc');p.add_argument('--clang',default='clang');p.add_argument('--opt',choices=('O1','O2','O3','Os'),default='O2')
    for flag in ('flag','gcc-flag','llvm-flag'):p.add_argument('--'+flag,action='append',default=[])
    p.add_argument('--jobs',type=int,default=min(os.cpu_count() or 1,4));p.add_argument('--cache',type=P);p.add_argument('--timeout-ms',type=int,default=5000)
    p.add_argument('--limit',type=int,default=256);p.add_argument('--generalize-all',action='store_true');a=p.parse_args()
    src=a.source.resolve();out=a.out.resolve()
    if not src.is_file():p.error('source must be one C translation unit; repeat for additional units')
    out.mkdir(parents=True,exist_ok=False);t=time.perf_counter()
    def run(script,*args):subprocess.run([sys.executable,str(ROOT/script),*map(str,args)],check=True)
    flags=[f'--{name}={v}' for name,values in [('flag',a.flag),('gcc-flag',a.gcc_flag),('llvm-flag',a.llvm_flag)] for v in values]
    run('trace_extract.py',src,'--project',a.project,'--out',out/'trace','--gcc',a.gcc,'--clang',a.clang,'--opt',a.opt,*flags)
    captured=time.perf_counter()
    run('mine_pipeline.py',out/'trace','--out',out/'training','--jobs',a.jobs,'--timeout-ms',a.timeout_ms,'--limit',a.limit,*(() if a.cache is None else ('--cache',a.cache.resolve())),*(() if not a.generalize_all else ('--generalize-all',)))
    save(out/'summary.json',dict(source=str(src),project=a.project,capture_seconds=round(captured-t,3),mining_and_verification_seconds=round(time.perf_counter()-captured,3),coverage=json.loads((out/'trace/coverage.json').read_text()),training=json.loads((out/'training/summary.json').read_text())))
    print('Complete:',out/'summary.json')
if __name__=='__main__':main()
