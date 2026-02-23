# build.ps1
# Windows x64 CMake build script for Sølv Wavetable.
#
#   .\build.ps1                   # Release build (default)
#   .\build.ps1 -Config Debug
#   .\build.ps1 -Clean            # Remove build dir first
#   .\build.ps1 -Config Debug -Clean
#
[CmdletBinding()]
param(
    [ValidateSet("Debug", "Release", "RelWithDebInfo")]
    [string] $Config = "Release",

    [switch] $Clean,

    # Override JUCE path; defaults to Source/JUCE submodule or %USERPROFILE%\JUCE
    [string] $JucePath = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$ProjectDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir   = Join-Path $ProjectDir "build"

Write-Host ""
Write-Host "====================================="
Write-Host "  Sølv Wavetable – Windows x64 Build"
Write-Host "====================================="
Write-Host "Config     : $Config"
Write-Host "Build dir  : $BuildDir"
Write-Host ""

# ── Optional clean ────────────────────────────────────────────────────────────
if ($Clean -and (Test-Path $BuildDir)) {
    Write-Host "Removing previous build directory..."
    Remove-Item -Recurse -Force $BuildDir
}

# ── CMake configure ────────────────────────────────────────────────────────────
$cmakeArgs = @(
    "-B", $BuildDir,
    "-G", "Visual Studio 17 2022",
    "-A", "x64"
)

if ($JucePath -ne "") {
    $cmakeArgs += "-DJUCE_PATH=$JucePath"
}

Write-Host "Configuring..."
& cmake $cmakeArgs $ProjectDir
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed (exit $LASTEXITCODE)." }

# ── CMake build ───────────────────────────────────────────────────────────────
Write-Host ""
Write-Host "Building ($Config)..."
& cmake --build $BuildDir --config $Config --parallel
if ($LASTEXITCODE -ne 0) { throw "CMake build failed (exit $LASTEXITCODE)." }

Write-Host ""
Write-Host "Build succeeded."
Write-Host "Artefacts: $BuildDir\solvwt_plugin_artefacts\$Config\"
