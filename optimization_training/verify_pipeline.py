"""Run restricted semantic adapters on captured pass evidence. Never assign native IDs."""
import argparse, collections, json, pathlib, re, hashlib
from bisect import bisect_left
from extract import canon, digest, save, filehash
from mine import span, file_lines, typedef_widths
from semantic import parse, prove_pair, prove, Unsupported, clean
from machine_semantic import prove_mir_cfg
from loop_semantic import bounded, induction
from rtl_semantic import prove_rtl
from gcc_semantic import prove_gcc
P=pathlib.Path

def index_ir(raw):
    p=raw/'llvm/trace.stderr';ls=file_lines(p);idx=collections.defaultdict(list);i=0
    while i<len(ls):
        m=re.match(r'^define\b.*?@([-\w.$]+)\(',ls[i]);
        if not m:i+=1;continue
        j=i+1
        while j<len(ls) and ls[j]!='}' and not ls[j].startswith('; *** IR Dump'):j+=1
        if j<len(ls) and ls[j]=='}':idx[m[1]].append((i+1,j+1));i=j+1
        else:i+=1
    return ls,idx

def prior(ls,idx,name,line):
    entries=idx.get(name,[]);k=bisect_left(entries,(line,0))-1
    if k<0:return None
    a,b=entries[k];body=ls[a-1:b];return body,{'start_line':a,'end_line':b,'content_sha256':digest(body),'symbol':name}

def direct_names(lines):
    return set(re.findall(r'\bcall\s+[^@\n]*@([-\w.$]+)\(', '\n'.join(lines)))-{x for x in re.findall(r'@([-\w.$]+)\(', '\n'.join(lines)) if x.startswith('llvm.')}

def callee_context(lines,ls,idx,line):
    fns={};evidence={};todo=sorted(direct_names(lines))
    while todo and len(evidence)<32:
        name=todo.pop()
        if name in evidence:continue
        v=prior(ls,idx,name,line)
        if not v:continue
        body,ev=v;evidence[name]=ev
        try:f=parse(body)
        except (Unsupported,ValueError,IndexError):continue
        if not f.internal:continue
        fns[name]=f;todo.extend(sorted(direct_names(body)-set(evidence)))
    return fns,evidence

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('trace',type=P);p.add_argument('--out',type=P,required=True);a=p.parse_args();raw=(a.trace/'raw').resolve();out=a.out.resolve();out.mkdir(parents=True,exist_ok=False);proofs=out/'proofs';proofs.mkdir();ls,idx=index_ir(raw);tracehash=filehash(raw/'llvm/trace.stderr');meta=json.loads((raw/'provenance.json').read_text());widths=typedef_widths(raw,meta['gcc']['target']);counts=collections.Counter();fam=collections.Counter();reasons=collections.Counter();patterns={};cache={}
    with (out/'semantic-ledger.jsonl').open('wb') as ledger:
        for line in (a.trace/'trace-observations.jsonl').open():
            r=json.loads(line);stage=r['stage'];kind=r['kind'];family=r['family'];row={k:r[k] for k in ('record_id','teacher','stage','family','symbol','pass','kind','split_group')};row.update(status='unknown',reason=None,proof_sha256=None,features=[],conditional_context=[],native_bank_id=None,locator=None,selector=None)
            try:
                if kind not in ('changed','representation_boundary'):raise Unsupported('not a paired transformation')
                if stage not in ('llvm_ir','mir','gimple','rtl'):raise Unsupported('stage adapter unavailable')
                if r['provenance']['target'] not in ('x86_64-unknown-linux-gnu','x86_64-pc-linux-gnu','x86_64-linux-gnu','x86_64-w64-mingw32','x86_64-pc-windows-msvc','x86_64-w64-windows-gnu','x86_64-pc-windows-gnu'):raise Unsupported('target not supported')
                before,after=span(raw,r['before']),span(raw,r['after']);query=None;features=[];ctx=[];cost=None;extra_queries=[]
                if stage=='gimple' and kind=='changed':
                    query,ac,bc,domain=prove_gcc(before,after,widths);features=['unsigned_gimple'];cost={'before_scalar_ops':ac,'after_scalar_ops':bc}
                elif stage=='llvm_ir' and kind=='changed':
                    cb,eb=callee_context(before,ls,idx,r['before']['start_line']);ca,ea=callee_context(after,ls,idx,r['after']['start_line'])
                    try:query,features,used,domain=prove_pair(before,after,cb,ca)
                    except Unsupported as e:
                        if 'loop requires induction' not in str(e):raise
                        used=[]
                        try:
                            query,domain=induction(before,after);features=['lockstep_loop_induction']
                            # SAT here only refutes the proposed invariant, not necessarily the functions.
                            if prove(query)[0]!='proved':raise Unsupported('lockstep invariant not established')
                        except Unsupported:
                            query,domain,cutoff=bounded(before,after);extra_queries=[('loop_cutoff',cutoff)];features=['exhaustive_bounded_cfg']
                    ctx=[dict(side=side,raw_sha256=tracehash,**e[n]) for side,e in [('before',eb),('after',ea)] for n in used if n in e]
                    # Callee snapshots are independently captured, not a simultaneous module snapshot.
                    # The proof is conditional on exact body hashes; never infer actual call resolution.
                elif stage=='rtl' and kind=='changed':
                    need_gcc14=re.search(r'\b14\.\d+\.\d+\b',meta['gcc']['compiler_version'])
                    if not need_gcc14:raise Unsupported('RTL hard-register numbering qualified for GCC 14 only')
                    if meta['gcc']['source_sha256']!=meta['llvm']['source_sha256']:raise Unsupported('cross-teacher source mismatch')
                    linux=lambda t:'linux' in t
                    if linux(meta['gcc']['target'])!=linux(meta['llvm']['target']):raise Unsupported('cross-teacher ABI mismatch')
                    sigs=idx.get(r['symbol'],[])
                    if not sigs:raise Unsupported('RTL ABI signature unavailable')
                    start,end=sigs[0];sig=ls[start-1:end]
                    query,ac,bc,domain=prove_rtl(before,after,sig,r['provenance']['target']);features=['gcc14_single_block_rtl'];cost={'before_rtl_sets':ac,'after_rtl_sets':bc};ctx=[dict(kind='cross_teacher_abi_signature',symbol=r['symbol'],raw_sha256=tracehash,start_line=start,end_line=end,content_sha256=digest(sig))]
                elif stage=='mir':
                    bridge=kind=='representation_boundary';sig,sig_ev=(before,r['before']) if bridge else (prior(ls,idx,r['symbol'],r['before']['start_line']) or (None,None));row['abi_signature_evidence']=dict(raw_sha256=tracehash,**sig_ev) if sig_ev else None
                    if not sig:raise Unsupported('IR signature unavailable')
                    query,ac,bc,domain,slots=prove_mir_cfg(before,after,sig,bridge,r['provenance']['target']);features=['register_semantics','isel_bridge' if bridge else 'mir_pair','acyclic_mir_paths'];features+=['abstract_private_spill_slots'] if slots else [];cost={'before_mir_instructions':ac,'after_mir_instructions':bc};row['cost_scope']='maximum modeled instructions along a syntactic path, not static code size'
                else:raise Unsupported('representation not supported')
                for label,obligation in extra_queries:
                    h=hashlib.sha256(obligation.encode()).hexdigest();row[label+'_sha256']=h
                    if h not in cache:
                        (proofs/(h+'.smt2')).write_text(obligation);cache[h]=prove(obligation)
                    if cache[h][0]!='proved':raise Unsupported(label+' not proved unreachable')
                key=hashlib.sha256(query.encode()).hexdigest();row['proof_sha256']=key;row['features']=features;row['conditional_context']=ctx;row['cost']=cost
                if key not in cache:
                    (proofs/(key+'.smt2')).write_text(query);cache[key]=prove(query)
                status,solver,answer=cache[key]
                dkey=hashlib.sha256(domain.encode()).hexdigest();row['source_domain_sha256']=dkey
                if dkey not in cache:
                    (proofs/(dkey+'.smt2')).write_text(domain);cache[dkey]=prove(domain)
                if cache[dkey][2]!='sat':status='unknown';answer='source domain empty or not established'
                row.update(status=status,solver=solver,reason=answer)
                if status=='proved':
                    # A query proof is not a reusable native transaction. Preserve trace-linked candidate separately.
                    pat={'stage':stage,'before':before,'after':after,'context':ctx,'scope':'conditional_cross_teacher_abi' if stage=='rtl' else 'conditional_callee_snapshot' if ctx else 'conditional_private_spill_slots' if 'abstract_private_spill_slots' in features else 'restricted_semantics'};pid=digest(pat);row['candidate_id']=pid;entry=patterns.setdefault(pid,dict(candidate_id=pid,**pat,proof_sha256=key,source_domain_sha256=dkey,extra_obligations={label:hashlib.sha256(q.encode()).hexdigest() for label,q in extra_queries},observations=[],features=features,native_bank_id=None,locator=None,selector=None));entry['observations'].append(r['record_id'])
                    if ctx or 'abstract_private_spill_slots' in features:row['status']='proved_conditional'
                    if stage=='llvm_ir':
                        af,bf=parse(before),parse(after);row['body_changed']=af.blocks!=bf.blocks
                    elif stage=='mir':
                        from phase_candidates import mir_lines
                        row['body_changed']=mir_lines(before)!=mir_lines(after)
                    else:row['body_changed']=before!=after
                    row['rtl_set_count_reduced']=bool(stage=='rtl' and cost and cost['after_rtl_sets']<cost['before_rtl_sets']);row['instruction_count_reduced']=bool(stage=='mir' and cost and cost['before_mir_instructions'] is not None and cost['after_mir_instructions']<cost['before_mir_instructions'])
                    # Detect differences that are just formatting/metadata via executable SMT query equivalence AND counts only.
                elif status=='disproved' and ctx:row['status']='disproved_conditional'
            except (Unsupported,ValueError,KeyError,IndexError,TypeError) as e:row['reason']=str(e)
            except Exception as e:row['reason']='solver_or_adapter_error:'+str(e)
            counts[row['status']]+=1;fam[family+':'+row['status']]+=1;reasons[(row['reason'] or '')[:120]]+=1;ledger.write(canon(row)+b'\n')
    with (out/'semantic-candidates.jsonl').open('wb') as f:
        for x in patterns.values():f.write(canon(x)+b'\n')
    save(out/'summary.json',dict(counts=counts,by_family=fam,distinct_proved_snapshots=len(patterns),solver_queries=len(cache),top_reasons=reasons.most_common(25),native_bank_additions=0,native_training_rows=0,scope='restricted GCC unsigned scalar and conditional GCC14 single-block RTL; LLVM acyclic integer/CFG/private or flat memory; x86-64 SysV/Win64 acyclic integer/vector-move MIR with flat memory and conditional private abstract spill slots; restricted loop induction and finite cutoff proofs; conditional callee snapshots; body semantics only, not full compiler semantics or native transactions'));print((out/'summary.json').read_text())
if __name__=='__main__':main()
