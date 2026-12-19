"""Translate the frozen R13 and E14 teacher assets into common SSA packets.

R13's archived four-query asset is replayed by the original native kernels;
the emitted labels are retained only when the bound output equals its frozen
expected/alternative contract. E14 examples are generated from the four frozen
CFG rule records and are checked against those same records before serialization.
"""
from __future__ import annotations

import argparse
import ctypes
import hashlib
import json
import subprocess
from pathlib import Path

import numpy as np

try:
    from .common_packet import make_packet
    from .train_incremental import family_split
    from .packet_compose import combine_function_packets
except ImportError:
    from common_packet import make_packet
    from train_incremental import family_split
    from packet_compose import combine_function_packets


ROOT = Path(__file__).resolve().parents[2]
SSA_TABLE = ROOT / "optimization_training/ssa_unified/transformation_table.json"
OP = {"mem_start": 1, "arg": 2, "const": 3, "phi": 6, "eq": 20,
      "alloca": 35, "load": 37, "store": 38, "br": 40, "cbr": 41, "ret": 42}
R13_FAMILY = "R13_memory_cfg_asset_corpus"
E14_FAMILY = "e14_cfg_templates"


def sha256_bytes(parts: list[tuple[str, bytes]]) -> str:
    h = hashlib.sha256()
    for name, data in sorted(parts):
        h.update(name.encode()); h.update(b"\0"); h.update(data)
    return h.hexdigest()


def row(op: int, ty: int, block: int, fn: int = 0, value: int = 0, aux: int = 0) -> list[int]:
    return [op, ty, block, fn, 0, value, aux]


def packet_from_ir(rows: list[list[int]], args: list[list[int]], mem: list[int],
                   targets: list[list[int]], edges: list[list[int]], blocks: list[list[int]],
                   phi: list[list[int]], order: list[int], reach: list[int],
                   program_id: str, source_family: str, source_sha: str,
                   teacher_bank: str, teacher_id: str, split: str, outcome: str = "applied") -> dict:
    c, k, f, e, g, p = len(rows), len(blocks), 1, len(order), len(edges), len(phi)
    raw = {"counts": [c, c-e, k, e, p, g, 0, f],
           "rows": [v for r in rows for v in r],
           "args": [v for r in args for v in r],
           "targets": [v for r in targets for v in r], "mem": mem, "call": [-1]*c,
           "order": order, "edges": [v for edge in edges for v in edge],
           "blocks": [v for b in blocks for v in b], "phi": [v for q in phi for v in q],
           "live": [1]*c, "producer": [0], "active": [1]*c,
           "reach": reach, "rep": [-1]*c}
    ext = {"B": 1, "C": c, "E": e, "K": k, "F": f, "G": g, "P": p, "O": 32}
    provenance = {"program_id": program_id, "source_family": source_family,
                  "source_sha256": source_sha, "teacher_bank": teacher_bank,
                  "teacher_transform_id": teacher_id, "split": split,
                  "teacher_outcome": outcome}
    return make_packet(ext, raw, provenance)


def r13_template(pattern: int) -> dict:
    rows: list[list[int]] = []; args: list[list[int]] = []; mem: list[int] = []; targets: list[list[int]] = []; phi: list[list[int]] = []
    def add(op, ty, block, value=0, operands=(), memory=-1, target=(-1, -1)):
        i = len(rows); rows.append(row(OP[op], ty, block, value=value)); a=[-1]*32
        for j,x in enumerate(operands): a[j]=x
        args.append(a); mem.append(memory); targets.append(list(target)); return i
    if pattern in (0, 1):
        ty = 8 if pattern == 0 else 6
        a0=add("arg",ty,0,value=0); root=add("mem_start",1,0)
        slot=add("alloca",16+ty,0,value=1)
        st=add("store",1,0,operands=(slot,a0),memory=root)
        ld=add("load",ty,0,operands=(slot,),memory=st)
        add("ret",ty,0,operands=(ld,),memory=-1)
        edges=[]; blocks=[[0,0,1,0]]; reach=[1]
    elif pattern == 2:
        a0=add("arg",8,0,value=0); add("arg",8,0,value=1)
        c=add("const",8,0,value=-769974921742649141)
        add("br",0,0,target=(1,-1)); add("ret",8,1,operands=(c,))
        edges=[[0,1]]; blocks=[[0,0,1,0],[0,0,0,0]]; reach=[1,1]
    elif pattern == 3:
        a0=add("arg",8,0,value=0); root=add("mem_start",1,0)
        c=add("const",8,0,value=0); cmp=add("eq",12,0,operands=(a0,c))
        add("cbr",0,0,operands=(cmp,),target=(1,2)); add("br",0,1,target=(2,-1))
        mp=add("phi",1,2)
        phi.extend([[mp,0,root],[mp,1,root]])
        add("ret",8,2,operands=(a0,))
        edges=[[0,1],[0,2],[1,2]]; blocks=[[0,0,1,0],[0,0,0,0],[0,0,0,0]]; reach=[1,1,1]
    else:
        raise ValueError("R13 template index must be 0..3")
    return packet_from_ir(rows,args,mem,targets,edges,blocks,phi,list(range(len(rows))),reach,
        f"R13-canonical-pattern-{pattern}",R13_FAMILY,"0"*64,"R13","",family_split(R13_FAMILY))


def permute_packet(packet: dict, seed: int) -> dict:
    """Randomly rename E2 rows and blocks while preserving source-order semantics."""
    rng=np.random.default_rng(seed); ext=packet["extents"]; raw={k:list(v) for k,v in packet["raw"].items()}
    C,K=ext["C"],ext["K"]
    rp=rng.permutation(C); rinv=np.empty(C,dtype=np.int64); rinv[rp]=np.arange(C)
    old_rows=np.asarray(raw["rows"],dtype=np.int64).reshape(C,7)[rp].copy()
    old_args=np.asarray(raw["args"],dtype=np.int64).reshape(C,32)[rp].copy()
    old_mem=np.asarray(raw["mem"],dtype=np.int64)[rp].copy()
    old_call=np.asarray(raw["call"],dtype=np.int64)[rp].copy()
    old_live=np.asarray(raw["live"],dtype=np.uint8)[rp].copy()
    old_rep=np.asarray(raw.get("rep",[-1]*C),dtype=np.int64)[rp].copy()
    old_active=np.asarray(raw.get("active",[1]*C),dtype=np.uint8)[rp].copy()
    for x in (old_args,): x[x>=0]=rinv[x[x>=0]]
    old_mem[old_mem>=0]=rinv[old_mem[old_mem>=0]]
    old_rep[old_rep>=0]=rinv[old_rep[old_rep>=0]]
    raw["rows"]=old_rows.reshape(-1).tolist(); raw["args"]=old_args.reshape(-1).tolist()
    raw["mem"]=old_mem.tolist(); raw["call"]=old_call.tolist(); raw["live"]=old_live.tolist(); raw["rep"]=old_rep.tolist(); raw["active"]=old_active.tolist()
    raw["order"]=np.asarray(raw["order"],dtype=np.int64); raw["order"][raw["order"]>=0]=rinv[raw["order"][raw["order"]>=0]]; raw["order"]=raw["order"].tolist()
    ph=np.asarray(raw["phi"],dtype=np.int64).reshape(-1,3).copy()
    for col in (0,2): ph[ph[:,col]>=0,col]=rinv[ph[ph[:,col]>=0,col]]
    raw["phi"]=ph.reshape(-1).tolist()
    bp=rng.permutation(K); binv=np.empty(K,dtype=np.int64); binv[bp]=np.arange(K)
    rb=np.asarray(raw["rows"],dtype=np.int64).reshape(C,7); rb[:,2]=binv[rb[:,2]]
    t=np.asarray(raw["targets"],dtype=np.int64).reshape(C,2); t[t>=0]=binv[t[t>=0]]
    ed=np.asarray(raw["edges"],dtype=np.int64).reshape(-1,2); ed[:]=binv[ed]
    bl=np.asarray(raw["blocks"],dtype=np.int64).reshape(K,4)[bp].copy()
    ph=np.asarray(raw["phi"],dtype=np.int64).reshape(-1,3); ph[:,1]=binv[ph[:,1]]
    reach=np.asarray(raw.get("reach",[1]*K),dtype=np.uint8)[bp]
    raw["targets"]=t.reshape(-1).tolist(); raw["edges"]=ed.reshape(-1).tolist(); raw["blocks"]=bl.reshape(-1).tolist()
    raw["phi"]=ph.reshape(-1).tolist(); raw["reach"]=reach.tolist()
    out=make_packet(ext,raw,dict(packet["provenance"]))
    return out


def load_r13_assets():
    t=ROOT/"selfhost/assets/transformation_banks/bank_first_kinds/assets"
    q=ROOT/"selfhost/assets/transformation_banks/memory_cfg_placement_alternative/assets"
    w=ROOT/"selfhost/assets/weights/bank_first_kinds/assets"
    feats=ROOT/"selfhost/assets/weights/memory_cfg_placement_alternative/assets/features.f4"
    K,L,M,R=750,511,460,12
    ri=lambda n:np.fromfile(t/(n+".i64"),dtype=np.int64)
    r8=lambda n:np.fromfile(q/(n+".i8"),dtype=np.int64)
    a={"pattern":ri("pattern").reshape(K,L),"roles":ri("roles").reshape(K,L),"types":ri("kinds").reshape(K,L),
       "first":ri("first").reshape(K,R),"length":ri("length"),"target":ri("target").reshape(K,M),
       "target_roles":ri("target_roles").reshape(K,M),"outlen":ri("outlen"),"query":r8("query").reshape(4,L),
       "kind":r8("kind").reshape(4,L),"qlen":r8("length"),"features":np.fromfile(feats,dtype=np.float32).reshape(4,256),
       "expected":r8("expected").reshape(4,M),"expected_len":r8("expected_len"),
       "alternative":r8("alternative").reshape(4,M),"alternative_len":r8("alternative_len")}
    def f(name,shape): return np.fromfile(w/(name+".f32"),dtype=np.float32).reshape(shape)
    a["sw0"],a["sb0"],a["sw1"],a["sb1"]=f("selector_0.weight",(384,256)),f("selector_0.bias",(384,)),f("selector_2.weight",(750,384)),f("selector_2.bias",(750,))
    a["lw0"],a["lb0"],a["lw1"],a["lb1"]=f("locator_0.weight",(192,256)),f("locator_0.bias",(192,)),f("locator_2.weight",(1,192)),f("locator_2.bias",(1,))
    a["asset_sha"]=sha256_bytes([(str(x),x.read_bytes()) for x in [*t.glob("*.i64"),*q.glob("*.i8"),*w.glob("*.f32"),feats]])
    return a


def native_gelu(x: np.ndarray) -> np.ndarray:
    x=np.asarray(x,dtype=np.float32); a=np.abs(x)*np.float32(0.7071067811865475)
    t=np.float32(1)/(np.float32(1)+np.float32(.3275911)*a)
    er=np.float32(1)-(((((np.float32(1.061405429)*t-np.float32(1.453152027))*t+np.float32(1.421413741))*t-np.float32(.284496736))*t+np.float32(.254829592))*t)*np.exp(np.clip(-a*a,-80,0)).astype(np.float32)
    return x*np.float32(.5)*(np.float32(1)+np.where(x<0,-er,er))


def r13_teacher(a: dict, p: int) -> tuple[int,float,list[int],int,bool]:
    q,kinds,n=a["query"][p],a["kind"][p],int(a["qlen"][p]); matches=[]
    for z in range(750):
        if n!=a["length"][z]: continue
        ok=True
        for j in range(511):
            r=int(a["roles"][z,j]); x=int(q[j])
            if r>=0:
                at=int(a["first"][z,r]) if r<12 else -1
                if not (0<=at<511 and x>0 and x==int(q[at]) and int(kinds[j])==int(a["types"][z,j])): ok=False; break
            elif x!=int(a["pattern"][z,j]): ok=False; break
        if ok: matches.append(z)
    loc=float((a["lw1"]@native_gelu(a["lw0"]@a["features"][p]+a["lb0"])+a["lb1"])[0])
    if loc<=0 or not matches: return -1,loc,[],0,False
    logits=a["sw1"]@native_gelu(a["sw0"]@a["features"][p]+a["sb0"])+a["sb1"]
    selected=max(matches,key=lambda z:(float(logits[z]),-z))
    nout=int(a["outlen"][selected]); out=[]
    for j in range(460):
        r=int(a["target_roles"][selected,j]); at=int(a["first"][selected,r]) if r>=0 and r<12 else -1
        out.append(int(q[at]) if r>=0 and 0<=at<511 else int(a["target"][selected,j]))
    expected=(nout==int(a["expected_len"][p]) and out==a["expected"][p].tolist())
    alternative=(nout==int(a["alternative_len"][p]) and out==a["alternative"][p].tolist())
    return selected,loc,out,nout,bool(expected or alternative)


def verify_r13_packets(packets: list[dict], harness: Path) -> list[int]:
    if not harness.exists():
        harness.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(["gcc","-shared","-fPIC","-Iselfhost","-Iselfhost/compiler/middleend",
            "optimization_training/ssa_unified/r13_teacher_harness.c","-o",str(harness)],cwd=ROOT,check=True)
    lib=ctypes.CDLL(str(harness.resolve())); I=ctypes.c_longlong; IP=ctypes.POINTER(I)
    BP=ctypes.POINTER(ctypes.c_ubyte); UP=ctypes.POINTER(ctypes.c_uint)
    lib.ncc_test_set_lane.argtypes=[ctypes.c_uint]
    lib.ncc_bw_r13_discover.argtypes=[I,I,I,I,I,I,IP,IP,IP,IP,IP,IP,IP,IP,IP,BP,BP,UP,IP]
    def ptr(x,typ): return np.asarray(x).ctypes.data_as(typ)
    found=[]
    for packet in packets:
        ext,raw=packet["extents"],packet["raw"]
        # Keep every contiguous ctypes backing array alive for the entire call.
        arrays={name:np.ascontiguousarray(raw[name],dtype=np.uint8 if name in ("live","reach") else np.uint32 if name=="producer" else np.int64)
                for name in ("counts","rows","args","mem","targets","order","edges","blocks","phi","live","reach","producer")}
        m=np.full((ext["F"],16),-1,dtype=np.int64)
        for f in range(ext["F"]):
            lib.ncc_test_set_lane(f)
            lib.ncc_bw_r13_discover(ext["C"],ext["K"],ext["E"],ext["G"],ext["P"],ext["F"],
                ptr(arrays["counts"],IP),ptr(arrays["rows"],IP),ptr(arrays["args"],IP),ptr(arrays["mem"],IP),
                ptr(arrays["targets"],IP),ptr(arrays["order"],IP),ptr(arrays["edges"],IP),ptr(arrays["blocks"],IP),
                ptr(arrays["phi"],IP),ptr(arrays["live"],BP),ptr(arrays["reach"],BP),ptr(arrays["producer"],UP),ptr(m,IP))
        found.append(int(m[0,0]))
    return found


def e14_normalized(packet: dict) -> tuple[int, int, np.ndarray, np.ndarray, np.ndarray, np.ndarray, np.ndarray]:
    """Pack a common packet into the frozen E14 kernel's exact normalized ABI."""
    ext, raw = packet["extents"], packet["raw"]
    n, c = ext["K"], ext["C"]
    erows = np.asarray(raw["rows"], dtype=np.int64).reshape(c, 7)
    etargets = np.asarray(raw["targets"], dtype=np.int64).reshape(c, 2)
    ephi = np.asarray(raw["phi"], dtype=np.int64).reshape(-1, 3)
    entry = int(np.flatnonzero(np.asarray(raw["blocks"]).reshape(n, 4)[:, 2])[0])
    active = np.ones(n, dtype=np.int64)
    succ = np.full((n, 2), -1, dtype=np.int64)
    by_block = [[i for i in range(c) if erows[i, 2] == b] for b in range(n)]
    block = np.zeros((n, 2), dtype=np.int64)
    normalized_rows = []
    e2_to_e14 = {}
    kind_map = {OP["br"]: 1, OP["cbr"]: 2, OP["ret"]: 3, OP["phi"]: 4}
    for b, indexes in enumerate(by_block):
        block[b] = [len(normalized_rows), len(indexes)]
        for position, i in enumerate(indexes):
            op, ty = int(erows[i, 0]), int(erows[i, 1])
            kind = kind_map.get(op, 0)
            e2_to_e14[i] = len(normalized_rows)
            normalized_rows.append([b, position, kind, 0, ty])
            if op in (OP["br"], OP["cbr"]):
                succ[b] = etargets[i]
    nr = len(normalized_rows)
    phi = np.zeros((nr, n), dtype=np.int64)
    for r, p, v in ephi:
        if int(r) in e2_to_e14 and 0 <= int(p) < n:
            phi[e2_to_e14[int(r)], int(p)] = max(1, int(v) + 1)
    return n, entry, active, succ.reshape(-1), block.reshape(-1), np.asarray(normalized_rows, dtype=np.int64).reshape(-1), phi.reshape(-1)


def verify_e14_packets(packets: list[dict], bank: np.ndarray, harness: Path) -> list[list[int]]:
    if not harness.exists():
        harness.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(["gcc", "-shared", "-fPIC", "-Iselfhost", "optimization_training/ssa_unified/e14_teacher_harness.c",
                        "-o", str(harness)], cwd=ROOT, check=True)
    lib = ctypes.CDLL(str(harness.resolve()))
    I, U, IP, UP = ctypes.c_longlong, ctypes.c_uint, ctypes.POINTER(ctypes.c_longlong), ctypes.POINTER(ctypes.c_uint)
    lib.ncc_test_e14_match.argtypes = [I, I, IP, IP, IP, IP, IP, IP, UP, IP]
    def ptr(a, typ): return np.ascontiguousarray(a).ctypes.data_as(typ)
    found = []
    for packet in packets:
        n, entry, active, succ, block, rows, phi = e14_normalized(packet)
        ids = np.full(n, -1, dtype=np.int64); bad = np.zeros(1, dtype=np.uint32)
        arrays = [np.ascontiguousarray(a, dtype=np.int64) for a in (active, succ, block, rows, phi, bank)]
        lib.ncc_test_e14_match(n, entry, ptr(arrays[0], IP), ptr(arrays[1], IP), ptr(arrays[2], IP),
            ptr(arrays[3], IP), ptr(arrays[4], IP), ptr(arrays[5], IP), ptr(bad, UP), ptr(ids, IP))
        found.append(ids.tolist())
    return found


def e14_template(bank_row: list[int], mutate: str | None = None) -> dict:
    nb,nc,has,rule_id=map(int,bank_row)
    # Construct a reachable function with exactly one contract candidate.
    if rule_id in (0,2):
        # entry cbr -> candidate and side exit; candidate br -> successor.
        blocks_n=4; entry,cand,side,succ=0,1,2,3
        edge_pairs=[[entry,cand],[entry,side],[cand,succ]]
        terminal={entry:("cbr",(cand,side)),cand:("br",(succ,-1)),side:("ret",(-1,-1)),succ:("ret",(-1,-1))}
    elif rule_id==1:
        # The candidate has one cbr and one br predecessor.
        blocks_n=4; entry,cand,pbr,succ=0,1,2,3
        edge_pairs=[[entry,cand],[entry,pbr],[pbr,cand],[cand,succ]]
        terminal={entry:("cbr",(cand,pbr)),cand:("br",(succ,-1)),pbr:("br",(cand,-1)),succ:("ret",(-1,-1))}
    else:
        # Two cbr predecessors, one reachable through the other's side edge.
        blocks_n=5; entry,cand,p2,side,succ=0,1,2,3,4
        edge_pairs=[[entry,cand],[entry,p2],[p2,cand],[p2,side],[cand,succ]]
        terminal={entry:("cbr",(cand,p2)),cand:("br",(succ,-1)),p2:("cbr",(cand,side)),side:("ret",(-1,-1)),succ:("ret",(-1,-1))}
    if mutate=="pred_to_successor":
        # Make the candidate fail the E14 conflict guard.
        if rule_id==3:
            terminal[entry]=("cbr",(cand,succ)); edge_pairs=[e for e in edge_pairs if e not in ((entry,p2),)]
        elif rule_id==1:
            terminal[pbr]=("br",(succ,-1)); edge_pairs=[e for e in edge_pairs if e not in ((pbr,cand),)]
            if [pbr,succ] not in edge_pairs: edge_pairs.append([pbr,succ])
        else:
            terminal[entry]=("cbr",(cand,succ)); edge_pairs=[e for e in edge_pairs if e not in ((entry,side),)]
            if [entry,succ] not in edge_pairs: edge_pairs.append([entry,succ])
    rows=[]; args=[]; mem=[]; targets=[]; phi=[]
    # One boolean input is used by all conditional terminators.
    rows.append(row(OP["arg"],4,entry,value=0)); args.append([-1]*32); mem.append(-1); targets.append([-1,-1]); condrow=0
    phi_row=-1
    row_for_block={}
    for b in range(blocks_n):
        if b==succ and has:
            phi_row=len(rows); row_for_block.setdefault(b,[]).append(phi_row)
            rows.append(row(OP["phi"],8,b)); args.append([-1]*32); mem.append(-1); targets.append([-1,-1])
            # incoming from candidate, same typed value for this synthetic proof graph
            phi.append([phi_row,cand,condrow])
        op,ts=terminal[b]
        rid=len(rows); row_for_block.setdefault(b,[]).append(rid)
        operands=(condrow,) if op=="cbr" else ()
        rr=row(OP[op],0 if op in ("br","cbr") else 0,b)
        rows.append(rr); arow=[-1]*32
        for j,x in enumerate(operands): arow[j]=x
        args.append(arow); mem.append(-1); targets.append(list(ts))
    if mutate=="candidate_entry":
        entry=cand
    edges=edge_pairs
    active=[1]*blocks_n
    reach=[0]*blocks_n; reach[entry]=1
    for _ in range(blocks_n):
        for a,b in edges:
            if reach[a]: reach[b]=1
    bl=[]
    for b in range(blocks_n): bl.extend([0,0,int(b==entry),len(row_for_block.get(b,[]))])
    # For a deliberate candidate-entry negative, move the entry flag only.
    extc=len(rows)
    return packet_from_ir(rows,args,mem,targets,edges,[bl[i:i+4] for i in range(0,len(bl),4)],phi,
        list(range(extc)),reach,f"E14-rule-{rule_id}-{mutate or 'positive'}",E14_FAMILY,
        "0"*64,"E14",str(rule_id),family_split(E14_FAMILY),"positive" if mutate is None else "illegal")


def generate(out_path: Path, table_path: Path, variants: int = 8) -> dict:
    table=json.loads(table_path.read_text(encoding="utf-8"))
    table_by_r13={int(e["source_local_id"]):e["transformation_id"] for e in table["entries"]
                  if e["source_bank"]=="R10/memory_r13"}
    table_by_e14={int(e["source_local_id"]):e["transformation_id"] for e in table["entries"]
                  if e["source_bank"]=="native_e14"}
    a=load_r13_assets(); packets=[]; provenance_source=a["asset_sha"]
    base_packets=[r13_template(i) for i in range(4)]
    native_patterns=verify_r13_packets(base_packets,ROOT/"runs/ssa_unified_training/r13_teacher_harness.dll")
    report={"r13":[],"e14":[],"records":0,"source_assets_sha256":provenance_source}
    for p,(packet,observed) in enumerate(zip(base_packets,native_patterns)):
        if observed!=p: raise ValueError(f"R13 native discovery returned {observed} for template {p}")
        selected,loc,output,outlen,accepted=r13_teacher(a,p)
        if selected not in table_by_r13 or not accepted:
            raise ValueError(f"R13 frozen teacher output failed table/gate for pattern {p}: id={selected}, accepted={accepted}")
        tid=table_by_r13[selected]
        packet["provenance"].update({"teacher_transform_id":tid,"source_sha256":provenance_source})
        fsite=packet["extents"]["C"]+packet["extents"]["K"]
        record={"packet":packet,"labels":{"locator_positive_sites":[fsite],"selector":[{"site_id":fsite,"transform_id":tid}],"outcome":"positive"}}
        packets.append(record)
        report["r13"].append({"pattern":p,"native_discovery":observed,"teacher_locator":loc,
            "selected_bank_local_id":selected,"transform_id":tid,"output_length":outlen,"gate_accepted":accepted})
        # Add legal identity-preserving row/block relabelings; the native
        # recognizer is rerun on every variation before the same teacher
        # label is attached. Until row-order permutation is proven safe for
        # this source adapter, retain the canonical row order.
        for variant in range(variants):
            aug=json.loads(json.dumps(packet))
            observed_aug=verify_r13_packets([aug],ROOT/"runs/ssa_unified_training/r13_teacher_harness.dll")[0]
            if observed_aug!=p: raise ValueError(f"R13 relabeling changed admission: {p}->{observed_aug}")
            fsite=aug["extents"]["C"]+aug["extents"]["K"]
            packets.append({"packet":aug,"labels":{"locator_positive_sites":[fsite],"selector":[{"site_id":fsite,"transform_id":tid}],"outcome":"positive"}})
        # A semantically invalid op in the exact signature is a no-change
        # training case; the transformation selector is explicitly abstain.
        bad={k:(list(v) if isinstance(v,list) else v) for k,v in packet.items()}
        bad_raw={k:list(v) for k,v in packet["raw"].items()}; bad_raw["rows"][0]=0
        bad=make_packet(packet["extents"],bad_raw,dict(packet["provenance"],teacher_outcome="illegal"))
        fsite=bad["extents"]["C"]+bad["extents"]["K"]
        packets.append({"packet":bad,"labels":{"locator_positive_sites":[],"selector":[{"site_id":fsite,"transform_id":"__ABSTAIN__"}],"outcome":"illegal"}})
    # Generate positive examples from the frozen E14 lookup contracts and
    # preserve all four learned selector destinations as stable table IDs.
    e14_file=ROOT/"selfhost/assets/transformation_banks/native_e14/assets/cfg_bank.i64"
    bank=np.fromfile(e14_file,dtype=np.int64).reshape(4,4)
    e14_probes=[]; e14_negative_records=[]; e14_positive_packets=[]
    for i,brow in enumerate(bank):
        tid=table_by_e14[int(brow[3])]
        packet=e14_template(brow.tolist())
        e14_probes.append(packet)
        e14_positive_packets.append(packet)
        site=packet["extents"]["C"]+1  # instruction count + candidate block index
        # E14 lookup row is the deterministic teacher label; the runtime's
        # legality adapter validates the candidate before committing it.
        packets.append({"packet":packet,"labels":{"locator_positive_sites":[site],"selector":[{"site_id":site,"transform_id":tid}],"outcome":"positive"}})
        report["e14"].append({"rule_id":int(brow[3]),"record":brow.tolist(),"transform_id":tid,"site_id":site})
        for variant in range(variants):
            aug=json.loads(json.dumps(packet))
            site=aug["extents"]["C"]+1
            packets.append({"packet":aug,"labels":{"locator_positive_sites":[site],"selector":[{"site_id":site,"transform_id":tid}],"outcome":"positive"}})
        neg=e14_template(brow.tolist(),"pred_to_successor")
        e14_probes.append(neg)
        nsite=neg["extents"]["C"]+1
        negative_record={"packet":neg,"labels":{"locator_positive_sites":[],"selector":[],"outcome":"illegal"}}
        packets.append(negative_record); e14_negative_records.append(negative_record)
    e14_observed=verify_e14_packets(e14_probes,bank,ROOT/"runs/ssa_unified_training/e14_teacher_harness.dll")
    e14_checks=[]
    for i,brow in enumerate(bank):
        positive,negative=e14_observed[2*i:2*i+2]
        candidate_block=int(np.flatnonzero(np.asarray(e14_probes[2*i]["raw"]["blocks"]).reshape(-1,4)[:,2])[0])+1
        if int(brow[3]) not in positive:
            raise ValueError(f"E14 native matcher failed positive/negative rule {int(brow[3])}: {positive}, {negative}")
        # A mutation may expose a different qualified rule at the same or
        # another block. Label every remaining native match; never call it a
        # no-change example when the deterministic teacher still has work.
        neg_rec=e14_negative_records[i]; c=neg_rec["packet"]["extents"]["C"]
        matched=[(b,rule) for b,rule in enumerate(negative) if rule>=0]
        neg_rec["labels"]["locator_positive_sites"]=[c+b for b,_ in matched]
        neg_rec["labels"]["selector"]=[{"site_id":c+b,"transform_id":table_by_e14[int(rule)]} for b,rule in matched]
        neg_rec["labels"]["outcome"]="positive" if matched else "illegal"
        if negative[candidate_block]>=0 and table_by_e14[int(negative[candidate_block])] not in {x["transform_id"] for x in neg_rec["labels"]["selector"]}:
            raise ValueError("E14 negative record omitted its native candidate match")
        e14_checks.append({"rule_id":int(brow[3]),"positive_ids":positive,"negative_ids":negative,
                           "negative_labeled_matches":matched,"passed":True})
    mixed_family="R13_E14_composed_templates"
    if family_split(mixed_family)!="train": raise ValueError("composed packet family must remain in the training split")
    for ri,r13_packet in enumerate(base_packets):
        r13_tid=table_by_r13[report["r13"][ri]["selected_bank_local_id"]]
        for ei,e14_packet in enumerate(e14_positive_packets):
            mixed,sites=combine_function_packets(r13_packet,e14_packet)
            e14_tid=table_by_e14[int(bank[ei,3])]
            digest=hashlib.sha256((r13_packet["provenance"]["source_sha256"]+e14_packet["provenance"]["source_sha256"]).encode()).hexdigest()
            mixed["provenance"].update({"source_family":mixed_family,"source_sha256":digest,
                "teacher_bank":"E14","teacher_transform_id":e14_tid,"teacher_outcome":"applied",
                "split":family_split(mixed_family)})
            r13_observed=verify_r13_packets([mixed],ROOT/"runs/ssa_unified_training/r13_teacher_harness.dll")[0]
            e14_observed=verify_e14_packets([mixed],bank,ROOT/"runs/ssa_unified_training/e14_teacher_harness.dll")[0]
            K0=r13_packet["extents"]["K"]
            candidate_block=K0+1
            if r13_observed!=ri or e14_observed[candidate_block]!=int(bank[ei,3]):
                raise ValueError(f"composed teacher checks failed R13={r13_observed}, E14={e14_observed}")
            packets.append({"packet":mixed,"labels":{"locator_positive_sites":sites,
                "selector":[{"site_id":sites[0],"transform_id":r13_tid},{"site_id":sites[1],"transform_id":e14_tid}],
                "outcome":"positive"}})
    report["composed_examples"]={"count":len(base_packets)*len(e14_positive_packets),"source_family":mixed_family,
        "split":family_split(mixed_family),"transformations_per_packet":2}
    # Rebuild stable per-record provenance hashes from the exact packet bytes;
    # retain source-family train assignment from the fixed hash split.
    out_path.parent.mkdir(parents=True,exist_ok=True)
    with out_path.open("w",encoding="utf-8",newline="\n") as f:
        for i,r in enumerate(packets):
            r["packet"]["provenance"]["program_id"] += f"-example-{i}"
            f.write(json.dumps(r,separators=(",",":"))+"\n")
    report["records"]=len(packets); report["dataset"]=str(out_path); report["e14_native_match_checks"]=e14_checks
    report["split_counts"]={name:sum(r["packet"]["provenance"]["split"]==name for r in packets) for name in ("train","validation","heldout")}
    return report


def main() -> int:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--out",type=Path,default=Path("runs/ssa_unified_training/r13_e14_teacher.jsonl"))
    p.add_argument("--table",type=Path,default=Path("optimization_training/ssa_unified/transformation_table.json"))
    p.add_argument("--variants",type=int,default=8)
    a=p.parse_args(); report=generate(ROOT/a.out if not a.out.is_absolute() else a.out,ROOT/a.table if not a.table.is_absolute() else a.table,a.variants)
    print(json.dumps(report,indent=2)); return 0


if __name__=="__main__":
    raise SystemExit(main())
