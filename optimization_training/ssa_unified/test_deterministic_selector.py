import hashlib
import json
import struct
import unittest
from pathlib import Path

from add_next_banks import k5_packet, signed_literal
from deterministic_selector import (DeterministicSSASelector, _gimple_scalar_graph,
                                    _llvm_scalar_graph, expand_rotate_graph)
from build_teacher_dataset import r13_template, e14_template, packet_from_ir, OP
from packet_compose import combine_function_packets

ROOT = Path(__file__).resolve().parents[2]
TABLE = ROOT / "optimization_training/ssa_unified/transformation_table.json"
R7 = ROOT / "optimization_training/banks/legacy/ssa/R7_ssa/bank.json"


class UnifiedDeterministicSelectorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.table = json.loads(TABLE.read_text(encoding="utf-8"))
        cls.selector = DeterministicSSASelector(cls.table)
        cls.records = json.loads(R7.read_text(encoding="utf-8"))
        cls.by_candidate = {row["candidate_id"]: row for row in cls.records}
        cls.rules = {entry["parameters"]["candidate_id"]: entry
                     for entry in cls.table["entries"]
                     if entry.get("source_bank") == "R7/ssa"
                     and entry.get("qualification") == "qualified_experimental"
                     and entry.get("parameters", {}).get("candidate_id") in cls.by_candidate}

    def test_all_qualified_k5_rules_match_their_frozen_e2_packets(self):
        self.assertGreater(len(self.rules), 0)
        source_hash = hashlib.sha256(R7.read_bytes()).hexdigest()
        checked = 0
        for candidate_id, entry in self.rules.items():
            packet = k5_packet(self.by_candidate[candidate_id], source_hash)
            ids = {x["transformation_id"] for x in self.selector.candidates(packet)}
            self.assertIn(entry["transformation_id"], ids, candidate_id)
            checked += 1
        self.assertEqual(checked, len(self.rules))

    def test_fixed_rotate_lowerings_are_formally_equivalent(self):
        import z3
        cases = set()
        for record in self.records:
            for side in ("before", "after"):
                graph = record[side]
                by_id = {int(n["id"]): n for n in graph["nodes"]}
                for node in graph["nodes"]:
                    if node.get("op") not in ("rotl", "rotr"): continue
                    width = int(node["type"]["bits"])
                    amount = int(by_id[int(node["operands"][1])]["attrs"]["value"])
                    cases.add((node["op"], width, amount))
        self.assertGreaterEqual(len(cases), 30)
        for op, width, amount in cases:
            x = z3.BitVec("x", width)
            if op == "rotl":
                native = z3.RotateLeft(x, amount)
                lowered = (x << amount) | z3.LShR(x, width - amount)
            else:
                native = z3.RotateRight(x, amount)
                lowered = z3.LShR(x, amount) | (x << (width - amount))
            solver = z3.Solver(); solver.add(native != lowered)
            self.assertEqual(solver.check(), z3.unsat, (op, width, amount))

    def test_selection_is_repeatable_and_preserves_packet(self):
        candidate_id, entry = next(iter(self.rules.items()))
        packet = k5_packet(self.by_candidate[candidate_id], hashlib.sha256(R7.read_bytes()).hexdigest())
        before = json.dumps(packet, sort_keys=True)
        first = self.selector.select(packet)
        second = self.selector.select(packet)
        self.assertEqual(first, second)
        self.assertTrue(all(x["deterministic"] for x in first))
        self.assertEqual(before, json.dumps(packet, sort_keys=True))

    def test_constant_mismatch_rejects_the_teacher_rule(self):
        candidate_id, entry = next((cid, e) for cid, e in self.rules.items()
                                   if any(n.get("op") == "const" for n in e["parameters"]["before"]["nodes"]))
        packet = k5_packet(self.by_candidate[candidate_id], hashlib.sha256(R7.read_bytes()).hexdigest())
        const_node = next(n for n in entry["parameters"]["before"]["nodes"] if n.get("op") == "const")
        const_width = int(const_node["type"]["bits"])
        value = int(const_node["attrs"]["value"]) & ((1 << const_width) - 1)
        raw = packet["raw"]
        actual = next(i for i, row in enumerate(zip(*[iter(raw["rows"])] * 7))
                      if row[0] == 3 and row[1] in (6, 8)
                      and ({6: 32, 8: 64}[row[1]]) == const_width
                      and (int(row[5]) & ((1 << const_width) - 1)) == value)
        raw["rows"][actual * 7 + 5] = value ^ 1
        ids = {x["transformation_id"] for x in self.selector.candidates(packet)}
        self.assertNotIn(entry["transformation_id"], ids)

    def test_one_selector_covers_r13_and_e14_and_mixed_packets(self):
        by_r13 = {int(e["source_local_id"]): e["transformation_id"]
                  for e in self.table["entries"] if e.get("source_bank") == "R10/memory_r13"
                  and e.get("qualification") == "qualified_experimental"}
        for pattern, local_id in enumerate((136, 155, 528, 729)):
            packet = r13_template(pattern)
            found = {x["transformation_id"] for x in self.selector.candidates(packet)}
            self.assertIn(by_r13[local_id], found, f"R13 pattern {pattern}")

        bank_path = ROOT / "selfhost/assets/transformation_banks/native_e14/assets/cfg_bank.i64"
        bank = struct.unpack("=" + "q" * (bank_path.stat().st_size // 8), bank_path.read_bytes())
        e14_entries = {int(e["source_local_id"]): e["transformation_id"]
                       for e in self.table["entries"] if e.get("source_bank") == "native_e14"
                       and e.get("qualification") == "qualified_experimental"}
        for record in (bank[i:i+4] for i in range(0, len(bank), 4)):
            packet = e14_template(list(record))
            found = {x["transformation_id"] for x in self.selector.candidates(packet)}
            self.assertIn(e14_entries[record[3]], found, f"E14 rule {record[3]}")

        mixed, _sites = combine_function_packets(r13_template(0), e14_template(list(bank[:4])))
        found = {x["transformation_id"] for x in self.selector.candidates(mixed)}
        self.assertIn(by_r13[136], found)
        self.assertIn(e14_entries[bank[3]], found)

    def test_same_selector_matches_native_e6_and_abstains_on_bad_order(self):
        entry = next(e for e in self.table["entries"] if e.get("source_bank") == "native_e6"
                     and e.get("qualification") == "qualified_experimental")
        rows = [[2, 2, 0, 0, 0, 0, 0], [33, 6, 0, 0, 0, 0, 0], [41, 0, 0, 0, 0, 0, 0]]
        args = [[-1] * 32, [0] + [-1] * 31, [1] + [-1] * 31]
        packet = packet_from_ir(rows, args, [-1] * 3, [[-1, -1]] * 3, [], [[0, 0, 1, 0]], [],
            [0, 1, 2], [1], "e6-exact-contract", "e6_selector_unit_test", "0" * 64,
            "E6", "0", "train")
        found = {x["transformation_id"] for x in self.selector.candidates(packet)}
        self.assertIn(entry["transformation_id"], found)
        packet["raw"]["order"] = [1, 0, 2]
        found = {x["transformation_id"] for x in self.selector.candidates(packet)}
        self.assertNotIn(entry["transformation_id"], found)

    def test_all_enabled_xr4_rules_share_the_same_selector(self):
        import z3
        entries = [e for e in self.table["entries"] if e.get("source_bank") == "R9/xr4"
                   and e.get("qualification") == "qualified_experimental"]
        self.assertEqual(len(entries), 8)
        ty_by_width = {32: 6, 64: 8}
        op_map = {"add": 7, "and": 14, "or": 15, "xor": 16,
                  "shl": 17, "lshr": 19, "mul": 9}

        def bv_expr(expr, width, variables):
            if expr[0] == "v":
                return variables.setdefault(int(expr[1]), z3.BitVec(f"r9_v{expr[1]}_{width}", width))
            if expr[0] == "c": return z3.BitVecVal(int(expr[1]) & ((1 << width) - 1), width)
            left, right = bv_expr(expr[1], width, variables), bv_expr(expr[2], width, variables)
            return {"add": lambda: left + right, "and": lambda: left & right,
                    "or": lambda: left | right, "xor": lambda: left ^ right,
                    "mul": lambda: left * right, "shl": lambda: left << right,
                    "lshr": lambda: z3.LShR(left, right)}[expr[0]]()

        for entry in entries:
            p = entry["parameters"]
            variables = {}
            solver = z3.Solver()
            solver.add(bv_expr(p["source"], p["width"], variables) !=
                       bv_expr(p["destination"], p["width"], variables))
            self.assertEqual(solver.check(), z3.unsat, str(entry["source_local_id"]))
            rows, args, mem, targets = [], [], [], []
            variables = {}

            def emit(expr):
                if expr[0] == "v":
                    port = int(expr[1])
                    if port not in variables:
                        variables[port] = len(rows)
                        rows.append([OP["arg"], ty_by_width[p["width"]], 0, 0, 0, port, 0])
                        args.append([-1] * 32); mem.append(-1); targets.append([-1, -1])
                    return variables[port]
                if expr[0] == "c":
                    rows.append([OP["const"], ty_by_width[p["width"]], 0, 0, 0,
                                 signed_literal(expr[1], p["width"]), 0])
                    args.append([-1] * 32); mem.append(-1); targets.append([-1, -1])
                    return len(rows) - 1
                left, right = emit(expr[1]), emit(expr[2])
                rows.append([op_map[expr[0]], ty_by_width[p["width"]], 0, 0, 0, 0, 0])
                a = [-1] * 32; a[:2] = [left, right]
                args.append(a); mem.append(-1); targets.append([-1, -1])
                return len(rows) - 1

            root = emit(p["source"])
            rows.append([OP["ret"], ty_by_width[p["width"]], 0, 0, 0, 0, 0])
            a = [-1] * 32; a[0] = root
            args.append(a); mem.append(-1); targets.append([-1, -1])
            count = len(rows)
            packet = packet_from_ir(rows, args, mem, targets, [], [[0, 0, 1, count]], [],
                list(range(count)), [1], f"xr4-{entry['source_local_id']}", "xr4_unit_test",
                "0" * 64, "XR4", str(entry["source_local_id"]), "train")
            found = {x["transformation_id"] for x in self.selector.candidates(packet)}
            self.assertIn(entry["transformation_id"], found, str(entry["source_local_id"]))

    def test_hashed_r7_cfg_rules_are_in_the_same_selector(self):
        import z3
        entries = [e for e in self.table["entries"] if e.get("source_bank") == "R7/cfg"
                   and e.get("qualification") == "qualified_experimental"]
        self.assertEqual(len(entries), 2)
        by_condition = {int(e["parameters"]["recipe"]["source"]["condition"]): e for e in entries}
        for entry in entries:
            solver = z3.Solver()
            solver.add(z3.parse_smt2_string(entry["parameters"]["proof"]))
            self.assertEqual(solver.check(), z3.unsat)
        for value in (0, 1, 2):
            rows = [[OP["const"], 6, 0, 0, 0, value, 0],
                    [OP["cbr"], 0, 0, 0, 0, 0, 0],
                    [OP["ret"], 0, 1, 0, 0, 0, 0],
                    [OP["ret"], 0, 2, 0, 0, 0, 0]]
            args = [[-1] * 32 for _ in rows]; args[1][0] = 0
            packet = packet_from_ir(rows, args, [-1] * 4, [[-1, -1], [1, 2], [-1, -1], [-1, -1]],
                [[0, 1], [0, 2]], [[0, 0, 1, 2], [0, 0, 0, 1], [0, 0, 0, 1]], [],
                [0, 1, 2, 3], [1, 1, 1], f"r7-cfg-{value}", "r7_cfg_unit_test", "0" * 64,
                "R7/cfg", str(value), "train")
            found = {x["transformation_id"] for x in self.selector.candidates(packet)}
            expected = by_condition[value]["transformation_id"] if value in by_condition else None
            if expected is None:
                self.assertFalse(found)
            else:
                self.assertEqual(found, {expected})

    def test_proved_gimple_scalar_rules_match_the_frozen_packet(self):
        entries = [e for e in self.table["entries"] if e.get("source_bank") == "R10/ssa"
                   and e.get("qualification") == "qualified_experimental"]
        self.assertEqual(len(entries), 15)
        op_map = {"arg": 2, "const": 3, "copy": 58, "add": 7, "mul": 9,
                  "and": 14, "xor": 16, "shl": 17, "lshr": 19, "or": 15}
        for entry in entries:
            recipe = entry["parameters"]["recipe"]
            parser = _gimple_scalar_graph if recipe["stage"] == "gimple" else _llvm_scalar_graph
            graph = expand_rotate_graph(parser(recipe["source"]))
            rows, args, mem, targets = [], [], [], []
            row_of = {}
            for node in graph["nodes"]:
                width = int(node["type"]["bits"]); typ = {32: 6, 64: 8}[width]
                attrs = node.get("attrs", {})
                value = int(attrs.get("port", 0)) if node["op"] == "arg" else (
                    signed_literal(attrs["value"], width) if node["op"] == "const" else 0)
                row_of[int(node["id"])] = len(rows)
                rows.append([op_map[node["op"]], typ, 0, 0, 0, value, 0])
                a = [-1] * 32
                for port, operand in enumerate(node.get("operands", [])): a[port] = row_of[int(operand)]
                args.append(a); mem.append(-1); targets.append([-1, -1])
            root = row_of[int(graph["outputs"][0])]
            rows.append([OP["ret"], rows[root][1], 0, 0, 0, 0, 0])
            a = [-1] * 32; a[0] = root
            args.append(a); mem.append(-1); targets.append([-1, -1])
            count = len(rows)
            packet = packet_from_ir(rows, args, mem, targets, [], [[0, 0, 1, count]], [],
                list(range(count)), [1], f"r10-ssa-{entry['source_local_id']}", "r10_gimple_scalar_test",
                "0" * 64, "R10/ssa", str(entry["source_local_id"]), "train")
            found = {x["transformation_id"] for x in self.selector.candidates(packet)}
            self.assertIn(entry["transformation_id"], found, str(entry["source_local_id"]))

    def test_proved_r10_constant_return_cfg_rule_uses_the_shared_selector(self):
        entry = next(e for e in self.table["entries"] if e.get("source_bank") == "R10/cfg"
                     and e.get("qualification") == "qualified_experimental")
        def make(value):
            rows = [[OP["const"], 6, 0, 0, 0, value, 0], [OP["br"], 0, 0, 0, 0, 0, 0],
                    [OP["ret"], 6, 1, 0, 0, 0, 0]]
            args = [[-1] * 32 for _ in rows]; args[2][0] = 0
            return packet_from_ir(rows, args, [-1] * 3, [[-1, -1], [1, -1], [-1, -1]],
                [[0, 1]], [[0, 0, 1, 2], [0, 0, 0, 1]], [], [0, 1, 2], [1, 1],
                f"r10-cfg-{value}", "r10_cfg_unit_test", "0" * 64, "R10/cfg", str(value), "train")
        found = {x["transformation_id"] for x in self.selector.candidates(make(803))}
        self.assertIn(entry["transformation_id"], found)
        found = {x["transformation_id"] for x in self.selector.candidates(make(804))}
        self.assertNotIn(entry["transformation_id"], found)


if __name__ == "__main__":
    unittest.main(verbosity=2)
