param([string]$Build = "$PSScriptRoot\build-windows")
$ErrorActionPreference = "Stop"
$Target = Join-Path $PSScriptRoot "vendor_v060\ptx6\target"
New-Item -ItemType Directory -Force $Build | Out-Null
$Build = (Resolve-Path $Build).Path
$Sources = @("emit.c", "b3\ast.c", "b3\semantic.c", "b3\ssa.c", "b3\alias.c", "b3\wire.c") |
    ForEach-Object { Join-Path $Target $_ }
Push-Location $Build
try {
    & cl.exe /nologo /O2 /std:c17 /TC "/I$Target" $Sources "/Fe:neurocc-ptx.exe"
    if ($LASTEXITCODE -ne 0) { throw "cl.exe failed with exit $LASTEXITCODE" }
} finally { Pop-Location }
