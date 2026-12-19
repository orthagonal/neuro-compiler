"""Lossless serializer/validator for the common experimental SSA input."""
from __future__ import annotations

from typing import Any

SCHEMA = "ssa-packet-graph-v1"
PACKET_ARRAYS = {
    "counts": (8, "i64"), "rows": (7, "i64"), "args": (32, "i64"),
    "targets": (2, "i64"), "mem": (1, "i64"), "call": (1, "i64"),
    "order": (1, "i64"), "edges": (2, "i64"), "blocks": (4, "i64"),
    "phi": (3, "i64"), "live": (1, "u8"), "producer": (1, "u32"),
}
OPTIONAL_ARRAYS = {"active": (1, "u8"), "reach": (1, "u8"),
                   "rep": (1, "i64"), "accepted": (1, "u8")}


def _int_list(value: Any, name: str, max_value: int | None = None) -> list[int]:
    if not isinstance(value, (list, tuple)):
        raise ValueError(f"{name} must be an integer array")
    out = []
    for i, item in enumerate(value):
        if isinstance(item, bool) or not isinstance(item, int):
            raise ValueError(f"{name}[{i}] is not an integer")
        if max_value is not None and not 0 <= item <= max_value:
            raise ValueError(f"{name}[{i}] is outside its unsigned range")
        out.append(item)
    return out


def _shape(extents: dict[str, int], field: str) -> int:
    factor, _dtype = PACKET_ARRAYS.get(field, OPTIONAL_ARRAYS.get(field, (1, "i64")))
    if field == "counts": return extents["B"] * factor
    if field == "rows": return extents["B"] * extents["C"] * factor
    if field == "args": return extents["B"] * extents["C"] * factor
    if field in ("targets", "mem", "call", "live", "rep", "active"):
        return extents["B"] * extents["C"] * factor
    if field == "order": return extents["B"] * extents["E"] * factor
    if field == "edges": return extents["B"] * extents["G"] * factor
    if field == "blocks": return extents["B"] * extents["K"] * factor
    if field == "phi": return extents["B"] * extents["P"] * factor
    if field == "reach": return extents["B"] * extents["K"] * factor
    if field == "accepted": return extents["B"] * extents["A"] * factor
    if field == "producer": return extents["B"]
    raise ValueError(f"unknown packet field: {field}")


def validate_extents(extents: dict[str, Any]) -> dict[str, int]:
    names = ("B", "C", "E", "K", "F", "G", "P", "O")
    if not isinstance(extents, dict) or set(extents) not in (set(names), set(names) | {"A"}):
        raise ValueError("extents must contain B,C,E,K,F,G,P,O and optional A for finalized accepted metadata")
    out = {}
    for k in names + ("A",):
        v = extents.get(k, 0)
        if isinstance(v, bool) or not isinstance(v, int):
            raise ValueError(f"extent {k} must be an integer")
        if v < (1 if k in ("B", "C", "K", "F") else 0):
            raise ValueError(f"extent {k} is below its minimum")
        out[k] = v
    return out


def _derive_sites(ext: dict[str, int], raw: dict[str, list[int]]) -> tuple[list[dict], list[dict]]:
    B,C,K,F,G=ext["B"],ext["C"],ext["K"],ext["F"],ext["G"]
    instruction_n=B*C; block_base=instruction_n; function_base=block_base+B*K
    edge_base=function_base+B*F
    sites=[]
    for q in range(instruction_n): sites.append({"site_id":q,"kind":"instruction","source_index":q,"anchor_row":q})
    for q in range(B*K): sites.append({"site_id":block_base+q,"kind":"block","source_index":q})
    for q in range(B*F): sites.append({"site_id":function_base+q,"kind":"function","source_index":q})
    for q in range(B*G): sites.append({"site_id":edge_base+q,"kind":"edge","source_index":q})
    if "accepted" in raw:
        for q in range(B*ext["A"]):
            sites.append({"site_id":len(sites),"kind":"acceptance","source_index":q})
    rel=[]
    def add(kind,src,dst,port=None,source_index=None):
        if src<0 or dst<0:return
        r={"kind":kind,"src":src,"dst":dst}
        if port is not None:r["port"]=port
        if source_index is not None:r["source_index"]=source_index
        rel.append(r)
    # Ordered operands and explicit memory/call dependencies are separate relations.
    args=raw["args"]
    for row in range(instruction_n):
        batch=row//C; local=row%C
        for port,value in enumerate(args[row*32:(row+1)*32]):
            if 0<=value<C:add("operand",batch*C+value,row,port,row*32+port)
        value=raw["mem"][row]
        if 0<=value<C:add("memory",batch*C+value,row,None,row)
        callee=raw["call"][row]
        if 0<=callee<F:add("call_target",row,function_base+batch*F+callee,None,row)
    # CFG block sites are distinct from SSA value sites.
    for q in range(B*G):
        a,z=raw["edges"][q*2:q*2+2]
        batch=q//G
        if 0<=a<K and 0<=z<K:add("cfg",block_base+batch*K+a,block_base+batch*K+z,None,q)
    for q in range(B*K):
        batch=q//K
        owner=raw["blocks"][q*4]
        if 0<=owner<F:add("function_member",block_base+q,function_base+batch*F+owner,None,q)
    for q in range(B*C):
        a,z=raw["targets"][q*2:q*2+2]
        b=q//C
        for port,v in enumerate((a,z)):
            if 0<=v<K:add("branch_target",q,block_base+b*K+v,port,q*2+port)
    for q in range(B*ext["P"]):
        row,block,value=raw["phi"][q*3:q*3+3]
        b=q//ext["P"] if ext["P"] else 0
        if 0<=row<C and 0<=value<C and 0<=block<K:
            add("phi_input",b*C+value,b*C+row,block,q)
    # Event sequence is preserved with explicit adjacent order links.
    E=ext["E"]
    for b in range(B):
        seq=raw["order"][b*E:(b+1)*E]
        for j,(a,z) in enumerate(zip(seq,seq[1:])):
            if 0<=a<C and 0<=z<C:add("event_order",b*C+a,b*C+z,None,b*E+j)
    # Row-to-block and row-to-function membership follows the native row layout.
    for q in range(instruction_n):
        block,function=raw["rows"][q*7+2:q*7+4]
        b=q//C
        local_row=q%C
        if 0<=block<K:add("function_member",b*C+local_row,block_base+b*K+block,None,q)
        if 0<=function<F:add("function_member",b*C+local_row,function_base+b*F+function,None,q)
    return sites,rel


def make_packet(extents: dict[str, Any], raw_arrays: dict[str, Any], provenance: dict[str, Any]) -> dict:
    """Validate and serialize one exact packet; never reindex or normalize payloads."""
    ext=validate_extents(extents)
    if not isinstance(raw_arrays,dict):raise ValueError("raw_arrays must be an object")
    missing=set(PACKET_ARRAYS)-set(raw_arrays)
    if missing:raise ValueError("missing packet arrays: "+", ".join(sorted(missing)))
    extra=set(raw_arrays)-set(PACKET_ARRAYS)-set(OPTIONAL_ARRAYS)
    if extra:raise ValueError("unknown packet arrays: "+", ".join(sorted(extra)))
    raw={}
    for k,(_n,dtype) in {**PACKET_ARRAYS,**OPTIONAL_ARRAYS}.items():
        if k not in raw_arrays:continue
        vals=_int_list(raw_arrays[k],k,255 if dtype=="u8" else 4294967295 if dtype=="u32" else None)
        expected=_shape(ext,k)
        if len(vals)!=expected:raise ValueError(f"{k} has {len(vals)} entries, expected {expected}")
        raw[k]=vals
    if not isinstance(provenance,dict) or not all(k in provenance for k in ("program_id","source_family","source_sha256","teacher_bank","teacher_transform_id","split")):
        raise ValueError("provenance is incomplete")
    sites,relations=_derive_sites(ext,raw)
    return {"schema":SCHEMA,"extents":ext,"raw":raw,"sites":sites,"relations":relations,"provenance":dict(provenance)}


def raw_packet(packet: dict) -> dict:
    """Return an independent raw-array copy for exact round-trip checks."""
    if packet.get("schema")!=SCHEMA:raise ValueError("unsupported SSA packet schema")
    return {k:list(v) for k,v in packet["raw"].items()}
