#!/usr/bin/env python3
"""Add post-rewrite hashes to the E17 migration registry."""

import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
registry_path = ROOT / "selfhost/registry/module-map.json"
registry = json.loads(registry_path.read_text(encoding="utf-8"))

for move in registry["moves"]:
    old_dir = move["old_dir"]
    new_dir = move["new_dir"]
    for record in move["files"]:
        relative = record["old_path"][len(old_dir) :].lstrip("/")
        path = ROOT / Path(new_dir, relative)
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        record["sha256_after"] = digest
        record["content_changed"] = digest != record["sha256"]

registry["hash_note"] = (
    "sha256 is the pre-migration content hash; sha256_after includes required path-reference rewrites."
)
registry_path.write_text(json.dumps(registry, indent=2) + "\n", encoding="utf-8", newline="")
