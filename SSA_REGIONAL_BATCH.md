# SSA and regional pipeline refactor

The symbol generator, COFF object generator and data-only path now have
separate private include files. The pipeline calls
`optimize_final_ssa` and `prepare_regional_candidates` to make the
execution order visible. Regional scratch remains owned by the calling
pipeline until machine emission finishes.

This is a source organization change. GPU kernels, learned assets and
launch order are intended to remain unchanged. Linux C17 compilation
(with and without NCC_R20_INLINE) and the 13 comparator tests passed.
Windows CUDA qualification remains pending.

Extract this overlay over the project with the preceding allocator and
machine helper overlays applied. From Developer PowerShell run
`python qualify_fast.py` to compare the candidate against the saved
qualification baseline. Use the same --mda argument as before if the
baseline included MDAnalysis.
