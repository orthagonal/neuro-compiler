$ErrorActionPreference = 'Stop'
$Tools = $PSScriptRoot
$Root = [IO.Path]::GetFullPath((Join-Path $Tools '..\..'))
$Build = Join-Path $Tools 'build-windows-smoke'
$Run = Join-Path $Build ('neural-probe-' + [guid]::NewGuid().ToString('N'))

function Invoke-CheckedCommand {
    param([string]$Command, [string[]]$Arguments)
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Command failed with exit $LASTEXITCODE" }
}

$Weights = Join-Path $Root 'assets\weights\g4b15b_shared\weights.f32'
$Hash = (Get-FileHash -Algorithm SHA256 $Weights).Hash.ToLowerInvariant()
if ($Hash -ne '158aa7fbe0f1357ea628151e8d79fbfa52bdbd54c19acfe6a747996aa4ea9060') {
    throw 'B15B weights do not match the frozen model.'
}
Invoke-CheckedCommand cmake @('-S', $Tools, '-B', $Build, '-G', 'NMake Makefiles', '-DCMAKE_BUILD_TYPE=Release')
Invoke-CheckedCommand cmake @('--build', $Build, '--config', 'Release', '--target', 'neurocc-ptx', 'neurocc-ptx-front')
New-Item -ItemType Directory -Force $Run | Out-Null
$Source = Join-Path $Run 'b15b_probe.cu'
$Ptx = Join-Path $Run 'b15b_probe.ptx'
$Exe = Join-Path $Run 'compare.exe'
Invoke-CheckedCommand python @((Join-Path $Tools 'extract_neural_probe.py'), '--root', $Root, '--output', $Source)
Invoke-CheckedCommand python @((Join-Path $Tools 'test_neural_probe.py'), '--root', $Root)
Invoke-CheckedCommand python @((Join-Path $Tools 'compile_ptx.py'), $Source, '--frontend', (Join-Path $Build 'neurocc-ptx-front.exe'), '--emitter', (Join-Path $Build 'neurocc-ptx.exe'), '--output', $Ptx)
Invoke-CheckedCommand nvcc @('-std=c++17', '-arch=sm_75', '-I', $Root, (Join-Path $Tools 'test_neural_probe.cu'), '-lcuda', '-o', $Exe)
if (Get-Command ptxas -ErrorAction SilentlyContinue) {
    Invoke-CheckedCommand ptxas @('-arch=sm_75', $Ptx, '-o', (Join-Path $Run 'b15b_probe.cubin'))
}
Invoke-CheckedCommand $Exe @($Ptx, $Weights)
$AddressWeights = Join-Path $Root 'assets\weights\g4b16c\weights.f32'
$AddressHash = (Get-FileHash -Algorithm SHA256 $AddressWeights).Hash.ToLowerInvariant()
if ($AddressHash -ne 'da9d30efebdb7f80324c77c637b4a353bb6787e355b247df9c014651be85ce03') {
    throw 'Address weights do not match the frozen model.'
}
$AddressSource = Join-Path $Run 'address_probe.cu'
$AddressPtx = Join-Path $Run 'address_probe.ptx'
$AddressExe = Join-Path $Run 'address_compare.exe'
Invoke-CheckedCommand python @((Join-Path $Tools 'extract_address_probe.py'), '--root', $Root, '--output', $AddressSource)
Invoke-CheckedCommand python @((Join-Path $Tools 'test_address_probe.py'), '--root', $Root)
Invoke-CheckedCommand python @((Join-Path $Tools 'compile_ptx.py'), $AddressSource, '--frontend', (Join-Path $Build 'neurocc-ptx-front.exe'), '--emitter', (Join-Path $Build 'neurocc-ptx.exe'), '--output', $AddressPtx)
Invoke-CheckedCommand nvcc @('-std=c++17', '-arch=sm_75', '-I', $Root, (Join-Path $Tools 'test_address_probe.cu'), '-lcuda', '-o', $AddressExe)
if (Get-Command ptxas -ErrorAction SilentlyContinue) {
    Invoke-CheckedCommand ptxas @('-arch=sm_75', $AddressPtx, '-o', (Join-Path $Run 'address_probe.cubin'))
}
Invoke-CheckedCommand $AddressExe @($AddressPtx, $AddressWeights)
Write-Host "B15B and address prediction comparisons passed. Probe files: $Run"
