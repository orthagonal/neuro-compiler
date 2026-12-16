param(
    [string]$Root = (Get-Location).Path,
    [string]$Benchmark = "C:/GitHub/library-benchmark/benchmark_compilers.py"
)
$ErrorActionPreference = "Stop"
Set-Location $Root
python optimization_training/native_xxhash_r5/apply.py --root .
if ($LASTEXITCODE -ne 0) { throw "XR5 install/GPU qualification failed; no benchmark run" }
powershell -ExecutionPolicy Bypass -File .\build.ps1 -BuildDir build_xr5
if ($LASTEXITCODE -ne 0) { throw "XR5 build failed; no benchmark run" }
python optimization_training/native_xxhash_r5/benchmark.py --root . --benchmark $Benchmark
if ($LASTEXITCODE -ne 0) { throw "XR5 benchmark qualification failed; preserve the ZIP/logs" }
