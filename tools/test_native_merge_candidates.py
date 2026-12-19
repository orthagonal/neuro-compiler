import struct
import tempfile
import unittest
from pathlib import Path

from extract_native_merge_candidates import index_units, load_unit, proposals


def graph():
    rows = [[0, 7, 0, 0, 0, 0, 0] for _ in range(7)]
    rows[2][0], rows[2][5] = 3, 0x55
    rows[3][0], rows[3][5] = 3, 0xffffffaa
    rows[4][0] = rows[5][0] = 14
    rows[6][0] = 15
    args = [[-1]*32 for _ in rows]
    args[4][:2], args[5][:2], args[6][:2] = [0, 2], [3, 1], [4, 5]
    return rows, args, [-1]*7, [-1]*7, bytearray([1]*7)


class Tests(unittest.TestCase):
    def test_match_and_bit_identity(self):
        hit, = proposals(*graph())
        self.assertEqual(hit["inputs"], [0, 1])
        self.assertIsNone(hit["transform_id"])
        for x in range(16):
            for y in range(16):
                for m in range(16):
                    self.assertEqual((x & m) | (y & (~m & 15)), ((x ^ y) & m) ^ y)

    def test_reject_noncomplement(self):
        g = graph()
        g[0][3][5] ^= 1
        self.assertEqual(list(proposals(*g)), [])

    def test_reject_effects_and_locations(self):
        for field, index in ((2, 4), (3, 5), (4, 6)):
            g = graph()
            g[field][index] = 0 if field == 4 else 1
            self.assertEqual(list(proposals(*g)), [])
        g = graph()
        g[0][4][3] = 1
        self.assertEqual(list(proposals(*g)), [])

    def test_capture_roundtrip(self):
        rows, args, mem, calls, live = graph()
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            def write(name, values):
                (p / ("unit0_after_" + name + ".i64")).write_bytes(
                    struct.pack("<" + "q"*len(values), *values))
            write("counts", [7] + [0]*7)
            write("rows", sum(rows, []))
            write("args", sum(args, []))
            write("mem", mem)
            write("call", calls)
            (p/"unit0_after_live.u8").write_bytes(live)
            files = index_units(p)["0"]
            self.assertEqual(len(list(proposals(*load_unit(files)))), 1)
            (p/"unit0_after_args.i64").write_bytes(b"")
            with self.assertRaises(ValueError):
                load_unit(files)


if __name__ == "__main__":
    unittest.main()
