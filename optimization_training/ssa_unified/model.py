"""One phase-wide locator and selector over lossless SSA packet graphs.

This module is experimental training code only. It proposes sites and stable
transformation IDs; deterministic compiler adapters remain responsible for
legality and transactional commit.
"""
from __future__ import annotations

import torch
from torch import nn


SITE_KINDS = {"instruction": 0, "block": 1, "function": 2, "edge": 3, "acceptance": 4}
RELATION_KINDS = {
    "operand": 0, "def_use": 1, "memory": 2, "branch_target": 3,
    "cfg": 4, "phi_input": 5, "event_order": 6, "function_member": 7,
    "call_target": 8,
}
NUMERIC_FEATURES = 42


def packet_tensors(packet: dict, device: torch.device | str = "cpu") -> dict[str, torch.Tensor]:
    """Create the common numeric model view without discarding packet data."""
    ext, raw, sites, relations = packet["extents"], packet["raw"], packet["sites"], packet["relations"]
    n = len(sites)
    kinds = torch.zeros(n, dtype=torch.long)
    opcodes = torch.zeros(n, dtype=torch.long)
    types = torch.zeros(n, dtype=torch.long)
    numeric = torch.zeros((n, NUMERIC_FEATURES), dtype=torch.float32)

    C, K, F, G, A = ext["C"], ext["K"], ext["F"], ext["G"], ext["A"]
    block_base, function_base, edge_base = ext["B"] * C, ext["B"] * (C + K), ext["B"] * (C + K + F)
    extent_context = [float(ext[k]) for k in ("B", "C", "E", "K", "F", "G", "P", "O", "A")]
    for s in sites:
        i, kind, source = s["site_id"], s["kind"], s["source_index"]
        kinds[i] = SITE_KINDS[kind]
        if kind == "instruction":
            row = raw["rows"][source * 7:source * 7 + 7]
            opcodes[i], types[i] = int(row[0]) & 0x7fffffff, int(row[1]) & 0x7fffffff
            numeric[i, :7] = torch.tensor(row, dtype=torch.float32)
            if int(row[0]) == 3:  # const: retain exact signed 64-bit payload.
                value = int(row[5]) & ((1 << 64) - 1)
                numeric[i, 33] = 1.0
                numeric[i, 38:42] = torch.tensor(
                    [((value >> (16 * part)) & 0xffff) / 65535.0 for part in range(4)],
                    dtype=torch.float32)
            numeric[i, 7] = float(raw["live"][source])
            for j, name in enumerate(("mem", "call"), start=8):
                numeric[i, j] = float(raw[name][source])
            # Operand arity and sentinel-aware operand positions are useful,
            # while the complete ordered argument array remains in raw.
            args = raw["args"][source * 32:source * 32 + 32]
            numeric[i, 10] = sum(v >= 0 for v in args)
            numeric[i, 11] = float(raw["targets"][source * 2] >= 0 or raw["targets"][source * 2 + 1] >= 0)
        elif kind == "block":
            numeric[i, :4] = torch.tensor(raw["blocks"][source * 4:source * 4 + 4], dtype=torch.float32)
        elif kind == "edge":
            numeric[i, :2] = torch.tensor(raw["edges"][source * 2:source * 2 + 2], dtype=torch.float32)
        elif kind == "acceptance":
            numeric[i, 0] = float(source % max(A, 1))
            numeric[i, 10] = float(raw["accepted"][source])
        elif kind == "function":
            # Function sites retain their original index and all associated
            # instruction membership is represented by typed graph relations.
            numeric[i, 0] = float(source % max(F, 1))
        # Every site receives the packet extents/counts and producer flags.
        # Optional finalized-SSA masks and representative/commit arrays are
        # attached only when the packet contains them.
        local_batch = source // C if kind == "instruction" else source // K if kind == "block" else source // F if kind == "function" else source // G if kind == "edge" and G else source // A if kind == "acceptance" and A else 0
        numeric[i, 12:21] = torch.tensor(extent_context, dtype=torch.float32)
        count_start = local_batch * 8
        numeric[i, 21:29] = torch.tensor(raw["counts"][count_start:count_start + 8], dtype=torch.float32)
        numeric[i, 29] = float(raw["producer"][local_batch])
        if kind == "instruction":
            numeric[i, 30] = float(raw.get("active", [0] * ext["B"] * C)[source])
            numeric[i, 31] = float(raw.get("rep", [-1] * ext["B"] * C)[source])
        elif kind == "block":
            numeric[i, 32] = float(raw.get("reach", [0] * ext["B"] * K)[source])
        # Keep an explicit presence mask for the four optional final-state
        # arrays, so absent metadata is distinguishable from a zero value.
        numeric[i, 34:38] = torch.tensor([float(k in raw) for k in ("active", "reach", "rep", "accepted")], dtype=torch.float32)

    if relations:
        typed_relations = [[r["src"], r["dst"], RELATION_KINDS[r["kind"]]] for r in relations]
        # Instruction rows carry an explicit function index, but the serialized
        # graph previously connected only blocks to functions. Add bidirectional
        # membership edges so a site can receive function-wide context in two
        # message-passing steps. This matters for exact rewrites whose defining
        # expression is deeper than the local receptive field.
        for row in range(ext["B"] * C):
            batch, local_row = divmod(row, C)
            function = int(raw["rows"][row * 7 + 3])
            if 0 <= function < F:
                function_site = function_base + batch * F + function
                relation_kind = RELATION_KINDS["function_member"]
                typed_relations.append([row, function_site, relation_kind])
                typed_relations.append([function_site, row, relation_kind])
        rel = torch.tensor(typed_relations, dtype=torch.long)
    else:
        rel = torch.empty((0, 3), dtype=torch.long)
    result = {"kinds": kinds, "opcodes": opcodes, "types": types,
              "numeric": numeric, "relations": rel}
    return {k: v.to(device) for k, v in result.items()}


class _TypedGraphNet(nn.Module):
    """Small typed message-passing graph network shared by each task module."""
    def __init__(self, output_count: int, hidden: int = 128, vocab_size: int = 32768):
        super().__init__()
        self.op = nn.Embedding(vocab_size, 24)
        self.ty = nn.Embedding(vocab_size, 16)
        self.kind = nn.Embedding(len(SITE_KINDS), 12)
        self.input = nn.Sequential(nn.Linear(NUMERIC_FEATURES + 24 + 16 + 12, hidden), nn.GELU(), nn.LayerNorm(hidden))
        self.rel = nn.Embedding(len(RELATION_KINDS), 16)
        self.message = nn.ModuleList(nn.Sequential(nn.Linear(hidden + 16, hidden), nn.GELU()) for _ in range(2))
        self.update = nn.ModuleList(nn.Sequential(nn.Linear(2 * hidden, hidden), nn.GELU(), nn.LayerNorm(hidden)) for _ in range(2))
        self.attention = nn.MultiheadAttention(hidden, num_heads=4, batch_first=True)
        self.attention_update = nn.Sequential(nn.Linear(2 * hidden, hidden), nn.GELU(), nn.LayerNorm(hidden))
        self.head = nn.Sequential(nn.Linear(hidden, hidden), nn.GELU(), nn.Linear(hidden, output_count))
        self.vocab_size = vocab_size

    def forward(self, x: dict[str, torch.Tensor]) -> torch.Tensor:
        h = self.input(torch.cat((x["numeric"], self.op(x["opcodes"] % self.vocab_size),
                                  self.ty(x["types"] % self.vocab_size), self.kind(x["kinds"])), dim=-1))
        edges = x["relations"]
        for msg_layer, update_layer in zip(self.message, self.update):
            agg = torch.zeros_like(h)
            if edges.numel():
                src, dst, rel = edges.unbind(dim=1)
                m = msg_layer(torch.cat((h[src], self.rel(rel)), dim=-1))
                agg.index_add_(0, dst, m)
                deg = torch.bincount(dst, minlength=h.shape[0]).clamp_min_(1).to(h.dtype).unsqueeze(1)
                agg = agg / deg
            h = update_layer(torch.cat((h, agg), dim=-1))
        global_context, _ = self.attention(h.unsqueeze(0), h.unsqueeze(0), h.unsqueeze(0), need_weights=False)
        h = self.attention_update(torch.cat((h, global_context.squeeze(0)), dim=-1))
        return self.head(h)


class SSALocator(_TypedGraphNet):
    """Single phase-wide network scoring every instruction/block/function/edge site."""
    def __init__(self, hidden: int = 128):
        super().__init__(1, hidden)


class SSASelector(_TypedGraphNet):
    """Single phase-wide network selecting a stable transformation-table ID."""
    def __init__(self, transformation_count: int, hidden: int = 128):
        if transformation_count < 1:
            raise ValueError("transformation table must not be empty")
        super().__init__(transformation_count + 1, hidden)  # zero is abstain/no-change
