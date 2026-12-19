# NeuroCompiler unified-bank overnight experiment

Date: 2026-12-19 (America/Chicago)

## Status

The experiment is **not qualified for promotion**. The checkout already contains a four-phase offline consolidation experiment, but its checkpoints are explicitly marked `production_ready: false`. Its replay/accounting tests pass, while its held-out observed-family performance is insufficient and it has no end-to-end unified compiler benchmark. The production compiler and frozen assets were not overwritten.

## Reproduction baseline

- Checkout: `version2`, commit `a10b70e31508f90d7f6e559f505bddd7f5cde3fb`.
- Existing tracked modifications: none at start. Pre-existing untracked files left untouched: `memory_index_tests.zip`, `tier/native_cases.bin`.
- `baseline_hashes.txt` pins `selfhost/b3/ops.h` to `9d68862bb58cc387388bb6c60f108087fe3d1331d85cbd2f6936b5c82c91353d` and `selfhost/legacy/e17_history/native_e2/pipeline.h` to `ec1a0d6ec2c1cef026bd48e87db626395908b24eef82bbf44be2d2fd154b33cf`.
- Active native manifests include `native_e8`, `native_e9`, `native_xr4`, `native_xr5`, `native_r15`, `native_r16`, and `native_r17`; historical `features_counts_length` is also present. Exact compiler configuration and all production asset hashes must be taken from the generated validation run and manifest files; this report does not claim those manifests constitute one unified active bank.
- Qualification command: `python qualify.py --smoke`. Output directory: `runs/validation_20261219_011251`. The run failed at link time: missing `g4b15_branch_run` and `g4b15_immediate_run` symbols. Details are in `summary.json` and `original/build.log`.
- Unified model accounting command: `python optimization_training/phase_banks/check_four.py --root optimization_training` (PASS, 9 checks).

## Bank and coverage inventory

| Scope | Locator/selector pairs | Catalog IDs | Evidence |
|---|---:|---:|---|
| Four phase experimental Python banks (SSA, ISEL, RegAlloc, MIR) | 4 | 5,415 | `optimization_training/banks/{phase}/` |
| Existing active/native production | Not reducible to one count from the offline catalog; the manifests and selfhost orchestration include multiple generations and legacy paths | separate banks/manifests | `selfhost/assets/manifests/`, `selfhost/` |
| Native R15 candidate | 1 logical SSA pair and 1 separate ISEL pair; diagnostic/partial adapter | 4,390 SSA classes, 46 ISEL classes, with only bounded executor support | `optimization_training/native_phase_banks/README.md` |

The four-phase dataset test accounts for 810 original legacy observations, 4,320 evidence rows and 5,415 catalog entries. Existing source/notes identify SSA scalar/CFG and bounded expression recipes, ISEL representation-boundary/rotate evidence, sparse pre-RA register-allocation evidence, and sparse MIR/scheduling evidence. This does **not** prove family-complete coverage. The current conversion has hard/deferred examples, narrow graph adapters, and no demonstrated broad coverage for memory/inlining, allocation/spilling/phi-copy, scheduling/branch edits, or all existing instruction families. Per-family source bank IDs, exact commit dependencies, and full orchestration order require a dedicated extraction from all active native manifests and pipeline code before an exhaustive inventory can be claimed.

Features are phase graph encodings packed into a 1024-element source-only hashed vector; graphs retain phase/substage, typed nodes/edges, ABI/width and attributes. Teacher provenance is retained in row metadata. Dataset checks verify example accounting, unique graph hashes and positive/negative disjointness. The checks do not establish program/source-family split hygiene: historical training split groups include broad labels such as `unknown`, and there is no untouched final held-out corpus demonstrated here.

## Training and checkpoint evidence

The existing experimental checkpoints are under `optimization_training/banks/{ssa,isel,regalloc,mir}/` and have `production_ready: false`. Existing model reports show 25 CPU epochs each:

| Phase | Observed rows | Held-out observed joint hits / examples | General holdout joint hits / groups |
|---|---:|---:|---:|
| SSA | 531 | 0 / 53 | 2,887 / 6,462 |
| ISEL | 103 | 0 / 3 | 30 / 59 |
| RegAlloc | 21 | 0 / 1 | 0 / 5 |
| MIR | 1 | no observed holdout rows | 0 / 8 |

These are replay classification metrics, not optimization-quality results. Checkpoint provenance hashes are recorded in `optimization_training/native_phase_banks/generated/provenance.json` for SSA/ISEL export inputs. No new training was launched because the checked-in training pipeline already generated these checkpoints, while its recorded deficits mean additional epochs would not establish missing transformation semantics, family coverage, or correctness. Checkpoint regeneration: `python optimization_training/phase_banks/train_four.py` (inspect CLI options first; outputs are experimental).

## Correctness and GPU status

- Passing evidence: 9 phase graph/dataset/checkpoint replay checks; exact accounting; graph feature replay; disjoint positive/negative labels.
- Existing R15 documentation reports offline CPU parity for 577/577 feature vectors and selector/locator decisions, plus archived SSA/CFG fixture parity. This is archived evidence, not a fresh run here.
- Not established: end-to-end differential execution of every phase transformation family; memory/CFG/inlining and register/MIR family-wide legality; property-based boundary suites; formal equivalence beyond the bounded scalar proofs; fresh library link/harness results for xxHash, LZ4, libtommath, Lua or MDAnalysis.
- Native GPU qualification for the isolated bounded R15 SSA candidate: **PASS on the local RTX 2060** for archived scalar plus CFG fixtures, ten CFG controls, and expected diagnostic ISEL proposals. Cubins and command are recorded in `optimization_training/SSA_UNIFICATION_STATUS.md`. This is not full unified SSA qualification: most SSA families still use legacy paths. No unified RegAlloc/MIR native adapters or complete GPU runtime benchmarks exist.

## Benchmark comparison

| Configuration | Correctness/compiler failures | Code size/runtime | Compile time/GPU memory | Learned banks invoked |
|---|---|---|---|---|
| A. Frozen production | Existing qualification runner pending; see run directory | No comparable fresh measurements | No comparable fresh measurements | Not counted in this run |
| B. Four unified phase banks | No end-to-end compiler configuration wired/qualified | Not measured | Not measured | 4 pairs in offline experiment; not invoked by production |
| C. Optimization disabled | Not run | Not measured | Not measured | Not applicable |

No regression thresholds were set and no final held-out benchmark set was opened. Thus the requested quality-retention experiment has not yet produced an A/B/C result.

## Failures, recommendation, next work

The principal blockers are zero held-out observed transformation hits in every phase with observed holdout rows, very sparse RegAlloc/MIR teacher coverage, lack of a demonstrated source-family split and untouched final test set, no measured A/B/C optimization benchmark, and no unified native GPU implementation. There is insufficient evidence to define safe promotion thresholds or claim coverage of the requested families.

Recommendation: **do not promote any phase**. SSA and ISEL are research candidates only; RegAlloc and MIR need substantially more verified teacher examples and adapters before meaningful unified quality evaluation. Preserve the frozen production compiler as the reference. Resume with exhaustive active-bank/orchestration extraction, train/test source-family audit, verified family-complete datasets, per-family correctness harnesses, then pre-register regression thresholds and run A/B/C benchmarks before the final held-out evaluation.

## Commands run

```powershell
python optimization_training\phase_banks\check_four.py --root optimization_training
python qualify.py --smoke
```

`rtk` was not installed/available in this environment, so shell commands were run directly. The existing qualification suite's completion status is in `runs/validation_20261219_011251/summary.json`.

## Focused SSA unified-format follow-up

### Final R13 + E14 experiment update

This update supersedes the earlier focused follow-up's “no checkpoint” status. The general four-phase qualification above remains unchanged. The experiment uses one shared SSA locator and one shared selector for two prior learned banks: R13 (`R10/memory_r13`) and E14 (`native_e14`). It enables 8 stable transformation IDs in a 5,249-entry table: the 4 R13 IDs actually emitted and accepted by the frozen teacher gates, plus all 4 E14 CFG rules. The full 750 R13 lookup slots are not covered.

The input format is `ssa-packet-graph-v1`, retaining raw typed SSA arrays and derived typed graph relations. Four R13 source templates were accepted by the original `ncc_bw_r13_discover`; all four frozen selector outputs passed their expected/alternative output gates. The four E14 rules and negative controls were checked with the original `ncc_e14_match`. All 16 pairings of R13 and E14 templates were composed into two-function packets and both native matchers recognized their respective sites.

Stage one trained R13 for 120 epochs. Stage two started from that checkpoint and replay-trained R13 while adding E14 plus 16 composed examples, for 240 stage-two epochs at hidden size 64 on CUDA. The replay gate measured R13 training locator F1 and selector top-1 at 1.0 before and after E14 (0.0 drop). The unified runtime invokes one learned locator/selector pair per packet. On the training corpus, R13 and E14 each reached 1.0 locator F1 and selector top-1; all 16 composed packets returned exactly both teacher transformation IDs in one invocation.

This demonstrates teacher-label fit for these observed templates, not compiler-quality parity. All 128 records map to the training split; validation and held-out sets are empty. Repeated canonical templates are oversampling, not independent programs. The original E14 native matcher was checked, but a full `e14_validate`/`e14_step` transaction replay, differential program execution, A/B optimization benchmarks, and native unified GPU integration were not qualified. Do not promote this checkpoint.

Artifacts: `optimization_training/ssa_unified/`, dataset `runs/ssa_unified_training/r13_e14_teacher.jsonl`, stage checkpoints `runs/ssa_unified_training/stage_1_R13/latest.pt` and `runs/ssa_unified_training/stage_2_E14/latest.pt`, and metrics `runs/ssa_unified_training/offline_qualification.json`. Baseline commit is `a10b70e31508f90d7f6e559f505bddd7f5cde3fb`. Dataset SHA-256 is `49bbcd40c310f36ed4b3f07fe4138b5dc906f3791193f9eaa33d4521c9a727b0`; stable table SHA-256 is `dedf8df946e24003b1f6e242f72a7a38256d0ff9de8ae2e0b959ffbaed43d8ed`; final checkpoint SHA-256 is `ae144dbfb4f2ac74727a72c222c0f215e229bb4a2fa2fb60c57ef14b3d341c73`. Frozen R13 teacher assets combined SHA-256 is `7da53848cb21db058b5737655e630af4375edaa1d3a01c85bf8f8b2a6d2b65ba`; frozen E14 `cfg_bank.i64` SHA-256 is `1c373547f036cbad223be34247b217647f76f889e154689487cc9b2081bd8d4c`. Training used base seed `20261219` (stage seeds `20261219` and `20261220`), hidden size 64, and 240 epochs per stage. No frozen production asset was changed.

```powershell
python -m unittest optimization_training.ssa_unified.test_common_packet -v
python optimization_training/ssa_unified/build_transformation_table.py
python optimization_training/ssa_unified/build_teacher_dataset.py --variants 12
python optimization_training/ssa_unified/train_incremental.py --data runs/ssa_unified_training/r13_e14_teacher.jsonl --epochs 120 --hidden 64
python optimization_training/ssa_unified/train_incremental.py --data runs/ssa_unified_training/r13_e14_teacher.jsonl --epochs 240 --hidden 64 --resume
python optimization_training/ssa_unified/qualify_unified.py --data runs/ssa_unified_training/r13_e14_teacher.jsonl --checkpoint runs/ssa_unified_training/stage_2_E14/latest.pt --table optimization_training/ssa_unified/transformation_table.json --out runs/ssa_unified_training/offline_qualification.json
```

### E6 + K5 continuation

This later experiment extends the same shared SSA locator/selector from R13 + E14 to the next two active SSA banks: native E6 branch-condition simplification and legacy K5 (`R7_ssa`) scalar graph rewrites. The proposed experimental bank has **one locator and one selector**, plus 114 active stable transformation IDs: 4 R13, 4 E14, 1 E6 and 105 K5. The frozen production compiler and production assets were not changed. Baseline commit: `a10b70e31508f90d7f6e559f505bddd7f5cde3fb`.

The initial isolated corpus contained 239 records (R13 56, E14 72, E6 5, K5 106), all assigned to training. It was later superseded by the four-family composed replay below. There is no independent validation or held-out K5 set; the single K5 source family is xxHash. K5 has 235 SMT-proved scalar recipes. Only 105 translate directly to currently represented SSA operations. The remaining 130 use rotate operations without a corresponding SSA packet opcode and were excluded. E6's host harness checked two positive width templates and rejected an invalid negative template using the native candidate/legality collector.

| Bank labels | Records | Locator F1 | Selector top-1 | Exact proposal records |
|---|---:|---:|---:|---:|
| R13 | 56 | 100% | 100% | 100% |
| E14 | 72 | 100% | 100% | 100% |
| E6 | 5 | 100% | 100% | 100% |
| K5 | 106 | 100% | 76.4% | 76.4% |

Best result is the hidden-64 attention checkpoint at epoch 909. Increasing hidden size to 128 and training its K5 stage to epoch 300 reached 74.5%. K5 exact recipe selection therefore does **not** reach parity. The 100% figures above are training-corpus teacher-label fit only. The E6 collector check and K5 per-recipe SMT proofs are not full differential execution of the integrated compiler transaction. No end-to-end compiler/library quality or unified native-GPU qualification was run. **Do not promote.**

Key intermediate artifacts: dataset builder `optimization_training/ssa_unified/add_next_banks.py`; best isolated checkpoint `runs/ssa_unified_training_e6_k5/stage_4_K5/epoch909_attention.pt`; isolated metrics `runs/ssa_unified_training_e6_k5/qualification_epoch909.json`; 128-hidden comparison `runs/ssa_unified_training_e6_k5_h128/offline_qualification_epoch300.json`. Transformation table SHA-256 `4ebe45ddbfb8547dca87b96d521da2c1c5e8950a9bc6eb4610529c4868d69c84`; epoch-909 checkpoint SHA-256 `e1743a3d3f24ab80c6ba474555db5249acbe7c6ffe501ba4f537cc2c0264a905`.

Reproduce the expanded data and initial four-stage training:

```powershell
python optimization_training/ssa_unified/build_transformation_table.py
python optimization_training/ssa_unified/add_next_banks.py --data runs/ssa_unified_training/r13_e14_teacher.jsonl --out runs/ssa_unified_training_e6_k5/r13_e14_e6_k5_teacher.jsonl
python optimization_training/ssa_unified/train_incremental.py --data runs/ssa_unified_training_e6_k5/r13_e14_e6_k5_teacher.jsonl --out runs/ssa_unified_training_e6_k5 --epochs 120 --hidden 64
python optimization_training/ssa_unified/continue_final_stage.py --data runs/ssa_unified_training_e6_k5/r13_e14_e6_k5_teacher.jsonl --checkpoint runs/ssa_unified_training_e6_k5/stage_4_K5/epoch840_attention.pt --out runs/ssa_unified_training_e6_k5_repro/stage_4_K5 --epochs 909 --seed 20261222
python optimization_training/ssa_unified/qualify_unified.py --data runs/ssa_unified_training_e6_k5/r13_e14_e6_k5_teacher.jsonl --checkpoint runs/ssa_unified_training_e6_k5_repro/stage_4_K5/latest.pt --table optimization_training/ssa_unified/transformation_table.json --out runs/ssa_unified_training_e6_k5_repro/qualification_epoch909.json
```

### Four-family simultaneous-opportunity replay update

The data builder now adds 105 synthetic packets, each containing one R13, one E14, one E6 and one distinct K5 opportunity. The total corpus is 344 records; all remain in the training split. Starting from the best single-family checkpoint, the shared pair was replay-trained through epoch 1029.

| Measure on training corpus | Result |
|---|---:|
| R13 standalone exact proposal records | 56/56 (100%) |
| E14 standalone/composed proposal records | 71/72 (98.6%); selector top-1 98.8% |
| E6 standalone exact proposal records | 5/5 (100%) |
| K5 standalone selector top-1 | 81/106 (76.4%) |
| Four-family packets exactly selecting all four edits | 78/105 (74.3%) |
| Labels correct inside four-family packets | 393/420 (93.6%) |
| One hand-selected packet with all four edits, one inference call | Exact match |

The one-call demonstration now succeeds for a packet with simultaneous R13, E14, E6 and K5 opportunities. The 105-packet aggregate still misses an expected proposal in about one quarter of packets; standalone K5 selection is unchanged at 76.4%. This shows the common model can handle simultaneous families in a concrete case, but it has not retained full K5 quality. R13 stayed exact; E14 moved from 100% to 98.8% selector accuracy after four-way replay. All results are training-corpus measurements; validation and final held-out metrics remain empty. Do not promote.

Final artifacts: expanded dataset `runs/ssa_unified_training_e6_k5/r13_e14_e6_k5_teacher.jsonl`; checkpoint `runs/ssa_unified_training_e6_k5_fourway/stage_4_K5/latest.pt`; qualification `runs/ssa_unified_training_e6_k5_fourway/offline_qualification.json`. Expanded dataset SHA-256 `aa222470b9fe082201122c7347774ae3cfdcb0c0277d1d2da26da15c788c9c32`; final checkpoint SHA-256 `bf8c8b2ddf03dd09762bde9f404a6dbd271b27fc573ea886cd7e64583741e8e3`.

Reproduce the four-family dataset and replay from the preserved epoch-909 checkpoint:

```powershell
python optimization_training/ssa_unified/add_next_banks.py --data runs/ssa_unified_training/r13_e14_teacher.jsonl --out runs/ssa_unified_training_e6_k5/r13_e14_e6_k5_teacher.jsonl
python optimization_training/ssa_unified/continue_final_stage.py --data runs/ssa_unified_training_e6_k5/r13_e14_e6_k5_teacher.jsonl --checkpoint runs/ssa_unified_training_e6_k5/stage_4_K5/epoch909_attention.pt --out runs/ssa_unified_training_e6_k5_fourway_repro/stage_4_K5 --epochs 1029 --seed 20261222
python optimization_training/ssa_unified/qualify_unified.py --data runs/ssa_unified_training_e6_k5/r13_e14_e6_k5_teacher.jsonl --checkpoint runs/ssa_unified_training_e6_k5_fourway_repro/stage_4_K5/latest.pt --table optimization_training/ssa_unified/transformation_table.json --out runs/ssa_unified_training_e6_k5_fourway_repro/offline_qualification.json
```

