param(
  [switch]$SkipBuild,
  [ValidateSet("release", "debug")]
  [string]$Preset = "release",
  [string]$IdaDirectory = "D:\IDA Professional 9.5"
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path

if (-not $SkipBuild) {
  & (Join-Path $PSScriptRoot "build.ps1") -Preset $Preset
}

$dll = Join-Path $root "build\$Preset\bin\ida_i18n.dll"
if (-not (Test-Path -LiteralPath $dll)) {
  throw "Built plugin not found: $dll"
}
$legacy = Join-Path $IdaDirectory "plugins\ida_pro_zh_cn.dll"
if ([IO.File]::Exists($legacy)) {
  [IO.File]::Delete($legacy)
}
Copy-Item -LiteralPath $dll -Destination (Join-Path $IdaDirectory "plugins\ida_i18n.dll") -Force

$run = Join-Path $root "build\verify"
New-Item -ItemType Directory -Force -Path $run | Out-Null
$target = Join-Path $run "test_target.dll"
if (-not (Test-Path -LiteralPath $target)) {
  Copy-Item -LiteralPath (Join-Path $IdaDirectory "plugins\nextfix.dll") -Destination $target
}
foreach ($name in @(
  "config.ini", "debug.log", "debug.log.missing.tsv", "debug.log.qss", "dump.tsv", "result.txt",
  "dump_initial.tsv", "dump_en.tsv", "dump_zh2.tsv"
)) {
  $path = Join-Path $run $name
  if ([IO.File]::Exists($path)) {
    [IO.File]::Delete($path)
  }
}

$env:IDAI18N_DEBUG = Join-Path $run "debug.log"
$env:IDAI18N_DUMP = Join-Path $run "dump.tsv"
$env:IDAI18N_CONFIG = Join-Path $run "config.ini"
$env:IDAI18N_TEST_RESULT = Join-Path $run "result.txt"
if (Test-Path Env:IDAI18N_UNBATCH) {
  Remove-Item Env:IDAI18N_UNBATCH
}

$script = Join-Path $PSScriptRoot "ida_verify.py"
$arguments = "-A -c -S`"$script`" `"$target`""
$process = Start-Process -FilePath (Join-Path $IdaDirectory "ida.exe") `
  -ArgumentList $arguments -WorkingDirectory $run -WindowStyle Hidden -PassThru
if (-not $process.WaitForExit(90000)) {
  $process.Kill()
  throw "IDA verification timed out"
}

$resultPath = Join-Path $run "result.txt"
if (-not (Test-Path -LiteralPath $resultPath)) {
  Write-Host "IDA exit code: $($process.ExitCode)"
  Get-Content -LiteralPath (Join-Path $run "debug.log") -ErrorAction SilentlyContinue
  throw "Verification result file was not produced"
}

$result = Get-Content -LiteralPath $resultPath -Raw
Write-Host $result
if ($result -notmatch "(?m)^status=PASS\r?$") {
  throw "Plugin verification failed"
}

