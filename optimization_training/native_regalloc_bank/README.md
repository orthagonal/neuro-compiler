# R17 consolidated RegAlloc bank candidate

Requires installed and benchmarked R16. Extract into the same repo. From Developer PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File .\optimization_training\native_regalloc_bank\run_local.ps1
```

The installer verifies the R16 ledger, compiles an SM75 module locally, runs CUDA feature/inference and legality-fixture gates, and then installs source and module changes with backups. It builds separately into `build_r17` and benchmarks exactly the R16 workload. No PyTorch or CPU graph computation is used during compilation. `--rollback` on apply.py restores R16 files if the R17 ledger still matches. The old build_r16 executable is retained. R16 diagnostic-only RA inference is removed from the live pipeline; the Win64 `e17bw_r6` proposal boundary now invokes the consolidated pair, and the unchanged original R6 commit kernel applies a single certified positive-gain transaction per function per round. Linux and other legacy allocation layers are unchanged. This does not implement general spilling, global reassignment or every teacher snapshot in the catalog.

The 43 captured R16 transactions (15 functions) are positive R6 decisions, not newly extracted GCC/LLVM decisions. Eleven existing frozen R6 IDs are mapped onto existing phase IDs 52–66, with no table entry renumbering. The 17 previous selector labels are preserved and rehearsed during training. The revised locator and selector are warm-started from R13. The selected new checkpoint is staged in this folder; previous R13 checkpoints remain untouched. All 43 captured sites and 129 synthetic ineligible controls are matched on training replay. Function-group holdout: 7/14 joint predictions, 6/42 synthetic negative false positives. No actual rejected native candidate population was present in the uploaded archive. False positive rate and live parity are unknown. The original R6 legality test (ABI, lifetime, live-out, interference and positive tied-copy gain) is retained, independently of network decisions. CPU native feature/inference replay passed 172 cases, and proposal legality passed 301 minimal normalized fixtures (43 positives, 258 rejection controls). These fixtures are not a whole-function replay. C17 syntax and source-anchor checks passed against the reconstructed R16 source. Physical GPU compilation and complete R17 compilation/benchmark are not yet tested.

The benchmark prints `R17 RegAlloc certified_proposals` for each round and counts actual selected transaction records from the retained `R16 RA_TEACHER` capture kernel (which now captures R17 decisions). That capture is enabled for qualification only; the R17 optimizer is enabled by default on the existing Win64 path. If no transactions are selected, the report shows zero, not a claimed performance improvement. Compare against R16's 43 original commits, all six reference checksums, and 12,295-byte .text size. No performance result has been predicted.

The xxhash BSWAP adapter binds archived selector IDs 12, 13, 15, 17 to 32-bit byte swaps and 21, 22, 24, 26 to 64-bit byte swaps. Both widths use the same native tied-input coalescing executor and retain its liveness, interference, home, and positive-gain guards. Its local opcode token is 97; width 32 or 64 distinguishes BSWAP from the existing 8-bit immediate operation with numeric code 97. The selector was updated with these eight labels while preserving its 172 prior replay decisions. GPU qualification includes eight positive BSWAP cases and 56 guard-rejection fixtures. The compiler's current R17 call site remains Win64-gated.

Offline retraining (PyTorch and NumPy required; original R13 bank input):

```powershell
python optimization_training/native_regalloc_bank/train.py --archive PATH_TO_R16_ZIP --bank optimization_training/banks/regalloc --out PATH_TO_NEW_STAGING_DIR
```

Note: training changes weights and requires generating a new payload integrity manifest before a new candidate can be installed.
