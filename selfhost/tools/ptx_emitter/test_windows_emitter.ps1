param([switch]$ArchiveParity)
$ErrorActionPreference = 'Stop'
$Tools = $PSScriptRoot
$Build = Join-Path $Tools 'build-windows-smoke'
$Run = Join-Path $Build ('run-' + [guid]::NewGuid().ToString('N'))
$Compact = [IO.Path]::GetFullPath((Join-Path $Tools '..\..\compiler\optimizer\isel_ids_templates\ptx\compact.cu'))

function Invoke-CheckedCommand {
    param([string]$Command, [string[]]$Arguments)
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Command failed with exit $LASTEXITCODE" }
}

Invoke-CheckedCommand cmake @('-S', $Tools, '-B', $Build, '-G', 'NMake Makefiles', '-DCMAKE_BUILD_TYPE=Release')
Invoke-CheckedCommand cmake @('--build', $Build, '--config', 'Release', '--target', 'neurocc-ptx', 'neurocc-ptx-front')
$Emitter = Join-Path $Build 'neurocc-ptx.exe'
$Frontend = Join-Path $Build 'neurocc-ptx-front.exe'
$Ptx = Join-Path $Run 'compact.ptx'
Invoke-CheckedCommand python @((Join-Path $Tools 'compile_ptx.py'), $Compact, '--frontend', $Frontend, '--emitter', $Emitter, '--output', $Ptx)
Invoke-CheckedCommand python @((Join-Path $Tools 'test_compact_ptx.py'), $Ptx)
if ($ArchiveParity) {
    Invoke-CheckedCommand python @((Join-Path $Tools 'qualify_ptx.py'), '--emitter', $Emitter, '--out', (Join-Path $Run 'archive'))
}
Write-Host "PASS. Native Windows emitter smoke test. PTX: $Ptx"
