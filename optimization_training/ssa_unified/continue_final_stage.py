"""Resume only the current final SSA-bank stage from a saved checkpoint."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import shutil

import torch

try:
    from .common_packet import SCHEMA
    from .train_incremental import BANK_ORDER, _fit, load_records
except ImportError:
    from common_packet import SCHEMA
    from train_incremental import BANK_ORDER, _fit, load_records


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--table", type=Path, default=Path("optimization_training/ssa_unified/transformation_table.json"))
    parser.add_argument("--checkpoint", type=Path, required=True,
                        help="checkpoint to seed output/latest.pt when the output stage is new")
    parser.add_argument("--out", type=Path, required=True,
                        help="stage directory; latest.pt is resumed if already present")
    parser.add_argument("--epochs", type=int, required=True, help="target total epoch number")
    parser.add_argument("--seed", type=int, default=20261222)
    args = parser.parse_args()

    saved = torch.load(args.checkpoint, map_location="cpu", weights_only=False)
    if saved.get("schema") != SCHEMA or saved.get("bank_order_index") != len(BANK_ORDER) - 1:
        raise ValueError("checkpoint is not the final ordered SSA bank stage")
    table = json.loads(args.table.read_text(encoding="utf-8"))
    allowed = {entry["transformation_id"] for entry in table["entries"]}
    qualified = {entry["transformation_id"] for entry in table["entries"]
                 if entry.get("qualification") in ("qualified", "qualified_experimental")}
    records, _counts, issues = load_records(args.data, allowed, qualified)
    if issues:
        raise ValueError(f"dataset has {len(issues)} rejected records: {issues[:3]}")

    args.out.mkdir(parents=True, exist_ok=True)
    latest = args.out / "latest.pt"
    if not latest.exists():
        shutil.copy2(args.checkpoint, latest)
    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    report, _locator, _selector, _id_map = _fit(
        records, int(saved["bank_order_index"]), args.out, args.epochs,
        int(saved["hidden"]), args.seed, device, True, None)
    print(json.dumps({"bank": BANK_ORDER[-1], "device": str(device), **report}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
