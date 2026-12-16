param(
  [string]$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
)

$ErrorActionPreference = 'Stop'
$Selfhost = Join-Path $Repo 'selfhost'
$OldRoot = Join-Path $Selfhost 'r20_native'
$LegacyRoot = Join-Path $Selfhost 'legacy\e17_history'
$Map = [ordered]@{}

function Category([string]$Module) {
  switch -Regex ($Module) {
    '^native_e3$|^native_e5b$' { return 'compiler\frontend' }
    '^native_e2$|^native_e17ax$' { return 'compiler\backend\x86_64' }
    '^native_e17ba$|^native_e17bf$|^native_e17bg$|^native_e17bh$|^native_e17bi$|^native_e17bk$' { return 'compiler\backend\coff_pe' }
    '^native_e7$|^native_e8$|^native_e9$|^native_e17bq$|^native_e17br$|^native_e17bs$|^native_e17bt$|^native_e17bu$|^native_e17bv$' { return 'compiler\optimizer' }
    '^native_k5_recovery$|^native_production$' { return 'runtime\gpu' }
    '^native_e17aw$' { return 'compiler\cli' }
    '^native_e17az$' { return 'compiler\cli' }
    default { return 'compiler\middleend' }
  }
}

function IsAsset([System.IO.FileInfo]$File) {
  return $File.Extension.ToLowerInvariant() -in @('.ptx','.cubin','.f32','.f4','.i64','.i8','.u8','.bin','.json','.txt') -and
    ($File.FullName -match '\\(assets|ptx)\\' -or $File.Extension.ToLowerInvariant() -in @('.cubin','.bin','.f32','.f4','.i64','.i8','.u8','.json'))
}

function AssetTarget([string]$Module, [string]$Relative, [string]$Extension) {
  $ext = $Extension.ToLowerInvariant()
  if ($ext -in @('.ptx','.cubin')) { $kind = 'ptx_cubin' }
  elseif ($ext -in @('.f32','.f4')) { $kind = 'weights' }
  elseif ($ext -in @('.i64','.i8','.u8','.bin')) { $kind = 'transformation_banks' }
  else { $kind = 'manifests' }
  return "assets\$kind\$Module\$Relative"
}

if (-not (Test-Path $OldRoot)) { throw "Missing source root: $OldRoot" }
$cmake = Get-Content -Raw (Join-Path $OldRoot 'native_e17az\CMakeLists.txt')
$Active = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($m in [regex]::Matches($cmake, 'native_[a-z0-9_]+')) { [void]$Active.Add($m.Value) }
[void]$Active.Add('native_e17az')
[void]$Active.Add('native_k5_recovery')

$Files = Get-ChildItem $OldRoot -Recurse -File
foreach ($f in $Files) {
  $rel = $f.FullName.Substring($OldRoot.Length + 1).Replace('\','/')
  $parts = $rel.Split('/', 2)
  $module = $parts[0]
  $inside = if ($parts.Count -eq 2) { $parts[1] } else { $f.Name }
  if ($module -eq 'literal_n13') {
    $new = "compiler/shared/literal_n13/$inside"
    $kind = 'shared'
  } elseif ($module -eq 'parity_c17') {
    $new = "compiler/shared/parity_c17/$inside"
    $kind = 'shared'
  } elseif (IsAsset $f) {
    $new = AssetTarget $module $inside $f.Extension
    $kind = 'asset'
  } elseif ($Active.Contains($module)) {
    $new = "$(Category $module)/$module/$inside"
    $kind = 'production'
  } else {
    $new = "legacy/e17_history/$module/$inside"
    $kind = 'legacy'
  }
  $sha = (Get-FileHash $f.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
  $Map[$rel] = [ordered]@{ old_path = "selfhost/r20_native/$rel"; new_path = "selfhost/$new"; kind = $kind; size = $f.Length; sha256 = $sha }
}

$mapByOld = @{}
foreach ($entry in $Map.Values) { $mapByOld[$entry.old_path.Substring('selfhost/r20_native/'.Length)] = $entry.new_path.Substring('selfhost/'.Length) }

# Rewrite path-bearing text before moving files. Include directives get project-root
# paths; ordinary asset/manifest/CMake references get their mapped relative path.
$TextExt = @('.c','.h','.cu','.s','.inc','.cmake','.txt','.json')
foreach ($f in $Files | Where-Object { $TextExt -contains $_.Extension.ToLowerInvariant() }) {
  $text = [IO.File]::ReadAllText($f.FullName)
  foreach ($old in ($mapByOld.Keys | Sort-Object Length -Descending)) {
    $new = $mapByOld[$old]
    $oldSlash = $old.Replace('/','\\')
    $newSlash = $new.Replace('/','\\')
    $text = $text.Replace("#include `"../$old`"", "#include `"$new`"")
    $text = $text.Replace("#include `"../$oldSlash`"", "#include `"$newSlash`"")
    $text = $text.Replace($old, $new)
    $text = $text.Replace($oldSlash, $newSlash)
  }
  [IO.File]::WriteAllText($f.FullName, $text, [Text.UTF8Encoding]::new($false))
}

# Move every file, retaining bytes; source and historical modules are separated by
# ownership while all runtime assets have one stable root.
foreach ($entry in $Map.Values) {
  $src = Join-Path $Repo ($entry.old_path.Replace('/','\'))
  $dst = Join-Path $Repo ($entry.new_path.Replace('/','\'))
  $dir = Split-Path $dst -Parent
  New-Item -ItemType Directory -Force $dir | Out-Null
  if (Test-Path $dst) { throw "Target already exists: $dst" }
  Move-Item -LiteralPath $src -Destination $dst
}

$oldCmake = Join-Path $Selfhost 'compiler\cli\native_e17az\CMakeLists.txt'
if (Test-Path $oldCmake) { Move-Item $oldCmake (Join-Path $Selfhost 'CMakeLists.txt') }
$rootCmake = Join-Path $Selfhost 'CMakeLists.txt'
$cmakeText = Get-Content -Raw $rootCmake
$cmakeText = $cmakeText.Replace('get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)', 'set(ROOT "${CMAKE_CURRENT_SOURCE_DIR}")')
$cmakeText = $cmakeText.Replace('add_executable(neurocc-verify-extensions verify_extensions.c', 'add_executable(neurocc-verify-extensions "${ROOT}/compiler/cli/extension_manifest_verify_extensions/verify_extensions.c"')
$cmakeText = $cmakeText.Replace('set(RUNTIME_SOURCES', 'include_directories("${ROOT}" "${ROOT}/legacy/e17_history")\nset(RUNTIME_SOURCES')
[IO.File]::WriteAllText($rootCmake, $cmakeText, [Text.UTF8Encoding]::new($false))

$ledger = [ordered]@{
  schema = 1
  generated = (Get-Date).ToUniversalTime().ToString('o')
  source_root = 'selfhost/r20_native'
  destination_root = 'selfhost'
  files = @($Map.Values)
}
$ledger | ConvertTo-Json -Depth 6 | Set-Content -Encoding UTF8 (Join-Path $Selfhost 'path-mapping.json')
Write-Host "Migrated $($Map.Count) files. Ledger: selfhost/path-mapping.json"
