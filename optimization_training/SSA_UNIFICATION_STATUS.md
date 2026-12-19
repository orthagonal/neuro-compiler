# SSA unified-bank focus

## Decision

Focus the consolidation experiment on SSA only. The proposed SSA architecture is one 1024-feature graph locator, one selector over stable SSA transformation IDs, and the existing typed transformation catalog plus deterministic legality/commit checks. Keep the production compiler unchanged while qualifying this candidate.

## What exists now

- Experimental pair: `optimization_training/banks/ssa/locator.pt` and `selector.pt`.
- Catalog: `optimization_training/banks/ssa/bank.json` (5,245 stable entries; 4,390 IDs in the trained selector).
- Feature/training records: `training_features.npz`, `training.jsonl`, `historical_patterns.jsonl`, and `negative_candidates.jsonl` in the same directory.
- Model is CPU-trained; checkpoint and catalog state both say `production_ready: false`.
- Prior model report records 32,416 unique graph groups, 16,822 positive rows, 531 observed teacher-derived rows, and 16,291 frozen-pattern rows, over 25 epochs.
- The catalog spans K5 root/full/slice patterns and source families `R7/ssa`, `R7/cfg`, `R9/xr4`, `R10/ssa`, `R10/cfg`, `R10/memory_r13`, `R10/memory_address`, `R10/inlining`, and unclassified records. This is a shared ID space and shared selector, but catalog membership alone does not mean a transformation has a working native executor.

## Coverage audit

SSA conversion accounts for 531 of 615 teacher rows; 84 are deferred. Deferred reasons include 48 exact-context snapshots without typed local edit/ABI/memory/CFG adapters, 17 with no demonstrated graph reduction, 15 non-intrinsic calls, and 4 multi-block or unparsed snapshots. There are 855 catalog entries whose table transformations were deferred by the converter. Observed converted examples are mostly scalar SSA (`R7/ssa`: 489); CFG contributes 12 rows across two sources, and R10 SSA/unclassified contributes only four rows. Although the catalog has 750 `R10/memory_r13`, 21 `R10/memory_address`, and 10 `R10/inlining` entries, the current observed conversion report does not establish successful memory or inlining training coverage.

The existing group-hash holdout is not a final source-family holdout. On it, the report shows 2,887/6,462 joint hits overall, but 0/53 observed-teacher examples; locator found 52/53 while selector hit 0/53. Full replay's 224/224 observed joint hits includes training observations and is not generalization evidence.

## Qualification gate

The unified SSA pair is **not ready for promotion**. It has not yet demonstrated family-complete legal application of scalar, memory, copy, phi, CFG, inlining, and other production SSA transformations; nor has it demonstrated end-to-end quality parity against frozen production. Do not interpret selector replay accuracy or a populated transformation catalog as compiler optimization quality.

Next SSA-only work: audit active SSA orchestration and executor IDs into a family-to-ID-to-contract matrix; convert or explicitly quarantine deferred rows; split by source family before training and reserve an untouched final test set; improve selector evaluation per family; run legality, transaction, differential behavior and edge-case checks; then compare frozen production, unified SSA, and optimization-disabled configurations on identical library fixtures. Only after offline evidence passes should the one SSA pair be connected to an isolated GPU build. Legacy SSA fallback must be counted explicitly.

## Reproduction

```powershell
python optimization_training\phase_banks\check_four.py --root optimization_training
```

This checks the shared dataset accounting and all four checkpoint replays; it is not an SSA compiler qualification. SSA weights are at the paths listed above, and the detailed source conversion/model metrics are `optimization_training/training_report.json` and `optimization_training/banks/ssa/model_report.json`.

## Latest focused SSA qualification (2026-12-19)

The R15 bounded SSA pair was compiled into an isolated directory and tested on the available GeForce RTX 2060. No production files were installed or changed.

```powershell
nvcc -cubin -arch=sm_75 -std=c++17 -O3 --fmad=false optimization_training\native_phase_banks\scalar.cu -o runs\ssa_unified_gpu_check\scalar.sm75.cubin
nvcc -cubin -arch=sm_75 -std=c++17 -O3 --fmad=false optimization_training\native_phase_banks\cfg\device.cu -o runs\ssa_unified_gpu_check\cfg.sm75.cubin
python optimization_training\native_phase_banks\gpu_check.py --scalar runs\ssa_unified_gpu_check\scalar.sm75.cubin --cfg runs\ssa_unified_gpu_check\cfg.sm75.cubin
```

Result: PASS. The GPU reproduced both archived scalar SSA results and complete archived SSA/CFG states, matched all 10 positive and negative CFG transaction controls, and returned the expected 7 ISEL diagnostic proposals in each archived fixture. Cubins: `runs/ssa_unified_gpu_check/scalar.sm75.cubin` (SHA-256 `0ed023c743141995c36535d648935aa87cbd27cd306b8099f555e2308c23cbad`) and `cfg.sm75.cubin` (`cb453474dd2fd47d0785bd12458fdca7418c9f3c0d0669cbc50d987ba7a2a92a`). This proves archived-fixture GPU correctness for the bounded adapter, not source-family completeness or quality parity.

The attempted production smoke qualification ended FAIL before compiling test inputs. `runs/validation_20261219_011251/summary.json` records link errors for missing `g4b15_branch_run` and `g4b15_immediate_run` in `pipeline_e15.c`. The installer preflight was also refused: `apply.py` does not match its frozen package hash, and the experimental package already has a backup/install ledger. Both are reasons to keep the candidate isolated; do not install it by bypassing integrity checks.

## Current precise outcome

There is a **working isolated GPU SSA candidate for the archived scalar plus CFG subset**, using the same learned SSA pair and stable phase catalog IDs. It is not a complete unified replacement: only eight scalar IDs and two CFG IDs have executors, while the rest of the trained selector output space abstains and existing production K5/memory/inlining/copy/phi paths remain outside this candidate. End-to-end parity against current production, per-family library quality, and fallback-free execution remain unproven. Recommendation remains no promotion; next implementation work is adding verified executor adapters to the shared SSA bank and validating them family by family.

## Project smoke parity after qualification harness repair

`python qualify.py --smoke` completed PASS in `runs/validation_20261219_064947/summary.json`. The original, instrumented, and candidate builds all passed asset/K5 checks and compiled/ran `hello.c` and `pressure.c`; outputs matched exactly for both fixtures. The 13 migration comparator checks also passed. This verifies the project qualification harness and current compiler variants. It does **not** compare a unified SSA-bank build: `qualify.py` has no such variant wired yet. The isolated R15 GPU fixture result remains the only unified-pair application evidence.

Next parity gate is still an isolated compiler variant that routes every supported SSA family through the shared pair/table and explicitly reports any old-bank fallback. Current supported GPU executors cover only the scalar and CFG subset; do not call the current smoke PASS unified-bank parity.
