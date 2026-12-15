param([string]$CudaRoot = $env:CUDA_PATH, [string]$BuildDir = "build")
$ErrorActionPreference = 'Stop'
$Root = $PSScriptRoot
$Native = Join-Path $Root 'selfhost\r20_native'
if (-not $CudaRoot) { $nvcc = Get-Command nvcc -ErrorAction Stop; $CudaRoot = Split-Path (Split-Path $nvcc.Source -Parent) -Parent }
$Include = Join-Path $CudaRoot 'include'
$Library = Join-Path $CudaRoot 'lib\x64\cuda.lib'
if (!(Test-Path (Join-Path $Include 'cuda.h')) -or !(Test-Path $Library)) { throw "Set -CudaRoot to your existing CUDA toolkit (13.4)." }
if (!(Test-Path (Join-Path $Native 'native_k5_recovery\ptx\queue_control.cubin'))) { throw 'Missing exported, qualified queue-control cubin; do not rebuild from an older overlay.' }
$Build = Join-Path $Root $BuildDir
& cmake -S (Join-Path $Native 'native_e17az') -B $Build -G 'NMake Makefiles' '-DCMAKE_BUILD_TYPE=Release' '-DNCC_QUALIFICATION_DRIVER=OFF' '-DNCC_K5_CUDA_GRAPH=ON' "-DNCC_K5_CUDA_INCLUDE=$Include" "-DNCC_K5_CUDA_LIBRARY=$Library"
if ($LASTEXITCODE -ne 0) { throw 'Configure failed' }
& cmake --build $Build --config Release --target neurocc neurold-pe neurocc-verify-extensions ncc_k5_queue_check
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
Push-Location $Native
try {
  & (Join-Path $Build 'neurocc.exe') --verify
  if ($LASTEXITCODE -ne 0) { throw 'Frozen runtime asset verification failed' }
  & (Join-Path $Build 'neurocc-verify-extensions.exe')
  if ($LASTEXITCODE -ne 0) { throw 'Extension asset verification failed' }
  & (Join-Path $Build 'ncc_k5_queue_check.exe')
  if ($LASTEXITCODE -ne 0) { throw 'GPU queue qualification failed' }
} finally { Pop-Location }
Write-Host "Clean compiler built and verified: $Build\neurocc.exe"
