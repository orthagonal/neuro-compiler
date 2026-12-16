param([string]$Root = (Get-Location).Path,[string]$Benchmark = "C:/GitHub/library-benchmark/benchmark_compilers.py")
$ErrorActionPreference = "Stop"
Set-Location $Root
python optimization_training/native_regalloc_bank/apply.py --root .
if ($LASTEXITCODE -ne 0) { throw "R17 install/GPU qualification failed; no benchmark run" }
powershell -ExecutionPolicy Bypass -File .\build.ps1 -BuildDir build_r17
if ($LASTEXITCODE -ne 0) { throw "R17 build failed; no benchmark run" }
python optimization_training/native_regalloc_bank/benchmark.py --root . --benchmark $Benchmark
if ($LASTEXITCODE -ne 0) { throw "R17 benchmark qualification failed; preserve ZIP/logs" }
