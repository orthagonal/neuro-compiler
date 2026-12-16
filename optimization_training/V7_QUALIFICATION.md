# V7: offline verification and neural CFG experiment

Research only. No production installer or changes to native compiler assets. The scalar and CFG branches belong to the existing locator and selector roles; table entries are proof-linked. All existing R2 IDs and the R3 backend tensors are preserved in the research checkpoint; production weights are untouched. The combined research checkpoint is not a native model export.

Results: 4320 evidence records, 2148 paired observations, 165 proved and 93 conditionally proved semantic snapshots plus 52 separate conditional structural certificates, 1838 remaining paired unknown. Pointer extension assumes flat address semantics and non-poison values on both sides; not general C pointer provenance. Scalar bank 235 entries, 24 reducing abstract operations and 211 neutral. 78 tests passed. The scalar CPU kernel replay on the archived post-optimization SSA commits three edits and removes one row; it does not establish an improvement over deployed R4. CFG replay changes a copied archive packet only: 601 rows and 91 blocks unreachable, 122 edge records and 308 phi records removed, 24 live phi rows remain; dominance and use checks pass; both intentionally invalid controls rejected. Original active/rep and edge buffers absent; original edge count matched from reconstructed terminators. Actual native CFG commit and backend correctness are unqualified. The same library is used for evaluation; no independent generalization claim. No machine-code or runtime improvement measured.

## Reproduce (optional, Linux CPU research)

Install requirements plus numpy and torch. Use the original v2 teacher trace directory, v3 mined ZIP, pre-R4 native SSA trace ZIP (`xxhash-r19-20261215-164447-078812.zip`), and original R2/R3 checkpoints. The accompanying evidence ZIP already contains the outputs. All output directories should be new. From repository root:

```
python -m unittest discover -s optimization_training/tests
python optimization_training/verify_parallel.py TRACE_DIR --out replay --jobs 4
python optimization_training/experiments/xxhash_all/train.py --mined MINED_ZIP --trace NATIVE_TRACE_ZIP --r2 R2_PT --out scalar_initial
python optimization_training/experiments/xxhash_all/local_mine.py --bank scalar_initial/research-bank.json --out local_mined
python optimization_training/experiments/xxhash_all/train.py --mined MINED_ZIP --trace NATIVE_TRACE_ZIP --r2 R2_PT --extra local_mined/bank.jsonl --out scalar_final
python optimization_training/experiments/xxhash_all/cfg_research.py --teacher-trace TRACE_DIR --proofs replay --native-trace NATIVE_TRACE_ZIP --scalar scalar_final/all-scalar-two-network-research.pt --r3 R3_PT --out cfg_train
python optimization_training/experiments/xxhash_all/cfg_transaction.py --trace NATIVE_TRACE_ZIP --cfg-report cfg_train/report.json --bank cfg_train/cfg-bank.json --out cfg_transaction
```

The native_cpu directory is a CPU replay harness, not deployable CUDA integration. It contains the generated research scalar weights and bank and proof-linked admission manifest. Regenerate into its generated directory with `export.py --r3 scalar_final/all-scalar-two-network-research.pt --bank scalar_final/research-bank.json --out optimization_training/experiments/xxhash_all/native_cpu/generated`. Then run `qualify.py --trace NATIVE_TRACE_ZIP --bank scalar_final/research-bank.json --r3 scalar_final/all-scalar-two-network-research.pt --out scalar_cpu.json` from that directory or with its full path. Requires a Linux C++17 compiler. The --r3 argument name is historical; pass the expanded scalar checkpoint. Do not install this module into production.
