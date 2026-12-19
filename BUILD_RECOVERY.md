# Build recovery

The previous naming overlay omitted unchanged dispatch files needed when
installing over an older monolithic source tree. In particular,
masks_prepare_plan/runtime.c must include runtime_stages/*.inc and match
plan.h. This cumulative overlay includes the source differences from the
original uploaded selfhost tree, including the earlier source splits.

Back up any local edits to selfhost before extracting into the repository
root. The overlay replaces matching source files. Frozen assets are
unchanged.

In Developer PowerShell run

    python qualify_fast.py

The reconstructed source tree passed all 81 GCC C17 syntax checks.
Windows/MSVC/CUDA linking and GPU qualification remain unverified.
If it fails, read the new run's build.log with Get-Content -Tail 100.
