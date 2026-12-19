$ErrorActionPreference = 'Stop'
$Tools = $PSScriptRoot
$Root = [IO.Path]::GetFullPath((Join-Path $Tools '..\..'))
$Build = Join-Path $Tools 'build-windows-smoke'
$Run = Join-Path $Build ('batch-' + [guid]::NewGuid().ToString('N'))

function Invoke-CheckedCommand {
    param([string]$Command, [string[]]$Arguments)
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Command failed with exit $LASTEXITCODE" }
}

Invoke-CheckedCommand cmake @('-S', $Tools, '-B', $Build, '-G', 'NMake Makefiles', '-DCMAKE_BUILD_TYPE=Release')
Invoke-CheckedCommand cmake @('--build', $Build, '--config', 'Release', '--target', 'neurocc-ptx', 'neurocc-ptx-front')
$Emitter = Join-Path $Build 'neurocc-ptx.exe'
$Frontend = Join-Path $Build 'neurocc-ptx-front.exe'
Invoke-CheckedCommand python @((Join-Path $Tools 'extract_device_batch.py'), '--root', $Root, '--out', $Run)
Invoke-CheckedCommand python @((Join-Path $Tools 'test_launch_wrappers.py'), (Join-Path $Run 'native_launch_wrappers.cuh'))
$Source = Join-Path $Run 'device_batch.cu'
$Ptx = Join-Path $Run 'device_batch.ptx'
Invoke-CheckedCommand python @((Join-Path $Tools 'compile_ptx.py'), $Source, '--frontend', $Frontend, '--emitter', $Emitter, '--output', $Ptx)
Invoke-CheckedCommand python @((Join-Path $Tools 'embed_batch_ptx.py'), '--source', $Source, '--ptx', $Ptx, '--output', (Join-Path $Run 'native_batch_ptx.h'))
Invoke-CheckedCommand python @((Join-Path $Tools 'test_device_batch.py'), $Ptx)
Write-Host "PASS. Native PTX batch: $Ptx"
