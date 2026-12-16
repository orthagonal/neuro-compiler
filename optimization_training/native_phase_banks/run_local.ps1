param([string]$Root = (Get-Location).Path,[string]$Benchmark = "C:/GitHub/library-benchmark/benchmark_compilers.py")
$ErrorActionPreference = "Stop"
Set-Location $Root
python optimization_training/native_phase_banks/apply.py --root .
if ($LASTEXITCODE -ne 0) { throw "R15 install/GPU qualification failed; no benchmark run" }
powershell -ExecutionPolicy Bypass -File .\build.ps1 -BuildDir build_r15
if ($LASTEXITCODE -ne 0) { throw "R15 build failed; no benchmark run" }
python optimization_training/native_phase_banks/benchmark.py --root . --benchmark $Benchmark
if ($LASTEXITCODE -ne 0) { throw "R15 benchmark qualification failed; preserve ZIP/logs" }
