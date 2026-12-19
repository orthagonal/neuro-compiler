"""Create lossless RegAlloc packets and a deterministic tensor selector bank."""
from __future__ import annotations
import hashlib, json
from pathlib import Path
from collections import Counter
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
DIM = 1024

def canon(x): return json.dumps(x, sort_keys=True, separators=(",", ":"), ensure_ascii=False)
def sha(b): return hashlib.sha256(b).hexdigest()
def load(p):
    if p.suffix == '.jsonl': return [json.loads(x) for x in p.read_text(encoding='utf-8').splitlines() if x.strip()]
    x=json.loads(p.read_text(encoding='utf-8'))
    if isinstance(x,list): return x
    if isinstance(x,dict):
        for k in ('records','entries','patterns','examples','transformations'):
            if isinstance(x.get(k),list): return x[k]
    return [x]

def sources():
    base=ROOT/'optimization_training'
    paths=[]
    for rel in ('banks/regalloc/training.jsonl','banks/regalloc/negative_candidates.jsonl',
                'banks/regalloc/historical_patterns.jsonl','hard/regalloc/records.jsonl',
                'hard/regalloc/table_entries.jsonl','native_regalloc_bank/records.json',
                'banks/regalloc/training_features.npz','native_regalloc_bank/features.npz',
                'banks/legacy/R12_catalogs/regalloc/training.jsonl',
                'banks/legacy/R12_catalogs/regalloc/bank.json',
                'banks/legacy/regalloc/R7_regalloc_research/bank.json'):
        p=base/rel
        if p.exists(): paths.append(p)
    return paths

def label(row):
    if not isinstance(row,dict): return 'unlabeled',[]
    ids=[]
    for k in ('selector_id','phase_id','transformation_id'):
        v=row.get(k)
        if isinstance(v,int): ids.append({'namespace':str(row.get('source','regalloc')),'local_id':v})
    for v in row.get('transformation_ids',[]) if isinstance(row.get('transformation_ids'),list) else []:
        if isinstance(v,dict): ids.append(v)
    if ids:return 'transformation',ids
    scope=row.get('scope','')
    if 'negative' in str(scope) or 'candidate' in str(scope): return 'negative_candidate',[]
    if row.get('kind') in ('negative','rejected'): return 'negative_candidate',[]
    return 'unknown',[]

def graph_tensor(row):
    g=row.get('graph') if isinstance(row,dict) else None
    if not isinstance(g,dict): return None,None
    raw=canon(g); gh=sha(raw.encode())
    a=np.zeros(DIM,dtype='<f4')
    def add(tok,w=1.):
        h=hashlib.blake2b(tok.encode(),digest_size=8,person=b'NCCRegA1').digest()
        i=int.from_bytes(h[:4],'little')%DIM
        a[i]+=w if h[4]&1 else -w
    add('abi:'+str(g.get('abi','unknown'))); add('substage:'+str(g.get('substage','unknown')))
    nodes=g.get('nodes',[]); add('n:'+str(len(nodes)))
    for i,n in enumerate(nodes):
        if isinstance(n,dict):
            op=str(n.get('op','?')); width=str(n.get('width','?'))
            add(f'node:{op}:{width}'); add(f'position:{i}:{op}:{width}',.5)
            for k,v in sorted(n.get('attrs',{}).items()): add(f'attr:{op}:{k}:{canon(v)}',.5)
    for e in g.get('edges',[]): add('edge:'+canon(e),.5)
    norm=float(np.linalg.norm(a))
    if norm:a*=8./norm
    return gh,a

def main():
    OUT.mkdir(parents=True,exist_ok=True); (OUT/'tensors').mkdir(exist_ok=True)
    packets=[]; coverage=[]; features=[]; targets=[]; exact={}; labels=Counter(); graphids={}
    for src in sources():
        raw=src.read_bytes(); start=len(packets)
        rel=src.relative_to(ROOT).as_posix()
        if src.suffix=='.npz':
            bundle={}; paths=[]
            with np.load(src,allow_pickle=False) as z:
                for name in z.files:
                    arr=np.ascontiguousarray(z[name]); dest=OUT/'tensors'/f'{src.stem}__{name}.npy'
                    np.save(dest,arr,allow_pickle=False); bundle[name]={'path':dest.relative_to(ROOT).as_posix(),'dtype':arr.dtype.str,'shape':list(arr.shape),'sha256':sha(dest.read_bytes())}
            packets.append({'schema':'regalloc-training-packet-v1','packet_id':rel+':tensor_bundle','kind':'tensor_bundle',
              'provenance':{'source_path':rel,'source_sha256':sha(raw),'source_row':None,'source_bank':None,'record_sha256':sha(raw)},
              'input':{'source_value':None,'graph_view':None,'tensor_bundle':bundle},
              'target':{'status':'unknown','transformation_ids':[],'teacher_output':{}},'labels':{}})
            coverage.append({'source':rel,'sha256':sha(raw),'source_rows':len(bundle),'represented_rows':len(bundle),'packet_start':start,'packet_end':len(packets)})
            continue
        records=load(src)
        for i,row in enumerate(records):
            status,ids=label(row); labels[status]+=1
            if src.name=='negative_candidates.jsonl': status='negative_candidate'; ids=[]; labels['unknown']-=1; labels[status]+=1
            elif src.name=='historical_patterns.jsonl' and status=='unknown': status='pattern'; labels['unknown']-=1; labels[status]+=1
            elif 'catalogs' in rel or rel.endswith('R7_regalloc_research/bank.json'):
                if status=='unknown': status='catalog'; labels['unknown']-=1; labels[status]+=1
            gh,feat=graph_tensor(row)
            idx=None
            if feat is not None:
                idx=len(features); features.append(feat); targets.append([int(x['local_id']) for x in ids if isinstance(x.get('local_id'),int)])
                if ids: exact.setdefault(gh,[]); exact[gh].extend(ids)
                graphids.setdefault(gh,[]).append(len(packets))
            packets.append({'schema':'regalloc-training-packet-v1','packet_id':f'{rel}:{i}',
              'kind':'observation' if status in ('transformation','negative_candidate') else 'catalog_or_context',
              'provenance':{'source_path':rel,'source_sha256':sha(raw),'source_row':i,
                'source_bank':row.get('source') if isinstance(row,dict) else None,
                'record_sha256':sha(canon(row).encode())},
              'input':{'source_value':row,'graph_view':row.get('graph') if isinstance(row,dict) else None,
                'tensor_row':idx,'graph_sha256':gh},
              'target':{'status':status,'transformation_ids':ids,
                'teacher_output':{k:row[k] for k in ('destination','after','recipe','proof','scope') if isinstance(row,dict) and k in row}},
              'labels':{'split_group':(row.get('group') or row.get('symbol') or row.get('function') if isinstance(row,dict) else None)}})
        coverage.append({'source':rel,'sha256':sha(raw),'source_rows':len(records),'represented_rows':len(records),'packet_start':start,'packet_end':len(packets)})
    (OUT/'dataset.jsonl').write_text(''.join(canon(x)+'\n' for x in packets),encoding='utf-8')
    if features:
        np.save(OUT/'tensors/features.f32.npy',np.stack(features).astype('<f4'),allow_pickle=False)
        np.save(OUT/'tensors/target_ids.i64.npy',np.array([json.dumps(x) for x in targets],dtype='<U512'),allow_pickle=False)
    # Stable IDs are namespace/local pairs; keep duplicates only once.
    ids={canon(i):i for values in exact.values() for i in values}
    entries=[{'phase_id':n,'transformation_id':v,'state':'observed_training_match'} for n,(_,v) in enumerate(sorted(ids.items()))]
    bank={'schema':'regalloc-unified-bank-v1','phase':'regalloc','selector':'deterministic_tensor_exact_match',
      'feature_dim':DIM,'abstain_id':None,'entries':entries,
      'match_tensor':{k:sorted({canon(x) for x in v}) for k,v in sorted(exact.items())},
      'production_ready':False}
    (OUT/'bank.json').write_text(json.dumps(bank,indent=2)+'\n',encoding='utf-8')
    tensor_inventory=[]
    for p in sorted((OUT/'tensors').glob('*.npy')):
        a=np.load(p,allow_pickle=False); tensor_inventory.append({'path':p.relative_to(ROOT).as_posix(),'dtype':a.dtype.str,'shape':list(a.shape),'sha256':sha(p.read_bytes())})
    manifest={'schema':'regalloc-training-packet-v1','packet_count':len(packets),'source_coverage':coverage,
      'status_counts':dict(labels),'graph_tensor_rows':len(features),'unique_graphs':len(graphids),
      'exact_selector_graphs':len(exact),'transformation_ids':len(entries),'tensor_inventory':tensor_inventory,
      'limitations':['catalog-only records are represented but are not teacher labels','native snapshots require legality adapters','exact graph hash lookup does not generalize to unseen graphs']}
    (OUT/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:manifest[k] for k in ('packet_count','status_counts','graph_tensor_rows','unique_graphs','exact_selector_graphs','transformation_ids')}))
if __name__=='__main__':main()
