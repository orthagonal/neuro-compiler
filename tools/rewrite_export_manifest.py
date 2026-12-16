#!/usr/bin/env python3
"""Rewrite export-manifest paths after the semantic selfhost migration."""

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
mapping = json.loads((ROOT / "selfhost/path-mapping.json").read_text(encoding="utf-8"))
paths = {item["old_path"]: item["new_path"] for item in mapping.get("files", [])}


def map_export_path(value: str):
    candidates = ["selfhost/r20_native/" + value]
    if value.startswith("native_e17"):
        slash = value.find("/")
        if slash >= 0:
            candidates.append("selfhost/r20_native/" + value[:slash] + "/ptx" + value[slash:])
    marker = "/ptx/"
    if marker in value:
        candidates.append("selfhost/r20_native/" + value.replace(marker, "/ptx/ptx/", 1))
    for candidate in candidates:
        if candidate in paths:
            return paths[candidate]
    return None


def rewrite(value):
    if isinstance(value, dict):
        return {key: rewrite(item) for key, item in value.items()}
    if isinstance(value, list):
        return [rewrite(item) for item in value]
    if not isinstance(value, str):
        return value
    if value.startswith("selfhost/r20_native/"):
        mapped = paths.get(value)
        if mapped:
            return mapped
        mapped = map_export_path(value.removeprefix("selfhost/r20_native/"))
        return mapped or value
    if value.startswith("native_e17"):
        mapped = map_export_path(value)
        if mapped:
            return mapped.removeprefix("selfhost/")
    return value


manifest_path = ROOT / "EXPORT_MANIFEST.json"
data = json.loads(manifest_path.read_text(encoding="utf-8"))
manifest_path.write_text(json.dumps(rewrite(data), indent=2) + "\n", encoding="utf-8", newline="")
