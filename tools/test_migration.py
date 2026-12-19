"""Negative controls for the native Win64 comparator, no GPU required."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

import compare_migration_captures as cmp


def words(*items):
    return struct.pack("<"+"q"*len(items), *items)


def fixture(root, unit=0, separate=False):
    root.mkdir(exist_ok=True)
    blobs = {"after_counts.i64": words(1,0,0,0,0,0,0,0),
             "after_blocks.i64": bytes(32), "after_edges.i64": b"",
             "after_order.i64": bytes(8), "after_phi.i64": b"",
             "frame.i64": words(16), "saved.i64": words(0),
             "postabi_record.i64": bytes(64),
             "machine_fn_size.i64": words(2), "machine_fn_offsets.i64": words(0,2),
             "machine_text.u8": b"\x90\xc3"}
    for k, size in cmp.SSA.items():
        blobs["after_"+k] = bytes(size)
    for k in ("mir", "physical"):
        blobs[k+"_count.i64"] = words(1)
        blobs[k+"_headers.i64"] = bytes(128)
        blobs[k+"_operands.i64"] = bytes(112)
    for k in ("pre_e7_machine_", "post_e7_machine_"):
        blobs[k+"count.i64"] = words(1)
        blobs[k+"headers.i64"] = bytes(64)
        blobs[k+"operands.i64"] = bytes(168)
    for k in ("begin","end","baseline_home","r9_home","r6_home","g2_home",
              "global_home","homes","owners","bank","width"):
        blobs[k+".i64"] = bytes(48)
    for k in cmp.LIVE:
        blobs[k+".u32"] = bytes(4)
    for k, v in blobs.items():
        if separate and (k in cmp.RA_FILES or k.startswith(("pre_e7_", "post_e7_"))):
            (root/"ra").mkdir(exist_ok=True)
            (root/"ra"/k).write_bytes(v)
        else:
            (root/f"unit{unit}_{k}").write_bytes(v)


class Tests(unittest.TestCase):
    def setUp(self):
        d = tempfile.TemporaryDirectory()
        self.addCleanup(d.cleanup)
        self.a, self.b = Path(d.name)/"a", Path(d.name)/"b"
        fixture(self.a)
        fixture(self.b)

    def check(self, stage=None):
        self.assertEqual(cmp.compare(self.a, self.b)["first_discrepancy"],
                         cmp.STAGES[stage] if stage is not None else None)

    def test_valid(self):
        self.check()

    def test_real_directory_layout(self):
        other = self.b.parent/"split"
        fixture(other, separate=True)
        (other/"ra"/"physical_headers.i64").write_bytes(bytes(1024))
        self.b = other
        self.check()

    def test_missing_counts_on_both(self):
        for p in (self.a,self.b):
            (p/"unit0_after_counts.i64").unlink()
        self.check(0)

    def test_longer_active_ssa(self):
        (self.b/"unit0_after_counts.i64").write_bytes(words(2,0,0,0,0,0,0,0))
        for name, size in cmp.SSA.items():
            (self.b/("unit0_after_"+name)).write_bytes(bytes(size*2))
        self.check(0)

    def test_capacity_padding(self):
        (self.b/"unit0_after_args.i64").write_bytes(bytes(256)+b"x"*256)
        (self.b/"unit0_machine_text.u8").write_bytes(b"\x90\xc3junk")
        self.check()

    def test_invalid_function_offsets(self):
        for d in (self.a,self.b):
            (d/"unit0_machine_fn_offsets.i64").write_bytes(words(0,1))
        self.check(7)

    def test_equal_truncation(self):
        for d in (self.a,self.b):
            (d/"unit0_mir_headers.i64").write_bytes(bytes(64))
        self.check(1)

    def test_mutations_at_each_stage(self):
        for i, name in enumerate(("after_live.u8","mir_operands.i64","live_in.u32",
                                  "baseline_home.i64","r6_home.i64","frame.i64",
                                  "post_e7_machine_headers.i64","machine_text.u8")):
            with self.subTest(name=name):
                p = self.b/("unit0_"+name)
                original = p.read_bytes()
                p.write_bytes(bytes([original[0]^1])+original[1:])
                self.check(i)
                p.write_bytes(original)

    def test_second_unit(self):
        fixture(self.a, 1)
        fixture(self.b, 1)
        (self.b/"unit1_machine_text.u8").write_bytes(b"\xcc\xc3")
        self.check(7)

    def test_different_units(self):
        fixture(self.b, 2)
        self.assertEqual(cmp.compare(self.a,self.b)["first_discrepancy"], "unit_set")

    def test_ambiguous(self):
        fixture(self.b, 2)
        (self.b/"baseline_home.i64").write_bytes(bytes(48))
        with self.assertRaises(ValueError):
            cmp.compare(self.a,self.b)

    def test_missing_evidence(self):
        for d in (self.a,self.b):
            (d/"unit0_baseline_home.i64").unlink()
        self.assertEqual(cmp.compare(self.a,self.b)["boundaries"][3]["status"],"incomplete")

    def test_cli_exit(self):
        for expected in (0,2):
            if expected:
                (self.b/"unit0_machine_text.u8").unlink()
            result = subprocess.run([sys.executable,cmp.__file__,self.a,self.b],capture_output=True)
            self.assertEqual(result.returncode, expected)
            self.assertEqual(bool(json.loads(result.stdout)["first_discrepancy"]),bool(expected))


if __name__ == "__main__":
    unittest.main(verbosity=2)
