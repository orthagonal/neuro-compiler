# Native PTX production integration

The default native batch retains the original 49 entries. Four additional
PTX modules supply G15, B15B (branch and immediate), address selection, and
R20 packed features. The launch adapters preserve the original CUDA call
interfaces. GPU buffers, graph decisions and edits stay on the device.
Frozen model files and IDs are unchanged.

The neural candidates use the previously qualified approximate PTX math.
The migrated B15B and G15 paths run one active thread per window. Address
inference uses a per-thread local workspace. R20 feature extraction mirrors
the bounded graph, token serialization and BLAKE2 hashing in feature.h.
The original CUDA sources remain available through the existing
NCC_NATIVE_PTX_BATCH=OFF configuration for qualification.

## Apply and qualify

Extract the overlay at the repository root, merging the selfhost directory.
From Developer PowerShell at that root, run

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\selfhost\tools\ptx_emitter\qualify_native_production.ps1
```

The command builds the default production configuration, runs the existing
build verification, optionally assembles all five modules with ptxas,
compiles the launch adapters, and compares the production G15, B15B,
address and packed-feature entries against CUDA on the GPU. It checks
frozen weight hashes before building. The original CUDA references are
compiled only for the comparison programs.

## Development checks

On the development host, the native frontend and emitter built successfully.
All five PTX modules emitted and passed source-to-entry ABI validation.
The original batch and neural launch adapters compiled with a host compiler.
The R20 serializer matched the original on 200 host graph fixtures.
The existing B15B and address host model tests and 1,116 G15 certificate
comparisons passed.

Windows CUDA compilation, PTX assembly and GPU execution of the integrated
production entries remain to be qualified. The earlier standalone GPU
probe results do not establish production parity. Serial neural execution
and local storage may affect performance. Measure representative workloads
after qualification.
