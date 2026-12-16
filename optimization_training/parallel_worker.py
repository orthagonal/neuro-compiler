"""Worker implementation: v5 semantic dispatch with a process-safe shared query cache."""
from verify_pipeline import *
import functools, time, sqlite3, os, tempfile
from verify import solve
from pathlib import Path

@functools.lru_cache(maxsize=32)
def read_snapshot(p):
    data=p.read_bytes()
    return hashlib.sha256(data).hexdigest(),data.decode('utf-8',errors='replace').splitlines()

def span(root,ev):
    p=(root/ev['path']).resolve()
    if not p.is_relative_to(root):raise ValueError('raw evidence path escapes root')
    h,lines=(tracehash,ls) if p==raw/'llvm/trace.stderr' else read_snapshot(p)
    if h!=ev['sha256'] or h!=raw_manifest.get(ev['path']):raise ValueError('raw evidence hash mismatch')
    a,b=ev['start_line']-1,ev['end_line']
    if not 0<=a<b<=len(lines):raise ValueError('invalid evidence span')
    result=[s.rstrip() for s in lines[a:b]]
    if digest(result)!=ev['content_sha256']:raise ValueError('content hash mismatch')
    return result

def init(root,proofdir,db_path,namespace,locks,timeout_ms,manifest):
    global raw,proofs,db,ns,mutexes,timeout,ls,idx,tracehash,meta,widths,stats,raw_manifest
    raw_manifest=manifest;raw=Path(root);proofs=Path(proofdir);ns=namespace;mutexes=locks;timeout=timeout_ms
    db=sqlite3.connect(db_path,timeout=60,isolation_level=None)
    # Read and hash the very same bytes that are indexed, not a second file read.
    tracehash,lines=read_snapshot(raw/'llvm/trace.stderr')
    if tracehash!=manifest['llvm/trace.stderr']:raise ValueError('LLVM trace manifest mismatch')
    import verify_pipeline as vp
    vp.file_lines=lambda p: lines if p==raw/'llvm/trace.stderr' else read_snapshot(p)[1]
    ls,idx=vp.index_ir(raw)
    for name in ('provenance.json','gcc/preprocessed.i'):
        if filehash(raw/name)!=manifest[name]:raise ValueError('raw context manifest mismatch: '+name)
    meta=json.loads((raw/'provenance.json').read_text());widths=typedef_widths(raw,meta['gcc']['target']);stats=collections.Counter()

def atomic_proof(path,query):
    if path.exists():
        if path.read_bytes()!=query.encode():raise ValueError('proof file integrity failure')
        return
    fd,tmp=tempfile.mkstemp(dir=path.parent,prefix='.proof-')
    try:
        with os.fdopen(fd,'wb') as f:f.write(query.encode())
        os.replace(tmp,path)
    finally:
        if os.path.exists(tmp):os.unlink(tmp)

def check(query):
    key=hashlib.sha256(query.encode()).hexdigest();stats['requests']+=1
    # Striped locks avoid solving duplicate queries simultaneously while allowing unrelated queries in parallel.
    with mutexes[int(key[:8],16)%len(mutexes)]:
        atomic_proof(proofs/(key+'.smt2'),query)
        hit=db.execute('SELECT answer,solver FROM proofs WHERE namespace=? AND digest=?',(ns,key)).fetchone()
        if hit is not None:
            answer,solver=hit
            if answer not in ('sat','unsat'):raise ValueError('invalid cache result')
            stats['hits']+=1
        else:
            t=time.perf_counter();answer,solver=solve(query,timeout_ms=timeout);stats['solves']+=1;stats['solver_seconds']+=time.perf_counter()-t
            if answer in ('sat','unsat'):
                db.execute('INSERT OR IGNORE INTO proofs VALUES (?,?,?,?)',(ns,key,answer,solver))
            else:stats['solver_unknown']+=1
    return {'unsat':'proved','sat':'disproved'}.get(answer,'unknown'),solver,answer

def record(r):
    stage=r['stage'];kind=r['kind'];family=r['family'];row={k:r[k] for k in ('record_id','teacher','stage','family','symbol','pass','kind','split_group')};row.update(status='unknown',reason=None,proof_sha256=None,features=[],conditional_context=[],native_bank_id=None,locator=None,selector=None);entry=None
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
                if 'loop requires induction' not in str(e):
                    query,features,used,domain=prove_pair(before,after,cb,ca,extended=True)
                else:
                    used=[]
                    try:
                        query,domain=induction(before,after);features=['lockstep_loop_induction']
                        # SAT here only refutes the proposed invariant, not necessarily the functions.
                        if check(query)[0]!='proved':raise Unsupported('lockstep invariant not established')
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
            if check(obligation)[0]!='proved':raise Unsupported(label+' not proved unreachable')
        key=hashlib.sha256(query.encode()).hexdigest();row['proof_sha256']=key;row['features']=features;row['conditional_context']=ctx;row['cost']=cost
        status,solver,answer=check(query)
        dkey=hashlib.sha256(domain.encode()).hexdigest();row['source_domain_sha256']=dkey
        if check(domain)[2]!='sat':status='unknown';answer='source domain empty or not established'
        row.update(status=status,solver=solver,reason=answer)
        if status=='proved':
            # A query proof is not a reusable native transaction. Preserve trace-linked candidate separately.
            if ctx or 'abstract_private_spill_slots' in features or any(f.startswith('conditional_') for f in features):row['status']='proved_conditional'
            if stage=='llvm_ir':
                af,bf=parse(before),parse(after);row['body_changed']=af.blocks!=bf.blocks
            elif stage=='mir':
                from phase_candidates import mir_lines
                row['body_changed']=mir_lines(before)!=mir_lines(after)
            else:row['body_changed']=before!=after
            row['rtl_set_count_reduced']=bool(stage=='rtl' and cost and cost['after_rtl_sets']<cost['before_rtl_sets']);row['instruction_count_reduced']=bool(stage=='mir' and cost and cost['before_mir_instructions'] is not None and cost['after_mir_instructions']<cost['before_mir_instructions'])
            pat={'stage':stage,'before':before,'after':after,'context':ctx,'scope':'conditional_flat_pointer_and_or_eager_nonpoison' if any(f.startswith('conditional_') for f in features) else 'conditional_cross_teacher_abi' if stage=='rtl' else 'conditional_callee_snapshot' if ctx else 'conditional_private_spill_slots' if 'abstract_private_spill_slots' in features else 'restricted_semantics'};pid=digest(pat);row['candidate_id']=pid;entry=dict(candidate_id=pid,**pat,proof_sha256=key,source_domain_sha256=dkey,extra_obligations={label:hashlib.sha256(q.encode()).hexdigest() for label,q in extra_queries},observations=[],features=features,native_bank_id=None,locator=None,selector=None);entry['observations'].append(r['record_id'])
            # Detect differences that are just formatting/metadata via executable SMT query equivalence AND counts only.
        elif status=='disproved' and (ctx or any(f.startswith('conditional_') for f in features)):row['status']='disproved_conditional'
    except (Unsupported,ValueError,KeyError,IndexError,TypeError) as e:row.update(status='unknown',reason=str(e));entry=None
    except Exception as e:row.update(status='unknown',reason='solver_or_adapter_error:'+str(e));entry=None
    if row['status']=='unknown' and stage=='gimple' and kind=='changed' and r['provenance']['target'] in ('x86_64-unknown-linux-gnu','x86_64-pc-linux-gnu','x86_64-linux-gnu','x86_64-w64-mingw32','x86_64-pc-windows-msvc','x86_64-w64-windows-gnu','x86_64-pc-windows-gnu'):
        from cfg_trace_verify import verify as cfg_verify, Unsupported as CFGUnsupported
        try:
            # Recheck both evidence spans. The certificate is conditional on identical hidden context.
            before,after=span(raw,r['before']),span(raw,r['after'])
            cert=cfg_verify(before,after)
            row['structural_certificate']=dict(certificate=cert,before=r['before'],after=r['after'],target=r['provenance']['target'],teacher=r['teacher'],compiler_version=r['provenance']['compiler_version'],source_sha256=r['provenance']['source_sha256'])
        except (CFGUnsupported,ValueError,KeyError,IndexError,TypeError) as e:
            row['structural_reason']=str(e)
    return row,entry

def batch(records):
    global stats
    stats=collections.Counter()
    result=[record(r) for r in records]
    return result,dict(stats)
