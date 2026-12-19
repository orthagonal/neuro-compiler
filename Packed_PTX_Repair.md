# Packed PTX JIT repair

Apply this overlay to the repository containing the previous native PTX
production overlay. It changes the packed-feature module only.

The packed source now splits graph extraction into smaller device functions.
The PTX finalizer lowers five pure lookup functions to constant-memory loads
and disables backend loop unrolling for this module. The production driver
loads this module with JIT optimization level 0 to reduce compiler resource
use. Other modules retain their existing JIT settings. This may reduce packed
feature throughput, which should be measured after qualification.

From Developer PowerShell at the repository root run

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\selfhost\tools\ptx_emitter\repair_packed_windows.ps1
```

The script rebuilds the compiler incrementally, assembles the packed module
with ptxas -O0 when available, and compares the rebuilt production PTX with
the original CUDA implementation on the GPU. The previous G15, B15B and
address comparisons passed and are not repeated.

Development checks passed for 200 host graph fixtures and all generated
lookup entries. The native emitter produced the revised PTX and ABI validation
passed. Windows assembly, JIT and GPU parity remain unverified here.
