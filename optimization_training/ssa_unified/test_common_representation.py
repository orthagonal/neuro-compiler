import unittest

from common_representation import decode_value, encode_value, generic_graph, make_example, semantic_graph_views


class CommonRepresentationTests(unittest.TestCase):
    def test_round_trip_types_and_large_scalars(self):
        value = {"op": "rotate_left_custom", "width": 127, "signed": False,
                 "literal": 2**100, "ratio": 0.125, "none": None,
                 "nested": ["value", {"edge_kind": "new_relation_kind"}]}
        self.assertEqual(decode_value(encode_value(value)), value)

    def test_graph_keeps_open_vocabulary_and_paths(self):
        graph = generic_graph({"nodes": [{"op": "rotate_left_custom"}],
                               "edges": [{"kind": "cross_block_memory_order"}]})
        self.assertIn("contains", graph["relation_vocabulary"])
        self.assertEqual(graph["encoding"], "typed-value-containment-v1")
        self.assertEqual(graph["edge_role_encoding"], "object-key-or-list-index")

    def test_graph_normalizes_implicit_and_explicit_ssa_edges(self):
        record = {"before": {"nodes": [{"id": 4, "op": "input", "operands": []},
                                           {"id": 8, "op": "rotate_custom", "operands": [4]}],
                             "edges": [], "blocks": [{"id": 0, "nodes": [4, 8]}],
                             "inputs": [4], "outputs": [8]}}
        views = semantic_graph_views(record)
        self.assertEqual(len(views), 1)
        self.assertEqual(views[0]["view_path"], "$/before")
        self.assertIn("operand", views[0]["relation_vocabulary"])
        self.assertIn("block_member", views[0]["relation_vocabulary"])
        self.assertEqual(views[0]["nodes"][1]["op"], "rotate_custom")

    def test_source_digest_is_stable(self):
        a = make_example(example_id="e", source_path="a.jsonl", source_index=0,
                         bank_id="bank", record={"id": 1})
        b = make_example(example_id="e", source_path="a.jsonl", source_index=0,
                         bank_id="bank", record={"id": 1})
        self.assertEqual(a["provenance"]["source_record_sha256"], b["provenance"]["source_record_sha256"])


if __name__ == "__main__":
    unittest.main()
