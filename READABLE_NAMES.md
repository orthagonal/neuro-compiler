# Descriptive compiler names

E6 is a historical implementation label for the native SSA/MIR rewrite
stage. It is not a C17 language feature. Its SSA pass handles a branch
condition/producer pattern; its MIR pass handles compare-and-branch
sequences. The surrounding compilation pipeline also carries other
recovery assets.

The mapping in READABLE_NAMES_MAP.json lists the renamed identifiers
and affected files. It also covers control-flow rewrite assets, dense
decision networks, regional candidates and inline tile workspace.
Host functions and types are renamed together throughout compiler
source, including the CUDA source reference to the regional workspace.

CUDA kernel entry points, PTX/cubin assets, manifests, environment
variable names and historical archives retain their original names.
Other numbered identifiers remain for a later role-by-role review.
Shared ABI types such as E2SSA remain unchanged.

## Installation

Extract the overlay into the project root after the preceding readability
batches. It contains selfhost/ paths and this documentation. Replace
matching source files. Any external C code calling the renamed host
functions or using the renamed types must use the mapping.

## Validation

All 81 C translation units listed in CMake passed GCC C17 syntax checks
in this environment. The 13 migration comparator tests passed.
Three pre-existing C syntax issues were corrected during checking.
Two files needed standard library headers and a pointer swap needed
the matching 64-bit pointer type.

Windows linking, CUDA compilation and GPU execution remain unverified.
Run the existing fast qualification on Windows after installing the
overlay. Frozen assets are unchanged.
