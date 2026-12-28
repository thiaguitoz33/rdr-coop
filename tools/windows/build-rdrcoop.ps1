<#
.SYNOPSIS
  Builds RDRCoop.asi and RDRCoopServer.exe from this repository and installs
  RDRCoop.asi next to RDR.exe.

.DESCRIPTION
  - Uses absolute paths only and prints every path it uses.
  - Builds the sources in this repository. There is no overlay from outside the repo.
  - Needs: CMake 3.20+ and Visual Studio 2022 with "Desktop development with C++".
#>
[CmdletBinding()]
param(
    [string]$GameDir = "$env:USERPROFILE\Downloads\Red Dead Redemption\Red Dead Redemption"
)

$ErrorActionPreference = "Stop"

function Need([string]$Name, [string]$Hint) {
    if (-not (Get-Command $Name -ErrorAction SilentlyContinue)) {
        throw "$Name was not found. $Hint"
    }
}

function Run([string]$Exe, [string[]]$Arguments) {
    & $Exe @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Exe failed with exit code $LASTEXITCODE"
    }
}

Need cmake "Install CMake 3.20 or newer and choose 'Add CMake to the system PATH'."

$scriptDir = $PSScriptRoot
if (-not $scriptDir) { $scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path }
$src = (Resolve-Path -LiteralPath (Join-Path $scriptDir "..\..")).Path

Write-Host "---- paths ----"
Write-Host "Script folder : $scriptDir"
Write-Host "Source folder : $src"
Write-Host "Game folder   : $GameDir"

if (-not (Test-Path -LiteralPath (Join-Path $src "CMakeLists.txt"))) {
    throw "CMakeLists.txt was not found in $src"
}
if (-not (Test-Path -LiteralPath (Join-Path $src "src\rdr_coop.cpp"))) {
    throw "src\rdr_coop.cpp was not found in $src"
}
if (-not (Test-Path -LiteralPath (Join-Path $GameDir "RDR.exe"))) {
    throw "RDR.exe was not found in $GameDir"
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path -LiteralPath $vswhere)) {
    throw "Visual Studio was not found. Install Visual Studio 2022 with the 'Desktop development with C++' workload."
}
$vs = & $vswhere -latest -products * -version "[17.0,18.0)" `
    -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) {
    throw "Visual Studio 2022 with the C++ x64 tools was not found."
}
Write-Host "Visual Studio : $vs"
Write-Host "---------------"

Push-Location -LiteralPath $src
try {
    $zip = Join-Path $src "third_party\ScriptHookRDR\ScriptHookRDR-SDK.zip"
    $sdkRoot = Join-Path $src "build\sdk"
    if (-not (Test-Path -LiteralPath $zip)) { throw "The ScriptHookRDR SDK archive is missing from the repository." }
    Expand-Archive -LiteralPath $zip -DestinationPath $sdkRoot -Force
    $sdk = Join-Path $sdkRoot "sdk"
    if (-not (Test-Path -LiteralPath (Join-Path $sdk "inc\main.h")) -or
        -not (Test-Path -LiteralPath (Join-Path $sdk "lib\ScriptHookRDR.lib"))) {
        throw "The SDK archive does not contain sdk\inc\main.h and sdk\lib\ScriptHookRDR.lib."
    }

    Run cmake @("-S", ".", "-B", "build", "-G", "Visual Studio 17 2022", "-A", "x64", "-DRDR_SDK=$sdk")
    Run cmake @("--build", "build", "--config", "Release", "--target",
                "RDRCoop", "RDRCoopServer", "coop_udp_test", "coop_reference")
    Run ctest @("--test-dir", "build", "-C", "Release", "--output-on-failure")

    $asi = Get-ChildItem -LiteralPath "build" -Recurse -Filter "RDRCoop.asi" | Select-Object -First 1
    $srv = Get-ChildItem -LiteralPath "build" -Recurse -Filter "RDRCoopServer.exe" | Select-Object -First 1
    if (-not $asi -or -not $srv) {
        throw "The build finished but RDRCoop.asi or RDRCoopServer.exe was not found."
    }

    $out = Join-Path $src "build\Release"
    New-Item -ItemType Directory -Force -Path $out | Out-Null
    Copy-Item -LiteralPath $asi.FullName -Destination $out -Force
    Copy-Item -LiteralPath $srv.FullName -Destination $out -Force

    # The ScriptHookRDR asi loader only scans the folder that holds RDR.exe.
    $dest = Join-Path $GameDir "RDRCoop.asi"
    if (Test-Path -LiteralPath $dest) { Copy-Item -LiteralPath $dest -Destination "$dest.bak" -Force }
    Copy-Item -LiteralPath (Join-Path $out "RDRCoop.asi") -Destination $dest -Force

    Write-Host ""
    Write-Host "Done." -ForegroundColor Green
    Write-Host "Plugin installed : $dest"
    Write-Host "Installed at     : $((Get-Item -LiteralPath $dest).LastWriteTime)   (now: $(Get-Date))"
    Write-Host "Relay            : $out\RDRCoopServer.exe"
}
finally {
    Pop-Location
}
