#!/usr/bin/env python3
"""Move native_e17 shards into semantic component directories.

The migration deliberately moves complete shard directories, preserving their
internal relative layout.  It records every moved file and hash so the build
can be checked without depending on the old opaque directory names.
"""

from __future__ import annotations

import hashlib
import json
import re
import shutil
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SELFHOST = ROOT / "selfhost"

GENERIC = {
    "runtime",
    "frozen",
    "kernels",
    "source",
    "provenance",
    "manifest",
    "vocab",
    "assets",
    "ptx",
    "qualify",
}


def digest(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def slug_for(directory: Path, sibling_files: list[Path]) -> str:
    tokens: list[str] = []
    for file in sibling_files:
        stem = file.stem.lower()
        stem = re.sub(r"[^a-z0-9]+", "_", stem).strip("_")
        if stem and stem not in GENERIC and stem not in tokens:
            tokens.append(stem)
    if not tokens:
        tokens.append("core")
    # Keep names readable while avoiding filesystem-name churn.
    name = "_".join(tokens[:3])
    return name[:72].rstrip("_")


def target_for(directory: Path, slug: str) -> Path:
    rel = directory.relative_to(SELFHOST)
    parts = rel.parts
    if parts[:2] == ("assets", "ptx_cubin"):
        files = list(directory.rglob("*"))
        if any(p.is_file() and p.suffix.lower() == ".cubin" for p in files):
            return SELFHOST / "assets" / "cubin" / "sm75" / slug
        return SELFHOST / "assets" / "ptx" / slug
    if parts[:2] == ("assets", "manifests"):
        return SELFHOST / "assets" / "manifests" / slug
    if parts[:2] == ("assets", "transformation_banks"):
        return SELFHOST / "assets" / "transformation_banks" / slug
    if parts[:2] == ("assets", "weights"):
        return SELFHOST / "assets" / "weights" / slug
    if parts[:1] == ("legacy",) and len(parts) >= 2:
        return SELFHOST / "legacy" / "e17_history" / slug
    # Replace only the opaque leaf; this keeps include-relative depth stable.
    return directory.parent / slug


def all_text_files() -> list[Path]:
    suffixes = {".c", ".h", ".inc", ".s", ".cu", ".json", ".ps1", ".py", ".md", ".txt", ""}
    result = []
    for path in ROOT.rglob("*"):
        if path.is_file() and path.suffix.lower() in suffixes and ".git" not in path.parts:
            result.append(path)
    return result


def main() -> None:
    directories = sorted(
        (p for p in SELFHOST.rglob("native_e17*") if p.is_dir()),
        key=lambda p: str(p),
    )
    if not directories:
        raise SystemExit("no native_e17 directories found")

    # Let matching IDs contribute their artifact names to the semantic name.
    by_id: dict[str, list[Path]] = {}
    for directory in directories:
        by_id.setdefault(directory.name, []).extend(directory.rglob("*"))

    moves: list[dict[str, object]] = []
    used: set[str] = set()
    for directory in directories:
        files = [p for p in by_id[directory.name] if p.is_file()]
        slug = slug_for(directory, files)
        target = target_for(directory, slug)
        base = target
        n = 2
        while str(target).lower() in used or target.exists():
            target = Path(f"{base}_{n}")
            n += 1
        used.add(str(target).lower())

        file_records = []
        for file in sorted(directory.rglob("*")):
            if file.is_file():
                file_records.append(
                    {
                        "old_path": file.relative_to(ROOT).as_posix(),
                        "sha256": digest(file),
                        "bytes": file.stat().st_size,
                    }
                )
        moves.append(
            {
                "legacy_id": directory.name,
                "old_dir": directory.relative_to(ROOT).as_posix(),
                "new_dir": target.relative_to(ROOT).as_posix(),
                "files": file_records,
            }
        )

    # Move complete directories first.  No destination is allowed to exist.
    for move in moves:
        old = ROOT / str(move["old_dir"])
        new = ROOT / str(move["new_dir"])
        new.parent.mkdir(parents=True, exist_ok=True)
        shutil.move(str(old), str(new))

    file_map: dict[str, str] = {}
    for move in moves:
        old_dir = Path(str(move["old_dir"]))
        new_dir = Path(str(move["new_dir"]))
        for record in move["files"]:  # type: ignore[union-attr]
            old = Path(str(record["old_path"]))
            rel = old.relative_to(old_dir)
            file_map[old.as_posix()] = (new_dir / rel).as_posix()

    # Update source/build references.  Paths are replaced longest-first.
    replacements: list[tuple[str, str]] = []
    for old, new in sorted(file_map.items(), key=lambda item: len(item[0]), reverse=True):
        replacements.append((old, new))
        if old.startswith("selfhost/"):
            replacements.append((old[len("selfhost/") :], new[len("selfhost/") :]))
        replacements.append((old.replace("/", "\\"), new.replace("/", "\\")))
    for path in all_text_files():
        try:
            text = path.read_text(encoding="utf-8")
        except (UnicodeDecodeError, OSError):
            continue
        updated = text
        for old, new in replacements:
            updated = updated.replace(old, new)
        if updated != text:
            path.write_text(updated, encoding="utf-8", newline="")

    registry = SELFHOST / "registry"
    registry.mkdir(parents=True, exist_ok=True)
    (registry / "module-map.json").write_text(
        json.dumps(
            {
                "schema": 2,
                "description": "Semantic migration of native_e17 shards.",
                "moves": moves,
                "files": [
                    {"old_path": old, "new_path": new}
                    for old, new in sorted(file_map.items())
                ],
            },
            indent=2,
        )
        + "\n",
        encoding="utf-8",
        newline="",
    )

    # Keep the existing export mapping useful after the physical move.
    mapping_path = SELFHOST / "path-mapping.json"
    if mapping_path.exists():
        mapping = json.loads(mapping_path.read_text(encoding="utf-8"))
        for item in mapping.get("files", []):
            old_new = item.get("new_path")
            if isinstance(old_new, str):
                item["new_path"] = file_map.get(old_new, old_new)
        mapping["schema"] = 2
        mapping["layout_registry"] = "selfhost/registry/module-map.json"
        mapping_path.write_text(json.dumps(mapping, indent=2) + "\n", encoding="utf-8", newline="")

    print(f"migrated {len(moves)} directories and {len(file_map)} files")


if __name__ == "__main__":
    main()
