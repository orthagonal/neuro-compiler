# Unified SSA bank

## Current unified-selector status

K5 is **not a separate selector or model**. K5/R7 scalar rules are entries in
the same phase-wide transformation table as R7 CFG, XR4, R10, R13, E14, and
E6. `DeterministicSSASelector.candidates()` runs the shared exact-match rule
set over one frozen `ssa-packet-graph-v1` packet and returns candidates from
all qualified families in one call. `select()` applies one stable ordering and
conflict policy. The runtime does not dispatch to per-family selectors or
silently fall back to legacy banks.

The current table has 270 qualified candidate rules: K5/R7 SSA 235, XR4 8,
R7 CFG 2, R10 SSA 15, R10 CFG 1, R13 memory 4, E14 CFG 4, and E6 SSA 1.
There is one learned locator checkpoint; transformation identification is
currently deterministic, and the prior learned selector head is not loaded.
This establishes shared recognition on the supported rule set, not complete
SSA transformation coverage or parity. The migration catalog still has 4,980
rows without qualified executable rules, and most of the newly covered R10
rules lack qualified native commit adapters. No production path or frozen
assets were changed. See the coverage and qualification limitations below.

## Common representation (`ssa-packet-graph-v1`)

Every example retains the complete immutable E2 SSA packet plus derived typed
relations. The packet is the source of truth; graph views never replace or
renumber compiler rows. This lets each transformation adapter consume exactly
the operands, effects, CFG, phi, function, and liveness facts it needs while the
locator and selector share one model input contract.

The raw packet carries extents `B,C,E,K,F,G,P,O` (plus finalized-only `A`)
and arrays with their native element types and exact padded contents:

| Field | Per-unit shape | Meaning |
|---|---:|---|
| `counts` | 8 | Compiler counts/capacities (preserved verbatim) |
| `rows` | `C x 7` | Opcode, type/width, block, function, and remaining row metadata |
| `args` | `C x 32` | Ordered operands with original sentinel values |
| `targets` | `C x 2` | Branch targets |
| `mem`, `call` | `C` each | Memory and call operands/tokens |
| `order` | `E` | Event/order sequence |
| `edges` | `G x 2` | CFG edge endpoints |
| `blocks` | `K x 4` | Block records |
| `phi` | `P x 3` | Phi row, predecessor block, incoming value |
| `live` | `C` bytes | Liveness mask |
| `producer` | `B` u32 | Producer/status flags |
| `accepted` | `A` bytes, finalized packets only | Accepted transformation outcomes |

Finalized SSA examples additionally retain `active`, `reach`, optional `rep`,
and optional `accepted` arrays. `accepted` is indexed by the separate allocation
extent `A`; those records become acceptance sites instead of being incorrectly
attached to SSA rows. The derived graph exposes instruction, block, function,
CFG-edge, and acceptance sites, with typed links for operands, memory
dependence, call targets, branches, CFG, phi inputs, event order, and function
membership.
Every link stores original IDs and operand ports. Model features include each
site's native row/block/edge record, packet extents and counts, producer status,
and optional final-state masks. Constants preserve their exact typed bits in
the raw packet. Unknown or reserved metadata also remains present in the raw
packet even where the current model view does not embed it.

### Shared model contract

The locator scores common `site` records; a site can refer to an instruction,
edge, block, function, or a typed subgraph anchor. The selector consumes the
same site's pooled graph context and returns a stable `transformation_id` from
one phase-wide table. Each table entry identifies its source bank/teacher ID,
parameter schema, legality contract, adapter, dependencies, and commit class.
No model proposes edits directly: deterministic adapters recheck legality and
transaction preconditions before applying a selected entry. All input examples
retain source/bank provenance, teacher outcome, no-change/illegal/conflict
labels, and a source-family split key.

This representation is lossless at the E2 packet boundary; the model's learned
embedding is a derived view. New edges/features may be added with a schema
version change, but the raw packet and stable IDs remain compatible.

## Incremental order and retention

This experiment trains only the requested R13 then E14 pair. Stage two starts
from the R13 checkpoint and replays R13 examples while adding E14 examples.
The deterministic G2A, R3, and E2 fold/CSE/dead-code passes are neighboring
fixed passes; they are not mislabeled as learned banks.

`packet.schema.json` defines the serialized packet. `common_packet.py` validates
shapes and derives typed relations without changing source indices.

`model.py` defines exactly one `SSALocator` and one `SSASelector`; each consumes
the same typed graph tensor view produced from the lossless packet. The selector
uses class zero as abstain/no-change. `train_incremental.py` accepts full packets
with source-family provenance and stable table labels, trains in R13 then E14
order, replays R13 at stage two, and reports both validation and training-replay
retention. Regression limits are 0.02 absolute for locator F1 and selector
top-1. `experimental_runtime.py` exposes proposals from the single pair; the
existing deterministic R13 and E14 adapters remain responsible for legality
and commit.

`build_transformation_table.py` creates the shared stable-ID table from the
existing 5,245-entry SSA catalog, plus the frozen E14 and E6 native contracts.
It qualifies only proven scalar rules with a frozen-packet lowering, enabled
XR4 entries with recorded equivalence proofs, hashed literal-branch
certificates, and native R13/E14/E6 rules with exact matchers.

## Current status

## Deterministic unified selector experiment

`deterministic_selector.py` now provides one selector interface over the
qualified stable-ID table. Its `candidates()` and `select()` methods combine
R7/K5, XR4, literal-branch CFG, R13, E14, and E6 rules. They
consume the frozen `ssa-packet-graph-v1` packet; no K5-specific packet schema,
network, or second public selector is introduced. `experimental_runtime.py`
uses the learned locator only for a score and uses this exact selector as the
authority for transformation IDs. A low locator score cannot hide an exact
candidate. The existing deterministic legality/transaction adapters remain
required before edits are committed.

Coverage is currently 270 qualified IDs: 235 R7/K5 scalar graph rules, eight
enabled XR4 integer rewrites, two literal-branch CFG rewrites, 15 straight-line
R10 SSA snapshots, one constant-return R10 CFG snapshot, four R13 memory rules,
four E14 CFG rules, and one E6 SSA rule. The frozen rotate operations
are lowered to `shl`/`lshr`/`or` in the existing packet; Z3 proves each unique
32/64-bit rotate lowering equivalent. Tests match every qualified R7/K5
graph, all eight XR4 rules, both CFG rules, all R13/E14 templates, a composed
R13+E14 packet, and an E6 positive/illegal-order pair. Replay over the 128
existing R13/E14 teacher records has zero missed labels and zero extra
candidates.

This does not cover every row in the 5,250-entry migration catalog. The 4,144
`frozen/K5-*` rows contain only opaque native E8 field hashes, not
transformation recipes. Another 746 R13 catalog IDs have no match in the four
existing native R13 contracts. The remaining 72 R10 entries cover inlining,
memory-address, CFG, non-scalar SSA, and unclassified snapshots; they require
native adapters and ABI/context fields that the current E2 packet does not
carry. Fourteen XR4 rows are disabled or were not admitted, and four frozen
R14 rows duplicate the E14 lookup. These remain explicit coverage gaps.

Selector coverage is not the same as successful rewrite execution. The 15 R10
SSA and one R10 CFG entries now have exact frozen-packet matchers and
teacher-derived target recipes, but their native commit adapters still need
qualification. No production transformation path was changed.

`build_teacher_dataset.py` translates four R13 frozen queries into canonical
full SSA packets, checks each packet with the original R13 native discovery
routine, and accepts labels only when frozen output matches its expected or
alternative gate. It translates all four E14 CFG table rows and checks positives
and negatives against the original native `ncc_e14_match`. Row/block-relabel
augmentation remains disabled because R13's ordering contract rejected one
permutation probe. The generator also creates all 16 pairings of R13 and E14
templates in one two-function packet and rechecks both native teachers. The
current generated set contains 128 records, all assigned to train because its
three source families hash to that split. Repeated canonical packets are
training oversampling, not independent samples. Thus the experiment has no
independent validation/held-out evidence or broad program-level parity
evidence. The R13 coverage is four teacher-observed IDs, not all 750 frozen
lookup slots.

The latest checkpoint uses one locator and one selector, trained for 240
epochs at hidden size 64 on CUDA. It reaches 100% locator F1 and selector top-1
on this training corpus for both teacher families. All 16 composed packets
produce both expected transformation IDs in one learned invocation. R13
training replay has zero metric drop after adding E14. The R13 native
discovery/frozen-output gate and E14 native lookup matcher were checked; the
full E14 legality transaction and differential execution have not been
qualified here.

Reproduce the data build, staged training, offline fit check and packet tests:

```powershell
python -m unittest optimization_training.ssa_unified.test_common_packet -v
python optimization_training/ssa_unified/build_transformation_table.py
python optimization_training/ssa_unified/build_teacher_dataset.py --variants 12
python optimization_training/ssa_unified/train_incremental.py --data runs/ssa_unified_training/r13_e14_teacher.jsonl --epochs 120 --hidden 64
python optimization_training/ssa_unified/train_incremental.py --data runs/ssa_unified_training/r13_e14_teacher.jsonl --epochs 240 --hidden 64 --resume
python optimization_training/ssa_unified/qualify_unified.py --data runs/ssa_unified_training/r13_e14_teacher.jsonl --checkpoint runs/ssa_unified_training/stage_2_E14/latest.pt --table optimization_training/ssa_unified/transformation_table.json --out runs/ssa_unified_training/offline_qualification.json
```

The checkpoint remains experimental. Passing teacher-label fit means the pair
can select the observed R13/E14 transformations on this corpus; it does not
establish held-out quality parity or production readiness.

## E6 and K5 continuation

The subsequent attempt adds the native E6 boolean-branch rewrite and the
legacy K5 (`R7_ssa`) scalar graph recipes to that same locator/selector pair.
Its best measured checkpoint and coverage limits are recorded in
[`overnight-report.md`](../../overnight-report.md#e6--k5-continuation).
K5 selector accuracy remains below parity, and its result has no held-out
source-family evidence. Keep these weights experimental.

The later four-family replay demonstrates one exact R13+E14+E6+K5 proposal in
one learned invocation. Across 105 composed training packets, 78 matched all
four labels exactly (74.3%); this is still below the required quality bar. See
the “Four-family simultaneous-opportunity replay update” in the report for the
checkpoint hash, dataset manifest and reproduction commands.

## G4B19R13 corpus expansion

The recovered normalized SSA corpus is imported at
[`r13_expanded/corpus.jsonl`](r13_expanded/corpus.jsonl). It contains 332
source graphs, all 750 rule IDs, and 776 allowed source/ID pairs. The source
graphs and exact, parameterized, or cross-teacher targets are retained in each
record's `source_payload`; ambiguous labels remain multi-target sets.

Rebuild and retrain the unified graph model:

```powershell
python optimization_training/ssa_unified/import_g4b19r13.py
python optimization_training/ssa_unified/train_g4b19r13_expanded.py --epochs 80
python optimization_training/ssa_unified/train_g4b19r13_expanded.py --epochs 20 --fit-split all --initial runs/ssa_unified_g4b19r13_expanded/final.pt --out runs/ssa_unified_g4b19r13_refit_all
```

The 80-epoch run is the source-family split evaluation. Most validation and
held-out rule IDs occur only in those splits, so the split cannot measure
generalization to unseen rule classes. The final 20-epoch checkpoint is then
refit on all 676 existing and recovered records; its split metrics are
in-sample. It has 864 learned IDs plus abstain and remains a research
checkpoint: G4B19R13's normalized contract does not qualify native rewrite
adapters or production application.

To materialize the 750 before/after records as explicit normalized function
graphs with CFG and phi-input edges, run:

```powershell
python optimization_training/ssa_unified/normalize_r13_function_graphs.py
```

The output is `r13_function_graphs.jsonl`. It preserves the source instruction
rows and is an intermediate graph form; the compiler still needs E2-native
matching, edit translation, and rule qualification for these records.
## R13 E2 conversion and safety qualification

`qualify_r13_e2.py` converts every R13 before/after function into an
`e2-semantic-graph-v1` record in `r13_e2_safety.jsonl`. The records carry the
normalized graph, native E2 opcode numbers where a direct mapping exists, and
symbolic E2 type descriptions. The converter also writes
`r13_e2_safety_summary.json`.

The qualification run covers all 750 rules:

- 386 have complete direct opcode mappings; 364 have at least one missing or
  ambiguous mapping. A source `select` has no direct E2 opcode, and a cast
  needs signedness and width encoded precisely before it can be qualified.
- 70 are marked `safe`: the native opcode mapping is complete and Z3 proves
  equal output for every input where the before graph is defined, within the
  pure, single-block bit-vector subset.
- 680 are marked `unproven`: their mapping is incomplete, or the current proof
  subset does not cover the rule. Their `safe_for_activation` field is false;
  they must stay inactive.
- 0 are marked `unsafe`: this run found no counterexample. `unsafe` is reserved
  for a proved difference, not for missing implementation or proof support.

These are E2 semantic graphs, not executable E2 row edits. The proof for the
full 750-rule bank excludes memory effects, pointers, multi-block control flow,
phi semantics, and unsupported arithmetic. The 63 one-block native scalar
candidates separately pass the scalar bit-vector proof and exact native-pattern
serialization checks; `r13_native_scalar_qualification.json` records them.
All 63 are now enabled in the compiler's unified scalar rule table. The CMake
generation step enables only candidates that pass this qualification report.

The xxHash candidate benchmark is in
`runs/xxhash_r13_candidates_20261221/report.json`. All 63 candidates were
enabled, but none matched this XXH32/XXH64 workload. Active and candidate-off
outputs were byte-identical, so the timing showed no R13 effect. The switch
`NCC_DISABLE_R13_SCALAR_CANDIDATES=1` disables only these candidates for a
matched comparison.

Regenerate the report with:

```powershell
python optimization_training/ssa_unified/qualify_r13_e2.py
```

Check the 63 native candidate encodings against the proved graphs with:

```powershell
python optimization_training/ssa_unified/qualify_r13_native_candidates.py
```

