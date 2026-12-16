# Automated semantic verification v4

Cumulative offline research package. Existing production optimizer weights, GPU implementation and lookup tables are untouched. The two-network locator/selector architecture remains the only learned optimization architecture. Deterministic instruction semantics are a verification oracle, not handcrafted optimization transformations.

## Run

From the repository root, install `optimization_training/requirements.txt`. Existing v2 xxHash evidence can be unpacked into a directory and re-used directly:

```powershell
python optimization_training/verify_pipeline.py optimization_training/runs/xxhash_trace --out optimization_training/runs/xxhash_semantic_v4
```

`mine_pipeline.py` now calls the new semantic stage automatically after the v3 mining stages. Fresh capture and mining commands remain as documented in `MINING_V3.md`. Output directories must not already exist. Tests: `cd optimization_training; python -m unittest discover -s tests -v`. Python 3.10+, Z3 (Python package or Linux shared library) and jsonschema. The tests for earlier extraction require GCC/Clang installed.

## Proof contracts

- LLVM whole-function snapshots: restricted defined integer values, constant in-range shifts, integer comparisons, casts, branches, phi, select, bswap/funnel shift, nonescaping typed scalar local objects, and direct scalar flat little-endian memory. Memory validity is a shared symbolic byte-address predicate; external memory is a symbolic array. Source-defined paths must have matching target-defined return and final memory. A separate SAT query checks the modeled source domain is nonempty. This is a restricted body proof, not full LLVM semantics, attribute/metadata equivalence or general C pointer provenance. Valid initialized memory, concrete inputs, ordinary single-threaded accesses and target model assumptions are required. Unknown metadata, poison-sensitive flags, arbitrary pointer arithmetic, unsupported effects and cyclic CFGs fail closed. No native rewrite guards have been generated yet.
- Direct internal calls: symbolically expand a captured internal callee body (single exit). The nearest prior callee snapshot is not guaranteed to be a simultaneous module snapshot; every such result is explicitly `proved_conditional` (or `disproved_conditional`) on the identified body hashes and matching resolution. External calls, recursion, and escaped stack pointers are unsupported. Do not promote without confirming callee identity/ABI and applicable effects in the actual native context.
- GCC GIMPLE: unsigned 32/64-bit scalar bodies with explicit destination types, copies, arithmetic/bitwise/constant shifts/rotates, sequential blocks and unconditional jumps. No general GCC memory, call, or conditional-CFG proof; no RTL adapter in this round.
- LLVM MIR: single-block integer register and scalar direct memory semantics, SysV x86-64 integer/pointer argument locations and integer/void returns. Virtual register reads must have definitions; 32-bit physical writes zero-extend; only supported caller-saved GPRs can be written; unsupported implicit effects and flags consumers are rejected. No stack/frame, vector, external-call or general branch proof, no byte encoding verification. Machine proofs are relative to the recorded IR ABI signature. IR-to-MIR bridges compare return/memory semantics rather than simply comparing instruction text. Real register coalescing and copy elimination evidence is supported; general live CFG/spill validation is still open.

A result `proved` is UNSAT of the modeled difference query and SAT of the modeled source domain. `disproved` is SAT of the difference query within that model. `unknown` covers unsupported records, context, solver results or errors. Some proofs are bookkeeping/metadata or semantically neutral changes. Snapshot pairs may represent multiple edits; they are not necessarily reusable or independent optimization templates. All native locator, selector and bank IDs remain null. No measured speed or byte benefit is inferred from abstract operation or MIR instruction counts.

## Outputs

- `semantic-ledger.jsonl`: one row for each v2 record, including reasons, semantic features, raw record ID, query digests, optional conditional callee evidence and ABI evidence, and provisional cost fields.
- `proofs/`: content-addressed SMT-LIB mismatch and source-domain queries. Re-run with Z3; inspect `source_domain_sha256` for the separate non-vacuity obligation.
- `semantic-candidates.jsonl`: proved snapshot candidates with source/target text and conditional context, explicitly not a native bank or training labels.
- `summary.json`: status and phase counts. V3 scalar candidate and proof results are independent; do not add v3 and v4 counts as unique transformations.

## Qualification

Actual v2 xxHash evidence, GCC 14.2 and LLVM 17, Linux x86-64, O2, XXH32/64 configuration. Z3 4.13.3.0. 4,320 records processed: 145 proved, 19 conditional, 4,156 unknown (2,172 not paired transformations). 36/36 cumulative unit tests passed, including deliberate wrong inline, aliasing/store, alignment, unsafe speculation, register clobber, and incorrect machine memory address. 9 machine pass snapshots reduced modeled MIR instruction count; 5 IR-to-MIR boundary proofs. The 4 canonical conversion functions each exhibit 5->4->2 modeled MIR instructions (return excluded). This is teacher evidence, not NeuroCompiler improvement. No CUDA run, Win64 qualification, native weight retraining, or new native bank entries. See the separate evidence archive for results and queries.

## Remaining work

General LLVM/GCC memory with pointer provenance/alias constraints; loops with inductive invariants and termination; vector/floating point; GCC RTL; full CFG MIR, spill slots and physical liveness, flags, ABI/calls and machine encoding; cross-compiler/native graph alignment and generalization; automatic native locator/selector labels with original append-only bank IDs. Unsupported must never become positive labels.
