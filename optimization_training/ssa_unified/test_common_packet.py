import unittest

try:
    from .common_packet import make_packet, raw_packet
except ImportError:  # Support direct execution from this directory.
    from common_packet import make_packet, raw_packet


def fixture():
    # Two instructions in one block/function with a branch edge and a phi.
    return ({"B": 1, "C": 2, "E": 2, "K": 2, "F": 1, "G": 1, "P": 1, "O": 2},
            {"counts": [2, 2, 0, 2, 1, 1, 1, 1],
             "rows": [40, 1, 0, 0, 0, 0, 0, 42, 1, 1, 0, 0, 0, 0],
             "args": [-1] * 64, "targets": [1, -1, -1, -1],
             "mem": [-1, -1], "call": [-1, -1], "order": [0, 1],
             "edges": [0, 1], "blocks": [0, 0, 0, 0, 0, 0, 1, 1],
             "phi": [1, 0, 0], "live": [1, 1], "producer": [0]},
            {"program_id": "fixture", "source_family": "test", "source_sha256": "0"*64,
             "teacher_bank": "E14", "teacher_transform_id": "E14:test", "split": "train"})


class CommonPacketTests(unittest.TestCase):
    def test_round_trip_preserves_every_raw_tensor(self):
        ext, raw, provenance = fixture()
        packet = make_packet(ext, raw, provenance)
        self.assertEqual(raw_packet(packet), raw)
        self.assertEqual(len(packet["sites"]), ext["B"]*(ext["C"]+ext["K"]+ext["F"]+ext["G"]))

    def test_phi_and_cfg_relations_keep_original_indices(self):
        ext, raw, provenance = fixture()
        packet = make_packet(ext, raw, provenance)
        self.assertIn({"kind": "cfg", "src": 2, "dst": 3, "source_index": 0}, packet["relations"])
        self.assertIn({"kind": "phi_input", "src": 0, "dst": 1, "port": 0, "source_index": 0}, packet["relations"])

    def test_calls_point_to_functions_not_ssa_rows(self):
        ext, raw, provenance = fixture()
        raw["call"] = [0, -1]
        packet = make_packet(ext, raw, provenance)
        self.assertIn({"kind": "call_target", "src": 0, "dst": 4, "source_index": 0}, packet["relations"])

    def test_rejects_truncated_or_retyped_input(self):
        ext, raw, provenance = fixture()
        raw["phi"] = [1, 0]
        with self.assertRaises(ValueError):
            make_packet(ext, raw, provenance)
        ext, raw, provenance = fixture()
        raw["live"] = [True, False]
        with self.assertRaises(ValueError):
            make_packet(ext, raw, provenance)

    def test_final_acceptance_extent_is_distinct_from_ssa_rows(self):
        ext, raw, provenance = fixture()
        ext["A"] = 3
        raw["accepted"] = [1, 2, 0]
        packet = make_packet(ext, raw, provenance)
        self.assertEqual([s["kind"] for s in packet["sites"][-3:]], ["acceptance"] * 3)
        self.assertEqual(raw_packet(packet)["accepted"], [1, 2, 0])


if __name__ == "__main__":
    unittest.main(verbosity=2)
