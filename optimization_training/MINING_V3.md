# Automated transformation mining v3

This is an offline research subsystem, not a production compiler replacement. It preserves exactly the existing locator network, selector network, and teacher-derived transformation lookup table. No new networks, no manually authored rewrite rules, no production weight or bank changes. A content hash is a **candidate ID**, never an existing native bank ID.

## Run

From the repository root (PowerShell or shell), install the v1 dependencies. The v3 cumulative archive includes v1/v2 sources, so no previous overlay is required.

```powershell
python -m pip install -r optimization_training/requirements.txt
python optimization_training/trace_extract.py path/to/xxhash64.c --project xxhash --out optimization_training/runs/xxhash_trace --opt O2
python optimization_training/mine_pipeline.py optimization_training/runs/xxhash_trace --out optimization_training/runs/xxhash_mined
```

Pass the exact benchmark include/define/target flags to `trace_extract.py`. The pipeline works with existing v2 evidence too; extract the trace evidence archive to a folder and pass that folder as the first argument. New output paths must not exist. Use `--generalize-all` to attempt literal abstraction of neutral candidates as well; default prioritizes operation-reducing candidates. `--limit` caps the number of proposed comparisons per observation (default 256); depth is limited to 5 and expression size to 32. These are deliberate research bounds, not exhaustive extraction. Use `--graph path/to/canonical.json` to produce graph-relative locator and selector candidates in the same pure bitvector schema, not raw native tensor labels.

## What is automated

- Verify raw evidence SHA-256 and span digest for each consumed record.
- Extract typed unsigned GCC GIMPLE and unflagged LLVM integer SSA subgraphs, including local regions inside larger functions. Resolve simple GCC unsigned typedefs on supported x86-64 ABIs.
- Propose root-aligned and equivalence-search before/after expressions. Abstract variable names into positional ports; preserve constants and shift constraints. Use concrete counterexamples to cheaply reject bad proposals, then SMT QF_BV equivalence proofs for every admitted pair. Search alignment is heuristic; a proof validates the rewrite for the specified domain, not that a given teacher pass applied that exact rewrite. No memory, CFG, poison/undef, liveness, ABI or physical register proof is implied. Defined stable operands, exact typed graph match, dominance/availability and preservation of effects and live interior definitions are mandatory when applying a rewrite.
- Deduplicate by content-addressed typed graph pairs. Try replacing shared fixed literals with free ports; accept only newly proved generalizations. Preserve original exact patterns and observed provenance. Abstract operation counts are DAG operation counts, not measured code size, cycle count or number of actual eliminated instructions.
- Generate teacher-relative root/port labels and candidate selector IDs. `match.py` rechecks candidate IDs and SMT proofs, then finds matches in compatible canonical graph packets. It emits no negative labels and no production IDs. For native inference, a subsequent adapter must map canonical graph ports to the actual GPU graph windows, enforce all guards and translate candidate IDs into append-only qualified existing-bank IDs.
- For unsupported phases, generate a separate **unverified** structural candidate index with consistent numbered SSA/virtual-register renaming, preserved physical register names/flags and raw source spans, plus direct-call count deltas for inlining-family passes. These are proposals, possibly bookkeeping, correlated changes or multi-edit effects. No native labels or semantic proofs.

## Outputs

`exact/coverage-ledger.jsonl` accounts for every v2 observation (unsupported and remarks included), `exact/proof-results.jsonl` records proofs/unknown/rejections/screening, `bank/bank-candidates.jsonl` contains exact and generalized proved scalar graph pairs, `bank/proofs/` contains SMT queries, `bank/teacher-labels.jsonl` contains teacher-only candidate labels. `phases/phase-candidates.jsonl` and `phases/inline-call-deltas.jsonl` are unverified queues for specialized adapters. `summary.json` summarizes the pipeline. The scalar bank schema enforces null production IDs and null measured objectives. Training requires native aligned examples, positive/eligible root labels, legal candidate ID sets, old model/manifest identity, replay coverage, and disjoint project splits; none is implied by teacher labels alone.

## Limitations and next phases

Only scalar local bitvector transformations are proved. Inlining needs callee expansion, ABI and effect verification; loops need induction and memory-dependence proofs; memory and CFG require effect/alias/control-flow contracts; ISEL and register allocation need target instruction semantics, ABI, physical liveness and equivalence verification. This release automatically queues evidence for these phases but does not certify them. The captured xxHash target is Linux x86-64, not the Win64 benchmark target. No neural retraining, native compiler code-size or runtime benchmark, nor GPU execution is claimed. Offline CPU proof/extraction does not change the GPU-only production requirement.
