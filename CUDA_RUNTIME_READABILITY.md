# CUDA runtime readability round

The integrated CUDA driver runtime is now organized into private includes
under `selfhost/compiler/middleend/integrated_pipeline/runtime_stages`.

The includes cover driver state, device memory and pooling, kernel dispatch,
driver helpers, context lifetime, graph replay, batch lanes, cleanup, host
transfers and statistics. The original runtime.c remains the translation
unit. Public APIs and the GPU queue implementation are unchanged.

## Verification

Linux GCC C17 optimized compilation passed. The entire compiled runtime
object was byte-identical to the pre-refactor object. All 13 comparator tests
passed. Windows/MSVC and CUDA execution remain to be qualified.

## Installation

Extract the overlay into the repository root over the previous readability
batch. Run `python qualify_fast.py` from Developer PowerShell. The existing
saved baseline is reused.
