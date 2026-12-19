# Native SSA merge investigation

The GCC pilot's smaller examples are unsigned constant-mask merges.
Native constant/AND/OR/XOR opcodes are 3/14/15/16, as used by
compiler/frontend/legacy/ast_lexer/optimize.c. Unsigned types 7 and 9
represent 32- and 64-bit values in type_forest/literals.c.

The E6 SSA bank in compiler/middleend/ssa_mir/ssa.c recognizes a
different branch/producer pattern. It cannot be assigned the pilot
transformation without additional work. The K5 graph BDD code includes
a separate bitwise proof path for its bounded graph representation.
That does not establish a matching learned table entry for these SSA
sites. No production IDs or weights have been changed.

## Capture and inspect on Windows

Copy tools/extract_native_merge_candidates.py and
tools/test_native_merge_candidates.py into the project's tools folder.
From Developer PowerShell, using your existing built compiler and one
small source file:

    New-Item -ItemType Directory -Force .\runs\merge_capture | Out-Null
    $env:NCC_XXHASH_TRACE_DIR = (Resolve-Path .\runs\merge_capture).Path
    try {
        & .\build_fast_validation\neurocc.exe .\tools\fixtures\pressure.c .\runs\merge_capture\pressure.obj
    } finally {
        Remove-Item Env:\NCC_XXHASH_TRACE_DIR
    }
    python tools\extract_native_merge_candidates.py .\runs\merge_capture --output .\runs\merge_capture\proposals.json

Use the path to your actual current build if it differs. The existing
diagnostic switch writes many backend tensors as well as SSA. Use a
fresh capture directory for each invocation and ensure the build includes
the diagnostic writer. The extractor expects unit-prefixed after files.

The extractor recognizes only same-location, unsigned, complementary
constant-mask patterns. It emits proposals, not legal edits or training
labels. It does not establish dominance, profitability or a specific
learned transformation ID. A zero count is a valid result, especially
if earlier passes already simplified the expression.

## Verification

    python tools/test_native_merge_candidates.py
    python tools/test_migration.py

The four new tests cover matching, bitwise identity on small values,
rejection of unsafe structural cases, and capture decoding. The identity
holds independently for each bit of fixed-width unsigned values.

## Remaining work

Collect actual native and GCC/LLVM outputs for the same source and
target, record function and site correspondence and size/runtime
objectives, and verify legality on the native graph. Map proven
rewrites to the existing learned bank schema or extend it with a
versioned entry. Train the existing locator and selector with positive,
negative and tied examples, then evaluate on held-out programs.
Synthetic source-pair measurements do not supply native training labels.
No physical CUDA or Windows qualification was available here.
