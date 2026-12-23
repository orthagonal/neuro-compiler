# Neuro-Compiler

An experimental GPU-based C17/CUDA compiler. Extracts optimization patterns from the other major compilers
and learns to apply them from experience rather than hard-coded algorithms.

Goals:
- allow LLMs to emit executable code directly, instead of source code that has to be passed to a compiler or interpreter
- allow neural networks to learn optimizations from other compilers like LLVM and GCC and apply those transformations
- parallelize compile processes for SIMD/SIMT processing


## ** UNDER CONSTRUCTION **

Structure:

- `selfhost/compiler`: canonical C17 frontend, middleend, optimizer, backend and CLI sources.
- `selfhost/runtime`: host/GPU runtime support.
- `selfhost/assets`: PTX/cubins, frozen weights, learned transformation banks and manifests.
- `selfhost/legacy/e17_history`: historical modules retained during migration.
- `selfhost/path-mapping.json`: machine-readable old-to-new path mapping with sizes and SHA-256 values.
- `selfhost/`: shared compiler schemas and IDs.
- `build.ps1`: Windows x64 Developer PowerShell build and integrity / GPU queue checks.
- `EXPORT_MANIFEST.json`: SHA-256 and sizes of copied files; records any export-only manifest cleanup.

No Python/PyTorch runtime, training code, training corpus, experiments, overlay installers, backup directories, old build outputs or qualification logs are required. A small native queue check and integrity verifier are kept because the existing build includes them. Original directory names are retained deliberately to preserve relative asset paths. The two old serialized PyTorch checkpoints (if present solely as extension provenance) are omitted; runtime tensors and bank bytes are retained. Manifest-bound JSON metadata is retained. The export does not change the original directory.

## Build

Open x64 Developer PowerShell and change to this directory. Run:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

If necessary specify `-CudaRoot 'C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.4'`. The already-qualified SM 7.5 queue cubin is copied unchanged; the build enables conditional GPU graphs and uses the installed driver import library. No additional package installation is intended.

## Use

Run from `selfhost` (the compiler resolves runtime assets relative to this directory):

```powershell
Set-Location .\selfhost
$cc = '..\build\neurocc.exe'
& $cc --help
& $cc --recover-k5-live -c C:\path\input.i -o C:\path\output.obj
```

Use a new output file, and the same compiler flags/profiles as your qualified workspace. The command above is illustrative; the existing frontend and language coverage limits still apply. `neurold-pe.exe` is the existing separate hosted linker. No change to optimization algorithms or learned weights is made by exporting. This export is not a new library-benchmark qualification.



python optimization_training/learn_from_source.py `
    path/to/source.c `
    --project mylibrary `
    --out optimization_training/runs/mylibrary_v6 `
    --opt O2 `
    --jobs 4 `
    --cache optimization_training/runs/teacher_proofs.sqlite
