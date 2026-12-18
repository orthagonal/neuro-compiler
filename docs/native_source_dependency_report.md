# Native source rename dependency report

Status: source-directory migration complete. Source ownership names have been
made semantic; frozen `native_*` asset directories remain unchanged.

The existing provenance ledger is
[`selfhost/path-mapping.json`](../selfhost/path-mapping.json). It contains 736
entries and maps the former `selfhost/r20_native` tree into the current layout.
This report adds semantic ownership and dependency information; it does not
replace that ledger.

## Applied first set

The following source directories were renamed and their include references were
updated:

- `compiler/optimizer/native_r16` -> `compiler/optimizer/module_bindings/backend`
- `compiler/optimizer/native_r17` -> `compiler/optimizer/module_bindings/regalloc`
- `compiler/optimizer/native_xr4` -> `compiler/optimizer/module_bindings/scalar`
- `compiler/optimizer/native_xr5` -> `compiler/optimizer/module_bindings/cfg`

The old source paths have no remaining references. The corresponding frozen
asset directories retain their original `native_*` names.

The second low-risk round is also applied:

- `compiler/middleend/native_e11` -> `compiler/middleend/regions`
- `compiler/middleend/native_e13` -> `compiler/middleend/banks_transactions`
- `compiler/middleend/native_e14` -> `compiler/middleend/control_flow`

Their CMake and header dependencies were updated; the old source paths have no
remaining references.

The third round is applied:

- `compiler/middleend/native_e10` -> `compiler/middleend/scheduling_splice`
- `compiler/middleend/native_e12` -> `compiler/middleend/inlining_tiles`

Their CMake and header dependencies were updated; the old source paths have no
remaining references.

The fourth round is applied:

- `compiler/middleend/native_e6` -> `compiler/middleend/ssa_mir`
- `compiler/optimizer/native_e7` -> `compiler/optimizer/epilogue_moves_spills`
- `compiler/optimizer/native_e8` -> `compiler/optimizer/register_allocation`
- `compiler/optimizer/native_e9` -> `compiler/optimizer/graph_roots`

Their CMake, CUDA, and header dependencies were updated; the old source paths
have no remaining references.

The fifth round is applied:

- `compiler/middleend/native_e15` -> `compiler/middleend/adapters_r9`
- `compiler/middleend/native_e16` -> `compiler/middleend/integrated_pipeline`

Their CMake, CLI, frontend, batch, CUDA allocator, and K5 dependencies were
updated. The old source paths have no remaining references. The K5 GPU queue
check passed when run from the production `selfhost` asset root.

The sixth round is applied:

- `compiler/frontend/native_e5b` -> `compiler/frontend/semantic_frontend`
- `legacy/e17_history/native_e3` -> `compiler/frontend/legacy/ast_lexer`
- `legacy/e17_history/native_e4` -> `compiler/frontend/legacy/type_forest`
- `legacy/e17_history/native_e5` -> `compiler/frontend/legacy/partition_regions`

Their frontend include chain and CMake dependencies were updated. The old
source paths have no remaining references, and both the frozen verification and
K5 queue check pass.

The seventh round is applied:

- `legacy/e17_history/native_production` -> `compiler/cli/production_driver`
- `runtime/gpu/native_k5_recovery` -> `runtime/gpu/k5_queue_recovery`

The production CLI include chain, CMake queue-check target, and graph-BDD/K5
runtime includes were updated. Frozen asset directory names were preserved.
The native compiler build, frozen verification, K5 queue check, and hello
compile pass after the move.

The eighth and final source round is applied as a compatibility-preserving
split of the mixed E2 directory:

- `legacy/e17_history/native_e2/device.h` and `pipeline.h` ->
  `compiler/shared/device_abi`
- `legacy/e17_history/native_e2/pipeline.c` ->
  `legacy/e17_history/e2_pipeline`
- The MIR, instruction-selection, allocator, rewrite, scalar-lowering, and
  object-writer sources -> `legacy/e17_history/e2_backend`

All active C17/CUDA includes and the twelve PTX-builder includes were updated.
The old source directory is gone; `native_e2` remains only in frozen asset
paths and historical provenance strings.

## Build ownership

The active CMake target directly owns:

- `compiler/frontend/semantic_frontend/pipeline_e5b.c`.
- Middleend runtimes from `ssa_mir` and `scheduling_splice` through
  `integrated_pipeline`.
- Optimizer runtimes from `epilogue_moves_spills`, `register_allocation`, and
  `graph_roots`.
- CUDA sources from `epilogue_moves_spills/ep_pack.cu` and
  `adapters_r9/r9_allocate.cu`.
- The K5 queue check from `runtime/gpu/k5_queue_recovery/queue_check.c`.
- Shared device ABI headers from `compiler/shared/device_abi`.
- E2 orchestration from `legacy/e17_history/e2_pipeline` and the historical
  x86/MIR backend from `legacy/e17_history/e2_backend`.

The CLI directly includes `compiler/cli/production_driver/driver.inc` and
`cli.inc`; the production driver is now in the active CLI source tree.

## Dependency classification

| Directory | Dependency shape | Rename implication |
|---|---|---|
| `compiler/frontend/native_e5b` | CMake entry point; includes legacy E5, shared device ABI, and E16 runtime | Rename only with CMake and include rewrite |
| `compiler/middleend/native_e6` | CMake runtime; consumed by E15, E7, initializer, and block emitters | High fan-out; migrate before dependent middleend modules |
| `compiler/middleend/native_e10` | CMake runtime; consumed by graph BDD, E11, and E15 | Rename with scheduler/splice include updates |
| `compiler/middleend/native_e11` | CMake runtime; consumed by E12 | Can follow E10 |
| `compiler/middleend/native_e12` | CMake runtime; consumed by E15 and R20 live region composition | Rename before E15 |
| `compiler/middleend/native_e13` | CMake runtime; consumed by feature-count code | Relatively isolated |
| `compiler/middleend/native_e14` | CMake runtime; consumed by E15 | Rename before E15 |
| `compiler/middleend/native_e15` | CMake runtime and CUDA source; CLI/backend, source-E15, block-E15, E16 consumers | Highest active middleend risk |
| `compiler/middleend/native_e16` | CMake runtime; frontend, CLI, batch, and K5 consumers | Rename only after CLI and K5 gates are ready |
| `compiler/optimizer/native_e7` | CMake runtime and CUDA epilogue source; E6/core/fold-frame consumers | Coordinate with spill and epilogue tests |
| `compiler/optimizer/native_e8` | CMake runtime; E9, core, and memory-placement consumers | Coordinate with register-allocation captures |
| `compiler/optimizer/native_e9` | CMake runtime; E8 and graph-BDD consumers | Rename after E8 path update |
| `compiler/optimizer/native_r16/r17/xr4/xr5` | Header-only module bindings; CLI and E15 consumers | Rename as bindings, preserving asset strings |
| `legacy/e17_history/native_e2` | Very wide fan-out; shared headers plus 12 PTX builder tools and active runtime/backend code | Split first; never treat as dead legacy |
| `legacy/e17_history/native_e3` | Included by E4 and agenda/metadata/string/adapter helpers | Rename as frontend legacy support |
| `legacy/e17_history/native_e4` | Included by E5, agenda, core, constants, and designator code | Rename as type/forest support |
| `legacy/e17_history/native_e5` | Included directly by active E5B frontend | Rename with E5B |
| `compiler/cli/production_driver` | CLI driver and sizing are directly included by production CLI | Completed with CLI include and executable gate |
| `runtime/gpu/k5_queue_recovery` | CMake queue check; integrated pipeline and graph-BDD runtime consumers; frozen PTX assets | Completed with K5 verification and asset paths unchanged |

## Applied split: native_e2

`native_e2` was not one coherent subsystem. Its files were divided into:

- Shared device/runtime ABI: `device.h`, `pipeline.h`, and common runtime
  contracts.
- Historical backend: `mir.c`, `object.c`, `ra.c`, `rewrite.c`, `encode.c`,
  `lower_scalar.c`, `primitives.c`, `ssa_finalize.c`, `symbols.c`, and related
  headers/includes.
- PTX-builder inputs consumed by tools under `tools/build_*_ptx.cu`.

The finalized map marks this as `split_then_rename`. The device ABI and E2
pipeline now have semantic source locations, while all PTX assets retain their
original `assets/ptx_cubin/native_e2` paths and hashes.

## Frozen asset boundary

The following asset trees retain their `native_*` names:

- `selfhost/assets/manifests`
- `selfhost/assets/ptx_cubin`
- `selfhost/assets/weights`
- `selfhost/assets/transformation_banks`

The active CLI references these paths directly, and frozen verification checks
their hashes. Source-code renaming must not rewrite these asset identifiers.

## Recommended migration order

1. Rename the low-fan-out module-binding headers (`r16`, `r17`, `xr4`, `xr5`).
2. Rename isolated middleend modules (`e11`, `e13`, `e14`, then `e10`, `e12`).
3. Rename E6, E7, E8, and E9 with register/MIR regression captures enabled.
4. Rename E15 and E16 together with the CLI and K5 gates.
5. Rename E5B and the legacy E3/E4/E5 frontend support as one frontend change.
6. Split and migrate E2 last, preserving compatibility includes during the
   split. **Applied.**
7. Rename `native_production` and K5 runtime after executable and queue
   qualification passes. **Applied.**

The source-directory migration is complete. Future work should touch only
semantic source paths; the `native_*` asset namespace is intentionally frozen.

## Final verification for the source migration

- `cmake --build build --target neurocc --parallel 2`: passed.
- `cmake --build build --target ncc_k5_queue_check --parallel 2`: passed.
- `neurocc.exe --verify`: `verified 203 frozen modules/assets`.
- `ncc_k5_queue_check.exe`: `K5 GPU queue check: PASS`.
- `hello.c` through the standard native CLI: valid COFF object, 506 bytes
  (`runs/rename_set8_hello.obj`).
- Path ledger: all 736 non-asset destination paths exist.
- Stale source scan: no active `legacy/e17_history/native_e2` source include
  remains; `native_*` occurrences are limited to frozen assets, provenance, or
  diagnostic run names.

Each step must update CMake/includes, rebuild incrementally, verify frozen
assets, and compile `hello.c` plus the qualified MDAnalysis inputs before the
next step begins.
