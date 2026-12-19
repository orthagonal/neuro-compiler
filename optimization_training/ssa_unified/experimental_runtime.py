"""Experimental unified SSA locator plus one deterministic phase selector."""
from __future__ import annotations

import json
from pathlib import Path

import torch

try:
    from .common_packet import SCHEMA
    from .deterministic_selector import DeterministicSSASelector
    from .model import SSALocator, packet_tensors
except ImportError:
    from common_packet import SCHEMA
    from deterministic_selector import DeterministicSSASelector
    from model import SSALocator, packet_tensors


class UnifiedSSABank:
    """One learned locator and one exact multi-family deterministic selector."""
    def __init__(self, checkpoint: Path, table_path: Path, device: str | None = None):
        self.device=torch.device(device or ("cuda" if torch.cuda.is_available() else "cpu"))
        self.saved=torch.load(checkpoint,map_location=self.device,weights_only=False)
        if self.saved.get("schema")!=SCHEMA or self.saved.get("bank_order_index")!=3:
            raise ValueError("checkpoint is not the final R13+E14+E6+K5 unified SSA stage")
        table=json.loads(table_path.read_text(encoding="utf-8"))
        self.table={e["transformation_id"]:e for e in table["entries"]
                    if e.get("qualification")=="qualified_experimental"}
        self.deterministic_selector=DeterministicSSASelector(table)
        self.ids=list(self.saved["transform_ids"])
        if any(tid not in self.table for tid in self.ids):
            raise ValueError("checkpoint includes an ID absent from the qualified transformation table")
        hidden=int(self.saved["hidden"])
        self.locator=SSALocator(hidden).to(self.device)
        self.locator.load_state_dict(self.saved["locator"])
        self.locator.eval()

    @torch.no_grad()
    def propose(self, packet: dict, locator_threshold: float=0.5) -> list[dict]:
        if packet.get("schema")!=SCHEMA: raise ValueError("unsupported common SSA packet")
        x=packet_tensors(packet,self.device)
        loc=torch.sigmoid(self.locator(x).squeeze(-1))
        proposals=[]
        # The deterministic matcher is authoritative: a low learned locator
        # score must not suppress an exact legal-family candidate.
        for candidate in self.deterministic_selector.select(packet):
            source=candidate["source_bank"]
            if source == "R10/memory_r13":
                site=packet["extents"]["C"]+packet["extents"]["K"]+candidate["function"]
            elif source == "native_e14":
                site=packet["extents"]["C"]+candidate["block"]
            else:
                site=candidate["root_row"]
            entry=self.table[candidate["transformation_id"]]
            site_score=float(loc[site]) if 0 <= site < loc.numel() else 0.0
            proposals.append({**candidate,"site_id":site,"site_kind":packet["sites"][site]["kind"],
                "locator_score":site_score,"locator_above_threshold":site_score>=locator_threshold,
                "selector_score":1.0,
                "adapter":entry.get("adapter"),"legality_contract":entry["legality_contract"]})
        return sorted(proposals,key=lambda p:(-p["locator_score"],p["site_id"],p["transformation_id"]))
