$ErrorActionPreference = 'Stop'

# Capability audit only: compare the recorded Python NeuroCompiler result with
# native neurocc on the exact same cached preprocessed inputs. No LLVM/GCC
# compilation is performed here.
$root = Split-Path -Parent $PSScriptRoot
$pythonRun = 'C:\GitHub\neuro-compiler-integrated\runs\lua_20261209_151645'
$pythonSummary = Join-Path $pythonRun 'summary.json'
$native = Join-Path $root 'build\neurocc.exe'
$out = Join-Path $root 'runs\python_native_capability_audit_20261217\lua'
New-Item -ItemType Directory -Force $out | Out-Null

function Invoke-Native([string]$inputPath, [string]$objectPath, [int]$timeoutSec = 15) {
  $si = [Diagnostics.ProcessStartInfo]::new()
  $si.FileName = $native
  $si.WorkingDirectory = Join-Path $root 'selfhost'
  $si.UseShellExecute = $false
  $si.CreateNoWindow = $true
  $si.RedirectStandardOutput = $true
  $si.RedirectStandardError = $true
  $si.Arguments = '-c "' + $inputPath + '" -o "' + $objectPath + '"'
  $p = [Diagnostics.Process]::new()
  $p.StartInfo = $si
  $sw = [Diagnostics.Stopwatch]::StartNew()
  [void]$p.Start()
  if (-not $p.WaitForExit($timeoutSec * 1000)) {
    try { $p.Kill() } catch {}
    $sw.Stop()
    return [pscustomobject]@{ Exit = -999; Seconds = [math]::Round($sw.Elapsed.TotalSeconds, 3); Output = 'TIMEOUT' }
  }
  $sw.Stop()
  $text = ($p.StandardOutput.ReadToEnd() + $p.StandardError.ReadToEnd()).Trim()
  [pscustomobject]@{ Exit = $p.ExitCode; Seconds = [math]::Round($sw.Elapsed.TotalSeconds, 3); Output = $text }
}

$j = Get-Content -Raw $pythonSummary | ConvertFrom-Json
$rows = @()
foreach ($u in $j.units) {
  $folder = Join-Path $pythonRun $u.name.Replace('.c', '')
  $inputPath = Join-Path $folder 'input.i'
  $object = Join-Path $out ($u.name.Replace('.c', '') + '.obj')
  $py = $u.results.integrated
  if (-not (Test-Path -LiteralPath $inputPath)) {
    $rows += [pscustomobject]@{ Source=$u.name; PythonPassed=[bool]$py.passed; PythonStage=$py.stage; NativePassed=$false; NativeExit=-998; NativeSeconds=0; NativeObjectBytes=0; NativeError='missing cached input.i' }
    continue
  }
  if (Test-Path -LiteralPath $object) { Remove-Item -LiteralPath $object -Force }
  $r = Invoke-Native $inputPath $object
  $ok = ($r.Exit -eq 0 -and (Test-Path -LiteralPath $object))
  $rows += [pscustomobject]@{
    Source=$u.name
    PythonPassed=[bool]$py.passed
    PythonStage=$py.stage
    NativePassed=$ok
    NativeExit=$r.Exit
    NativeSeconds=$r.Seconds
    NativeObjectBytes=if($ok){(Get-Item -LiteralPath $object).Length}else{0}
    NativeError=if($ok){''}else{$r.Output}
  }
}

$report = [ordered]@{
  PythonRun = $pythonRun
  NativeCompiler = $native
  InputContract = 'same cached input.i files produced by the Python benchmark'
  Excluded = @('LLVM', 'GCC')
  Rows = $rows
  Totals = [ordered]@{
    Files = $rows.Count
    PythonPassed = ($rows | Where-Object PythonPassed).Count
    NativePassed = ($rows | Where-Object NativePassed).Count
    BothPassed = ($rows | Where-Object { $_.PythonPassed -and $_.NativePassed }).Count
    PythonOnly = ($rows | Where-Object { $_.PythonPassed -and -not $_.NativePassed }).Count
    NativeOnly = ($rows | Where-Object { -not $_.PythonPassed -and $_.NativePassed }).Count
    Neither = ($rows | Where-Object { -not $_.PythonPassed -and -not $_.NativePassed }).Count
  }
}
$report | ConvertTo-Json -Depth 8 | Set-Content -Encoding UTF8 (Join-Path $out 'summary.json')
$rows | Select-Object Source,PythonPassed,NativePassed,NativeExit,NativeObjectBytes,NativeError | Format-Table -AutoSize
$report.Totals | ConvertTo-Json
