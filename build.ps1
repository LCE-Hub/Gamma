param(
  [switch]$ExportsOnly,
  [switch]$SkipExports,
  [switch]$SkipGamma,
  [switch]$RebuildGame,
  [string]$GameTarget = "Minecraft.Client",
  [string]$Config = "Release",
  [string]$GameSource = "",
  [string]$GameBuild = "",
  [string]$BuildDir = "",
  [string]$OutputDir = "",
  [string]$CMake = "cmake",
  [string]$CMakeGenerator = "",
  [string]$Toolchain = "",
  [string]$Nm = "",
  [string]$Ar = "",
  [string]$Cxx = "",
  [switch]$Help
)

$ErrorActionPreference = "Stop"
function Show-Usage {
  @"
Usage: build.ps1 [options]

Options:
  -ExportsOnly          Generate Minecraft.Client.Exports.h only
  -SkipExports          Skip exports header generation
  -SkipGamma            Skip building Gamma/mods
  -RebuildGame          Rebuild the game target after generating exports
  -GameTarget NAME      Game target to rebuild (default: Minecraft.Client)
  -Config NAME          Build config for game rebuild (default: Release)
  -GameSource PATH      Game source root (default: repo root)
  -GameBuild PATH       Game build dir (default: build\windows64-clang)
  -BuildDir PATH        Gamma build dir (default: Gamma\build)
  -OutputDir PATH       Output dir for Gamma DLL/mods (default: GameBuild\Minecraft.Client)
  -CMake PATH           cmake executable
  -CMakeGenerator NAME  CMake generator
  -Toolchain PATH       CMake toolchain file
  -Nm PATH              llvm-nm executable
  -Ar PATH              llvm-ar executable
  -Cxx PATH             C++ compiler for ExportGameSymbols tool
  -Help                 Show this help
"@
}

if ($Help) {
  Show-Usage
  exit 0
}

$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$Repo = Split-Path -Parent $Root
if ([string]::IsNullOrEmpty($GameSource)) { $GameSource = $Repo }
if ([string]::IsNullOrEmpty($GameBuild)) { $GameBuild = Join-Path $Repo "build\windows64-clang" }
if ([string]::IsNullOrEmpty($BuildDir)) { $BuildDir = Join-Path $Root "build" }
if ([string]::IsNullOrEmpty($OutputDir)) { $OutputDir = Join-Path $GameBuild "Minecraft.Client" }
function Resolve-Tool($Name, $Value, $Candidates) {
  if (-not [string]::IsNullOrEmpty($Value)) { return $Value }
  $cmd = Get-Command $Name -ErrorAction SilentlyContinue
  if ($cmd) { return $cmd.Source }
  foreach ($Candidate in $Candidates) {
    if (Test-Path $Candidate) { return $Candidate }
  }
  return $Name
}

$Nm = Resolve-Tool "llvm-nm" $Nm @(
  "C:\Program Files\LLVM\bin\llvm-nm.exe",
  "C:\Program Files (x86)\LLVM\bin\llvm-nm.exe"
)
$Ar = Resolve-Tool "llvm-ar" $Ar @(
  "C:\Program Files\LLVM\bin\llvm-ar.exe",
  "C:\Program Files (x86)\LLVM\bin\llvm-ar.exe"
)
if ([string]::IsNullOrEmpty($Cxx)) {
  $clang = Get-Command clang++ -ErrorAction SilentlyContinue
  if ($clang) { $Cxx = $clang.Source }
  else {
    $cl = Get-Command cl -ErrorAction SilentlyContinue
    if ($cl) { $Cxx = $cl.Source }
    else { $Cxx = "clang++" }
  }
}

$ExportsHeader = Join-Path $GameSource "Minecraft.Client\Minecraft.Client.Exports.h"
New-Item -ItemType Directory -Force -Path (Join-Path $BuildDir "Tools") | Out-Null
if (-not $SkipExports) {
  $Inputs = @()
  $ClientObjDirs = @(
    (Join-Path $GameBuild "Minecraft.Client\CMakeFiles\Minecraft.Client.dir"),
    (Join-Path $GameBuild "Minecraft.Client\Minecraft.Client.dir")
  )
  foreach ($Dir in $ClientObjDirs) {
    if (Test-Path $Dir) { $Inputs += $Dir; break }
  }
  $WorldLibs = @(
    (Join-Path $GameBuild "Minecraft.World\Minecraft.World.lib"),
    (Join-Path $GameBuild "Minecraft.World\Release\Minecraft.World.lib"),
    (Join-Path $GameBuild "Minecraft.World\Debug\Minecraft.World.lib")
  )
  foreach ($Lib in $WorldLibs) {
    if (Test-Path $Lib) { $Inputs += $Lib; break }
  }
  foreach ($Name in @("4J_Input.lib", "4J_Storage.lib", "4J_Render_PC.lib")) {
    $Lib = Join-Path $GameSource "Minecraft.Client\Windows64\4JLibs\libs\$Name"
    if (Test-Path $Lib) { $Inputs += $Lib }
  }
  $Iggy = Join-Path $GameSource "Minecraft.Client\Windows64\Iggy\lib\iggy_w64.lib"
  if (Test-Path $Iggy) { $Inputs += $Iggy }
  $Missing = $false
  foreach ($Input in $Inputs) {
    if (-not (Test-Path $Input)) { $Missing = $true; break }
  }

  if ($Missing) {
    if (-not (Test-Path $ExportsHeader)) {
      New-Item -ItemType Directory -Force -Path (Split-Path -Parent $ExportsHeader) | Out-Null
      Set-Content -Path $ExportsHeader -Value "#pragma once`r`n" -NoNewline
      Write-Host "Gamma: created empty exports header at $ExportsHeader"
      Write-Host "Gamma: build the game once, then rerun .\Gamma\build.ps1"
      exit 0
    }
    Write-Warning "Gamma: missing game build inputs; skipping exports generation"
  } else {
    $ToolExe = Join-Path $BuildDir "Tools\ExportGameSymbols.exe"
    $ToolSrc = Join-Path $Root "Tools\ExportGameSymbols.cpp"
    if ($Cxx.ToLower().EndsWith("cl.exe") -or $Cxx.ToLower() -eq "cl") {
      & $Cxx /nologo /std:c++17 /EHsc /O2 /Fe:$ToolExe $ToolSrc
    } else {
      & $Cxx -std=c++17 -O2 -o $ToolExe $ToolSrc
    }
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    & $ToolExe --nm $Nm --ar $Ar --out $ExportsHeader @Inputs
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    if ($RebuildGame) {
      & $CMake --build $GameBuild --target $GameTarget --config $Config
      if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
  }
}

if (-not $SkipGamma -and -not $ExportsOnly) {
  $ConfigureArgs = @("-S", $Root, "-B", $BuildDir, "-DGAME_SOURCE_DIR=$GameSource", "-DGAMMA_OUTPUT_DIR=$OutputDir")
  if (-not [string]::IsNullOrEmpty($CMakeGenerator)) {
    $ConfigureArgs = @("-S", $Root, "-B", $BuildDir, "-G", $CMakeGenerator, "-DGAME_SOURCE_DIR=$GameSource", "-DGAMMA_OUTPUT_DIR=$OutputDir")
  }
  if (-not [string]::IsNullOrEmpty($Toolchain)) {
    $ConfigureArgs += "-DCMAKE_TOOLCHAIN_FILE=$Toolchain"
  }
  & $CMake @ConfigureArgs
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
  & $CMake --build $BuildDir --config Release
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
