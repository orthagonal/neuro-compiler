"""Capture all exposed GCC/LLVM pass evidence; no native training labels are emitted."""
import argparse, collections, difflib, json, pathlib, re, shutil, sys
from extract import run, filehash, save, canon, digest
from jsonschema import Draft202012Validator
P=pathlib.Path
ROOT=P(__file__).resolve().parent
DUMP=re.compile(r'\.(\d+)([tir])\.([^/]+)$')
MARK=re.compile(r'^(; |# |)\*\*\* IR Dump (Before|After) (.*?) \*\*\*:?\s*$')
FAMILIES=[('inlining',r'inlin'),('register_allocation',r'greedy|virtreg|regalloc|reload|\bira\b|coalesc|liveinterval|phi-node-elimination|stack-slot|stack-color'),('instruction_selection',r'isel|instruction selection|\bexpand\b|legaliz|machine-combin|peephole|\bcombine\b|postrapseudo'),('scheduling',r'sched|reorder'),('loop',r'loop|unroll|vector|licm|ivopt|unswitch|lcssa|cunroll|lim[0-9]|vect'),('memory',r'memory|memcpy|alias|\bdse\d*\b|sroa|\bsra\b|load|store'),('cfg',r'cfg|branch|jump|taildup|block-placement|ifcvt|ifcombine|tailr'),('frame',r'prolog|epilog|frame|stack rebase'),('interprocedural',r'cgraph|ipa|devirt|functionattr|fnsummary|globalopt|globaldce|\bicf\b'),('scalar',r'instcombine|const|ccp|prop|\bfre\d*\b|\bpre\b|gvn|simplif|dce|vrp|reassoc')]
def family(name,stage):
    return next((f for f,rx in FAMILIES if re.search(rx,name,re.I)), 'interprocedural' if stage=='ipa' else 'other')
def lines(p): return p.read_text(encoding='utf-8',errors='replace').splitlines()
def body(t): return [x.rstrip() for x in t[1][t[2]:t[3]]] if t else []
def span(t,root):
    if not t:return None
    p,ls,a,b=t
    return dict(path=p.relative_to(root).as_posix(),sha256=filehash(p),start_line=a+1,end_line=b,content_sha256=digest(body(t)))
def gcc_parts(ls,stage):
    starts=[(i,m[1]) for i,l in enumerate(ls) if (m:=re.match(r'^;; Function .*? \(([^,]+),',l))]; out={}; dup=set()
    for j,(a,s) in enumerate(starts):
        b=starts[j+1][0] if j+1<len(starts) else len(ls)
        if stage!='rtl':
            x=next((i for i in range(a+2,b) if ls[i]=='{'),None)
            if x is None:continue
            y=next((i+1 for i in range(x+1,b) if ls[i]=='}'),None)
            if y is None:continue
            a,b=x-1,y
        else:
            x=next((i for i in range(a+1,b) if re.match(r'^\((?:insn|jump_insn|call_insn|debug_insn|note|code_label|barrier)\b',ls[i])),None)
            if x is None:continue
            a=x
        if s in out:dup.add(s)
        out[s]=(a,b)
    return {s:t for s,t in out.items() if s not in dup},len(dup)
def llvm_parts(ls,a,b,machine):
    out={}; dup=set(); i=a
    while i<b:
        m=re.match(r'^# Machine code for function (.*?):' if machine else r'^define\b[^\n]*?@("[^"\n]+"|[-\w.$]+)\(',ls[i])
        if not m:i+=1;continue
        j=next((j+1 for j in range(i+1,b) if (ls[j].startswith('# End machine code for function ') if machine else ls[j]=='}')),None)
        if j is None:i+=1;continue
        s=m[1].strip('"');
        if s in out:dup.add(s)
        out[s]=(i,j);i=j
    return {s:t for s,t in out.items() if s not in dup},len(dup)
class Miner:
    def __init__(self,root,f,project,meta):
        self.root=root;self.f=f;self.project=project;self.meta=meta;self.c=collections.Counter();self.fam=collections.Counter();self.passes=collections.Counter();self.visits=collections.Counter();self.issues=[];self.v=Draft202012Validator(json.loads((ROOT/'schema/trace-v2.schema.json').read_text()))
    def emit(self,t,stage,name,s,kind,relation,x=None,y=None,edits=None,remark=None):
        r=dict(schema_version='2.0',project=self.project,teacher=t,stage=stage,**{'pass':name},family=family(name,stage),symbol=s,kind=kind,relation=relation,before=span(x,self.root),after=span(y,self.root),edits=edits,remark=remark,provenance=self.meta[t],verification='unverified',labels={'locator':None,'selector':None,'native_bank_id':None,'native_manifest_sha256':None},objective={'runtime_ns':None,'machine_bytes':None},split_group=self.project)
        r['record_id']=digest(r);self.v.validate(r);self.f.write(canon(r)+b'\n');self.c[t+':'+kind]+=1;self.fam[t+':'+r['family']+':'+kind]+=1;self.passes[t+':'+name]+=1
    def compare(self,t,stage,name,s,x,y,relation):
        a,b=body(x),body(y)
        if x and y and a==b:self.c[t+':unchanged']+=1;return
        edits=[dict(op=k,before=[i,j],after=[u,v]) for k,i,j,u,v in difflib.SequenceMatcher(None,a,b,autojunk=True).get_opcodes() if k!='equal'] if x and y else None
        self.emit(t,stage,name,s,'changed' if x and y else 'added' if y else 'removed',relation,x,y,edits)
    def gcc(self,d):
        prior={}; last={}
        for p in sorted((p for p in d.iterdir() if DUMP.search(p.name)),key=lambda p:(int(DUMP.search(p.name)[1]),p.name)):
            _,code,name=DUMP.search(p.name).groups(); stage={'t':'gimple','i':'ipa','r':'rtl'}[code];ls=lines(p);self.c['gcc:dump_files']+=1;self.visits['gcc:'+stage+':'+name]+=1;fs,dups=gcc_parts(ls,stage);self.c['gcc:duplicate_symbols']+=dups;self.c['gcc:body_snapshots']+=len(fs)
            if not fs:self.c['gcc:no_body_dumps']+=1
            for s,(a,b) in fs.items():
                y=(p,ls,a,b);k=(stage,s);x=prior.get(k)
                if x:self.compare('gcc',stage,name,s,x,y,'ordered_dump_observation')
                elif stage=='rtl' and s in last:self.emit('gcc',stage,name,s,'representation_boundary','gimple_to_rtl',last[s],y)
                else:self.c['gcc:first_body']+=1
                prior[k]=y
                if stage!='rtl':last[s]=y
        p=d/'optimization.txt';ls=lines(p)
        for i,l in enumerate(ls):
            if (m:=re.search(r': (optimized|missed|note):\s*(.*)',l)):
                status,msg=m.groups(); name='inline' if re.search(r'inlin',msg,re.I) else 'loop' if re.search(r'loop|vectoriz',msg,re.I) else 'remark'; edge=re.search(r'Inlining (.+?)/\d+ into (.+?)/\d+',msg); extra={'callee':edge[1],'caller':edge[2]} if edge else {}; self.emit('gcc','remarks',name,extra.get('caller'),'remark','reported_'+status,y=(p,ls,i,i+1),remark={'status':status,'text':l,**extra})
    def llvm(self,d):
        p=d/'trace.stderr';ls=lines(p);marks=[(i,m.groups()) for i,l in enumerate(ls) if (m:=MARK.match(l))];stack=[];last={};first=set()
        for j,(i,(prefix,when,desc)) in enumerate(marks):
            end=marks[j+1][0] if j+1<len(marks) else len(ls);machine=prefix=='# ';stage='mir' if machine else 'llvm_ir';fs,dups=llvm_parts(ls,i+1,end,machine);self.c['llvm:duplicate_symbols']+=dups;key=(prefix,desc,tuple(fs) if machine else ());self.c['llvm:'+when.lower()+'_markers']+=1
            if when=='Before':stack.append((key,i,end,fs));continue
            if not stack or stack[-1][0]!=key:self.c['llvm:unpaired_after']+=1;self.issues.append([i+1,desc,'unpaired after']);continue
            _,a,b,old=stack.pop();self.c['llvm:paired_passes']+=1;name=desc.split(' on ',1)[0] if prefix=='; ' else desc;self.visits['llvm:'+stage+':'+name]+=1
            for s in sorted(set(old)|set(fs)):
                x=(p,ls,*old[s]) if s in old else None;y=(p,ls,*fs[s]) if s in fs else None
                self.compare('llvm',stage,name,s,x,y,'paired_pass')
                if not machine and y:last[s]=y
                if machine and y and s not in first:
                    first.add(s)
                    if s in last:self.emit('llvm',stage,name,s,'representation_boundary','llvm_ir_to_mir',last[s],y)
            if ls[a+1:b]!=ls[i+1:end]:self.emit('llvm',stage,name,None,'scope_change','paired_pass_scope',(p,ls,a,b),(p,ls,i,end))
        self.c['llvm:unclosed_before']+=len(stack)
        self.issues.extend([[a+1,k[1],'unclosed before'] for k,a,b,fs in stack])
        for p in d.glob('*.opt.yaml'):
            ls=lines(p);starts=[(i,m[1]) for i,l in enumerate(ls) if (m:=re.match(r'^--- !(\w+)',l))]
            for j,(a,status) in enumerate(starts):
                b=starts[j+1][0] if j+1<len(starts) else len(ls);fields={m[1]:m[2].strip() for l in ls[a:b] if (m:=re.match(r'^(Pass|Name|Function):\s*(.*)$',l))};self.emit('llvm','remarks',fields.get('Pass','unknown'),fields.get('Function'),'remark','reported_'+status.lower(),y=(p,ls,a,b),remark={'status':status,'name':fields.get('Name'),**{m[1].lower():m[2].strip() for l in ls[a:b] if (m:=re.match(r'^\s*- (Callee|Caller):\s*(.*)$',l))}})
def capture(src,raw,args):
    meta={}; flags=['-std=c17','-'+args.opt,*args.flag];flags=[('-I'+str(P(x[2:]).resolve())) if x.startswith('-I') and len(x)>2 else x for x in flags]
    for t,exe,extra in [('gcc',args.gcc,args.gcc_flag),('llvm',args.clang,args.llvm_flag)]:
        d=raw/t;d.mkdir(parents=True);exe=shutil.which(exe) or str(P(exe).resolve());ff=flags+extra;ver=run([exe,'--version'],d,'version').splitlines()[0];target=run([exe,*extra,'-dumpmachine'],d,'target').strip();shutil.copyfile(src,d/'source.c');run([exe,*ff,'-E',str(src),'-o','preprocessed.i'],d,'preprocess');trace=['-fdump-tree-all','-fdump-ipa-all','-fdump-rtl-all','-fopt-info-all=optimization.txt'] if t=='gcc' else ['-fsave-optimization-record','-mllvm','-print-before-all','-mllvm','-print-after-all'];cmd=[exe,*ff,*trace,'-c',str(src),'-o','teacher.o'];run(cmd,d,'trace');meta[t]=dict(compiler_version=ver,target=target,argv=cmd,source_sha256=filehash(src),preprocessed_sha256=filehash(d/'preprocessed.i'),object_sha256=filehash(d/'teacher.o'))
    save(raw/'provenance.json',meta);return meta
def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('source');ap.add_argument('--project',required=True);ap.add_argument('--out',required=True);ap.add_argument('--gcc',default='gcc');ap.add_argument('--clang',default='clang');ap.add_argument('--opt',choices=['O1','O2','O3','Os'],default='O2');ap.add_argument('--flag',action='append',default=[]);ap.add_argument('--gcc-flag',action='append',default=[]);ap.add_argument('--llvm-flag',action='append',default=[]);args=ap.parse_args();out=P(args.out).resolve();out.mkdir(parents=True,exist_ok=False);raw=out/'raw';meta=capture(P(args.source).resolve(),raw,args)
    with (out/'trace-observations.jsonl').open('wb') as f:
        m=Miner(raw,f,args.project,meta);m.gcc(raw/'gcc');m.llvm(raw/'llvm')
    result=dict(counts=m.c,families=m.fam,passes=m.passes,pass_visits=m.visits,issues=m.issues,verified_new_transformations=0,native_training_rows=0);save(out/'coverage.json',result);save(out/'raw-manifest.json',[dict(path=p.relative_to(raw).as_posix(),sha256=filehash(p),size=p.stat().st_size) for p in sorted(raw.rglob('*')) if p.is_file()]);print(json.dumps(result['counts'],indent=2))
if __name__=='__main__':sys.exit(main())
