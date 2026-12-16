"""Offline R13 conversion and independent phase model training."""
import argparse,collections,hashlib,pathlib,shutil,time
import numpy as np
import torch
from torch import nn
from phase_graph import *
P=pathlib.Path; PHASES=('ssa','isel','regalloc','mir'); DIM=1024
def js(p):return json.loads(p.read_text(encoding='utf8'))
def rows(p):return [json.loads(x) for x in p.read_text(encoding='utf8').splitlines() if x]
def dump(p,x):p.parent.mkdir(parents=True,exist_ok=True);p.write_text(json.dumps(x,sort_keys=True,indent=2)+'\n',encoding='utf8')
def jl(p,x):p.parent.mkdir(parents=True,exist_ok=True);p.write_text(''.join(canonical(r)+'\n' for r in x),encoding='utf8')
def digest(x):return hashlib.sha256(canonical(x).encode()).hexdigest()
def read_k5(root):
    a=root/'selfhost/assets';m=js(a/'manifests/native_e8/assets/manifest.json');out={}
    for mode in ('root','full','slice'):
        out[mode]={}
        for k,v in m[mode]['fields'].items():
            if k not in ('kind','literal','same','widths','op','ref','fixed','val','out'):continue
            raw=(a/'transformation_banks/native_e8/assets'/f'{mode}_{k}.i64').read_bytes();require(hashlib.sha256(raw).hexdigest()==v['sha256'],'frozen K5 digest mismatch');out[mode][k]=np.frombuffer(raw,'<i8').reshape(v['shape'])
    return out

def convert(base,out,native):
    k5=read_k5(native) if native else {};report={};converted={};cats={p:js(base/p/'bank.json') for p in PHASES};records={}
    for p in PHASES:
        for r in rows(base/p/'training.jsonl'):
            q=cats[p]['entries'][r['selector_id']]['payload'].get('recipe',{})
            if r.get('record_id') and q.get('kind')=='representation_boundary':records[r['record_id']]=q
    for phase in PHASES:
        entries=cats[phase]['entries'];labels=rows(base/phase/'training.jsonl');good=[];hard=[];proto=[];negative=[];observed=set()
        def add(g,i,s,l,scope='observed',group=None):
            item=dict(graph=g,selector_id=i,source=s,scope=scope,group=str(group or l.get('symbol') or l.get('function') or 'unknown'),provenance=l)
            (proto if scope=='frozen_pattern' else good).append(item)
        def neg(g,s,group,scope):negative.append(dict(graph=g,source=s,group=str(group),scope=scope))
        for j,r in enumerate(labels):
            i=r['selector_id'];e=entries[i];v=e['payload'];l=r['legacy'];s=r['source'];obs=l.get('symbol') or l.get('function') or 'unknown';meta=dict(row=j,record_id=r.get('record_id',l.get('record_id')),symbol=obs);scope='observed'
            try:
                if s=='R7/ssa':require(v['verification']['status']=='proved','scalar proof absent');g=scalar(v['before']);meta['proof']=v['verification']['proof_sha256']
                elif s=='R9/xr4':require(v['enabled'],'reserved native slot');g=expression(v['source'],v['width']);meta.update(proof=l['proof_sha256'],records=l['record_ids'])
                elif s in ('R7/cfg','R10/cfg_native'):g=branch(v['recipe']['source']['condition']);meta['proof']=v['proof_sha256']
                elif s=='R11/rotate':
                    ops={7:'add',8:'sub',9:'mul',14:'and',15:'or',16:'xor',17:'shl',18:'ashr',19:'lshr'};g=expression([ops[v['root']],[ops[v['lhs']],['v',0],['c',v['a']]],[ops[v['rhs']],['v',0],['c',v['b']]]],v['w']);meta.update(native_root=l['root_ssa'],proof=v['proof'],symbol='native:'+str(l['function']));scope='archived_recipe_replay'
                elif s=='R10/isel' and v.get('recipe',{}).get('encoding')=='native-ssa-to-observed-rotate-v1':
                    q=v['recipe'];require(l['proof']['status']=='proved','rotate proof absent');g=expression(q['source'],q['width']);meta.update(proof=l['proof'],native_root=l['teacher_locator']['native_row'],capture=l['teacher_locator']['native_capture_sha256']);scope='archived_recipe_replay'
                elif s=='R7/isel_research':require(l['record_id'] in records,'IR boundary graph absent');g=ir_source(records[l['record_id']]['source']);meta['proof']=l['proof_sha256'];scope='teacher_region'
                elif s=='R7/regalloc_research':
                    require(l['scope']=='proved','conditional RTL register binding');g=machine(l['normalized_before'],'sysv','pre_ra');dest=machine(l['normalized_after'],'sysv','post_ra');require(g!=dest,'no semantic instruction change');meta['proof']=l['proof_sha256'];scope='teacher_region';neg(dest,s+':destination',obs,'destination_not_annotated')
                elif s.startswith('R10/'):
                    q=v.get('recipe',{});require(q.get('encoding')=='typed-snapshot-staging-v1','staged recipe requires binding');stage=q['stage'];require(l.get('proof',{}).get('status') in ('proved','proved_conditional'),'proof missing');scope='teacher_region';meta['proof']=l['proof']
                    if phase=='isel' and q['kind']=='representation_boundary':g=ir_source(q['source'])
                    elif phase in ('mir','regalloc') and stage=='mir':
                        require(s!='R10/stack_frame','frame state requires separate binding');sub='pre_ra' if phase=='regalloc' else 'unknown';g=machine(q['source'],'sysv',sub);dest=machine(q['destination'],'sysv',sub);require(g!=dest,'annotation-only change');count=lambda a:sum(n['op'] not in ('register','const','region') for n in a['nodes']);require(count(dest)<count(g),'no demonstrated instruction removal or aligned allocation improvement');neg(dest,s+':destination',obs,'destination_not_annotated')
                    elif phase=='ssa' and stage=='llvm_ir' and s in ('R10/ssa','R10/unclassified','R10/cfg'):
                        g=ir_source(q['source']);dest=ir_source(q['destination']);require(g!=dest and len(dest['nodes'])<len(g['nodes']),'no demonstrated source graph reduction');neg(dest,s+':destination',obs,'destination_not_annotated')
                    else:raise Deferred('exact-context snapshot requires typed local edit/ABI/memory/CFG adapter')
                else:raise Deferred('unrecognized source representation')
                add(g,i,s,meta,scope);observed.add(i)
            except (Deferred,KeyError,ValueError,IndexError,TypeError) as ex:hard.append(dict(row_index=j,selector_id=i,reason=str(ex),record=r))
        fh=[]
        for e in entries:
            ns=e['origin']['namespace'];i=e['id'];v=e['payload'];local=e['origin']['local_id']
            try:
                if ns.startswith('frozen/K5-'):
                    mode=ns.split('-')[-1];require(k5,'native tensors absent');t=k5[mode];j=int(local);require(j>0,'reserved null ID');widths=[w for w,ok in zip((8,16,32,64),t['widths'][j]) if ok];require(widths,'no supported width');graphs=[]
                    for w in widths:
                        g=k5_root(t['kind'][j],t['literal'][j],t['same'][j],w) if mode=='root' else k5_region(t['op'][j],t['ref'][j],t['fixed'][j],t['val'][j],t['out'][j],w);graphs.append((g,w))
                    for g,w in graphs:add(g,i,ns,{'native_id':local,'width':w},'frozen_pattern','prototype')
                elif ns=='R10/schedule_r11':require(v['id']>0 and v['shape'],'reserved no-op');g=machine(v['shape'],'unknown','unknown',symbolic=True);add(g,i,ns,{'native_id':local},'frozen_pattern','prototype')
                elif ns=='frozen/G3C':
                    # Reconstruct legal algebraic source prototypes from existing affine target templates.
                    # These are admissibility labels, NOT teacher profitability labels.
                    op,src,ix,scale,formula=v['template'][:5];require(src in (0,1) and ix in (0,1,3),'unsupported affine template')
                    for w in (32,64):
                        if op==1:
                            require(scale in (1,2,4,8) and formula in (0,1),'unsupported LEA formula')
                            a=int(src==0)+(scale if ix==0 else 0);b=int(src==1)+(scale if ix==1 else 0)
                            cases=[(a,b,d) for d in ((-128,-1,1,127,128) if formula==1 else (0,))]
                        elif op==3:
                            require(src==0 and ix==3 and formula==3,'unsupported IMUL formula');cases=[(c,0,0) for c in (-8,-1,2,3,4,5,7,8,9,16)]
                        else:raise Deferred('unsupported target opcode')
                        for a,b,d in cases:
                            terms=[]
                            for port,c in enumerate((a,b)):
                                if c:terms.append(['v',port] if c==1 else ['mul',['v',port],['c',c]])
                            if d:terms.append(['c',d])
                            if not terms:continue
                            t=terms[0]
                            for term in terms[1:]:t=['add',t,term]
                            if t[0] in ('v','c'):continue
                            g=expression(t,w);add(g,i,ns,{'native_id':local,'width':w,'coefficients':[a,b,d],'scope':'algebraic source prototype; no profitability label'},'frozen_pattern','prototype')
                elif ns=='frozen/R6':raise Deferred('opcode-only recipe; aligned pre-allocation homes needed')
                elif ns in ('R10/memory_r13','frozen/R14','frozen/R11-defuse'):raise Deferred('full source graph/native binding not recovered in R12')
                elif i not in observed:raise Deferred('no converted positive observation')
            except (Deferred,KeyError,IndexError,TypeError,ValueError) as ex:fh.append(dict(selector_id=i,reason=str(ex),entry=e))
        for x in good+proto:
            g=x['graph'];a=g['anchor'];choices=[i for i,n in enumerate(g['nodes']) if i!=a and n['op'] not in ('input','const','register','block','pad')]
            if choices:neg(dict(g,anchor=choices[0]),x['source']+':other_anchor',x['group'],'not_annotated_anchor')
        if phase=='ssa':neg(branch(None),'literal_branch:nonliteral','control','out_of_literal_branch_contract')
        pos_keys={digest(x['graph']) for x in good+proto};negative=[x for x in negative if digest(x['graph']) not in pos_keys]
        d=out/'banks'/phase;d.mkdir(parents=True,exist_ok=True);cat=cats[phase];cat['production_ready']=False;cat['model_slots']={'locator':'locator.pt','selector':'selector.pt'};cat['training_contract']='phase-graph-v1';dump(d/'bank.json',cat)
        jl(d/'training.jsonl',good);jl(d/'historical_patterns.jsonl',proto);jl(d/'negative_candidates.jsonl',negative);jl(out/'hard'/phase/'records.jsonl',hard);jl(out/'hard'/phase/'table_entries.jsonl',fh)
        converted[phase]=(good,proto,negative,entries);report[phase]=dict(original_rows=len(labels),converted_rows=len(good),deferred_rows=len(hard),observed_ids=len(observed),frozen_pattern_examples=len(proto),frozen_pattern_ids=len({x['selector_id'] for x in proto}),negative_rows=len(negative),deferred_table_entries=len(fh),reasons=dict(collections.Counter(x['reason'] for x in hard)),sources=dict(collections.Counter(x['source'] for x in good)));assert len(good)+len(hard)==len(labels);print(phase,{k:v for k,v in report[phase].items() if k not in ('reasons','sources')},flush=True)
    for f in ('aliases.jsonl','evidence.jsonl','native_asset_inventory.json'):
        if (base/f).exists():shutil.copy2(base/f,out/'banks'/f)
    if (base/'evidence.jsonl').exists():
        evidence=rows(base/'evidence.jsonl');jl(out/'hard'/'unresolved_evidence.jsonl',[r for r in evidence if r.get('disposition') not in ('staged_or_bound',)])
    dump(out/'conversion_report.json',report);return converted,report

def pack(g):
    """Source-only feature hash. Exact graph records retained separately."""
    a=np.zeros(DIM,np.float32);ns=g['nodes'];root=g['anchor'];incoming=collections.defaultdict(list)
    def tok(*v,weight=1):
        h=hashlib.blake2b(canonical(v).encode(),digest_size=8,person=b'NCCgraph').digest();i=int.from_bytes(h[:4],'little')%DIM;a[i]+=weight if h[4]&1 else -weight
    tok('abi',g['abi']);tok('substage',g['substage']);tok('size',len(ns));tok('root',ns[root]['op'],ns[root]['width'],weight=2)
    for i,n in enumerate(ns):
        op=n['op'];w=n['width'];r=i==root;tok('node',op,w,r);tok('position',i,op,w)
        for k,v in n['attrs'].items():
            tok('attr',op,k,v,r);tok('positionattr',i,k,v)
            if k=='value' and isinstance(v,int):
                for j in range(8):tok('constant-byte',i,j,(v>>(8*j))&255)
    for i,j,k,p in g['edges']:
        incoming[j].append((i,k,p));tok('edge',ns[i]['op'],ns[j]['op'],k,p,i==root,j==root);tok('edge-position',i,j,k,p)
    def path(i,seq,depth):
        if depth==0:return
        for j,k,p in incoming[i]:
            q=seq+((k,p,ns[j]['op'],ns[j]['width']),);tok('rootpath',q,weight=2);path(j,q,depth-1)
    path(root,(),2);return a/max(1,np.linalg.norm(a))*8

def model(n):return nn.Sequential(nn.Linear(DIM,128),nn.ReLU(),nn.Linear(128,n))
def fit(phase,data,out,epochs=30,device='cpu'):
    good,proto,negative,entries=data;positives=good+proto;require(positives and negative,'insufficient labels for '+phase);groups={}
    for x in positives+negative:
        h=digest(x['graph']);z=groups.setdefault(h,dict(graph=x['graph'],ids=set(),observed=0,patterns=0,negative=0));
        if 'selector_id' in x:z['ids'].add(x['selector_id']);z['patterns' if x['scope']=='frozen_pattern' else 'observed']+=1
        else:z['negative']+=1
    keys=sorted(groups);arr=[groups[k] for k in keys];ids=sorted(set().union(*(z['ids'] for z in arr)));idx={v:i for i,v in enumerate(ids)}
    X=torch.from_numpy(np.stack([pack(z['graph']) for z in arr])).to(device);Y=torch.tensor([bool(z['ids']) for z in arr],device=device);weights=torch.tensor([min(4.,1+np.log1p(z['observed']+z['patterns']+z['negative'])) for z in arr],dtype=torch.float32,device=device);targets=torch.zeros((len(arr),len(ids)),dtype=torch.bool,device=device)
    for i,z in enumerate(arr):
        if z['ids']:targets[i,[idx[j] for j in z['ids']]]=True
    hold=torch.tensor([int(h[:8],16)%5==0 for h in keys],device=device);train=~hold
    def train_pair(mask,ep):
        torch.manual_seed(912);loc=model(1).to(device);sel=model(len(ids)).to(device);ol=torch.optim.AdamW(loc.parameters(),lr=.003);os=torch.optim.AdamW(sel.parameters(),lr=.003);ix=torch.where(mask)[0];ip=torch.where(mask&Y)[0];require(len(ix)>0 and len(ip)>0,'empty split');pw=torch.tensor(max(.1,float((~Y[ix]).sum()/Y[ix].sum())),device=device)
        for e in range(ep):
            for b in ix[torch.randperm(len(ix),device=device)].split(256):
                ol.zero_grad();v=nn.functional.binary_cross_entropy_with_logits(loc(X[b]).flatten(),Y[b].float(),pos_weight=pw,reduction='none');(v*weights[b]).mean().backward();ol.step()
            for b in ip[torch.randperm(len(ip),device=device)].split(256):
                os.zero_grad();logp=nn.functional.log_softmax(sel(X[b]),dim=-1);loss=-torch.logsumexp(logp.masked_fill(~targets[b],-torch.inf),dim=1);(loss*weights[b]).mean().backward();os.step()
        return loc,sel
    def metrics(loc,sel,mask,seen):
        with torch.no_grad():
            p=loc(X).flatten()>0;s=sel(X).argmax(1);correct=targets[torch.arange(len(arr),device=device),s];pos=mask&Y;neg=mask&~Y;covered=pos&(targets&seen).any(1)
            return dict(groups=int(mask.sum()),positive=int(pos.sum()),negative=int(neg.sum()),locator_hits=int((p&pos).sum()),locator_false=int((p&neg).sum()),selector_hits=int((correct&pos).sum()),joint_hits=int((p&correct&pos).sum()),seen_class_positive=int(covered.sum()),seen_class_joint=int((p&correct&covered).sum()))
    start=time.time();loc,sel=train_pair(train,epochs);seen=targets[train].any(0);evaluation=metrics(loc,sel,hold,seen);observed=torch.tensor([z['observed']>0 for z in arr],device=device);eval_obs=metrics(loc,sel,hold&observed,seen)
    loc,sel=train_pair(torch.ones_like(train),epochs);full=metrics(loc,sel,torch.ones_like(train),targets.any(0));full_obs=metrics(loc,sel,observed,targets.any(0));d=out/'banks'/phase
    for name,net in [('locator',loc),('selector',sel)]:torch.save(dict(schema='phase-graph-v1',phase=phase,network=name,feature_dim=DIM,hidden=128,state_dict={k:v.cpu() for k,v in net.state_dict().items()},selector_ids=ids if name=='selector' else None,production_ready=False),d/(name+'.pt'))
    cat=js(d/'bank.json');cat['trained_selector_ids']=ids;cat['selector_slot_to_phase_id']=ids;dump(d/'bank.json',cat)
    np.savez_compressed(d/'training_features.npz',features=X.cpu().numpy(),positive=Y.cpu().numpy(),selector_targets=np.packbits(targets.cpu().numpy(),axis=1),selector_ids=np.array(ids),holdout=hold.cpu().numpy(),graph_sha256=np.array(keys))
    res=dict(unique_graphs=len(arr),trained_ids=len(ids),training_positive_rows=len(positives),observed_rows=len(good),frozen_pattern_rows=len(proto),holdout=evaluation,holdout_observed=eval_obs,full_replay=full,full_observed_replay=full_obs,seconds=round(time.time()-start,2),device=device,epochs=epochs,production_ready=False);dump(d/'model_report.json',res);print(phase,'training',json.dumps(res),flush=True);return res

def main():
    p=argparse.ArgumentParser();p.add_argument('--r12',type=P,required=True);p.add_argument('--native-root',type=P);p.add_argument('--out',type=P,required=True);p.add_argument('--epochs',type=int,default=30);p.add_argument('--threads',type=int,default=4);p.add_argument('--device',default='cpu');a=p.parse_args();torch.set_num_threads(a.threads);data,report=convert(a.r12,a.out,a.native_root);results={}
    for phase in PHASES:results[phase]=fit(phase,data[phase],a.out,a.epochs,a.device)
    dump(a.out/'training_report.json',dict(conversion=report,models=results,network_count=8,bank_count=4,production_changed=False,scope='offline research; original native checkpoints retained; GPU feature packing and executor not wired'))
if __name__=='__main__':main()
