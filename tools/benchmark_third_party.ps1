$ErrorActionPreference = 'Stop'
$root = 'C:\GitHub\neuro-compiler'
$lua = 'C:\GitHub\neuro-compiler-integrated\third_party\lua-5.4.7\src'
$out = Join-Path $root 'runs\third_party_native_bench_20261217\lua_small'
New-Item -ItemType Directory -Force $out | Out-Null
$clang = (Get-Command clang.exe).Source
$native = Join-Path $root 'build\neurocc.exe'

function Invoke-Timed([string]$File, [string[]]$Arguments, [string]$Cwd, [int]$TimeoutSec = 90) {
  $si = [Diagnostics.ProcessStartInfo]::new()
  $si.FileName = $File; $si.WorkingDirectory = $Cwd; $si.UseShellExecute = $false
  $si.CreateNoWindow = $true; $si.RedirectStandardOutput = $true; $si.RedirectStandardError = $true
  foreach ($a in $Arguments) { [void]$si.ArgumentList.Add($a) }
  $p = [Diagnostics.Process]::new(); $p.StartInfo = $si
  $sw = [Diagnostics.Stopwatch]::StartNew(); [void]$p.Start()
  if (-not $p.WaitForExit($TimeoutSec * 1000)) {
    try { $p.Kill() } catch {}
    $sw.Stop(); return [pscustomobject]@{ Exit = -999; Seconds = [math]::Round($sw.Elapsed.TotalSeconds, 3); Err = 'TIMEOUT' }
  }
  $sw.Stop(); $o = $p.StandardOutput.ReadToEnd(); $e = $p.StandardError.ReadToEnd()
  [pscustomobject]@{ Exit = $p.ExitCode; Seconds = [math]::Round($sw.Elapsed.TotalSeconds, 3); Out = $o; Err = $e }
}

$rows = @()
foreach ($name in 'lctype', 'lopcodes', 'linit', 'lzio') {
  $src = Join-Path $lua ($name + '.c'); $i = Join-Path $out ($name + '.i')
  $lo = Join-Path $out ($name + '_llvm.obj'); $no = Join-Path $out ($name + '_native.obj')
  $pp = Invoke-Timed $clang @('--target=x86_64-pc-windows-msvc', '-std=c17', '-I', $lua, '-E', '-P', $src, '-o', $i) $root
  $llvm = @(); $nat = @()
  if ($pp.Exit -eq 0) {
    1..2 | ForEach-Object { $llvm += Invoke-Timed $clang @('-O2', '-c', $i, '-o', $lo) $root }
    1..2 | ForEach-Object {
      if (Test-Path $no) { Remove-Item -LiteralPath $no -Force }
      $nat += Invoke-Timed $native @('-c', $i, '-o', $no) (Join-Path $root 'selfhost')
    }
  }
  $rows += [pscustomobject]@{
    Case = $name; PreprocessExit = $pp.Exit; PreprocessSeconds = $pp.Seconds
    PreprocessedBytes = if (Test-Path $i) { (Get-Item $i).Length } else { 0 }
    LLVMExit = ($llvm | ForEach-Object Exit) -join ','; LLVMSeconds = ($llvm | ForEach-Object Seconds) -join ','
    LLVMObjectBytes = if (Test-Path $lo) { (Get-Item $lo).Length } else { 0 }
    NativeExit = ($nat | ForEach-Object Exit) -join ','; NativeSeconds = ($nat | ForEach-Object Seconds) -join ','
    NativeObjectBytes = if (Test-Path $no) { (Get-Item $no).Length } else { 0 }
    NativeError = ($nat | Where-Object { $_.Exit -ne 0 } | Select-Object -First 1 -ExpandProperty Err)
  }
}
$rows | Format-Table -AutoSize
$rows | ConvertTo-Json -Depth 3 | Set-Content (Join-Path $out 'summary.json')

$xx = 'C:\GitHub\neuro-compiler-integrated\n10_research\xxhash'
$xxout = Join-Path $root 'runs\third_party_native_bench_20261217\xxhash'
New-Item -ItemType Directory -Force $xxout | Out-Null
$xxrows = @()
foreach ($case in @(
  [pscustomobject]@{ Name = 'probe'; Source = (Join-Path $xx 'probe.c'); Include = $xx; Extra = @('-U_WIN32') },
  [pscustomobject]@{ Name = 'recovered_input'; Source = 'C:\GitHub\neuro-compiler-integrated\compatibility_recovery\cases\xxhash\input.c'; Include = $xx; Extra = @() }
)) {
  $i = Join-Path $xxout ($case.Name + '.i'); $lo = Join-Path $xxout ($case.Name + '_llvm.obj')
  $no = Join-Path $xxout ($case.Name + '_native.obj')
  $ppargs = @('--target=x86_64-pc-windows-msvc', '-std=c17') + $case.Extra + @('-I', $case.Include, '-E', '-P', $case.Source, '-o', $i)
  $pp = Invoke-Timed $clang $ppargs $root
  $llvm = @(); $nat = @()
  if ($pp.Exit -eq 0) {
    1..2 | ForEach-Object { $llvm += Invoke-Timed $clang @('-O2', '-c', $i, '-o', $lo) $root }
    1..2 | ForEach-Object {
      if (Test-Path $no) { Remove-Item -LiteralPath $no -Force }
      $nat += Invoke-Timed $native @('-c', $i, '-o', $no) (Join-Path $root 'selfhost')
    }
  }
  $xxrows += [pscustomobject]@{
    Case = $case.Name; PreprocessExit = $pp.Exit; PreprocessSeconds = $pp.Seconds
    PreprocessedBytes = if (Test-Path $i) { (Get-Item $i).Length } else { 0 }
    LLVMExit = ($llvm | ForEach-Object Exit) -join ','; LLVMSeconds = ($llvm | ForEach-Object Seconds) -join ','
    LLVMObjectBytes = if (Test-Path $lo) { (Get-Item $lo).Length } else { 0 }
    NativeExit = ($nat | ForEach-Object Exit) -join ','; NativeSeconds = ($nat | ForEach-Object Seconds) -join ','
    NativeObjectBytes = if (Test-Path $no) { (Get-Item $no).Length } else { 0 }
    NativeError = ($nat | Where-Object { $_.Exit -ne 0 } | Select-Object -First 1 -ExpandProperty Err)
  }
}
$xxrows | Format-Table -AutoSize
$xxrows | ConvertTo-Json -Depth 3 | Set-Content (Join-Path $xxout 'summary.json')
