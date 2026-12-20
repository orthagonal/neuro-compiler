"""Run the experimental unified SSA locator/selector on a compiler SSA trace.

This is a qualification probe for the exact compiler tensor snapshot. It does
not modify compiler state or claim that the native compiler has integrated the
experimental bank.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path

import numpy as np
import torch

from common_packet import make_packet
from experimental_runtime import UnifiedSSABank
from model import SSASelector, packet_tensors


def read_i64(root: Path, stem: str, width: int | None = None) -> list[int]:
    values = np.fromfile(root / stem, dtype="<i8")
    if width is not None and values.size % width:
        raise ValueError(f"{stem} has {values.size} values; expected a multiple of {width}")
    return values.astype(np.int64, copy=False).tolist()


def read_u8(root: Path, stem: str) -> list[int]:
    return np.fromfile(root / stem, dtype=np.uint8).astype(np.uint8, copy=False).tolist()


def read_u32(root: Path, stem: str) -> list[int]:
    return np.fromfile(root / stem, dtype="<u4").astype(np.uint32, copy=False).tolist()


def load_packet(root: Path, unit: int, prefix: str) -> dict:
    stem = f"unit{unit}_{prefix}_"
    names = {
        "counts": "counts.i64", "rows": "rows.i64", "args": "args.i64",
        "targets": "targets.i64", "mem": "mem.i64", "call": "call.i64",
        "order": "order.i64", "edges": "edges.i64", "blocks": "blocks.i64",
        "phi": "phi.i64", "live": "live.u8",
    }
    raw = {}
    for name, suffix in names.items():
        path = root / f"{stem}{suffix}"
        if not path.is_file():
            raise FileNotFoundError(path)
        raw[name] = read_u8(root, f"{stem}{suffix}") if name == "live" else read_i64(root, f"{stem}{suffix}")

    n = len(raw["live"])
    if n < 1 or len(raw["rows"]) != n * 7 or len(raw["args"]) != n * 32:
        raise ValueError("trace row tensors disagree on the SSA capacity")
    if len(raw["blocks"]) % 4 or len(raw["edges"]) % 2 or len(raw["order"]) < 0 or len(raw["phi"]) % 3:
        raise ValueError("trace contains malformed packet array lengths")

    K = len(raw["blocks"]) // 4
    G = len(raw["edges"]) // 2
    E = len(raw["order"])
    P = len(raw["phi"]) // 3
    C = int(raw["counts"][0])
    F = max((raw["rows"][row * 7 + 3] for row in range(n)), default=-1) + 1
    F = max(F, max((raw["blocks"][block * 4] for block in range(K)), default=-1) + 1)
    if C != n or K < 1 or F < 1:
        raise ValueError(f"invalid trace extents: C={C}, rows={n}, K={K}, F={F}")

    optional = {
        "active": ("active.u8", read_u8),
        "reach": ("reach.u8", read_u8),
        "rep": ("rep.i64", read_i64),
        "producer": ("producer.u32", read_u32),
    }
    for name, (suffix, reader) in optional.items():
        path = root / f"{stem}{suffix}"
        if path.is_file():
            raw[name] = reader(root, f"{stem}{suffix}")

    extents = {"B": 1, "C": C, "E": E, "K": K, "F": F,
               "G": G, "P": P, "O": 32, "A": 0}
    # Older compiler traces omitted the producer status word. The current
    # trace writer includes it; retain zero only for backward-compatible probes.
    if "producer" not in raw:
        raw["producer"] = [0]
    provenance = {
        "program_id": "xxhash-live-compiler-trace",
        "source_family": "xxhash",
        "source_sha256": "737498be5e5c8b5ad621de477dc506741577258095ba7fac17921286ef2ec05a",
        "teacher_bank": "unified_ssa_probe",
        "teacher_transform_id": "unknown",
        "split": "live_probe",
    }
    return make_packet(extents, raw, provenance)


def function_views(packet: dict) -> list[tuple[int, dict, list[int]]]:
    """Build per-function model views and preserve a view-site -> packet-site map."""
    ext, source = packet["extents"], packet["raw"]
    C, K, F = ext["C"], ext["K"], ext["F"]
    row_records = [source["rows"][q * 7:q * 7 + 7] for q in range(C)]
    block_records = [source["blocks"][q * 4:q * 4 + 4] for q in range(K)]
    views = []
    for function in range(F):
        old_rows = [q for q, row in enumerate(row_records) if row[3] == function]
        old_blocks = [q for q, block in enumerate(block_records) if block[0] == function]
        if not old_rows or not old_blocks:
            continue
        rmap = {old: new for new, old in enumerate(old_rows)}
        bmap = {old: new for new, old in enumerate(old_blocks)}
        c, k = len(old_rows), len(old_blocks)
        rows, args, targets, mem, call, live = [], [], [], [], [], []
        active, rep = [], []
        for old in old_rows:
            row = list(row_records[old])
            row[2] = bmap.get(row[2], -1)
            row[3] = 0
            rows.extend(row)
            old_args = source["args"][old * 32:old * 32 + 32]
            args.extend(rmap.get(value, -1) if value >= 0 else -1 for value in old_args)
            old_targets = source["targets"][old * 2:old * 2 + 2]
            targets.extend(bmap.get(value, -1) if value >= 0 else -1 for value in old_targets)
            value = source["mem"][old]
            mem.append(rmap.get(value, -1) if value >= 0 else -1)
            callee = source["call"][old]
            call.append(0 if callee == function else -1)
            live.append(source["live"][old])
            if "active" in source: active.append(source["active"][old])
            if "rep" in source: rep.append(rmap.get(source["rep"][old], -1))
        blocks = []
        reach = []
        for old in old_blocks:
            block = list(block_records[old]); block[0] = 0
            blocks.extend(block)
            if "reach" in source: reach.append(source["reach"][old])
        order = [rmap[value] for value in source["order"] if value in rmap]
        edges, old_edges = [], []
        for edge in range(ext["G"]):
            a, z = source["edges"][edge * 2:edge * 2 + 2]
            if a in bmap and z in bmap:
                edges.extend((bmap[a], bmap[z])); old_edges.append(edge)
        phi = []
        for offset in range(0, len(source["phi"]), 3):
            row, block, value = source["phi"][offset:offset + 3]
            if row in rmap and block in bmap and value in rmap:
                phi.extend((rmap[row], bmap[block], rmap[value]))
        e, g, p = len(order), len(edges) // 2, len(phi) // 3
        counts = [c, c - e, k, e, p, g, 0, 1]
        raw = {"counts": counts, "rows": rows, "args": args, "targets": targets,
               "mem": mem, "call": call, "order": order, "edges": edges,
               "blocks": blocks, "phi": phi, "live": live, "producer": source["producer"]}
        if "active" in source: raw["active"] = active
        if "reach" in source: raw["reach"] = reach
        if "rep" in source: raw["rep"] = rep
        provenance = dict(packet["provenance"])
        provenance["program_id"] += f":function:{function}"
        view = make_packet({"B": 1, "C": c, "E": e, "K": k, "F": 1,
                            "G": g, "P": p, "O": 32, "A": 0}, raw, provenance)
        global_sites = old_rows + [C + old for old in old_blocks] + [C + K + function]
        global_sites.extend(C + K + F + old for old in old_edges)
        views.append((function, view, global_sites))
    return views


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("trace_dir", type=Path)
    parser.add_argument("--unit", type=int, default=0)
    parser.add_argument("--prefix", choices=("before", "after"), default="after")
    parser.add_argument("--checkpoint", type=Path,
        default=Path("runs/ssa_unified_training_e6_k5/stage_4_K5/latest.pt"))
    parser.add_argument("--table", type=Path,
        default=Path("optimization_training/ssa_unified/transformation_table.json"))
    parser.add_argument("--device", default="cuda")
    args = parser.parse_args()

    packet = load_packet(args.trace_dir, args.unit, args.prefix)
    bank = UnifiedSSABank(args.checkpoint, args.table, args.device)
    selector = SSASelector(len(bank.ids), int(bank.saved["hidden"])).to(bank.device)
    selector.load_state_dict(bank.saved["selector"])
    selector.eval()

    def learned_selector(tensors: dict[str, torch.Tensor]) -> torch.Tensor:
        return selector(tensors)

    proposals = bank.propose(packet)
    x = packet_tensors(packet, bank.device)
    with torch.no_grad():
        scores = torch.sigmoid(bank.locator(x).squeeze(-1)).cpu().tolist()
    function_scores = [0.0] * len(packet["sites"])
    function_selector_ids = [0] * len(packet["sites"])
    with torch.no_grad():
        for _function, view, global_sites in function_views(packet):
            vx = packet_tensors(view, bank.device)
            vscore = torch.sigmoid(bank.locator(vx).squeeze(-1)).cpu().tolist()
            vselector = learned_selector(vx).argmax(dim=-1).cpu().tolist()
            for local_site, global_site in enumerate(global_sites):
                function_scores[global_site] = vscore[local_site]
                function_selector_ids[global_site] = vselector[local_site]
    top_sites = sorted(range(len(scores)), key=lambda site: (-scores[site], site))[:20]
    with torch.no_grad():
        selector_ids = learned_selector(x).argmax(dim=-1).cpu().tolist()
    id_to_class = {tid: index + 1 for index, tid in enumerate(bank.ids)}
    for proposal in proposals:
        proposed_class = selector_ids[proposal["site_id"]]
        proposal["learned_selector_id"] = bank.ids[proposed_class - 1] if proposed_class else None
        proposal["learned_selector_match"] = proposal["learned_selector_id"] == proposal["transformation_id"]
    learned_selector_hits = sum(p["learned_selector_match"] for p in proposals)
    for proposal in proposals:
        proposal["function_locator_score"] = function_scores[proposal["site_id"]]
        proposal["function_locator_above_threshold"] = function_scores[proposal["site_id"]] >= 0.5
        local_class = function_selector_ids[proposal["site_id"]]
        local_id = bank.ids[local_class - 1] if local_class else None
        proposal["function_selector_id"] = local_id
        proposal["function_selector_match"] = local_id == proposal["transformation_id"]
    output = {
        "status": "experimental_probe_only",
        "device": str(bank.device),
        "checkpoint": str(args.checkpoint),
        "table": str(args.table),
        "source_sha256": packet["provenance"]["source_sha256"],
        "extents": packet["extents"],
        "site_counts": {kind: sum(site["kind"] == kind for site in packet["sites"])
                        for kind in ("instruction", "block", "function", "edge")},
        "locator_threshold": 0.5,
        "locator_sites_above_threshold": sum(score >= 0.5 for score in scores),
        "locator_max_score": max(scores, default=0.0),
        "locator_positive_site_ids": [site for site, score in enumerate(scores) if score >= 0.5],
        "function_locator_sites_above_threshold": sum(score >= 0.5 for score in function_scores),
        "function_locator_candidate_hits": sum(function_scores[p["site_id"]] >= 0.5 for p in proposals),
        "function_selector_candidate_hits": sum(p["function_selector_match"] for p in proposals),
        "locator_top_sites": [{"site_id": site, "kind": packet["sites"][site]["kind"],
                               "source_index": packet["sites"][site]["source_index"],
                               "score": scores[site]} for site in top_sites],
        "learned_selector_candidate_hits": learned_selector_hits,
        "learned_selector_candidate_accuracy": learned_selector_hits / max(len(proposals), 1),
        "proposal_count": len(proposals),
        "proposals": proposals,
    }
    print(json.dumps(output, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
