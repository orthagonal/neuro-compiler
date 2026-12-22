# Reusable SSA rewrite engine design

## Decision

Represent an optimization as a typed graph rewrite rule, not as a selector class
with a rule-specific native adapter. The selector proposes a stable rule ID and
match site. A shared matcher, legality checker, and transaction engine interpret
the rule. Rule-specific executable code is reserved for operations that cannot
be expressed by the rewrite language.

This design targets the native E2 SSA graph described by
`packet.schema.json`. Training packets, source examples, rewrite rules, and
learned checkpoints remain separate artifacts. A training label is not an
executable rule.

## Rule format: `ssa-rewrite-v1`

Each immutable rule has a stable ID and these sections:

```json
{
  "schema": "ssa-rewrite-v1",
  "id": "ssa:G4B19R13:332",
  "version": 1,
  "match": { "nodes": [], "edges": [], "root": "n0" },
  "bind": [{ "name": "x", "type": "value", "width": "same_as:n0" }],
  "guards": [],
  "edit": [],
  "result": { "root": "n0", "changed_nodes": [] },
  "proof": { "status": "unqualified", "evidence": [] },
  "provenance": {}
}
```

The match pattern addresses semantic fields from the common SSA graph: opcode,
type/width, ordered operands, block/function membership, CFG/phi links, memory
and call effects, and any explicitly requested liveness or producer facts. IDs
inside a rule are local symbolic names; they never refer directly to packet row
numbers.

Bindings capture existing values, constants, blocks, or functions. Guards are
typed predicates over those bindings and the matched graph (for example,
matching widths, dominance, nonzero divisors, or no intervening memory write).
Guards are declarative operators with a versioned meaning, not arbitrary code.

The edit section is a small transaction language:

- create, delete, or replace an instruction;
- set an ordered operand or branch target;
- add/remove a CFG edge or phi input;
- replace uses of a value;
- set a result mapping for values and control-flow exits.

Derived fields such as use counts, liveness, event order, and capacities are
recomputed by shared graph maintenance code. A rule may not write raw packet
arrays or compiler allocation pointers directly.

## Runtime flow

1. Decode the compiler's native E2 packet into a checked graph view while
   retaining row IDs and all unknown raw metadata.
2. Run the deterministic matcher for rules allowed by the active bank. It
   returns concrete matches and bindings. The learned selector may rank these
   candidates; it cannot invent a rule or edit.
3. Check rule guards and the rule's qualified proof/legality contract against
   the current native graph and target context.
4. Apply the edit to a private transaction copy. Rebuild derived relations and
   verify graph invariants, types, dominance, CFG/phi consistency, memory
   ordering, and resource bounds.
5. Commit atomically if every check passes. Otherwise discard the copy and
   leave the compiler graph unchanged.

This makes the deterministic matcher and transaction engine authoritative. A
model score only chooses among verified candidates. Model abstention and
unknown IDs are ordinary no-change outcomes.

## Converting current R13 data

`convert_r13_to_rewrite_ir.py` now emits an initial normalized candidate bank
at `r13_rewrite_ir.json`. It preserves the 750 stable IDs and all 332 exact,
261 parameterized, and 157 cross-teacher templates. The first converter uses a
whole-function structural match and `replace_matched_graph`; it does not yet
derive a compact subgraph edit or make a rule executable on native E2 SSA.
Every emitted rule is marked `normalized_candidate_requires_native_bridge`.

`normalize_r13_function_graphs.py` now turns all 750 before/after snapshots
into explicit `r13-function-graph-v1` records in `r13_function_graphs.jsonl`.
Each graph has function, argument, block, and instruction nodes, plus value-use,
CFG, and phi-input edges. It retains the original rows on the instruction
nodes. The generated corpus contains CFG edges for 453 rules and phi-input
edges for 362. This completes the normalized graph conversion; it does not
produce E2-native edits or qualify runtime execution.

The expanded corpus contains normalized `before` graphs and rule targets; the
parameter bank also contains role-based before/after templates. An offline
converter should derive a candidate `ssa-rewrite-v1` rule by:

1. canonicalizing graph-local names and identifying parameter roles;
2. computing the structural before/after diff;
3. emitting the smallest match pattern, explicit bindings, guards, and edit;
4. replaying the edit on the original normalized example and requiring exact
   equality with the recorded `after` graph;
5. enumerating and proving the permitted parameter domain under the existing
   normalized semantics contract;
6. translating the candidate against native E2 SSA and requiring native
   legality plus differential correctness before marking it executable.

Exact examples that only match a complete graph remain research templates until
the converter can identify a safe subgraph match. Cross-teacher targets stay as
multi-target sets for learning, but each executable rewrite must have its own
unambiguous edit and proof record. Catalog IDs with no verified before/after
recipe do not become executable rules.

## Reversible bank selection

The compiler uses a compiled, hash-checked rewrite bank. It has two explicit
configurations:

- `stable`: current qualified native rule set;
- `candidate`: stable rules plus a named set of newly qualified rules.

An opt-in `NCC_SSA_REWRITE_BANK=candidate` selects the candidate manifest; the
default remains `stable`. The active manifest hash and committed rule IDs are
printed in diagnostics. Switching back means unsetting the variable. A
candidate bank is rejected if any rule schema version, proof status, or asset
hash fails validation. Research `.pt` checkpoints are exported separately to a
runtime selector format and cannot make a rule executable by themselves.

## Qualification and benchmark gates

Before a rule enters `candidate`:

- normalized replay must reproduce each recorded `after` graph;
- native packet replay must pass type/CFG/SSA invariant checks;
- semantic differential proof or exhaustive bounded checking must pass for
  all declared parameter cases;
- negative and near-match fixtures must produce no commit;
- repeated application must be deterministic and transaction rollback exact.

For xxHash, build stable and candidate configurations from the same sources and
assets. Run the existing correctness vectors first, then compare object text
size and executable runtime on identical inputs. Keep compiler build time as a
separate metric. A shadow-only selector replay is useful for candidate
coverage, but is not a program optimization benchmark.

## Implementation order

1. Define the schema and validator, then convert one parameterized rule to the
   format and replay it in a standalone interpreter.
2. Add a native E2 graph bridge and transactional edit application for the
   scalar instruction subset. Keep the runtime candidate bank disabled.
3. Prove and qualify one xxHash-relevant rule end to end; exercise rollback and
   stable/candidate bank switching.
4. Benchmark stable versus candidate on xxHash.
5. Expand supported edit operations and convert more rules. Add specialized
   code only for new semantic operations, not for each rule ID.

The first implementation should not attempt all 750 R13 IDs. It should prove
that a rule can travel from source template through generic native matching,
checking, and commit without a rule-specific adapter.

## Current prototype evidence

### Compiler wiring correction

The compiler's `isel_ids_templates` path is not this reusable rewrite engine.
It uses an exact pattern catalogue generated offline, followed by a
G3C-specific affine MIR recognizer and template commit routine. That path does
not execute the learned locator or selector checkpoint at compile time, and
its affine recognizer is not a general interpreter for `ssa-rewrite-v1` edits.
The legacy commit route now requires `NCC_ENABLE_LEGACY_AFFINE_ISEL` to be set;
the default compiler path leaves the MIR unchanged. This prevents the narrow
handwritten executor from being presented as runtime application of the new
rule bank.

The remaining work to use the full stated design is to extend this bridge
beyond scalar trees and run the trained locator/selector over native
candidates. The shared scalar transaction executor exists in the
`ncc_us_apply` path in `unified_scalar_bank.cu`.

### Shared native E2 matcher

`selfhost/compiler/middleend/ssa_mir/native_e2_graph_match.cuh` now contains
the common device-side matcher used by the unified scalar SSA bank. It matches
typed nodes and ordered operands against native E2 rows and returns a mapping
from rule-local nodes to concrete SSA row IDs. It checks liveness, block and
function scope, repeated value bindings, constants, argument ports, and
operand counts. The current serialized rule subset is scalar trees with up to
two operands per node; CFG, memory, call, and phi pattern relations are not
supported by this matcher yet.

`convert_r13_scalar_native.py` now converts 63 of the 750 R13 examples into
that native before/after node format. CMake includes these candidates in the
same generated rule table used by the shared matcher and scalar transaction
executor. They are marked inactive because their source examples are not
native-qualified and the trained selector is not wired to this table. The
other 687 rules are reported as deferred: 453 need multi-block/CFG support,
86 use unsupported argument types, 86 use `alloca`, 37 use comparisons, 11
use casts, 8 use other binary operations, 4 need more replacement rows than
the current edit engine can reuse, and 2 exceed its 32-node limit.

The `ncc_runtime` target built successfully after extracting the matcher,
adding the conservative R13 converter, and including its inactive candidates
in the generated rule table. This validates compilation and integration, not
native execution or semantic qualification of the R13 rules.

`rewrite_engine.py` is a reusable reference interpreter for whole-function
normalized graph rules. `validate_rewrite_bank.py` replays all 750 source
templates, including 1,044 parameter-role assignments, with zero mismatches.
This validates the normalized rule format and interpreter; it is not a native
E2 runtime engine.

`benchmark_xxhash_rewrites.py` matches all six labeled targets in the three
recovered xxHash graphs and reports normalized SSA instruction deltas. The
native function probe in `benchmark_xxhash_native_rewrite.py` applies rule
`ssa:G4B19R13:110` to the recovered `XXH128_cmp` graph, emits before/after C,
and compiles both with NeuroCompiler. On this probe, rule 110 produced 489
bytes of text before and after; 150-million-call medians were 1.004 and 1.003
seconds, within run noise. Rule 421 also produced 489 bytes and about 1.008 vs
1.007 seconds. Rule 109 increased text by 39 bytes and measured about 0.966 vs
1.019 seconds. Each run passed 64 deterministic input pairs. NeuroCompiler's
existing lowering erased the one-instruction difference for rule 110/421;
rule 109's graph has no instruction reduction and its generated C lowered
worse. No useful code-size or runtime gain was measured. This benchmark applies
the rewrite in the reference engine before compilation; the compiler itself
does not load the rewrite bank.

The earlier full-unit attempt used `xxhash64.c`, which defines
`XXH_NO_XXH3`. That excludes `XXH128_cmp`, so its identical before/after
objects do not measure this rewrite. Enabling XXH3 makes the full translation
unit exceed NeuroCompiler's parser window (15,104 tokens) and it is rejected
before code generation. There is no valid full-library size or runtime result
yet. The single-function probe does compile the target function and remains
the valid native-code measurement for rules 109, 110, and 421.
