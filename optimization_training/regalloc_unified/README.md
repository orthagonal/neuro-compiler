# Unified RegAlloc bank

This experiment puts the available RegAlloc observations, negative candidates,
historical patterns, native captures, and catalogs behind one lossless packet
contract. `regalloc-training-packet-v1` keeps each original record as typed
JSON; graph views and tensor views are derived and never replace the source.
Unavailable payloads (such as optimizer state inside old checkpoints) are
inventoried by hash and are not presented as training examples.

Build the packet corpus and deterministic tensor bank from the repository root:

```powershell
python optimization_training/regalloc_unified/build_bank.py
```

`train_bank.py` trains one locator/selector pair on the original 39-row,
1,024-wide RegAlloc tensor contract. The selector consumes fixed deterministic
feature tensors and maps output slots to stable phase IDs; ties resolve to the
lowest slot. The parity split and baseline tensor labels are preserved exactly.
The broader packet corpus remains available for future adapter work, but rows
without a graph-feature/label adapter are not silently converted into training
examples. The resulting model is experimental and does not replace native
allocation legality, ABI checks, or transaction adapters.

`dataset.jsonl` retains all source rows and source hashes. `bank.json` contains
stable IDs and recipes/contracts copied by reference from catalogs. `tensors/`
contains deterministic graph features, target-ID sets, and exact imported native
feature arrays. `manifest.json` reports source-level conservation and labels.
Catalog entries and native capture rows are kept distinct from teacher-positive
examples; synthetic negatives are not interpreted as formal no-change proofs.
Train and measure parity with:

```powershell
python optimization_training/regalloc_unified/train_bank.py --epochs 25 --device cpu
```

The latest run reproduces the original phase-bank report exactly: held-out
joint 0/1 and full replay joint 11/11. Those figures match the existing baseline,
including its poor single-positive holdout result; they demonstrate metric
parity, not improved generalization. R17's 43 native decisions use a separate
feature contract and remain a separately reported qualification set.

## Native compiler integration

The live compiler now has one RegAlloc bank dispatch in
`selfhost/compiler/middleend/adapters_r9/pipeline_stages/regalloc_phase_bank.inc`.
The home checkpoint dispatches the existing native R9, R17/R6, G2 affinity,
and G4B12 global-live adapters. The G2C phi adapter runs through the same bank
after physical MIR is materialized, since that adapter needs physical move
records. Frame layout, spill-slot reuse, ABI assignment, and legality checks
remain RegAlloc processing and safety machinery.

The `experimental_bank` deterministic tensor selector itself is not installed
in the compiler. Its exact graph signatures have no runtime feature adapter or
action mapping to the native adapters above, and its report marks it
`production_ready: false`. The integrated dispatch therefore uses the existing
native adapters; it does not claim that the experimental selector replaces
them. A C stress probe and xxhash qualification for the dispatch are in the
worktree/evidence captured with this integration.
