$ErrorActionPreference = 'Stop'
$Tools = $PSScriptRoot
$Root = [IO.Path]::GetFullPath((Join-Path $Tools '..\..'))
$Repo = [IO.Path]::GetFullPath((Join-Path $Root '..'))
$Build = Join-Path $Repo 'build'
$Batch = Join-Path $Build 'native_batch'
$Run = Join-Path $Build ('packed-repair-' + [guid]::NewGuid().ToString('N'))
function Invoke-CheckedCommand {
    param([string]$Command, [string[]]$Arguments)
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Command failed with exit $LASTEXITCODE" }
}
if (!(Test-Path (Join-Path $Build 'CMakeCache.txt'))) {
    throw 'The previous production build is required. Run qualify_native_production.ps1 first.'
}
New-Item -ItemType Directory -Force $Run | Out-Null
# Rebuild the production module and executable incrementally.
Invoke-CheckedCommand cmake @('--build',$Build,'--config','Release','--target','neurocc')
$Ptx = Join-Path $Batch 'packed.ptx'
if (!(Test-Path $Ptx)) { throw "Missing production PTX: $Ptx" }
$Text = Get-Content -Raw -LiteralPath $Ptx
if (!$Text.Contains('ncc_packed_table_sig')) { throw 'The rebuilt packed module lacks the repaired lookup tables.' }
$Ptxas = Get-Command ptxas -ErrorAction SilentlyContinue
if (!$Ptxas -and $env:CUDA_PATH) {
    $Candidate = Join-Path $env:CUDA_PATH 'bin\ptxas.exe'
    if (Test-Path $Candidate) { $Ptxas = Get-Item $Candidate }
}
if ($Ptxas) {
    $PtxasExe = if ($Ptxas.Source) { $Ptxas.Source } else { $Ptxas.FullName }
    Invoke-CheckedCommand $PtxasExe @('-arch=sm_75','-O0',$Ptx,'-o',(Join-Path $Run 'packed.cubin'))
}
$Exe = Join-Path $Run 'test_packed_gpu.exe'
Invoke-CheckedCommand nvcc @('-std=c++17','-arch=sm_75','-I',$Root,(Join-Path $Tools 'test_packed_gpu.cu'),'-lcuda','-o',$Exe)
Invoke-CheckedCommand $Exe @($Ptx)
Write-Host "Packed production PTX GPU comparison passed. Compiler: $Build\neurocc.exe"
