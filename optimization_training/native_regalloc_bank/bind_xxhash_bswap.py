#!/usr/bin/env python3
"""Bind archived xxhash BSWAP rules to the native tied-op RegAlloc selector.

The update adds only selector examples for the eight archived R10 IDs and
distills the pre-update selector over its existing qualification examples.
The GPU executor continues to enforce all liveness, interference and gain
guards before applying a home change.
"""
from __future__ import annotations

import json
from pathlib import Path
import numpy as np
import torch
from torch import nn

HERE = Path(__file__).resolve().parent
IDS = [12, 13, 15, 17, 21, 22, 24, 26]


def main():
    from train import feature, model

    bank = json.loads((HERE / "bank.json").read_text())
    selector_ids = bank["selector_slot_to_phase_id"]
    selector = model(len(selector_ids))
    ck = torch.load(HERE / "selector.pt", map_location="cpu", weights_only=True)
    selector.load_state_dict(ck["state_dict"])
    selector.eval()

    rules = []
    for rid in IDS:
        w, op = (32, 97) if rid < 20 else (64, 97)
        rules.append(dict(bank_id=rid, opcode=op, width=w,
                          src_begin=0, src_end=2, dst_begin=2, dst_end=3,
                          src_home=3, dst_home=12, row=2))
    x = torch.tensor(np.stack([feature(r) for r in rules]), dtype=torch.float32)
    y = torch.tensor([selector_ids.index(r["bank_id"]) for r in rules], dtype=torch.long)
    output_binding = torch.full((len(rules),), 15, dtype=torch.long)
    rule_map = torch.tensor([bank["native_bindings"].get(str(i), -1) for i in selector_ids])

    # Existing captured and negative fixture features act as a frozen teacher.
    old = np.load(HERE / "features.npz")
    old_x = torch.tensor(np.concatenate([old["positive"], old["negative"]]), dtype=torch.float32)
    with torch.no_grad():
        teacher = selector(old_x).detach()
    out_weight = selector[2].weight
    out_bias = selector[2].bias
    for p in selector.parameters():
        p.requires_grad_(False)
    out_weight.requires_grad_(True)
    out_bias.requires_grad_(True)
    opt = torch.optim.AdamW([out_weight, out_bias], lr=0.008, weight_decay=0.0)
    torch.set_num_threads(2)
    for _ in range(500):
        opt.zero_grad()
        logits = selector(x)
        preserve = nn.functional.mse_loss(selector(old_x), teacher)
        loss = nn.functional.cross_entropy(logits, y) + 4.0 * preserve
        loss.backward()
        opt.step()

    with torch.no_grad():
        pred = selector(x).argmax(dim=1)
        assert torch.equal(rule_map[pred], output_binding), (pred.tolist(), rule_map[pred].tolist(), output_binding.tolist())
    torch.save(dict(ck, state_dict=selector.state_dict(), production_ready=False), HERE / "selector.pt")
    # Rewrite only selector tensors in the generated device include.
    lines = (HERE / "weights.inc").read_text().splitlines()
    for line_i, line in enumerate(lines):
        if line.startswith("PG_DATA float r17_sw["):
            values = selector[0].weight.detach().numpy().ravel()
            lines[line_i] = f"PG_DATA float r17_sw[{len(values)}]={{" + ",".join(float(v).hex()+"f" for v in values) + "};"
        elif line.startswith("PG_DATA float r17_sb["):
            values = selector[0].bias.detach().numpy().ravel()
            lines[line_i] = f"PG_DATA float r17_sb[{len(values)}]={{" + ",".join(float(v).hex()+"f" for v in values) + "};"
        elif line.startswith("PG_DATA float r17_so["):
            values = selector[2].weight.detach().numpy().ravel()
            lines[line_i] = f"PG_DATA float r17_so[{len(values)}]={{" + ",".join(float(v).hex()+"f" for v in values) + "};"
        elif line.startswith("PG_DATA float r17_sob["):
            values = selector[2].bias.detach().numpy().ravel()
            lines[line_i] = f"PG_DATA float r17_sob[{len(values)}]={{" + ",".join(float(v).hex()+"f" for v in values) + "};"
    (HERE / "weights.inc").write_text("\n".join(lines) + "\n")
    report = {"rules": IDS, "positive_selector_predictions": int((rule_map[pred] == output_binding).sum()),
              "positive_count": len(IDS), "preserved_examples": len(old_x),
              "preservation": "MSE distillation from pre-update selector logits",
              "production_ready": False}
    (HERE / "bswap_binding_report.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
