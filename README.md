# Clean NeuroCompiler workspace

Exported from the local source tree, not reconstructed from old overlays.

- `selfhost/r20_native/native_*`: C17 runtime and kernel sources, GPU PTX/cubins, runtime inference weights and learned lookup tables.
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

Run from the asset directory (the current compiler resolves modules relative to its working directory):

```powershell
Set-Location .\selfhost\r20_native
$cc = '..\..\build\neurocc.exe'
& $cc --help
& $cc --recover-k5-live -c C:\path\input.i -o C:\path\output.obj
```

Use a new output file, and the same compiler flags/profiles as your qualified workspace. The command above is illustrative; the existing frontend and language coverage limits still apply. `neurold-pe.exe` is the existing separate hosted linker. No change to optimization algorithms or learned weights is made by exporting. This export is not a new library-benchmark qualification.
