$ErrorActionPreference = 'Stop'
$Tools = $PSScriptRoot
$Root = [IO.Path]::GetFullPath((Join-Path $Tools '..\..'))
$Repo = [IO.Path]::GetFullPath((Join-Path $Root '..'))
$Run = Join-Path $Tools ('build-windows-smoke\production-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $Run | Out-Null
function Invoke-CheckedCommand {
    param([string]$Command, [string[]]$Arguments)
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Command failed with exit $LASTEXITCODE" }
}
$G15 = Join-Path $Root 'assets\weights\g4b15_branch\weights.f32'
$B15 = Join-Path $Root 'assets\weights\g4b15b_shared\weights.f32'
$Address = Join-Path $Root 'assets\weights\g4b16c\weights.f32'
$Hashes = @{
    $G15 = '871d15338252c043fa5d3b3d27708c16dd9a11139ed28e18da8933f64ee80f2c'
    $B15 = '158aa7fbe0f1357ea628151e8d79fbfa52bdbd54c19acfe6a747996aa4ea9060'
    $Address = 'da9d30efebdb7f80324c77c637b4a353bb6787e355b247df9c014651be85ce03'
}
foreach ($Path in $Hashes.Keys) {
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $Path).Hash.ToLowerInvariant() -ne $Hashes[$Path]) {
        throw "Frozen weight hash mismatch: $Path"
    }
}
# Build the production configuration once, including its existing verification.
Invoke-CheckedCommand powershell.exe @('-NoProfile','-ExecutionPolicy','Bypass','-File',(Join-Path $Repo 'build.ps1'))
$Batch = Join-Path $Repo 'build\native_batch'
foreach ($Module in @('device_batch','g15','b15b','address','packed')) {
    if (!(Test-Path (Join-Path $Batch ($Module + '.ptx')))) { throw "Missing production module $Module" }
}
if (Get-Command ptxas -ErrorAction SilentlyContinue) {
    foreach ($Module in @('device_batch','g15','b15b','address','packed')) {
        $PtxArgs = @('-arch=sm_75')
        if ($Module -eq 'packed') { $PtxArgs += '-O0' }
        $PtxArgs += @((Join-Path $Batch ($Module + '.ptx')),'-o',(Join-Path $Run ($Module + '.cubin')))
        Invoke-CheckedCommand ptxas $PtxArgs
    }
}
Invoke-CheckedCommand python @((Join-Path $Tools 'test_launch_wrappers.py'),(Join-Path $Batch 'native_launch_wrappers.cuh'))
Invoke-CheckedCommand python @((Join-Path $Tools 'test_neural_wrappers.py'),(Join-Path $Batch 'neural_wrappers.cuh'))
$Fixture = Join-Path $Run 'fixture.bin'
Invoke-CheckedCommand python @((Join-Path $Tools 'test_g15_cert.py'),'--root',$Root,'--fixture',$Fixture)
Invoke-CheckedCommand python @((Join-Path $Tools 'extract_test_reference.py'),'--root',$Root,'--output',(Join-Path $Run 'reference_kernels.cuh'))
foreach ($Test in @('test_g15_cert','test_neural_production','test_packed_gpu')) {
    $Exe = Join-Path $Run ($Test + '.exe')
    Invoke-CheckedCommand nvcc @('-std=c++17','-arch=sm_75','-I',$Root,'-I',$Run,(Join-Path $Tools ($Test + '.cu')),'-lcuda','-o',$Exe)
}
Invoke-CheckedCommand (Join-Path $Run 'test_g15_cert.exe') @((Join-Path $Batch 'g15.ptx'),$G15,$Fixture)
Invoke-CheckedCommand (Join-Path $Run 'test_neural_production.exe') @((Join-Path $Batch 'b15b.ptx'),(Join-Path $Batch 'address.ptx'),$B15,$Address,$Fixture)
Invoke-CheckedCommand (Join-Path $Run 'test_packed_gpu.exe') @((Join-Path $Batch 'packed.ptx'))
Write-Host "Production native PTX qualification passed. Results: $Run"
