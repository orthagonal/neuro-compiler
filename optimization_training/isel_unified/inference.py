"""Offline inference wrapper: one learned locator and one tensor selector."""
from __future__ import annotations

import json
from pathlib import Path

import numpy as np
import torch
from torch import nn

from .train_bank import FEATURE_DIM, HIDDEN, pack_graph


def make_model(outputs):
    return nn.Sequential(nn.Linear(FEATURE_DIM, HIDDEN), nn.ReLU(), nn.Linear(HIDDEN, outputs))


class UnifiedISELBank:
    """One learned locator plus one deterministic selector; never commits edits."""

    def __init__(self, bank_dir: Path, device="cpu"):
        self.bank_dir = Path(bank_dir)
        self.device = torch.device(device)
        self.locator_meta = torch.load(self.bank_dir / "locator.pt", map_location="cpu", weights_only=False)
        if self.locator_meta.get("network") != "locator":
            raise ValueError("bank must contain one learned locator checkpoint")
        self.locator = make_model(1).to(self.device)
        self.locator.load_state_dict(self.locator_meta["state_dict"])
        self.locator.eval()
        archive = np.load(self.bank_dir / "selector_tensors.npz", allow_pickle=False)
        self.selector_ids = archive["selector_ids"].astype(np.int64)
        self.graph_bytes = torch.as_tensor(archive["graph_bytes"], dtype=torch.uint8, device=self.device)
        self.graph_lengths = torch.as_tensor(archive["graph_lengths"], dtype=torch.int64, device=self.device)
        self.graph_targets = torch.as_tensor(archive["graph_targets"], dtype=torch.bool, device=self.device)
        self.feature_bytes = torch.as_tensor(archive["feature_bytes"], dtype=torch.uint8, device=self.device)
        self.feature_targets = torch.as_tensor(archive["feature_targets"], dtype=torch.bool, device=self.device)
        self.selector_kind = "deterministic_exact_tensor_lookup"
        lookup = json.loads((self.bank_dir / "transformation_lookup.json").read_text(encoding="utf-8"))
        self.entries = {int(entry["phase_id"]): entry for entry in lookup["entries"]}
        if sorted(self.entries) != list(range(51)):
            raise ValueError("expected complete 51-entry ISEL transformation lookup")

    def input_views(self, packet):
        if packet.get("schema") != "isel-training-packet-v1":
            raise ValueError("expected isel-training-packet-v1")
        graph = packet.get("input", {}).get("graph_view")
        if graph:
            if any(node.get("kind") == "opaque_source_payload" for node in graph.get("nodes", [])):
                return None, graph, None
            return pack_graph(graph), graph, None
        for rep in packet.get("input", {}).get("representations", []):
            if rep.get("role") == "feature_tensor" and rep.get("shape") == [FEATURE_DIM]:
                return np.asarray(rep["data"], dtype=np.float32), None, np.asarray(rep["data"], dtype=np.float32)
        return None, None, None

    def _match_selector(self, graph=None, feature=None):
        if graph is not None:
            raw = json.dumps(graph, sort_keys=True, separators=(",", ":")).encode("utf-8")
            if not self.graph_bytes.shape[0] or len(raw) > self.graph_bytes.shape[1]:
                return []
            query = torch.zeros((self.graph_bytes.shape[1],), dtype=torch.uint8, device=self.device)
            query[:len(raw)] = torch.as_tensor(np.frombuffer(raw, dtype=np.uint8).copy(), device=self.device)
            hit = (self.graph_lengths == len(raw)) & torch.all(self.graph_bytes == query.unsqueeze(0), dim=1)
            rows = torch.nonzero(hit, as_tuple=False).flatten()
            targets = self.graph_targets[rows] if len(rows) else self.graph_targets[:0]
        elif feature is not None:
            raw = np.asarray(feature, dtype=np.float32).tobytes(order="C")
            if not self.feature_bytes.shape[0]:
                return []
            query = torch.as_tensor(np.frombuffer(raw, dtype=np.uint8).copy(), dtype=torch.uint8, device=self.device)
            hit = torch.all(self.feature_bytes == query.unsqueeze(0), dim=1)
            rows = torch.nonzero(hit, as_tuple=False).flatten()
            targets = self.feature_targets[rows] if len(rows) else self.feature_targets[:0]
        else:
            return []
        if not len(rows):
            return []
        slots = torch.nonzero(torch.any(targets, dim=0), as_tuple=False).flatten().cpu().tolist()
        return sorted({int(self.selector_ids[i]) for i in slots})

    def propose(self, packet):
        feature, graph, feature_tensor = self.input_views(packet)
        if feature is None:
            return {"status": "abstain", "reason": "no executable common graph view or feature tensor", "proposals": []}
        x = torch.as_tensor(feature, dtype=torch.float32, device=self.device).reshape(1, FEATURE_DIM)
        with torch.no_grad():
            logit = float(self.locator(x).flatten()[0].item())
        if logit <= 0:
            return {"status": "no_candidate", "locator_logit": logit, "proposals": []}
        phase_ids = self._match_selector(graph=graph, feature=feature_tensor)
        if not phase_ids:
            return {"status": "abstain", "reason": "no exact deterministic tensor-selector match", "locator_logit": logit, "proposals": []}
        proposals = []
        for phase_id in phase_ids:
            entry = self.entries.get(phase_id)
            if entry is None or entry["status"] != "selectable_by_train_side_exact_tensor_pattern":
                continue
            proposals.append({"phase_id": phase_id, "score": 1.0, "match": "exact_tensor", "lookup": entry})
        if not proposals:
            return {"status": "abstain", "reason": "exact match has no train-side selectable lookup ID", "locator_logit": logit, "proposals": []}
        return {
            "status": "proposal",
            "locator_logit": logit,
            "selector": self.selector_kind,
            "proposals": proposals,
            "commit": False,
        }
