# V6: efficient teacher verification and extraction

Offline research tooling only. Existing production C17/CUDA, two neural networks (locator + selector), weights and transformation bank IDs are untouched. This release does not turn raw teacher snapshots into executable native transactions.

## Replay existing xxHash capture (Windows Developer PowerShell)

From the repository root, after extracting the cumulative ZIP over the existing `optimization_training` folder:

```powershell
python -m pip install -r optimization_training/requirements.txt
python -m unittest discover -s optimization_training/tests -v
python optimization_training/verify_parallel.py optimization_training/runs/xxhash_trace_v2 `
  --out optimization_training/runs/xxhash_verify_v6 `
  --jobs 4 --cache optimization_training/runs/teacher_proofs.sqlite
```

Use a new `--out` directory for every run. Reuse the same cache path for future runs. `--jobs 1` is often faster for very small datasets. Each process indexes the LLVM trace in memory; avoid setting a high worker count on memory-constrained systems. A cache is trusted local research state; use a fresh path to force full proof replay. Cache keys include exact SMT query SHA-256, solver implementation/version and verifier source hashes. Only SAT and UNSAT results are cached. Within one run striped process locks prevent concurrent duplicate solver execution. All raw spans retain file and content digest checks, including manifest membership. Preserve the input trace unchanged while a run is in progress. Timeout controls bound individual solver checks, not total compiler capture or symbolic construction time.

Outputs: `semantic-ledger.jsonl` retains the original SMT status; `semantic-candidates.jsonl` holds original SMT-proved snapshots; `structural-ledger.jsonl` and `structural-proofs/` hold separate conditional GIMPLE control-flow certificates. A row with SMT status unknown and a structural certificate has a *conditional structural* proof only. `retry-ledger.jsonl` contains paired observations with neither kind of proof. Unpaired observations are not rejected optimizations. `summary.json` separates counts, wall time, solver execution and cache hits. All native IDs/labels remain null.

Retry previously unresolved records after extending adapters, or allow longer SMT timeouts:

```powershell
python optimization_training/verify_parallel.py optimization_training/runs/xxhash_trace_v2 `
  --only-records optimization_training/runs/xxhash_verify_v6/retry-ledger.jsonl `
  --out optimization_training/runs/xxhash_retry_v6 `
  --jobs 4 --timeout-ms 15000 --cache optimization_training/runs/teacher_proofs.sqlite
```

Longer timeouts do not help unsupported semantics. Filter `--family cfg` (repeatable) to prioritize a family. This is not a proof of full C/LLVM/GCC/x86 semantics. The CFG certificate requires identical reachable statements and branch predicates plus identical types, target, callee bindings and hidden context. It can resolve literal boolean tests and label-only jump stuttering. It is not a native CFG edit or general dead-code optimizer.

## New source -> training candidates

```powershell
python optimization_training/learn_from_source.py path/to/source.c --project mylibrary `
  --out optimization_training/runs/mylibrary_v6 --opt O2 --jobs 4 `
  --cache optimization_training/runs/teacher_proofs.sqlite
```

This invokes the existing GCC/LLVM pass capture, scalar mining and generalization, structural candidate extraction, and new parallel verification in a single command. Specify `--gcc` and `--clang` and repeat `--flag=-I...`, `--flag=-D...`, `--gcc-flag=...`, `--llvm-flag=...` to reproduce the intended build. One translation unit at a time; arbitrary build-system/compile-database ingestion is not implemented. Default generalization is reducing candidates only; use `--generalize-all` to attempt all scalar templates. Scalar discovery/generalization remain serial; the parallel proof executor covers semantic pass-trace verification. Native training requires separate graph alignment and executable verified lookup-table binding. No new native labels are fabricated.

## Qualification

Linux x86-64, GCC 14.2, Clang 17, Z3 shared library 4.13.3.0. 73/73 unit tests passed. Same 4,320 xxHash records (2,148 paired) in three runs: 165 proved + 66 conditional SMT snapshots; 52 additional conditional GIMPLE certificates, 1,865 paired unknown. Serial/parallel/warm semantic and structural ledgers byte-identical. 462 query requests, 210 cold solver executions, 252 cache hits; 0 solver executions on warm replay. This is exact-query deduplication, not semantic equivalence-class proof caching. The measured old v5.1 run took 7.23 s, v6 cold serial 6.10 s, cold four workers 5.85 s, warm four workers 4.99 s (single runs on this container, capture excluded; timings not guaranteed). Fresh source smoke: 309 records, 9 validated scalar candidates, 118 SMT-proved/conditionally proved snapshots. Not a full-library native code-size or runtime improvement. No physical GPU or Windows execution of v6 performed.
