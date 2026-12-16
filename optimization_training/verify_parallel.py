"""Offline parallel verification with exact SMT query caching and retry ledgers."""
import argparse, collections, concurrent.futures, hashlib, json, multiprocessing, os, pathlib, sqlite3, time
from extract import canon, digest, save
from verify import solve
import parallel_worker as worker
P=pathlib.Path; ROOT=P(__file__).resolve().parent

def read_rows(p):
    with p.open(encoding='utf-8') as f:
        for line in f:
            if line.strip():yield json.loads(line)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('trace',type=P);p.add_argument('--out',type=P,required=True)
    p.add_argument('--cache',type=P,help='Trusted local SQLite cache; reuse across runs')
    p.add_argument('--jobs',type=int,default=min(os.cpu_count() or 1,4));p.add_argument('--timeout-ms',type=int,default=5000)
    p.add_argument('--only-records',type=P,help='JSONL ledger of record IDs to revisit')
    p.add_argument('--family',action='append',help='Limit to these pass families; repeatable')
    a=p.parse_args();t=time.perf_counter()
    if not 1<=a.jobs<=64 or not 1<=a.timeout_ms<=600000:p.error('jobs 1..64 and timeout 1..600000 ms required')
    trace=a.trace.resolve();raw=(trace/'raw').resolve();out=a.out.resolve();out.mkdir(parents=True,exist_ok=False);proofs=out/'proofs';proofs.mkdir()
    cache=(a.cache or out/'proof-cache.sqlite').resolve();cache.parent.mkdir(parents=True,exist_ok=True)
    answer,version=solve('(set-logic QF_BV)\n(assert true)\n(check-sat)\n',timeout_ms=a.timeout_ms)
    if answer!='sat':raise RuntimeError('solver preflight failed')
    try:
        import z3
        solver_id='python:'+z3.get_full_version()
    except ImportError:solver_id='shared-library:'+version
    namespace=digest({'engine':'parallel-v7','solver':solver_id,'sources':{f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in sorted(ROOT.glob('*.py'))}})
    with sqlite3.connect(cache,timeout=60) as db:
        db.execute('PRAGMA journal_mode=WAL');db.execute("CREATE TABLE IF NOT EXISTS proofs(namespace TEXT NOT NULL,digest TEXT NOT NULL,answer TEXT NOT NULL CHECK(answer IN ('sat','unsat')),solver TEXT NOT NULL,PRIMARY KEY(namespace,digest))")
    manifest={r['path']:r['sha256'] for r in json.loads((trace/'raw-manifest.json').read_text(encoding='utf-8'))}
    for name in ('llvm/trace.stderr','gcc/preprocessed.i','provenance.json'):
        if hashlib.sha256((raw/name).read_bytes()).hexdigest()!=manifest.get(name):raise ValueError('manifest mismatch: '+name)
    wanted={r['record_id'] for r in read_rows(a.only_records)} if a.only_records else None
    records=[r for r in read_rows(trace/'trace-observations.jsonl') if (wanted is None or r['record_id'] in wanted) and (not a.family or r['family'] in a.family)]
    ids=[r['record_id'] for r in records]
    if len(ids)!=len(set(ids)):raise ValueError('duplicate observation ID')
    if wanted is not None and not a.family and set(ids)!=wanted:raise ValueError('requested record ID missing from trace')
    ctx=multiprocessing.get_context('spawn');locks=[ctx.Lock() for _ in range(64)]
    args=(str(raw),str(proofs),str(cache),namespace,locks,a.timeout_ms,manifest)
    work=[records[i:i+32] for i in range(0,len(records),32)]
    counts=collections.Counter();families=collections.Counter();reasons=collections.Counter();paired_reasons=collections.Counter();stats=collections.Counter();patterns={};paired=0;retry=0;structural=collections.Counter();structural_ids=set();certdir=out/'structural-proofs';certdir.mkdir()
    with (out/'semantic-ledger.jsonl').open('wb') as ledger,(out/'retry-ledger.jsonl').open('wb') as pending,(out/'structural-ledger.jsonl').open('wb') as structural_ledger:
        def consume(results):
            nonlocal paired,retry
            for ix,(rows,metrics) in enumerate(results):
                stats.update(metrics)
                for row,entry in rows:
                    cert=row.pop('structural_certificate',None)
                    if cert is not None:
                        h=digest(cert);(certdir/(h+'.json')).write_bytes(canon(cert));structural_ids.add(h);structural[row['family']]+=1
                        row['structural_proof_sha256']=h;row['structural_status']='proved_conditional'
                        structural_ledger.write(canon(dict(record_id=row['record_id'],symbol=row['symbol'],family=row['family'],pass_name=row['pass'],status='proved_conditional',proof_sha256=h,source_unreachable=cert['certificate']['source_unreachable'],target_unreachable=cert['certificate']['target_unreachable'],native_bank_id=None,locator=None,selector=None))+b'\n')
                    status=row['status'];reason=row['reason'] or '';counts[status]+=1;families[row['family']+':'+status]+=1;reasons[reason[:120]]+=1
                    if row['kind'] in ('changed','representation_boundary'):
                        paired+=1
                        if status=='unknown' and cert is None:
                            retry+=1;paired_reasons[reason[:120]]+=1;pending.write(canon(row)+b'\n')
                    if entry:
                        pid=entry['candidate_id'];old=patterns.get(pid)
                        if old:
                            for field in ('proof_sha256','source_domain_sha256','extra_obligations'):
                                if old[field]!=entry[field]:raise RuntimeError('candidate proof identity conflict: '+pid)
                            old['observations'].extend(entry['observations'])
                        else:patterns[pid]=entry
                    ledger.write(canon(row)+b'\n')
                if (ix+1)%25==0:print(f'Processed {min((ix+1)*32,len(records))}/{len(records)} records',flush=True)
        if a.jobs==1:
            worker.init(*args);consume(map(worker.batch,work))
        else:
            with concurrent.futures.ProcessPoolExecutor(max_workers=a.jobs,mp_context=ctx,initializer=worker.init,initargs=args) as pool:consume(pool.map(worker.batch,work,chunksize=1))
    with (out/'semantic-candidates.jsonl').open('wb') as f:
        for v in patterns.values():f.write(canon(v)+b'\n')
    proofids={x.stem for x in proofs.glob('*.smt2')}
    report=dict(counts=dict(counts),by_family=dict(families),distinct_proved_snapshots=len(patterns),solver_queries=len(proofids),proof_requests=stats['requests'],solver_executions=stats['solves'],cache_hits=stats['hits'],solver_unknown=stats['solver_unknown'],summed_solver_seconds=round(stats['solver_seconds'],3),wall_seconds=round(time.perf_counter()-t,3),jobs=a.jobs,timeout_ms=a.timeout_ms,solver=solver_id,cache_namespace=namespace,evidence_records=len(records),paired_observations=paired,unpaired_records=len(records)-paired,paired_unknown=retry,additional_structural_conditional=sum(structural.values()),distinct_structural_certificates=len(structural_ids),structural_by_family=dict(structural),top_reasons=reasons.most_common(25),paired_unknown_reasons=paired_reasons.most_common(25),native_bank_additions=0,native_training_rows=0,scope='v5 SMT semantics plus conditional flat-address GEP and eager nonpoison truncation; separate conditional GIMPLE trace bisimulation; no native transactions')
    save(out/'summary.json',report);print(json.dumps(report,indent=2))
if __name__=='__main__':main()
