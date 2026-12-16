# Semantic verification v5 (cumulative)

Offline research only: no production compiler files, weights, or transformation-bank IDs changed. Exactly two learned networks (locator and selector) and a transformation lookup table remain the architecture. The verifier is deterministic and does not select optimizations.

## Local verification

Extract this ZIP into the repository root (overlay `optimization_training/`). Extract the original `xxhash_full_teacher_trace_v2.zip` into a new directory such as `optimization_training/runs/xxhash_trace_v2` so that `raw/` and `trace-observations.jsonl` are directly inside it. From repository root in PowerShell:

```powershell
python -m pip install -r optimization_training/requirements.txt
python -m unittest discover -s optimization_training/tests -v
python optimization_training/verify_pipeline.py optimization_training/runs/xxhash_trace_v2 --out optimization_training/runs/xxhash_verify_v5
```

The final output directory must not exist. This replays captured Linux evidence even on Windows, not a Win64 compiler qualification. Unit tests include Win64 integer register argument and nonvolatile-register guards. GCC and Clang must be on PATH for the older capture test (see `tests/test_extractor.py`). Python 3.10+, Z3 and jsonschema. Fresh local capture is described in `TRACE_V2.md`; match compiler target, ABI, source and flags. Use compatible MinGW GCC and Clang Win64 targets, and run separately for each translation unit. GCC 14 RTL numbering is version-specific. Do not mix Linux and Win64 traces in a comparison. See `SEMANTIC_V4.md` for inherited restrictions.

## Test import hotfix (v5.1)

All test modules now resolve the local optimization_training modules independently of test discovery order. The root-level command above was rerun with PYTHONPATH unset: 60 tests passed on Linux. No proof engine, training or compiler source was modified. The v5 trace qualification below is unchanged.

## New proof contracts

- LLVM loops: verify SSA definition uniqueness, CFG targets and dominance. For pure canonical four-block loops, prove equal initial carried state, equal continuation conditions, equal next-state on every continuing iteration, and equal returned value on exit. This is lockstep induction with matching typed phi-state correspondence; it does not infer arbitrary invariants, relate loops with different iteration counts, or prove termination independently. Pure lockstep divergence is shared in the restricted model. A failed induction hypothesis is not a program counterexample. Fallback finite exploration proves both source and target iteration cutoffs unreachable with a separate UNSAT obligation (default five visits to a block); no positive proof from merely bounded sampling. General cyclic memory/poison/alias semantics remain unsupported. Calls in bounded loops are rejected.
- LLVM MIR: expand acyclic paths and parallel PHI copies, simulate integer registers, compare/test and supported condition flags, explicit branches and fallthrough, verify final return and memory for all source-defined paths. Cyclic machine CFG, unsupported instructions, implicit effects, calls, stack arguments and unmodeled register classes remain unknown. Maximum modeled path instruction count is not static code size. Win64 register arguments RCX/RDX/R8/R9 and nonvolatile guards have fixture coverage only; no Windows compiler capture executed here.
- Spill slots: typed abstract nonescaping frame indices with declared sizes, byte-level initialization and bounds, separate from external memory; conditional on private, disjoint, valid slots before frame lowering. No physical RSP layout, callee-saved restoration, stack probing, unwinding or ABI stack argument proof. Negative tests reject an uninitialized slot, out-of-bounds slot, and wrong clobber. Physical frame/stack-coloring proofs are not complete.
- Vector moves: 128-bit unaligned MOVUPS/MOVDQU loads/stores, register moves and supported zeroing pseudos, with symbolic byte memory; no general SIMD arithmetic, floating point, YMM/ZMM aliases, or aligned vector-memory instruction semantics. On Win64 only volatile XMM0-5 admitted.
- GCC 14 RTL: single basic block with SI/DI typed register sets, constants, restricted integer ops, scalar flat-memory loads/stores, ABI return use and simple_return; hard-register IDs 0-91 and pseudo IDs >=92 specific to the captured GCC 14 x86 backend. Other hard regs, control flow, calls, arbitrary parallel effects, subregisters and physical frame operations rejected. Since the ABI signature is obtained from corresponding LLVM source capture, every RTL result is conditional on its exact recorded signature and target agreement; same source hash checked but preprocessing/ABI consistency must be established independently. GCC GIMPLE-to-RTL boundaries are not proved.

Every successful snapshot retains content-addressed SMT mismatch and source-domain queries, and cutoff query when applicable. A proof remains restricted to the modeled body and assumptions, not a verified native rewrite. All native labels are null. Unknown, disproved and conditional records must not be auto-promoted. Existing v3 scalar candidates are independent; do not add snapshot counts to them as unique transforms.

## Qualification

Actual v2 xxHash trace (GCC 14.2, Clang 17, Linux x86-64, O2, XXH32/64), Z3 4.13.3.0. 4,320 records: 165 proved, 66 conditional, 4,089 unknown. Compared with v4 (145 + 19), 67 additional proved/conditional records: 20 LLVM MIR and 47 GCC RTL (conditional). 2,172 records are not paired changes; 1,917 paired/boundary records remain unknown. 11 modeled MIR count reductions, including new XXH32_copyState (8->6) and XXH64_copyState (14->12), and 4 conditional GCC RTL reload set reductions (4->2). Some records are bookkeeping or repeated changes, not unique transformations. 60/60 regression tests pass. The loop/spill/multi-block validators pass fixtures; no newly proved actual xxHash loop or spill snapshot in this run. General pointer/provenance, poison flags, cyclic MIR, full register allocation/frame, arbitrary loop transformations, external calls, full GCC GIMPLE/RTL, SIMD and native graph alignment still require development. No new measured code size or runtime. This is not a complete verification solution.
