"""Mine provisional phase-specific structural templates, not semantic proofs.
Preserves physical register names, literal values, flags and raw evidence.
Virtual registers/SSA names are renamed consistently within each before/after pair.
"""
import argparse,collections,json,pathlib,re
from extract import canon,digest,save
from mine import span
P=pathlib.Path
CALL_LLVM=re.compile(r'\b(?:call|invoke)\b[^@\n]*@([-\w.$]+)\(')
CALL_GCC=re.compile(r'(?:^|=\s*)([A-Za-z_][\w.$]*)\s*\([^;]*\);$')
VREG=re.compile(r'(?<![\w.])%\d+(?![\w.])')
# Do not remove physical register/subregister identifiers, immediates, memory flags or operand classes.
def mir_lines(lines):
    out=[]
    for l in lines:
        s=re.sub(r'^\s*\d+[A-Z]\s+','',l).strip()
        if not s or s.startswith(('# Machine code for function','# End machine code for function')):continue
        s=re.sub(r',\s*debug-location !\d+(?:;.*)?$','',s)
        out.append(s)
    return out
def normalize_pair(before,after,stage):
    mapping={}
    def norm(s):
        if stage not in ('mir','llvm_ir'):return s.strip()
        # Only numbered virtual registers or numbered SSA values; named values and physical registers retained.
        return VREG.sub(lambda m:mapping.setdefault(m[0],f'%v{len(mapping)}'),s.strip())
    if stage=='mir':before,after=mir_lines(before),mir_lines(after)
    return [norm(x) for x in before],[norm(x) for x in after]
def direct_calls(lines,stage):
    c=collections.Counter()
    for l in lines:
        if stage=='llvm_ir':
            for m in CALL_LLVM.finditer(l):
                if not m[1].startswith('llvm.'):c[m[1]]+=1
        elif stage in ('gimple','ipa'):
            m=CALL_GCC.search(l.strip())
            if m and m[1] not in ('if','while','switch','return','goto'):c[m[1]]+=1
    return c
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('trace',type=P);p.add_argument('--out',type=P,required=True);a=p.parse_args();raw=(a.trace/'raw').resolve();a.out.mkdir(parents=True,exist_ok=False);bank={};counts=collections.Counter();inline=[];stages=collections.Counter()
    for l in (a.trace/'trace-observations.jsonl').open():
        r=json.loads(l);stage=r['stage'];family=r['family']
        if r['kind']!='changed':continue
        # Prioritize phase evidence not yet supported by scalar proof engine.
        if stage not in ('mir','rtl','ipa') and family not in ('inlining','loop','memory','cfg','interprocedural'):continue
        before,after=span(raw,r['before']),span(raw,r['after']);x,y=normalize_pair(before,after,stage)
        counts['changed_records_processed']+=1
        if x==y:counts['format_only_after_normalization']+=1;continue
        # Keep full normalized scope, not a guessed atomic edit. This is only a structural candidate.
        pattern=dict(stage=stage,family=family,before=x,after=y);k=digest(pattern);row=bank.setdefault(k,dict(candidate_id=k,**pattern,verification='unverified',native_bank_id=None,locator=None,selector=None,observations=[]));row['observations'].append(dict(record_id=r['record_id'],teacher=r['teacher'],symbol=r['symbol'],**{'pass':r['pass']},before=r['before'],after=r['after'],split_group=r['split_group']));stages[stage]+=1
        if family=='inlining' and stage in ('gimple','ipa','llvm_ir'):
            removed=direct_calls(before,stage)-direct_calls(after,stage)
            for callee,n in sorted(removed.items()):inline.append(dict(candidate_id=k,record_id=r['record_id'],teacher=r['teacher'],caller=r['symbol'],callee=callee,net_removed_direct_calls=n,verification='unverified',reason='call removal observed during inlining-family pass; not proof of inline substitution'))
    for name,rows in [('phase-candidates.jsonl',bank.values()),('inline-call-deltas.jsonl',inline)]:
        with (a.out/name).open('wb') as f:
            for row in rows:f.write(canon(row)+b'\n')
    counts['distinct_structural_candidates']=len(bank);counts['inline_call_delta_records']=len(inline);counts['net_removed_direct_calls']=sum(x['net_removed_direct_calls'] for x in inline);counts['verified_transformations']=0;save(a.out/'summary.json',{'counts':counts,'stage_observations':stages,'scope':'structural evidence only; no proof or native labels'});print((a.out/'summary.json').read_text())
if __name__=='__main__':main()
