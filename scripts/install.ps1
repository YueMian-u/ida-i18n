param(
  [string]$IdaDirectory = "D:\IDA Professional 9.5",
  [ValidateSet("release", "debug")]
  [string]$Preset = "release",
  [switch]$Build,
  [switch]$Uninstall
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$plugins = Join-Path $IdaDirectory "plugins"
$destination = Join-Path $plugins "ida_i18n.dll"
$legacy = Join-Path $plugins "ida_pro_zh_cn.dll"

if ($Uninstall) {
  if ([IO.File]::Exists($destination)) {
    [IO.File]::Delete($destination)
    Write-Host "Removed $destination"
  } else {
    Write-Host "Plugin is not installed: $destination"
  }
  if ([IO.File]::Exists($legacy)) {
    [IO.File]::Delete($legacy)
    Write-Host "Removed legacy plugin: $legacy"
  }
  exit 0
}

$source = Join-Path $root "build\$Preset\bin\ida_i18n.dll"
if ($Build -or -not (Test-Path -LiteralPath $source)) {
  & (Join-Path $PSScriptRoot "build.ps1") -Preset $Preset
}
if (-not (Test-Path -LiteralPath $source)) {
  throw "Built plugin not found: $source"
}
if (-not (Test-Path -LiteralPath $plugins)) {
  throw "IDA plugins directory not found: $plugins"
}

if ([IO.File]::Exists($destination)) {
  $backup = "$destination.bak"
  [IO.File]::Copy($destination, $backup, $true)
  Write-Host "Backed up previous plugin to $backup"
}
Copy-Item -LiteralPath $source -Destination $destination -Force
if ([IO.File]::Exists($legacy)) {
  [IO.File]::Delete($legacy)
  Write-Host "Removed legacy plugin: $legacy"
}

$sourceHash = (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash
$destHash = (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
if ($sourceHash -ne $destHash) {
  throw "Installed plugin hash mismatch"
}
Write-Host "Installed $destination"
Write-Host "SHA256 $destHash"

