# SSA common representation v2

`common_v2` is the lossless common envelope for SSA optimization training
examples. It replaces the E2-only assumptions in `common_packet.py` as the
dataset interchange format; the v1 packet remains available to the existing
experimental model and production path.

Each example has three aligned inputs:

1. `value` preserves the complete source record as JSON with its original
   object/list structure and scalar kinds. JSON integers retain arbitrary
   precision; float values round-trip through Python's shortest exact decimal
   form. This retains unfamiliar opcodes, relation kinds, widths, ABI
   attributes, proof guards, before/after graphs, recipes and provenance.
2. `graph` declares the value as an open-vocabulary containment graph.
   Object keys and list indices are edge roles, preserving field names and
   operand/order positions. Edges can be materialized directly from the JSON
   tree, so the graph view does not duplicate every value.
3. `semantic_graphs` translates embedded SSA/CFG graphs to shared node and
   relation fields. It keeps original op names, widths, attributes, block
   membership, interfaces, and arbitrary edge kinds. Unknown or dangling links
   are retained in `unresolved_links` and the original `value` remains intact.
4. `tensor_views` references exact dtype/shape binary arrays and, where
   applicable, the row slice belonging to the example. It does not convert
   integer or floating-point values to a common lossy dtype.

Labels and legality/proof contracts are kept in `labels`, while `provenance`
identifies the source bank, file, row and canonical source-record hash.
Transformation catalogs are listed separately in `manifest.json`; catalog
entries are not counted as teacher training examples. R13's 750 native slots
are represented as unlabeled bank rows because its labels file is empty.

Rebuild and audit from the repository root:

```powershell
py optimization_training/ssa_unified/build_common_dataset.py
py optimization_training/ssa_unified/audit_common_dataset.py
py optimization_training/ssa_unified/test_common_representation.py
py optimization_training/ssa_unified/train_common_v2_smoke.py --out runs/ssa_common_v2_smoke_repro
```

`manifest.json` reports every source and row count. The audit checks typed
record round trips, graph references, tensor file hashes, dtype/shape, slice
bounds and per-source coverage. This establishes representational coverage;
it does not claim that one learned locator/selector has already learned to
interpret every family or that its optimization quality is qualified.
