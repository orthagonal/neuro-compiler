# Phase 1 and 2 qualification

Run from an x64 Visual Studio Developer PowerShell with CUDA 13.4, CMake and Python available.

    python qualify.py --smoke

To include the four archived qualified MDAnalysis inputs, supply their directory.

    python qualify.py --mda C:\path\to\qualified\inputs

The runner builds in a temporary copy. Results and logs remain under
`runs/validation_<timestamp>`. The original source tree stays unchanged.
The smoke run compares original, instrumented and refactored builds using
hello and register-pressure fixtures. It links and executes both fixtures.
The full run additionally compiles the four MDAnalysis files. It does not
execute MDAnalysis or establish parity with PyTorch.

The original is reconstructed from the uploaded source and the saved
reference files in `tools/reference`. The instrumented version uses the
original CLI with the new backend probes. The candidate uses the split CLI
and probes. Each build runs the existing asset and GPU queue checks.

Check `summary.json` for failures. A strict tensor comparison can report
incomplete when a tensor is unavailable. Inspect the per-case comparison
JSON and compile logs. Diagnostic files are currently intended for one
translation unit per invocation. Raw register IDs and tensor layouts must
agree for bytewise comparison.

For CPU-only comparator tests run `python tools/test_migration.py`.
The Windows runner requires a physical CUDA device. It has not been
executed on Windows in the development environment.
