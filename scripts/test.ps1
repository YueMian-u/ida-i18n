param(
  [ValidateSet("release", "debug")]
  [string]$Preset = "release"
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$python = if ($env:PYTHON) { $env:PYTHON } else { "python" }

& $python (Join-Path $root "tools\check_catalog.py") (Join-Path $root "data\zh_CN.tsv")
if ($LASTEXITCODE -ne 0) {
  throw "Catalog validation failed"
}

$testExe = Join-Path $root "build\$Preset\bin\ida_i18n_tests.exe"
if (-not (Test-Path -LiteralPath $testExe)) {
  throw "Test executable not found: $testExe. Run scripts\build.ps1 first."
}

Push-Location $root
try {
  & ctest --preset $Preset
  if ($LASTEXITCODE -ne 0) {
    throw "Unit tests failed"
  }
} finally {
  Pop-Location
}

