# Private backend pipeline readability batch

This overlay finishes the current private pipeline readability pass.
It expands compressed statements and wraps long calls in the private
pipeline includes. It also extracts whole-region rewriting and COFF
construction into `write_compilation_coff`. The caller retains ownership
of the splice and unwind storage.

Scope is the adapters_r9 backend pipeline. Other compiler modules,
CUDA kernels, model assets and public interfaces are outside this pass.

## Local checks

GCC C17 optimized compilation passed with and without NCC_R20_INLINE.
All 13 migration comparator tests passed. The formatting-only step
produced an identical optimized object to its input. The extracted
COFF helper changed the optimized object, so runtime parity still needs
Windows CUDA qualification.

## Install and qualify

Extract the ZIP into the repository root over the preceding batch.
Run `python qualify_fast.py` in Developer PowerShell. The existing
saved baseline is reused. Add `--baseline <validation-directory>` to
select a specific successful baseline.
