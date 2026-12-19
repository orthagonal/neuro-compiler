# Descriptive interface pass

This cumulative overlay includes the preceding SSA/MIR naming batch.
It renames 242 host types and functions across the frontend, middle end,
optimizer and CUDA runtime. The mapping and affected source paths are in
DESCRIPTIVE_PASS_MAP.json and READABLE_NAMES_MAP.json.

Examples

| Historical | Descriptive |
|---|---|
| E3Lex | LexedTokens |
| E3Chart | ParseChart |
| E4Forest | TypeParseForest |
| E5BSolution | RegionSolveResult |
| E17BLayout | RecordLayoutAnalysis |
| E17ABAnalysis | SemanticAnalysis |
| E8R6Model | AllocationRefinementModel |
| E17BPAssets | GraphRewriteAssets |
| E16Cuda | CudaRuntime |
| e16_cuda_open | open_cuda_runtime |

CUDA kernel entry points, frozen assets, environment variables, shared
E2 ABI types, historical archives and on-disk layout strings remain
unchanged. Some internal filenames, directory names and recovery IDs
still carry historical labels. These require separate path and asset
migration work. External C/CUDA callers using renamed interfaces must
adopt the mapping.

The qualification reference sources have been updated to use the
renamed interfaces. The pointer swap in both reference pipeline snapshots
uses the same 64-bit pointer type as the candidate.

## Checks

GCC C17 syntax checks passed for all 81 C translation units listed by
CMake. Both reference pipeline and preview variants also passed syntax
checks. The 13 migration tests and 4 native merge research tests passed.
Windows linking, CUDA compilation and GPU execution remain unverified.

## Install

Extract into the project root after the earlier pipeline readability
batches. This overlay includes the previous descriptive-name batch.
Run python qualify_fast.py in Developer PowerShell to compare against
the saved successful baseline. It rebuilds the candidate and runs the
existing comparisons. Use --smoke only for the two small fixtures.
