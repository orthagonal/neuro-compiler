# Common ISEL training format

`isel-training-packet-v1` is the ISEL equivalent of the SSA packet: one
phase-wide record contract for inputs, teacher outputs, negative candidates,
legality/proof metadata, transformation IDs, and source provenance.

Every packet retains its exact source JSON or typed tensor values. A common
typed graph view is added when an existing adapter can construct one. If it
cannot, the packet carries an opaque typed node plus the original input and
target payloads; the example stays in the dataset and is explicitly marked
`deferred`. The graph view is derived and never replaces source data. This
avoids silently dropping ABI-sensitive GCC RTL, LLVM IR/MIR, or legacy tensor
records just because the current graph adapter cannot interpret them.

Transformation IDs retain both the stable phase ID and the original
`namespace/local_id`. Labels distinguish teacher transformations, symbolic
patterns, negative training candidates, and deferred examples. Negative
candidates are not mislabeled as formally proved no-change results. Tensor
bundles retain each array's name, dtype, shape, and values; arrays with
different extents are not given invented row alignments.

## Current coverage

Rebuild with:

```powershell
python optimization_training/isel_unified/build_dataset.py
```

This writes `dataset.jsonl` and `manifest.json` in this directory. Current
generated packet counts:

| Packet kind | Count | Contents |
|---|---:|---|
| Teacher observations | 107 | All original R12 ISEL rows; 103 graph-translated, 4 preserved as opaque/deferred |
| Graph examples | 2,765 | 103 converted positives, 162 frozen/source patterns, 225 negative candidates, 2,275 live R11 native candidates |
| Prior model tensor examples | 300 | Exact 1,024-wide inputs, locator labels, packed selector outputs expanded to stable IDs, and holdout flags |
| Native tensor bundles | 3 | R11 SSA/MIR fixture arrays and legacy `bank.i32`, with native dtypes and shapes; non-live rows are preserved but unlabeled |
| Transformation entries | 75 | 50 phase-table entries, 7 legacy R11 rules, 17 R10 catalog entries, and one G4B16C address-fold contract |
| Source records | 13 | Five R7 variants, seven R11 SMT proofs, and the previous bank configuration |

The builder also records SHA-256 hashes for frozen weights, template tables,
manifests, source catalogs, and fixtures. It checks teacher-row count
conservation, packet ID uniqueness, feature tensor dimensions, and that the
locator labels agree with the multi-label selector targets.

## Known source gaps

The historical G3C and G4B16C training corpora are not present in this
checkout. Their frozen weights, transformation assets, and provenance hashes
are inventoried, but weights cannot reconstruct missing training examples.
The R11 fixture tensors are retained intact, though the original per-row
source graph capture is absent. These are explicit data-availability gaps,
not silently dropped or fabricated training examples.

This format establishes coverage of the available source records. It does not
claim all records are currently trainable, that the graph adapter is lossless
for every domain, or that a unified model is qualified to replace production
ISEL banks. The four deferred examples remain candidates for future adapter
work.

## Experimental unified bank

`train_deterministic_bank.py` reads the packet dataset and recomputes graph
features. It verifies that the original 300 graph inputs and labels still
match the previous model tensor records, then adds the eligible R11 fixture
candidates. The active bank has one learned locator and one deterministic
tensor selector. The selector does exact tensor comparisons against 128
train-side graph patterns and 124 feature-tensor patterns, then emits stable
phase IDs for the common lookup table. It has no learned selector head or
legacy fallback. All 51 transformation contracts remain in the lookup,
including one parameterized G4B16C address-fold entry. Five IDs (0–3 and 50)
lack train-side patterns; another 12 IDs occur only in the held-out split.

Reproduce the dataset and CUDA training:

```powershell
python optimization_training/isel_unified/build_dataset.py
python optimization_training/isel_unified/train_deterministic_bank.py --epochs 120 --seed 43117 --device cuda
```

The locator checkpoint, resumable optimizer snapshot, selector tensors, selector
ID map, transformation lookup, configuration, and metrics are under
[`experimental_bank`](experimental_bank). The previous learned selector is
archived under `learned_selector_baseline/` and is not loaded. The latest run
trained on CUDA in about 9.7 seconds of measured optimizer time. It used 2,265 unique graphs
(191 positive, 2,074 negative candidates), including 2,275 eligible R11 input
rows. R11's original function-14 holdout stays in validation: 714 rows,
including 20 positives. The total validation split is 45.6% because this
historical holdout is larger than the usual 20% group sample.

On that split, locator recall was 93.7%, with a 0.10% false positive rate on
negative candidates. The exact selector matched **128/128** train-side
positive graphs and made zero validation proposals on negative graphs. It
matched **0/63** held-out positive graphs, including **0/20** positives in the
original R11 function-14 holdout. Exact matching recognizes stored tensor
patterns and abstains on unseen graphs. The locator found all 20 function-14
positives and rejected all 529 negative candidate graphs, so the remaining
R11 gap is selector pattern coverage. There is only one source program family,
so this is not an independent program holdout.

`inference.py` loads the locator, exact tensor selector, and lookup table and
returns a non-committing proposal for an exact match. Opaque/deferred and
unseen graphs abstain; no learned-selector fallback runs. Native transformation
commits, legality transactions, code-quality parity, and production GPU wiring
are not qualified.
