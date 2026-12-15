$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$selfhost = Join-Path $repo 'selfhost'
$entries = @()

foreach ($file in Get-ChildItem $selfhost -Recurse -File | Where-Object Name -ne 'path-mapping.json') {
  $rel = $file.FullName.Substring($selfhost.Length + 1).Replace('\','/')
  $old = $null
  $new = "selfhost/$rel"
  if ($rel -match '^compiler/shared/(literal_n13|parity_c17)/(.*)$') {
    $old = "selfhost/r20_native/$($Matches[1])/$($Matches[2])"
  } elseif ($rel -match '^(?:compiler/[^/]+(?:/[^/]+)?|runtime/[^/]+|legacy/e17_history)/((?:native_[^/]+))/(.*)$') {
    $old = "selfhost/r20_native/$($Matches[1])/$($Matches[2])"
  } elseif ($rel -match '^assets/ptx_cubin/(native_[^/]+)/(.*)$') {
    $old = "selfhost/r20_native/$($Matches[1])/ptx/$($Matches[2])"
  } elseif ($rel -match '^assets/(weights|transformation_banks|manifests)/(native_[^/]+)/(.*)$') {
    $inside = $Matches[3]
    if ($inside.StartsWith('assets/')) { $oldInside = $inside } else { $oldInside = $inside }
    $old = "selfhost/r20_native/$($Matches[2])/$oldInside"
  }
  if (-not $old) { continue }
  $kind = if ($rel.StartsWith('assets/')) { 'asset' } elseif ($rel.StartsWith('legacy/')) { 'legacy' } elseif ($rel.StartsWith('compiler/shared/')) { 'shared' } else { 'production' }
  $entries += [ordered]@{ old_path = $old; new_path = $new; kind = $kind; size = $file.Length; sha256 = (Get-FileHash $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() }
}
$entries += [ordered]@{ old_path = 'selfhost/r20_native/native_e17az/CMakeLists.txt'; new_path = 'selfhost/CMakeLists.txt'; kind = 'configuration'; size = 0; sha256 = '' }

[ordered]@{
  schema = 1
  generated = (Get-Date).ToUniversalTime().ToString('o')
  source_root = 'selfhost/r20_native'
  destination_root = 'selfhost'
  files = $entries
} | ConvertTo-Json -Depth 6 | Set-Content -Encoding UTF8 (Join-Path $selfhost 'path-mapping.json')
Write-Host "Refreshed $($entries.Count) path mappings"
