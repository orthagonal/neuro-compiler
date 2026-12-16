# NeuroCompiler optimization training — v1

Offline research subsystem, independent of the production GPU compiler. The production design remains exactly two neural networks and a lookup table:

1. **Locator network**: identifies eligible edit points in native NeuroCompiler graph tensors. The label is the verified positive node/region, together with the eligible mask; unlabeled is not negative.
2. **Selector network**: selects a transformation bank ID at that edit point. Multiple verified teacher alternatives should remain separate observations, with objective-specific ranking.
3. **Transformation lookup table**: contains the actual typed graph rewrites, bindings and legality constraints. Candidate hashes are NOT production IDs. Only verified, native-aligned and explicitly registered candidates may enter a bank. Existing IDs must never be renumbered; preserve manifest hashes and checkpoint compatibility.

The verifier is deterministic, not a third learned network. No handcrafted optimization rule is used to generate teacher targets. CPU teacher execution/verification is offline only, never production compilation. Existing production files, weights and banks are untouched.

## Run

From `C:\GitHub\neuro-compiler` in PowerShell (Python 3.10+, GCC and Clang available):

```powershell
python -m pip install -r optimization_training/requirements.txt
python optimization_training/extract.py optimization_training/examples/scalar.c --project smoke --out optimization_training/runs/smoke
python optimization_training/extract.py C:/GitHub/library-benchmark/path/to/xxhash.c --project xxhash --out optimization_training/runs/xxhash --opt O3
```

Pass `--gcc` and `--clang` with executable paths if needed. Pass shared flags as `--flag=-Iabsolute/path` or `--flag=-DNAME=1` (repeat); use `--gcc-flag` / `--llvm-flag` for teacher-specific flags. Directory inputs recursively select `.c` files; prefer explicitly selected translation units for real projects. Match target triple, ABI, source revision, defines, include paths and optimization flags to benchmark builds. This first version does not import compilation databases or reproduce arbitrary build systems. Run directories must not already exist. Compiler dumps may consume considerable disk; choose output paths accordingly. Only execute trusted codebases and trusted compiler executables. Tests: from this directory, `python -m unittest discover -s tests -v`.

## Data contract

`schema/training-v1.schema.json` is a JSON Schema 2020-12 observation contract. `before` and `after` store typed nodes, ordered operands, input/output IDs, blocks, edges, effects and constraints. Current implementation is a deliberately strict pure scalar bitvector subset (GCC unsigned 32-bit; LLVM 32/64-bit), single block, same-width inputs, one return. Unsupported IR is skipped, not approximated. Memory effects, CFG, flags/poison, vector and floating point, register allocation and ABI require dedicated semantic adapters/verifiers. The schema reserves fields for these future stages; it does not implement them.

Each observation contains source/preprocessed hashes, teacher version, target, flags, function symbol, pass, raw evidence path/hash and line range, aligned inputs/outputs, proof status and SMT query digest, objectives (operation counts, plus optional measured runtime and bytes), and training labels. The proof establishes equality of supported normalized graph semantics, not full-source or native machine-code correctness. `runtime_ns` and `machine_bytes` are null until measured at matching scope. Fewer graph operations are not a measured speedup. Equal or worse-cost but valid teacher rewrites are retained for later ranking. `split_group` currently groups by project; corpus splitting and near-duplicate detection are future work.

Output files:
- `raw/`: preprocessed source, compiler version/target, commands, GCC tree/RTL dumps and optimization remarks, LLVM IR before/after pass trace and optimization records, assembly and object files.
- `observations.jsonl`: all normalized changed graph pairs, with proof state.
- `verified.jsonl`: proved teacher candidates only, **not** native training rows.
- `quarantine.jsonl`: failed/unknown/unsupported proofs; never train on these as positive labels.
- `bank-candidates.jsonl`: content-addressed exact graph pair candidates (not generalized templates or native IDs).
- `proofs/`: replayable SMT-LIB queries; `summary.json`: counts/failures.

GCC pairs are consecutive supported snapshots observed in tree dump order, not guaranteed single-pass causality. LLVM pairs match before/after pass trace markers. Function-level pairing is within a single teacher, not cross-compiler alignment. Neither model is trained yet. Native labels and bank IDs remain null; the schema rejects native-aligned records missing proof, native graph identity or selector/locator labels. A future native adapter must additionally enforce cross-field consistency, legal bindings, exact native graph semantics and current manifest membership before any training or production promotion.

## Next integration

- Feed per-function benchmark deficits and actual compile commands into the extractor; retain all teacher alternatives.
- Recover existing native graph encodings, learned transformation table IDs and model feature contracts; align teacher regions with native SSA/MIR and verify the actual native substitution.
- Generalize/deduplicate graph templates, extend verification for memory/CFG/inlining and joint instruction selection/register allocation; extract actual backend targets from RTL/MIR/assembly.
- Emit locator training rows (graph, eligible mask, positive edit points) and selector rows (graph/edit point, legal candidate IDs, verified target IDs and objective labels). Append new verified table entries, never silently alter existing IDs.
- Train the two existing networks, qualify on held-out codebases, export compatible weights and GPU-resident tables only after correctness and benchmark gates.

## Initial qualification (Linux x86-64)

GCC 14.2.0, Clang 17.0.0, Z3: 3/3 regression tests passed. Scalar smoke: 1 GCC + 7 LLVM verified candidate observations. Real configured xxHash translation unit (XXH32/64, no XXH3; extracted from prior benchmark evidence), O2, Linux host target: 0 GCC + 8 LLVM verified scalar observations; 3,478 GCC and 6,889 LLVM unsupported snapshot/function occurrences (not unique functions). This is **not** Windows ABI qualification or a benchmark of performance, and is not a complete optimization dataset. See `qualification/` for summaries; full raw capture is separate. No native labels or production bank registrations were made.

## Current cumulative release

See `SEMANTIC_V5.md` for current proof contracts, qualification and Windows replay instructions. `SEMANTIC_V4.md` and earlier sections document historical scope.

### V6 parallel verification
See `PARALLEL_V6.md` for the one-command source-to-candidates pipeline, parallel replay, cache, retry ledger and qualification. This supersedes the v5 replay command for new runs.
