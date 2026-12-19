# Native PTX emitter integration

The archived NeuroCompiler 0.6.0 C17 emitter lowers the historical typed AST,
B3 plan and SSA to PTX 7.0 for sm_75. The offline source frontend now uses
fixed-width wire IDs and builds with the Windows emitter.

The Windows R20 build generates PTX from
`compiler/optimizer/isel_ids_templates/ptx/compact.cu` and embeds it in the
runtime. The module contains the three G3C compaction kernels and the R20
epilogue packing kernel. The C driver wrapper loads the module per CUDA
context and preserves the existing launch and synchronization interfaces.
The original CUDA files remain as references and are no longer built in the
Windows R20 target.

## Quick Windows test

From Developer PowerShell for Visual Studio, at the repository root

```powershell
.\selfhost\tools\ptx_emitter\test_windows_emitter.ps1
```

This builds both native executables with CMake/NMake, compiles the project
kernels, checks their PTX ABI, and runs the bounded instruction model. It needs
Python and the Visual Studio C17 toolchain. It does not require CUDA hardware.

For the archived byte comparisons as well

```powershell
.\selfhost\tools\ptx_emitter\test_windows_emitter.ps1 -ArchiveParity
```

Build the full compiler with the existing `build.ps1` command. This still requires
the CUDA toolkit and the other CUDA translation units still use NVCC.

## Verification

The archived emitter reproduced 11/11 PTX modules and metadata from archived
ASTs, including the combined live module. The rebuilt source frontend also
reproduced the math module from source. The integrated project kernels passed
31 modeled cases on Linux. No Windows compiler or CUDA hardware was available
for the development run. PTX modeling does not establish driver JIT or GPU
execution correctness.

To run the archived checks on WSL

```bash
cd selfhost/tools/ptx_emitter
bash build_wsl.sh
python3 qualify_ptx.py --emitter build/neurocc-ptx --out build/qualification
```

Add `--frontend build/neurocc-ptx-front` to reparse every archived source.
This slower check requires a new output directory.

## Scope

The CUDA adapter accepts a restricted device-only subset. The current R20
stage, register allocator, branch optimizer and address-weight CUDA units
still use C++ or toolkit libraries outside this subset. They remain on NVCC.
The emitter is a build-time tool and does not replace GPU-resident compiler
optimization with CPU execution.

The source fixtures and target originate from NeuroCompiler 0.6.0. The target
alias gather and frontend trace use fixed-width IDs. Binary output modes
preserve PTX and metadata bytes on Windows.
