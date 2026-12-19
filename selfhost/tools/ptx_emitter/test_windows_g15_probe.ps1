$ErrorActionPreference = 'Stop'
$Tools = $PSScriptRoot
$Root = [IO.Path]::GetFullPath((Join-Path $Tools '..\..'))
$Build = Join-Path $Tools 'build-windows-smoke'
$Run = Join-Path $Build ('g15-probe-' + [guid]::NewGuid().ToString('N'))
function Invoke-CheckedCommand {
    param([string]$Command, [string[]]$Arguments)
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Command failed with exit $LASTEXITCODE" }
}
$Weights = Join-Path $Root 'assets\weights\g4b15_branch\weights.f32'
if ((Get-FileHash -Algorithm SHA256 $Weights).Hash.ToLowerInvariant() -ne '871d15338252c043fa5d3b3d27708c16dd9a11139ed28e18da8933f64ee80f2c') {
    throw 'G15 weights do not match the frozen model.'
}
Invoke-CheckedCommand cmake @('-S', $Tools, '-B', $Build, '-G', 'NMake Makefiles', '-DCMAKE_BUILD_TYPE=Release')
Invoke-CheckedCommand cmake @('--build', $Build, '--config', 'Release', '--target', 'neurocc-ptx', 'neurocc-ptx-front')
New-Item -ItemType Directory -Force $Run | Out-Null
$Fixture = Join-Path $Run 'fixture.bin'
Invoke-CheckedCommand python @((Join-Path $Tools 'test_g15_cert.py'), '--root', $Root, '--fixture', $Fixture)
$Source = Join-Path $Run 'g15_probe.cu'
$Ptx = Join-Path $Run 'g15_probe.ptx'
Invoke-CheckedCommand python @((Join-Path $Tools 'extract_g15_probe.py'), '--root', $Root, '--output', $Source)
Invoke-CheckedCommand python @((Join-Path $Tools 'compile_ptx.py'), $Source, '--frontend', (Join-Path $Build 'neurocc-ptx-front.exe'), '--emitter', (Join-Path $Build 'neurocc-ptx.exe'), '--output', $Ptx)
$CertSource = Join-Path $Run 'g15_cert.cu'
$CertPtx = Join-Path $Run 'g15_cert.ptx'
Invoke-CheckedCommand python @((Join-Path $Tools 'extract_g15_cert_probe.py'), '--root', $Root, '--output', $CertSource)
Invoke-CheckedCommand python @((Join-Path $Tools 'compile_ptx.py'), $CertSource, '--frontend', (Join-Path $Build 'neurocc-ptx-front.exe'), '--emitter', (Join-Path $Build 'neurocc-ptx.exe'), '--output', $CertPtx)
if (Get-Command ptxas -ErrorAction SilentlyContinue) {
    Invoke-CheckedCommand ptxas @('-arch=sm_75', $Ptx, '-o', (Join-Path $Run 'g15_probe.cubin'))
    Invoke-CheckedCommand ptxas @('-arch=sm_75', $CertPtx, '-o', (Join-Path $Run 'g15_cert.cubin'))
}
$Exe = Join-Path $Run 'compare.exe'
Invoke-CheckedCommand nvcc @('-std=c++17', '-arch=sm_75', '-I', $Root, (Join-Path $Tools 'test_g15_probe.cu'), '-lcuda', '-o', $Exe)
Invoke-CheckedCommand $Exe @($Ptx, $Weights)
$CertExe = Join-Path $Run 'cert_compare.exe'
Invoke-CheckedCommand nvcc @('-std=c++17', '-arch=sm_75', '-I', $Root, (Join-Path $Tools 'test_g15_cert.cu'), '-lcuda', '-o', $CertExe)
Invoke-CheckedCommand $CertExe @($CertPtx, $Weights, $Fixture)
Write-Host "G15 model and full candidate comparisons passed. Probe files: $Run"
