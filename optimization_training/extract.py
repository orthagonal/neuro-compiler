"""Capture GCC/LLVM teacher evidence and mine verified scalar graph candidates."""
import argparse, bisect, collections, functools, hashlib, json, pathlib, re, shutil, subprocess, sys
from graphs import gcc_graph, llvm_graph, Unsupported
from verify import verify
from jsonschema import Draft202012Validator
P=pathlib.Path
ROOT=P(__file__).resolve().parent

def canon(obj): return json.dumps(obj,sort_keys=True,separators=(',',':'),ensure_ascii=False).encode()
def digest(obj): return hashlib.sha256(canon(obj)).hexdigest()
@functools.lru_cache(maxsize=4096)
def filehash(p):
    h=hashlib.sha256()
    with p.open("rb") as f:
        for block in iter(lambda:f.read(1024*1024),b""): h.update(block)
    return h.hexdigest()
def save(p,obj): p.write_text(json.dumps(obj,indent=2,sort_keys=True)+'\n',encoding='utf-8')
def run(cmd, cwd, name, stdin=None):
    with (cwd/(name+'.stdout')).open('wb') as out,(cwd/(name+'.stderr')).open('wb') as err:
        p=subprocess.run(cmd,cwd=cwd,stdout=out,stderr=err,input=stdin)
    save(cwd/(name+'.command.json'),{'argv':cmd,'cwd':str(cwd),'returncode':p.returncode})
    if p.returncode: raise RuntimeError(f'{name} failed: {cwd/(name+".stderr")}')
    return (cwd/(name+'.stdout')).read_text(encoding='utf-8',errors='replace') if name in ('version','target','macros') else None

def read(p): return p.read_text(encoding='utf-8',errors='replace')
def evidence(p,root,a,b): return dict(path=p.relative_to(root).as_posix(),sha256=filehash(p),start_line=a,end_line=b)

def gcc_functions(text):
    markers=list(re.finditer(r'^;; Function ([^\s(]+) \(([^,]+),.*$',text,re.M))
    for i,m in enumerate(markers):
        end=markers[i+1].start() if i+1<len(markers) else len(text)
        yield m[2],text[m.end():end],text.count('\n',0,m.start())+1,text.count('\n',0,end)+(0 if text[:end].endswith('\n') else 1)

def llvm_functions(text):
    for m in re.finditer(r'^define\s+[^\n]*?@([-\w.$]+)\([^\n]*\{\s*\n.*?^\}',text,re.M|re.S):
        yield m[1],m[0],text.count('\n',0,m.start())+1,text.count('\n',0,m.end())+1

def gcc_pairs(folder,root,stats):
    prior={}
    files=sorted((p for p in folder.iterdir() if re.search(r'\.\d+t\.',p.name)),key=lambda p:(int(re.search(r'\.(\d+)t\.',p.name)[1]),p.name))
    started=False
    for p in files:
        if p.name.endswith('.ssa'): started=True
        if not started: continue
        if p.name.endswith(('.statistics','.earlydebug','.debug')): continue
        for symbol,body,a,b in gcc_functions(read(p)):
            try: g=gcc_graph(body)
            except Unsupported as e: stats['gcc_unsupported']+=1; prior.pop(symbol,None); continue
            ev=evidence(p,root,a,b); old=prior.get(symbol); prior[symbol]=(g,ev)
            if old and old[0]!=g: yield symbol,'observed:'+p.name.split('.')[-1],old[0],g,old[1],ev

def llvm_pairs(p,root,stats):
    t=read(p); newlines=[m.start() for m in re.finditer(r'\n',t)]; markers=list(re.finditer(r'^; \*\*\* IR Dump (Before|After) (.*?) on (.*?) \*\*\*\s*$',t,re.M)); stack=[]
    for i,m in enumerate(markers):
        end=markers[i+1].start() if i+1<len(markers) else len(t); content=t[m.end():end]; offset=bisect.bisect_left(newlines,m.end()); key=(m[2],m[3]); fs={}
        for symbol,body,a,b in llvm_functions(content):
            try: g=llvm_graph(body)
            except Unsupported: stats['llvm_unsupported']+=1; continue
            fs[symbol]=(g,evidence(p,root,offset+a,offset+b))
        if m[1]=='Before': stack.append((key,fs)); continue
        if not stack or stack[-1][0]!=key:
            stats['llvm_unpaired']+=1; stack.clear(); continue
        _,old=stack.pop()
        for symbol,(g,ev) in fs.items():
            if symbol in old and old[symbol][0]!=g: yield symbol,m[2],old[symbol][0],g,old[symbol][1],ev
    stats['llvm_unclosed']+=len(stack)

def count(g): return sum(n['op'] not in ('input','const') for n in g['nodes'])

def main():
    ap=argparse.ArgumentParser(description=__doc__); ap.add_argument('sources',nargs='+'); ap.add_argument('--project',required=True); ap.add_argument('--out',required=True); ap.add_argument('--gcc',default='gcc'); ap.add_argument('--clang',default='clang'); ap.add_argument('--opt',choices=['O1','O2','O3','Os'],default='O2'); ap.add_argument('--flag',action='append',default=[]); ap.add_argument('--gcc-flag',action='append',default=[]); ap.add_argument('--llvm-flag',action='append',default=[]); args=ap.parse_args()
    root=P(args.out).resolve(); root.mkdir(parents=True,exist_ok=False); proofs=root/'proofs'; proofs.mkdir(); stats=collections.Counter(); bank={}; failures=[]; records=[]; seen=set(); schema=json.loads((ROOT/'schema/training-v1.schema.json').read_text()); validator=Draft202012Validator(schema)
    paths=sorted({p.resolve() for s in args.sources for p in (P(s).rglob('*.c') if P(s).is_dir() else [P(s)])})
    for src in paths:
        for teacher,exe,extra in [('gcc',args.gcc,args.gcc_flag),('llvm',args.clang,args.llvm_flag)]:
            folder=root/'raw'/(src.stem+'-'+digest(str(src))[:12])/teacher; folder.mkdir(parents=True); flags=['-std=c17','-'+args.opt,'-g',*args.flag,*extra]; flags=[('-I'+str(P(f[2:]).resolve())) if f.startswith('-I') and len(f)>2 else f for f in flags]
            try:
                exe=shutil.which(exe) or str(P(exe).resolve()); version=run([exe,'--version'],folder,'version').splitlines()[0]; target=run([exe,'-dumpmachine'],folder,'target').strip(); source_hash=filehash(src); shutil.copyfile(src,folder/'source.c'); run([exe,*flags,'-E',str(src),'-o','preprocessed.i'],folder,'preprocess'); prehash=filehash(folder/'preprocessed.i')
                if teacher=='gcc':
                    run([exe,*flags,'-fdump-tree-all','-fdump-rtl-all','-fopt-info-all=optimization.txt','-c',str(src),'-o','teacher.o'],folder,'compile'); macros=run([exe,*flags,'-dM','-E','-x','c','-'],folder,'macros',b''); pairs=gcc_pairs(folder,root,stats) if re.search(r'^#define __SIZEOF_INT__ 4$',macros,re.M) and re.search(r'^#define __CHAR_BIT__ 8$',macros,re.M) else []; 
                else:
                    run([exe,*flags,'-c','-fsave-optimization-record',str(src),'-o','teacher.o'],folder,'compile'); run([exe,*flags,'-S','-emit-llvm','-mllvm','-print-before-all','-mllvm','-print-after-all',str(src),'-o','optimized.ll'],folder,'trace'); pairs=llvm_pairs(folder/'trace.stderr',root,stats)
                run([exe,*flags,'-S',str(src),'-o','teacher.s'],folder,'assembly')
                for symbol,stage,before,after,ev1,ev2 in pairs:
                    if len(before['inputs'])!=len(after['inputs']): stats['input_mismatch']+=1; continue
                    tid=digest({'stage':'ssa','before':before,'after':after}); key=(str(src),teacher,symbol,tid)
                    if key in seen: continue
                    seen.add(key); v=verify(before,after,proofs); good=v['status']=='proved'; stats[teacher+'_'+v['status']]+=1
                    prov=dict(project=args.project,translation_unit=str(src),source_sha256=source_hash,preprocessed_sha256=prehash,teacher=teacher,compiler_version=version,target=target,flags=flags,symbol=symbol,**{'pass':stage},before_evidence=ev1,after_evidence=ev2)
                    rec=dict(schema_version='1.0',record_id=digest({'provenance':prov,'candidate':tid}),provenance=prov,stage='ssa',family='scalar',before=before,after=after,alignment=dict(scope='function',method='same teacher symbol; positional input and return alignment',input_pairs=[[x,y] for x,y in zip(before['inputs'],after['inputs'])],output_pairs=[[before['outputs'][0],after['outputs'][0]]],native_graph_sha256=None),verification=v,objective=dict(before_ops=count(before),after_ops=count(after),runtime_ns=None,machine_bytes=None,measurement_scope=None),labels=dict(state='teacher_candidate' if good else 'quarantined',locator=None,selector=None,split_group=args.project),bank=dict(candidate_sha256=tid,native_bank_id=None,native_manifest_sha256=None)); validator.validate(rec); records.append(rec)
                    if good: bank.setdefault(tid,dict(candidate_sha256=tid,stage='ssa',family='scalar',before=before,after=after,observations=[]))['observations'].append(rec['record_id'])
                stats[teacher+'_compiled']+=1
            except (OSError,RuntimeError) as e: failures.append({'source':str(src),'teacher':teacher,'error':str(e)})
    for name,subset in [('observations.jsonl',records),('verified.jsonl',[r for r in records if r['verification']['status']=='proved']),('quarantine.jsonl',[r for r in records if r['verification']['status']!='proved']),('bank-candidates.jsonl',list(bank.values()))]:
        with (root/name).open('wb') as f:
            for r in subset: f.write(canon(r)+b'\n')
    summary=dict(stats=stats,source_count=len(paths),observations=len(records),bank_candidates=len(bank),native_training_rows=0,failures=failures); save(root/'summary.json',summary); print(json.dumps(summary,indent=2)); return int(bool(failures) or not paths)
if __name__=='__main__': sys.exit(main())
