"""Small reference interpreter for normalized ``ssa-rewrite-v1`` rules."""
from __future__ import annotations

import copy
import json
from pathlib import Path
from typing import Any


def _role_graph(graph: dict, roles: list[dict]) -> dict:
    role_names = {r["name"] for r in roles}
    role_markers = {r["name"]: {"$role": r["name"], "$type": r["value_type"]} for r in roles}
    out = copy.deepcopy(graph)
    out["args"] = [a for a in out["args"] if a[1] not in role_names]
    def visit(value: Any) -> Any:
        if isinstance(value, str) and value in role_markers:
            return role_markers[value]
        if isinstance(value, list): return [visit(v) for v in value]
        if isinstance(value, dict): return {k: visit(v) for k, v in value.items()}
        return value
    return visit(out)


def canonical_graph(graph: dict) -> dict:
    """Canonicalize SSA/block names without reordering instructions or CFG blocks."""
    out = copy.deepcopy(graph)
    blocks = list(out["blocks"])
    entry = out["entry"]
    order = [entry] + [b for b in blocks if b != entry]
    names: dict[str, str] = {b: f"b{i}" for i, b in enumerate(order)}
    arg_index = 0
    for ty, name in out.get("args", []):
        if isinstance(name, str) and name.startswith("%"):
            names[name] = f"%a{arg_index}"; arg_index += 1
    value_index = 0
    for block in order:
        for row in out["blocks"][block]:
            if len(row) > 1 and isinstance(row[1], str) and row[1].startswith("%"):
                names[row[1]] = f"%v{value_index}"; value_index += 1
    def remap(value: Any) -> Any:
        if isinstance(value, str): return names.get(value, value)
        if isinstance(value, list): return [remap(v) for v in value]
        if isinstance(value, dict): return {names.get(k, k): remap(v) for k, v in value.items()}
        return value
    result = remap(out)
    result["blocks"] = {names[b]: result["blocks"][names[b]] for b in order}
    result["entry"] = names[entry]
    return result


def _bind(pattern: Any, actual: Any, values: dict[str, Any]) -> bool:
    if isinstance(pattern, dict) and set(pattern) == {"$role", "$type"}:
        name, ty = pattern["$role"], pattern["$type"]
        if isinstance(actual, (dict, list)):
            return False
        if ty == "ptr":
            if actual != "null": return False
        elif ty == "i1":
            if actual not in ("true", "false", "0", "1", 0, 1): return False
        if isinstance(actual, str):
            if ty not in ("ptr", "i1"):
                try: int(actual, 10)
                except ValueError:
                    try: int(actual, 0)
                    except ValueError: return False
        elif not isinstance(actual, (int, bool)):
            return False
        if name in values: return values[name] == actual
        values[name] = actual
        return True
    if type(pattern) is not type(actual): return False
    if isinstance(pattern, dict):
        return pattern.keys() == actual.keys() and all(_bind(pattern[k], actual[k], values) for k in pattern)
    if isinstance(pattern, list):
        return len(pattern) == len(actual) and all(_bind(x, y, values) for x, y in zip(pattern, actual))
    return pattern == actual


def _substitute(value: Any, bindings: dict[str, Any]) -> Any:
    if isinstance(value, str): return bindings.get(value, value)
    if isinstance(value, list): return [_substitute(v, bindings) for v in value]
    if isinstance(value, dict): return {k: _substitute(v, bindings) for k, v in value.items()}
    return value


class RewriteEngine:
    def __init__(self, bank: dict):
        if bank.get("schema") != "ssa-rewrite-bank-v1":
            raise ValueError("unsupported rewrite-bank schema")
        self.rules = list(bank["rules"])
        self._patterns = {}
        ids = set()
        for rule in self.rules:
            if rule.get("schema") != "ssa-rewrite-v1" or rule["id"] in ids:
                raise ValueError("invalid or duplicate rewrite rule")
            ids.add(rule["id"])
            self._patterns[rule["id"]] = canonical_graph(
                _role_graph(rule["match"]["graph"], rule.get("bind", [])))

    def match_rule(self, rule: dict, graph: dict) -> dict | None:
        candidate = canonical_graph(graph)
        values: dict[str, Any] = {}
        return values if _bind(self._patterns[rule["id"]], candidate, values) else None

    def match(self, graph: dict) -> list[dict]:
        matches = []
        for rule in self.rules:
            bindings = self.match_rule(rule, graph)
            if bindings is not None:
                matches.append({"rule_id": rule["id"], "bindings": bindings})
        return matches

    def apply(self, rule_id: str, graph: dict) -> dict | None:
        rule = next((r for r in self.rules if r["id"] == rule_id), None)
        if rule is None: raise KeyError(rule_id)
        bindings = self.match_rule(rule, graph)
        if bindings is None: return None
        if len(rule.get("edit", [])) != 1 or rule["edit"][0].get("op") != "replace_matched_graph":
            raise ValueError(f"unsupported edit operation in {rule_id}")
        result = copy.deepcopy(rule["edit"][0]["graph"])
        role_names = {r["name"] for r in rule.get("bind", [])}
        result["args"] = [a for a in result["args"] if a[1] not in role_names]
        result = _substitute(result, bindings)
        return result


def load_bank(path: Path) -> RewriteEngine:
    return RewriteEngine(json.loads(path.read_text(encoding="utf-8")))
