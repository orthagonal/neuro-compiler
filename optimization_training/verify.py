"""SMT proof of equality of total, pure bitvector graphs; no proof for other encodings."""
import ctypes, ctypes.util, hashlib

OPS={'add':'bvadd','sub':'bvsub','mul':'bvmul','and':'bvand','or':'bvor','xor':'bvxor','shl':'bvshl','lshr':'bvlshr','ashr':'bvashr'}
def smt(before,after):
    if any(g['encoding']!='scalar-bv-v1' or g['effects'] or g['constraints'] or len(g['blocks'])!=1 or g['edges'] or len(g['outputs'])!=1 for g in (before,after)): raise ValueError('unsupported graph')
    if len(before['inputs'])!=len(after['inputs']): raise ValueError('input count')
    widths=lambda g:[g['nodes'][i]['type']['bits'] for i in g['inputs']]
    if widths(before)!=widths(after): raise ValueError('input type mismatch')
    lines=['(set-logic QF_BV)','(set-option :timeout 5000)']
    for i,w in enumerate(widths(before)): lines.append(f'(declare-fun x{i} () (_ BitVec {w}))')
    def emit(g,p):
        vals=[]
        for i,n in enumerate(g['nodes']):
            w=n['type']['bits']; op=n['op']; ids=n['operands']; a=n['attrs']
            if n['id']!=i or n['type']['kind']!='bitvector' or any(j<0 or j>=i or g['nodes'][j]['type']['bits']!=w for j in ids): raise ValueError('invalid graph')
            v=[vals[j] for j in ids]
            if op=='input':
                pos=a['position']; assert g['inputs'][pos]==i; expr=f'x{pos}'
            elif op=='const': expr=f'(_ bv{int(a["value"])} {w})'
            elif op in OPS or op in ('rotl','rotr'):
                if len(v)!=2: raise ValueError('arity')
                if op in ('shl','lshr','ashr','rotl','rotr'):
                    c=g['nodes'][ids[1]]
                    if c['op']!='const' or not 0<=int(c['attrs']['value'])<w: raise ValueError('partial shift')
                if op in OPS: expr=f'({OPS[op]} {v[0]} {v[1]})'
                else: expr=f'((_ rotate_{"left" if op=="rotl" else "right"} {int(c["attrs"]["value"])}) {v[0]})'
            else: raise ValueError('unsupported op')
            name=f'{p}{i}'; lines.append(f'(define-fun {name} () (_ BitVec {w}) {expr})'); vals.append(name)
        return vals[g['outputs'][0]],g['nodes'][g['outputs'][0]]['type']['bits']
    a,wa=emit(before,'a'); b,wb=emit(after,'b')
    if wa!=wb: raise ValueError('output width mismatch')
    lines.extend([f'(assert (not (= {a} {b})))','(check-sat)'])
    return '\n'.join(lines)+'\n'

def solve(query,timeout_ms=5000):
    if not isinstance(timeout_ms,int) or timeout_ms<1:raise ValueError("positive solver timeout required")
    import re
    query=re.sub(r"\(set-option :timeout \d+\)",f"(set-option :timeout {timeout_ms})",query)
    try:
        import z3
    except ImportError:
        # Allows offline Linux qualification against the installed Z3 shared library.
        path=ctypes.util.find_library('z3')
        if not path: raise RuntimeError('install z3-solver')
        lib=ctypes.CDLL(path); P=ctypes.c_void_p; S=ctypes.c_char_p
        for name,args,ret in [('Z3_mk_config',[],P),('Z3_mk_context',[P],P),('Z3_del_config',[P],None),('Z3_del_context',[P],None),('Z3_eval_smtlib2_string',[P,S],S),('Z3_get_full_version',[],S)]:
            f=getattr(lib,name); f.argtypes=args; f.restype=ret
        cfg=lib.Z3_mk_config(); ctx=lib.Z3_mk_context(cfg); lib.Z3_del_config(cfg)
        try: return lib.Z3_eval_smtlib2_string(ctx,query.encode()).decode().strip(),lib.Z3_get_full_version().decode()
        finally: lib.Z3_del_context(ctx)
    solver=z3.Solver(); solver.set(timeout=timeout_ms); solver.from_string('\n'.join(l for l in query.splitlines() if not l.startswith('(check-sat') and not l.startswith('(set-option'))); return str(solver.check()),z3.get_version_string()

def verify(before,after,proof_dir):
    result=dict(status='unknown',method='smt-qf-bv',semantic_scope='total pure scalar graph; no memory, CFG, flags or ABI proof',proof_sha256=None,solver=None,reason=None)
    try:
        query=smt(before,after); digest=hashlib.sha256(query.encode()).hexdigest(); (proof_dir/(digest+'.smt2')).write_bytes(query.encode()); result['proof_sha256']=digest
        answer,version=solve(query); result['solver']=version; result['status']={'unsat':'proved','sat':'disproved'}.get(answer,'unknown'); result['reason']=answer
    except (ValueError,AssertionError,KeyError,IndexError,TypeError) as e: result.update(status='unsupported',reason=str(e))
    except Exception as e: result['reason']=str(e)
    return result
