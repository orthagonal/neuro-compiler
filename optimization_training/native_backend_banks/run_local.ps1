param([string]$Root = (Get-Location).Path,[string]$Benchmark = "C:/GitHub/library-benchmark/benchmark_compilers.py")
$ErrorActionPreference = "Stop"
Set-Location $Root
python optimization_training/native_backend_banks/apply.py --root .
if ($LASTEXITCODE -ne 0) { throw "R16 install/GPU qualification failed; no benchmark run" }
powershell -ExecutionPolicy Bypass -File .\build.ps1 -BuildDir build_r16
if ($LASTEXITCODE -ne 0) { throw "R16 build failed; no benchmark run" }
python optimization_training/native_backend_banks/benchmark.py --root . --benchmark $Benchmark
if ($LASTEXITCODE -ne 0) { throw "R16 benchmark qualification failed; preserve ZIP/logs" }
