# build-setup.ps1
# Windows x64 – one-time environment bootstrap.
# Run from the project root in an elevated (or plain user) PowerShell session.
#
#   .\build-setup.ps1
#   .\build-setup.ps1 -JuceVersion 8.0.12
#
[CmdletBinding()]
param(
    [string] $JuceVersion = "8.0.12"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

Write-Host ""
Write-Host "===================================="
Write-Host "  Sølv Wavetable – Windows Setup"
Write-Host "===================================="
Write-Host "Script directory : $ScriptDir"
Write-Host "JUCE version     : $JuceVersion"
Write-Host ""

# ── Prerequisite checks ────────────────────────────────────────────────────────
function Require-Command {
    param([string]$Name, [string]$InstallHint)
    if (-not (Get-Command $Name -ErrorAction SilentlyContinue)) {
        Write-Error "Required tool '$Name' not found. $InstallHint"
    }
}

Require-Command "cmake"   "Install from https://cmake.org/download/ or: winget install Kitware.CMake"
Require-Command "git"     "Install from https://git-scm.com/ or: winget install Git.Git"

# Verify Visual Studio / MSVC is available
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    $vsInstall = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null
    if ($vsInstall) {
        Write-Host "Visual Studio found : $vsInstall"
    } else {
        Write-Warning "Visual Studio with MSVC (C++ workload) not found. Install 'Desktop development with C++' from the VS Installer."
    }
} else {
    Write-Warning "vswhere not found – cannot verify Visual Studio installation."
}

# ── JUCE submodule ─────────────────────────────────────────────────────────────
$JuceDest = Join-Path $ScriptDir "Source\JUCE"

if (Test-Path (Join-Path $JuceDest "CMakeLists.txt")) {
    Write-Host "JUCE submodule already present at: $JuceDest"
} else {
    Write-Host "Cloning JUCE $JuceVersion → $JuceDest ..."
    & git -C $ScriptDir submodule add --quiet --branch $JuceVersion `
        https://github.com/juce-framework/JUCE.git Source/JUCE
    if ($LASTEXITCODE -ne 0) {
        # Submodule may already be registered; try init+update instead.
        & git -C $ScriptDir submodule update --init --recursive Source/JUCE
    }
    Write-Host "JUCE cloned successfully."
}

# ── Build directory ────────────────────────────────────────────────────────────
$BuildDir = Join-Path $ScriptDir "build"
if (-not (Test-Path $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir | Out-Null
}

# ── VST3 output directory ──────────────────────────────────────────────────────
$Vst3Dir = Join-Path $env:APPDATA "VST3"
if (-not (Test-Path $Vst3Dir)) {
    New-Item -ItemType Directory -Path $Vst3Dir | Out-Null
    Write-Host "Created VST3 directory: $Vst3Dir"
}

Write-Host ""
Write-Host "Setup complete."
Write-Host "Next step – configure and build:"
Write-Host ""
Write-Host "    .\build.ps1"
Write-Host "    # or manually:"
Write-Host "    cmake -B build -G `"Visual Studio 17 2022`" -A x64"
Write-Host "    cmake --build build --config Release --parallel"
Write-Host ""
