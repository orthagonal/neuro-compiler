# Neuro-Compiler migration audit

Date: 2026-12-16. Scope: the historical PyTorch baseline, native workspace,
and `r20_recovery2_candidate_20261216-190735-835009`.

## Verified

- Historical MDAnalysis 2.10.0 TRR/XTC sources and archived settings are
  present in `neuro-compiler-integrated/compatibility_recovery`; its report
  records four byte-identical GPU compilation replays for each selected unit.
- The historical PyTorch semantic regression suite passed, including all five
  expected rejection controls.
- The R20 candidate configured and built with CUDA 13.4, then passed frozen
  asset verification, extension verification, and the GPU K5 queue check.
- The R20 overlay is promoted into the native workspace. The incremental
  native build and the same three gates pass.
- `hello.c` compiled through the standard GPU CLI to a 510-byte COFF object.
  The pre-overlay, candidate, and promoted objects share SHA-256
  `90c0ccf82f3a513f0a669b909ea6e1a4c26fd5603fe620a56c8b8da4e8fa8fca`.
- An opt-in diagnostic capture produced 34 tensors, including SSA, virtual
  MIR, homes/owners/banks, frame/saved state, physical MIR, and machine sizes.
  It is enabled only by `NCC_XXHASH_TRACE_DIR`.
- Candidate-versus-promoted capture comparison for `hello.c` reports
  `first_discrepancy: null` across all eight comparator boundaries; evidence is
  in `runs/r20_trace_hello/candidate_vs_promoted.json`.
- The standard native CLI successfully compiled all four archived, qualified
  MDAnalysis inputs from the historical Windows/PyTorch qualification run:
  `trr.i` (27,852 bytes, 7.68 s), `trr_seek.i` (2,513 bytes, 2.69 s),
  `xdrfile_xtc.i` (2,735 bytes, 2.16 s), and `xtc_seek.i` (2,946 bytes,
  3.79 s). These are GPU compilation timings measured independently per
  process on 2026-12-16.
- The native frozen-module gate passes from the production asset root:
  203 frozen modules/assets, 167 extension assets, and the GPU K5 queue check.
- The legacy `pointers_slots/slots.c` translation was rebuilt through the CUDA
  13.4 device ABI wrapper and emitted as PTX 7.0, preserving the production
  module name `ncc_e17u_slots`; the rebuilt asset loads and frozen verification
  passes.
- A fresh qualified `trr.i` compile after that repair remains correct and
  produces a 27,852-byte object in 8.00 seconds, including CLI startup.

## Repaired overlay

The promoted candidate restores the existing GPU implementations for live R20
scalar inlining, G4B15 branch recovery, epilogue packing, R9/R17 capacity
handling, G4B12 global affinity, address selection, and region dispatch. It
also removes inherited artificial truncation gates while retaining device-side
capacity validation.

## Remaining discrepancies

Full application-level parity is not yet proven. The native diagnostic schema
does not emit independent tensors for interference, initial homes before learned
coalescing, or a separate spill-elimination delta. The historical archive also
does not contain those exact PyTorch tensors, so no fabricated comparison is
reported. The comparator below marks these boundaries missing.

The historical qualification scope is eight selected units, not all upstream
MDAnalysis libraries or Lua/C17 projects. Lua system-header support and the
documented extended C17 operations remain outside verified scope.

For the exact archived `trr` source capture, the earliest native/PyTorch
discrepancy remains source SSA: 13 rows, 425 argument scalars, and 801 live
bits. The mismatched rows are the record-pointer add/subscript family (native
operation 9 versus the Python operation-3 memory-event encoding). Rebuilding
the `ncc_e17u_slots` module makes the asset load successfully but does not
remove this discrepancy, so later MIR/allocation parity is not claimed.

The unqualified upstream `xdrfile_trr.c` is intentionally rejected by both
SSA implementations because it uses `plcholder` uninitialized. The archived
qualified baseline initializes it to `NULL`; the successful native timings
above use the corresponding preprocessed qualified inputs.

## Comparator

`tools/compare_migration_captures.py` compares captures in boundary order,
trims known padded prefixes, and reports the earliest missing or mismatching
boundary. It exits 2 on a discrepancy for automated repair loops.
## 2026-12-17 active-pipeline audit update

The active GPU plan was instrumented at `ncc_e17ad_plan_masks`, both slot writers,
event emission, and both scatter stages. The first observed application discrepancy
is in the emitted event tensor, before register allocation: 13 record-update rows
remain different from the recovered PyTorch capture (26 scalar fields, plus 425
argument and 801 liveness scalars). The native final source capture is otherwise
11,508 rows, 11,508 argument rows, and 11,508 liveness entries, so this is not an
identifier-padding issue.

The native compiler verifies all 203 frozen assets after rebuilding. Current TRR
native measurements are 7.12--7.21 s CLI-inclusive compile time and a 27,852-byte
object. The qualified PyTorch baseline supplied for the same TRR case is 5.365 s
build/link, 55,296-byte executable, 12,896-byte object text, and 4.930 ms trial
time. Full application parity is therefore not yet verified.
# 2026-12-17 exact TRR native qualification update

The exact preprocessed `trr.i` used by the successful PyTorch run was compiled
through the native C17/CUDA CLI after rebuilding the compiler. Three fresh
CLI-inclusive runs produced 27,852-byte objects in 7.05 s, 7.13 s, and 7.25 s
(median 7.13 s). The native compiler passed frozen asset verification (203
modules/assets), extension verification (167 assets), and the K5 GPU queue
check.

The same-input Python structured-plan capture reports 7 functions, 465 blocks,
83 values, 2,819 events, and 556 edges. Native reports the same counts. Active
event permutations, slot keys after capacity normalization, and block-marker
key/value sets match. Final event tensors differ only in 12 block identifiers
(four repeated control-flow groups); event operations, types, origins,
arguments, targets, and ordering otherwise match. These identifiers are still
an unresolved native emitter/block-boundary discrepancy, not accepted as full
parity.

The native object remains substantially larger than the PyTorch compiler's
12,896-byte object-text result, so backend/register/machine-code parity is not
yet established. No full migration-parity claim is made.

The same native build also compiled `trr_seek.i` (2.56 s, 2,513 bytes),
`xdrfile_xtc.i` (1.96 s, 2,735 bytes), and `xtc_seek.i` (3.43 s, 2,946
bytes), all with zero compiler failures. A candidate ternary-emitter asset was
rejected because it changed semantic validation status, so it was discarded;
the verified asset set remains intact.

