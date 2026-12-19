# Baseline measurement

## Local host compilation

Measured GCC compiling C17 source files, not NeuroCompiler compiling user programs.
Baseline is the original uploaded source tree. Candidate is the current refactored
tree. Each pair was alternated over four iterations with the first discarded.
Times are medians of three subprocess wall times on this Linux host.

| Translation unit | Baseline seconds | Candidate seconds | Object bytes identical |
|---|---:|---:|---|
| Register allocation | 0.274 | 0.302 | Yes |
| Spill cleanup | 0.466 | 0.423 | Yes |
| Masks and Plan | 0.602 | 0.644 | Yes |
| CUDA host runtime | 0.325 | 0.321 | Yes |
| Backend pipeline | 2.065 | 2.221 | No |

Flags were `-std=c17 -O2 -Wno-incompatible-pointer-types -w` with each
tree's selfhost and root include directories. Timings are short and noisy.
The backend object comparison spans all preceding refactors, including
function extraction. Its difference requires target qualification and does
not by itself establish a functional regression.

## Windows target benchmark

Extract the accompanying ZIP into the repository root. Preserve a known-good
baseline executable and its matching assets. The production executable
locates assets relative to its directory, so keep both builds in compatible
locations under the repository root. From Developer PowerShell run

```powershell
python benchmark_baseline.py --baseline-exe .\build_baseline\neurocc.exe --candidate-exe .\build_fast_validation\neurocc.exe
```

Use your actual baseline executable path. Optionally add
`--source path\to\trr.i path\to\trr_seek.i` for qualified MDAnalysis inputs.
The default is hello and register pressure. The runner alternates order,
discards one warmup per executable, and reports five-run medians, x64 text
section sizes and hashes, and relocation hashes. The output directory contains
logs and summary.json. Timing includes process startup and asset loading.
It does not measure generated program throughput or prove semantic parity.
Text differences are reported for review and do not automatically indicate
incorrect code. Windows CUDA execution was unavailable for this local report.
