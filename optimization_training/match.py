"""Find proved bank patterns in canonical scalar graph packets, for offline label generation.
Native IDs require a separately reviewed adapter/manifest. This tool emits candidate IDs only.
"""
import argparse,json,pathlib
from extract import canon,digest,save
from verify import smt,solve
P=pathlib.Path

def check_graph(g):
    if g['encoding']!='scalar-bv-v1' or g['effects'] or g['constraints'] or g['edges'] or len(g['blocks'])!=1 or len(g['outputs'])!=1:raise ValueError('unsupported graph scope')
    ns=g['nodes'];ins=g['inputs'];out=g['outputs'][0]
    if not 0<=out<len(ns) or g['blocks'][0]['nodes']!=list(range(len(ns))) or len(set(ins))!=len(ins):raise ValueError('invalid graph layout')
    for i,n in enumerate(ns):
        if n['id']!=i or n['type']['kind']!='bitvector' or n['type']['bits'] not in (32,64) or any(not isinstance(x,int) or not 0<=x<i or ns[x]['type']!=n['type'] for x in n['operands']):raise ValueError('invalid node')
        op=n['op'];v=n['operands'];a=n['attrs'];w=n['type']['bits']
        if op=='input':
            if v or set(a)!={'position'} or not 0<=a['position']<len(ins) or ins[a['position']]!=i:raise ValueError('invalid port')
        elif op=='const':
            if v or set(a)!={'value'} or not 0<=int(a['value'])<1<<w:raise ValueError('invalid constant')
        elif op in ('add','sub','mul','and','or','xor','shl','lshr','ashr','rotl','rotr'):
            if len(v)!=2 or a:raise ValueError('invalid op')
            if op in ('shl','lshr','ashr','rotl','rotr') and (ns[v[1]]['op']!='const' or int(ns[v[1]]['attrs']['value'])>=w):raise ValueError('invalid shift')
        else:raise ValueError('unsupported node')
    if {i for i,n in enumerate(ns) if n['op']=='input'}!=set(ins):raise ValueError('unlisted port')

def match(pattern,target,root):
    p,t=pattern['nodes'],target['nodes'];bindings={};matched={}
    def visit(a,b):
        if a in matched:return matched[a]==b
        x,y=p[a],t[b]
        if x['type']!=y['type']:return False
        if x['op']=='input':bindings[x['attrs']['position']]=b;matched[a]=b;return True
        if x['op']!=y['op'] or x['attrs']!=y['attrs'] or len(x['operands'])!=len(y['operands']):return False
        matched[a]=b
        return all(visit(i,j) for i,j in zip(x['operands'],y['operands']))
    if visit(pattern['outputs'][0],root) and len(bindings)==len(pattern['inputs']):return [bindings[i] for i in range(len(bindings))]
    return None

def scan(graph,bank):
    check_graph(graph)
    for row in bank:
        a,b=row['before'],row['after'];check_graph(a);check_graph(b)
        if row['candidate_id']!=digest({'contract':'pure-total-bv-v1','before':a,'after':b}):raise ValueError('candidate ID mismatch')
        # Reprove untrusted incoming candidates rather than trusting their JSON status.
        query=smt(a,b);import hashlib
        if hashlib.sha256(query.encode()).hexdigest()!=row['verification']['proof_sha256'] or solve(query)[0]!='unsat':raise ValueError('candidate proof failed')
        for n in graph['nodes']:
            root=n['id'];binding=match(a,graph,root)
            if binding is not None:yield {'graph_sha256':digest(graph),'locator_root':root,'selector_candidate_id':row['candidate_id'],'port_bindings':binding,'target_kind':'canonical_graph_candidate_only','native_locator':None,'native_selector':None,'native_bank_id':None}

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('graph',type=P);p.add_argument('bank',type=P);p.add_argument('--out',type=P,required=True);a=p.parse_args();g=json.loads(a.graph.read_text());bank=[json.loads(l) for l in a.bank.read_text().splitlines()];rows=list(scan(g,bank));a.out.write_bytes(b''.join(canon(r)+b'\n' for r in rows));print(f'{len(rows)} candidate matches; 0 native labels')
if __name__=='__main__':main()
