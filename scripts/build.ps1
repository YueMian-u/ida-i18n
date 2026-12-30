param(
  [ValidateSet("release", "debug")]
  [string]$Preset = "release",
  [switch]$Clean,
  [switch]$Install
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$buildDir = Join-Path $root "build\$Preset"

if ($Clean -and (Test-Path -LiteralPath $buildDir)) {
  $resolved = (Resolve-Path -LiteralPath $buildDir).Path
  if (-not $resolved.StartsWith($root + "\", [StringComparison]::OrdinalIgnoreCase)) {
    throw "Unsafe build directory: $resolved"
  }
  Get-ChildItem -LiteralPath $resolved -Recurse -Force -File -ErrorAction SilentlyContinue |
    ForEach-Object { $_.Attributes = [IO.FileAttributes]::Normal }
  [IO.Directory]::Delete($resolved, $true)
}

function Find-VcVars64 {
  $candidates = @()
  if ($env:VCVARS64) {
    $candidates += $env:VCVARS64
  }
  $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
  if (Test-Path -LiteralPath $vswhere) {
    $paths = & $vswhere -latest -prerelease -products * -property installationPath 2>$null
    foreach ($path in $paths) {
      $candidates += (Join-Path $path.Trim() "VC\Auxiliary\Build\vcvars64.bat")
    }
  }
  $candidates += @(
    "F:\Visual Studio 2026\Insiders\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
  )
  foreach ($candidate in $candidates) {
    if ($candidate -and (Test-Path -LiteralPath $candidate)) {
      return $candidate
    }
  }
  throw "Visual Studio vcvars64.bat was not found."
}

$vcvars = Find-VcVars64
$bat = Join-Path $env:TEMP ("idai18n-build-" + [guid]::NewGuid().ToString("N") + ".bat")
$lines = @(
  "@echo off",
  "call `"$vcvars`" >nul",
  "if errorlevel 1 exit /b 1",
  "cd /d `"$root`"",
  "cmake --preset $Preset",
  "if errorlevel 1 exit /b 1",
  "cmake --build --preset $Preset",
  "exit /b %errorlevel%"
)
Set-Content -LiteralPath $bat -Value $lines -Encoding Ascii
try {
  & cmd.exe /d /c "`"$bat`""
  if ($LASTEXITCODE -ne 0) {
    throw "Build failed with exit code $LASTEXITCODE"
  }
} finally {
  if ([IO.File]::Exists($bat)) {
    [IO.File]::Delete($bat)
  }
}

if ($Install) {
  & (Join-Path $PSScriptRoot "install.ps1") -Preset $Preset
}

