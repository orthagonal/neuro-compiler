"""Run mining, literal abstraction, structural phase extraction and semantic verification in one offline command."""
import argparse,json,pathlib,subprocess,sys,hashlib,os
from jsonschema import Draft202012Validator
from extract import canon,save,digest
P=pathlib.Path;ROOT=P(__file__).resolve().parent

def validate_bank(run):
    schema=Draft202012Validator(json.loads((ROOT/'schema/mined-v3.schema.json').read_text()));ids=set();labels=[]
    for l in (run/'bank-candidates.jsonl').read_text().splitlines():
        r=json.loads(l);schema.validate(r);k=r['candidate_id']
        if k in ids or k!=digest({'contract':'pure-total-bv-v1','before':r['before'],'after':r['after']}):raise ValueError('bank ID invalid')
        ids.add(k);h=r['verification']['proof_sha256'];p=run/'proofs'/(h+'.smt2')
        if hashlib.sha256(p.read_bytes()).hexdigest()!=h:raise ValueError('proof digest invalid')
        for o in r['observations']:
            labels.append(dict(candidate_id=k,teacher_locator={'root':o['before_root'],'line':o['before_line'],'ports':o['bindings']},teacher_selector=k,native_locator=None,native_selector=None,native_bank_id=None,record_id=o['record_id'],split_group=o['split_group'],target_kind='teacher_candidate_only'))
    (run/'teacher-labels.jsonl').write_bytes(b''.join(canon(r)+b'\n' for r in labels));return {'validated_candidates':len(ids),'teacher_candidate_labels':len(labels),'native_labels':0}

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('trace',type=P);p.add_argument('--out',type=P,required=True);p.add_argument('--limit',type=int,default=256);p.add_argument('--generalize-all',action='store_true');p.add_argument('--graph',type=P,action='append',default=[]);p.add_argument('--jobs',type=int,default=min(os.cpu_count() or 1,4));p.add_argument('--cache',type=P);p.add_argument('--timeout-ms',type=int,default=5000);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False)
    def run(name,*args):subprocess.run([sys.executable,str(ROOT/name),*map(str,args)],check=True)
    run('mine.py',a.trace,'--out',a.out/'exact','--limit',a.limit)
    run('generalize.py',a.out/'exact','--out',a.out/'bank',*(() if a.generalize_all else ('--reducing-only',)))
    run('phase_candidates.py',a.trace,'--out',a.out/'phases')
    run('verify_parallel.py',a.trace,'--out',a.out/'semantic','--jobs',a.jobs,'--timeout-ms',a.timeout_ms,*(() if a.cache is None else ('--cache',a.cache)))
    counts=validate_bank(a.out/'bank')
    for i,g in enumerate(a.graph):run('match.py',g,a.out/'bank/bank-candidates.jsonl','--out',a.out/f'graph-labels-{i}.jsonl')
    save(a.out/'summary.json',dict(validation=counts,exact=json.loads((a.out/'exact/summary.json').read_text()),bank=json.loads((a.out/'bank/summary.json').read_text()),phases=json.loads((a.out/'phases/summary.json').read_text()),semantic=json.loads((a.out/'semantic/summary.json').read_text())))
if __name__=='__main__':main()
