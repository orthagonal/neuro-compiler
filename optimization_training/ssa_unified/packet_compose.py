"""Compose independent single-function common SSA packets for offline inference checks."""
from __future__ import annotations

import hashlib
import numpy as np

try:
    from .common_packet import make_packet
except ImportError:
    from common_packet import make_packet


def combine_function_packets(first: dict, second: dict) -> tuple[dict, list[int]]:
    ea, eb = first["extents"], second["extents"]
    ra, rb = first["raw"], second["raw"]
    C0,K0,F0=ea["C"],ea["K"],ea["F"]
    C,K,F=ea["C"]+eb["C"],ea["K"]+eb["K"],ea["F"]+eb["F"]
    def joined(name: str, dtype=np.int64):
        a=np.asarray(ra[name],dtype=dtype).copy(); b=np.asarray(rb[name],dtype=dtype).copy()
        if name=="rows":
            a=a.reshape(ea["C"],7); b=b.reshape(eb["C"],7).copy(); b[:,2]+=K0; b[:,3]+=F0
            return np.concatenate((a,b)).reshape(-1).tolist()
        if name in ("args","mem","rep"):
            b[b>=0]+=C0
        elif name=="call": b[b>=0]+=F0
        elif name=="targets": b[b>=0]+=K0
        elif name=="order": b[b>=0]+=C0
        elif name=="edges": b[b>=0]+=K0
        elif name=="blocks":
            a=a.reshape(ea["K"],4); b=b.reshape(eb["K"],4).copy(); b[:,0]+=F0
            return np.concatenate((a,b)).reshape(-1).tolist()
        elif name=="phi":
            b=b.reshape(eb["P"],3).copy(); b[:,0]+=C0; b[:,1]+=K0; b[:,2]+=C0
            return np.concatenate((a.reshape(ea["P"],3),b)).reshape(-1).tolist()
        return np.concatenate((a,b)).tolist()
    ext={"B":1,"C":C,"E":ea["E"]+eb["E"],"K":K,"F":F,
         "G":ea["G"]+eb["G"],"P":ea["P"]+eb["P"],"O":max(ea["O"],eb["O"])}
    raw={name:joined(name) for name in ("counts","rows","args","targets","mem","call","order","edges","blocks","phi","live")}
    raw["counts"]=[C,ra["counts"][1]+rb["counts"][1],K,ra["counts"][3]+rb["counts"][3],ext["P"],ext["G"],0,F]
    raw["producer"]=[0]
    for name in ("active","reach"):
        if name in ra and name in rb: raw[name]=joined(name,np.uint8)
    provenance={"program_id":"combined-R13-E14-functions","source_family":"combined_R13_E14_synthetic",
        "source_sha256":hashlib.sha256((first["provenance"]["source_sha256"]+second["provenance"]["source_sha256"]).encode()).hexdigest(),
        "teacher_bank":"R13+E14","teacher_transform_id":"mixed","split":"not_training"}
    packet=make_packet(ext,raw,provenance)
    C0,K0=ea["C"],ea["K"]
    return packet,[C+K,C+K0+1]
