"""Append teacher-derived E6 and K5 examples to the R13/E14 common packet set."""
from __future__ import annotations

import argparse
import ctypes
import hashlib
import json
import subprocess
from pathlib import Path

import numpy as np

try:
    from .build_teacher_dataset import OP, packet_from_ir
    from .common_packet import make_packet
    from .packet_compose import combine_function_packets
    from .train_incremental import family_split
    from .deterministic_selector import expand_rotate_graph
except ImportError:
    from build_teacher_dataset import OP, packet_from_ir
    from common_packet import make_packet
    from packet_compose import combine_function_packets
    from train_incremental import family_split
    from deterministic_selector import expand_rotate_graph

ROOT=Path(__file__).resolve().parents[2]
K5_BANK=ROOT/"optimization_training/banks/legacy/ssa/R7_ssa/bank.json"
K5_CKPT=ROOT/"optimization_training/banks/legacy/ssa/R7_ssa/checkpoint.pt"
K5_FAMILY="K5_R7_ssa_xxhash"
E6_FAMILY="native_e6_boolean_branch_contract"
OP_MAP={"input":OP["arg"],"const":OP["const"],"add":7,"sub":8,"mul":9,
        "and":14,"or":15,"xor":16,"shl":17,"ashr":18,"lshr":19}
TY={32:6,64:8}
NATIVE_BOOL=33
NATIVE_COPY=4


def e6_template(t:int=8,negative:bool=False)->dict:
    rows=[[OP["arg"],t,0,0,0,0,0],
          [NATIVE_BOOL,6,0,0,0,0,0],
          [OP["cbr"],0,0,0,0,0,0],
          [OP["ret"],0,1,0,0,0,0],
          [OP["ret"],0,2,0,0,0,0]]
    args=[[-1]*32 for _ in rows]
    args[1][0]=0; args[2][0]=0 if negative else 1
    targets=[[-1,-1],[-1,-1],[1,2],[-1,-1],[-1,-1]]
    if negative: rows[1][0]=NATIVE_COPY
    edges=[[0,1],[0,2]]; blocks=[[0,0,1,3],[0,0,0,1],[0,0,0,1]]
    return packet_from_ir(rows,args,[-1]*5,targets,edges,blocks,[],list(range(5)),[1,1,1],
        f"E6-bool-branch-{t}-{'negative' if negative else 'positive'}",E6_FAMILY,
        hashlib.sha256((ROOT/"selfhost/assets/transformation_banks/native_e6/assets/ssa_program.i64").read_bytes()).hexdigest(),
        "E6","",family_split(E6_FAMILY),"illegal" if negative else "applied")


def verify_e6(packets:list[dict],harness:Path)->list[list[dict]]:
    if not harness.exists():
        harness.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(["gcc","-shared","-fPIC","-Iselfhost","optimization_training/ssa_unified/e6_teacher_harness.c",
                        "-o",str(harness)],cwd=ROOT,check=True)
    lib=ctypes.CDLL(str(harness.resolve()))
    I=ctypes.c_longlong; BP=ctypes.POINTER(ctypes.c_ubyte); UP=ctypes.POINTER(ctypes.c_uint)
    IP=ctypes.POINTER(ctypes.c_longlong); FP=ctypes.POINTER(ctypes.c_float)
    lib.ncc_test_e6_collect.argtypes=[I,I,I,IP,IP,IP,IP,IP,IP,IP,BP,UP,BP,BP,FP,IP,IP,IP]
    result=[]
    for packet in packets:
        ext,raw=packet["extents"],packet["raw"]; C,E,P=ext["C"],ext["E"],ext["P"]
        names=("counts","rows","args","mem","call","order","phi","live","producer")
        arrays={n:np.ascontiguousarray(raw[n],dtype=np.uint8 if n=="live" else np.uint32 if n=="producer" else np.int64) for n in names}
        cand=np.zeros(C,dtype=np.uint8); legal=np.zeros(C,dtype=np.uint8); feats=np.zeros((C,24),dtype=np.float32)
        producer=np.full(C,-1,dtype=np.int64); value=np.full(C,-1,dtype=np.int64); dest=np.full(C,-1,dtype=np.int64)
        ptr=lambda a,t:a.ctypes.data_as(t)
        lib.ncc_test_e6_collect(C,E,P,ptr(arrays["counts"],IP),ptr(arrays["rows"],IP),ptr(arrays["args"],IP),
            ptr(arrays["mem"],IP),ptr(arrays["call"],IP),ptr(arrays["order"],IP),ptr(arrays["phi"],IP),
            ptr(arrays["live"],BP),ptr(arrays["producer"],UP),ptr(cand,BP),ptr(legal,BP),ptr(feats,FP),
            ptr(producer,IP),ptr(value,IP),ptr(dest,IP))
        result.append([{"row":i,"candidate":int(cand[i]),"legal":int(legal[i]),"features":feats[i].tolist(),
                        "producer":int(producer[i]),"value":int(value[i]),"destination":int(dest[i])} for i in range(C) if cand[i]])
    return result


def signed_literal(value, width):
    value=int(value)&((1<<width)-1)
    return value-(1<<width) if value>=(1<<(width-1)) else value


def k5_packet(record:dict,source_sha:str)->dict:
    graph=expand_rotate_graph(record["before"]); width=int(record["width"]); ty=TY[width]
    nodes=graph["nodes"]; row_of={}; rows=[]; args=[]; mem=[]; targets=[]
    for node in nodes:
        op=node["op"]
        if op not in OP_MAP: raise ValueError(f"unsupported K5 opcode {op}")
        rowid=len(rows); row_of[int(node["id"])]=rowid
        value=0
        if op=="input": value=int(node.get("attrs",{}).get("port",node.get("attrs",{}).get("position",0)))
        elif op=="const": value=signed_literal(node.get("attrs",{}).get("value",0),width)
        rows.append([OP_MAP[op],ty,0,0,0,value,0])
        a=[-1]*32
        for j,arg in enumerate(node.get("operands",[])):
            if j>=32: raise ValueError("K5 operand arity exceeds E2 argument capacity")
            a[j]=row_of[int(arg)]
        args.append(a);mem.append(-1);targets.append([-1,-1])
    output=graph["outputs"][0]; root=row_of[int(output)]
    ret=len(rows); rows.append([OP["ret"],ty,0,0,0,0,0]); a=[-1]*32;a[0]=root
    args.append(a);mem.append(-1);targets.append([-1,-1])
    c=len(rows)
    return packet_from_ir(rows,args,mem,targets,[],[[0,0,1,c]],[],list(range(c)),[1],
        f"K5-{record['candidate_id']}",K5_FAMILY,source_sha,"K5",record["candidate_id"],family_split(K5_FAMILY),"applied")


def no_change_packet()->dict:
    rows=[[OP["arg"],8,0,0,0,0,0],[OP["ret"],8,0,0,0,0,0]];args=[[-1]*32 for _ in rows];args[1][0]=0
    return packet_from_ir(rows,args,[-1,-1],[[-1,-1],[-1,-1]],[],[[0,0,1,2]],[],[0,1],[1],
        "K5-no-change-input-return",K5_FAMILY,hashlib.sha256(K5_BANK.read_bytes()).hexdigest(),
        "K5","__ABSTAIN__",family_split(K5_FAMILY),"no_change")


def add(data_path:Path,table_path:Path,variants:int=2)->dict:
    table=json.loads(table_path.read_text(encoding="utf-8"))
    id_by_e6=next(e["transformation_id"] for e in table["entries"] if e["source_bank"]=="native_e6")
    k5_ids={int(e["source_local_id"]):e["transformation_id"] for e in table["entries"]
            if e["source_bank"]=="R7/ssa" and e["qualification"]=="qualified_experimental"}
    base=[json.loads(line) for line in data_path.read_text(encoding="utf-8").splitlines() if line.strip()]
    records=[];e6pos=[e6_template(t) for t in (6,8)];e6neg=e6_template(8,True)
    observed=verify_e6(e6pos+[e6neg],ROOT/"runs/ssa_unified_training/e6_teacher_harness.dll")
    for packet,result in zip(e6pos,observed[:2]):
        hits=[x for x in result if x["legal"]]
        if len(hits)!=1 or hits[0]["row"]!=2 or hits[0]["producer"]!=1 or hits[0]["value"]!=0:
            raise ValueError(f"E6 native collector rejected positive template: {hits}")
        site=2
        for _ in range(variants):
            records.append({"packet":packet,"labels":{"locator_positive_sites":[site],"selector":[{"site_id":site,"transform_id":id_by_e6}],"outcome":"positive"}})
    if any(x["candidate"] for x in observed[2]): raise ValueError("E6 negative template unexpectedly matches")
    negsite=e6neg["extents"]["C"]+e6neg["extents"]["K"]
    records.append({"packet":e6neg,"labels":{"locator_positive_sites":[],"selector":[{"site_id":negsite,"transform_id":"__ABSTAIN__"}],"outcome":"illegal"}})

    source=json.loads(K5_BANK.read_text(encoding="utf-8"));source_sha=hashlib.sha256(K5_BANK.read_bytes()).hexdigest()
    source_to_local={int(x["source_local_id"]):x["transformation_id"] for x in table["entries"]
                     if x["source_bank"]=="R7/ssa" and x["qualification"]=="qualified_experimental"}
    k5_report={"total_proved":0,"supported_translated":0,"unsupported":0,"records":0,"proof_hashes":[]}
    for local,teacher in enumerate(source):
        if teacher.get("verification",{}).get("status")=="proved":k5_report["total_proved"]+=1
        try: packet=k5_packet(teacher,source_sha)
        except (KeyError,ValueError,TypeError):
            k5_report["unsupported"]+=1;continue
        if local not in source_to_local:
            raise ValueError(f"K5 candidate {local} translated but has no active table ID")
        if teacher["verification"].get("status")!="proved": raise ValueError(f"K5 source {local} lacks SMT proof")
        root=packet["extents"]["C"]-1
        site=root
        records.append({"packet":packet,"labels":{"locator_positive_sites":[site],
            "selector":[{"site_id":site,"transform_id":source_to_local[local]}],"outcome":"positive"}})
        k5_report["supported_translated"]+=1;k5_report["records"]+=1
        k5_report["proof_hashes"].append(teacher["verification"]["proof_sha256"])
    # A shared no-change example explicitly trains abstention for K5.
    packet=no_change_packet(); site=packet["extents"]["C"]+packet["extents"]["K"]
    records.append({"packet":packet,"labels":{"locator_positive_sites":[],"selector":[{"site_id":site,"transform_id":"__ABSTAIN__"}],"outcome":"no_change"}})

    # Put one verified opportunity from each family into the same packet while
    # retaining every translated K5 recipe label. This trains the shared pair
    # on simultaneous opportunities, not only isolated family examples.
    by_bank={}
    for item in base+records:
        bank=item["packet"]["provenance"]["teacher_bank"]
        if bank in ("R13","E14","E6","K5") and item["labels"]["outcome"]=="positive" and bank not in by_bank:
            by_bank[bank]=item
    if set(by_bank)!={"R13","E14","E6","K5"}:
        raise ValueError(f"cannot compose all SSA banks; positive templates found for {sorted(by_bank)}")
    k5_positives=[item for item in records if item["packet"]["provenance"]["teacher_bank"]=="K5"
                  and item["labels"]["outcome"]=="positive"]
    for index,k5 in enumerate(k5_positives):
        parts=[by_bank[bank] for bank in ("R13","E14","E6")]+[k5]
        combined=None; offsets=[]; labels=[]
        for item in parts:
            if combined is None:
                combined=item["packet"]; offset=0
            else:
                offset=combined["extents"]["C"]
                combined,_=combine_function_packets(combined,item["packet"])
            offsets.append(offset)
            labels.extend({"site_id":entry["site_id"]+offset,"transform_id":entry["transform_id"]}
                          for entry in item["labels"]["selector"] if entry["transform_id"]!="__ABSTAIN__")
        tid=k5["labels"]["selector"][0]["transform_id"]
        combined["provenance"].update({"program_id":f"K5-four-bank-composed-{index}",
            "source_family":K5_FAMILY,"teacher_bank":"K5","teacher_transform_id":tid,
            "split":family_split(K5_FAMILY),"teacher_outcome":"applied"})
        records.append({"packet":combined,"labels":{"locator_positive_sites":[x["site_id"] for x in labels],
            "selector":labels,"outcome":"positive"}})
    for i,item in enumerate(records):
        item["packet"]["provenance"]["program_id"]+=f"-next-bank-example-{i}"
    out=base+records
    data_path.write_text("".join(json.dumps(r,separators=(",",":"))+"\n" for r in out),encoding="utf-8",newline="\n")
    return {"input_records":len(base),"added_records":len(records),"composed_four_family_records":len(k5_positives),"final_records":len(out),
        "e6_positive_templates":len(e6pos),"e6_negative_native_matches":observed[2],"k5":k5_report,
        "families_added":{"E6":E6_FAMILY,"K5":K5_FAMILY},"split_counts":{
            s:sum(r["packet"]["provenance"]["split"]==s for r in out) for s in ("train","validation","heldout")}}


def main()->int:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--data",type=Path,default=Path("runs/ssa_unified_training/r13_e14_teacher.jsonl"))
    p.add_argument("--table",type=Path,default=Path("optimization_training/ssa_unified/transformation_table.json"))
    p.add_argument("--out",type=Path,default=Path("runs/ssa_unified_training_e6_k5/r13_e14_e6_k5_teacher.jsonl"))
    p.add_argument("--variants",type=int,default=2)
    a=p.parse_args();source=ROOT/a.data if not a.data.is_absolute() else a.data
    target=ROOT/a.out if not a.out.is_absolute() else a.out;table=ROOT/a.table if not a.table.is_absolute() else a.table
    target.parent.mkdir(parents=True,exist_ok=True)
    if target.resolve()==source.resolve():raise ValueError("extension output must preserve the R13/E14 dataset")
    source_copy=target.with_suffix(".base.jsonl");source_copy.write_bytes(source.read_bytes())
    report=add(source_copy,table,a.variants);target.write_bytes(source_copy.read_bytes())
    print(json.dumps({**report,"dataset":str(target)},indent=2));return 0


if __name__=="__main__":raise SystemExit(main())
