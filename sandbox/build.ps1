# build.ps1 - compile and run the Vector/Matrix tests with MSVC (Visual Studio, as vswhere finds it)
#
# Usage (from any directory):
#   powershell -ExecutionPolicy Bypass -File "cpp\sandbox\build.ps1"
#
# cmd.exe is disabled by policy on this machine, so vcvars64.bat and
# Enter-VsDevShell cannot be used. This script sets INCLUDE / LIB / PATH
# for cl.exe by hand instead.
#
# MSVC has no /std:c++98 switch; its oldest mode is C++14 (the default).
# The sources are strict C++98, a subset of that, so they compile unchanged.
# /permissive- enforces standard conformance, /W4 enables most warnings.
# -Linker ms|gride: the linker of the two programs (scripts\toolset.ps1, Build-Program).
param([string]$Linker = "")

$ErrorActionPreference = "Stop"

$Sandbox = $PSScriptRoot
$Src     = Split-Path $Sandbox -Parent

# --- toolset locations (Visual Studio's default MSVC toolset, scripts\toolset.ps1 tells why; the newest Windows SDK) ---
# Visual Studio: the newest instance with the C++ x64 tools that vswhere (the installer's) finds; the old fixed folder
# only when there is no vswhere (2026-12-18: Visual Studio 2026 18.12 removed, 18.13 installed in another folder)
# $VsVersion: the Visual Studio versions the reference may come from, as vswhere's -version range (the pin)
$VsVersion = "[18.0,19.0)"
$VsRoot  = ""
$VsWhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $VsWhere) { $VsRoot = "$(& $VsWhere -latest -products * -version $VsVersion -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)".Trim() }
elseif (Test-Path "D:\Microsoft Visual Studio 2026\VC\Tools\MSVC") { $VsRoot = "D:\Microsoft Visual Studio 2026" }
if ($VsRoot -eq "" -or -not (Test-Path "$VsRoot\VC\Tools\MSVC")) { throw "no Visual Studio $VsVersion with the C++ x64 tools (vswhere finds none)" }
$MsvcVer = ""
$MsvcDefault = "$VsRoot\VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt"
if (Test-Path $MsvcDefault) { $MsvcVer = "$(Get-Content $MsvcDefault -TotalCount 1)".Trim() }
if ($MsvcVer -eq "" -or -not (Test-Path "$VsRoot\VC\Tools\MSVC\$MsvcVer\bin\Hostx64\x64\cl.exe")) {
    $MsvcVer = (Get-ChildItem "$VsRoot\VC\Tools\MSVC" | Where-Object { Test-Path "$($_.FullName)\bin\Hostx64\x64\cl.exe" } | Sort-Object Name | Select-Object -Last 1).Name
}
# $MsvcPin: a toolset folder named explicitly (the pin), taken over Visual Studio's default when it is not "": the
# reference compiler is cl 19.44.35230 (v143, toolset 14.44.35207) from release 6.1.53 on, the user's choice of
# 2026-12-18; Visual Studio 18.13's default is 14.52.37025 (cl 19.52.37032)
$MsvcPin = "14.44.35207"
if ($MsvcPin -ne "") {
    if (-not (Test-Path "$VsRoot\VC\Tools\MSVC\$MsvcPin\bin\Hostx64\x64\cl.exe")) { throw "the pinned toolset $MsvcPin is not in $VsRoot" }
    $MsvcVer = $MsvcPin
}
$Msvc    = "$VsRoot\VC\Tools\MSVC\$MsvcVer"
$SdkRoot = "C:\Program Files (x86)\Windows Kits\10"
# $SdkPin: a Windows SDK version named explicitly (the pin); "" takes the newest with the UCRT. 10.0.26100.0, the
# reference SDK before 6.1.53 (10.0.28000.0 is installed too, unused)
$SdkPin  = "10.0.26100.0"
$SdkVer  = $SdkPin
if ($SdkVer -eq "") { $SdkVer = (Get-ChildItem "$SdkRoot\Include" -ErrorAction SilentlyContinue | Where-Object { Test-Path "$($_.FullName)\ucrt" } | Sort-Object Name | Select-Object -Last 1).Name }
if (-not $SdkVer -or -not (Test-Path "$SdkRoot\Include\$SdkVer\ucrt")) { throw "no Windows SDK $SdkPin with the UCRT under $SdkRoot\Include" }

$env:PATH    = "$Msvc\bin\Hostx64\x64;$env:PATH"
$env:INCLUDE = "$Msvc\include;$SdkRoot\Include\$SdkVer\ucrt;$SdkRoot\Include\$SdkVer\um;$SdkRoot\Include\$SdkVer\shared"
$env:LIB     = "$Msvc\lib\x64;$SdkRoot\Lib\$SdkVer\ucrt\x64;$SdkRoot\Lib\$SdkVer\um\x64"

$cl = "$Msvc\bin\Hostx64\x64\cl.exe"
. "$Sandbox\scripts\toolset.ps1"
Assert-Linker

Write-Host "=== Toolset ==="
Write-Host "MSVC $MsvcVer, Windows SDK $SdkVer"
Write-Host ""

# The project path contains spaces, which Windows PowerShell 5.1 mangles when
# passing /I and /Fe arguments to a native exe. Work inside the sandbox
# directory with relative paths instead.
Push-Location $Sandbox
try {
    function Build-Test([string]$name) {
        Write-Host "=== Building $name ==="
        Build-Program @("/EHsc", "/W4", "/permissive-", "/I..", "/Fo.\", "..\$name.cpp") @(".\$name.obj") ".\$name.exe" | ForEach-Object { Write-Host $_ }
        if ($LASTEXITCODE -ne 0) { throw "$name failed to compile (exit code $LASTEXITCODE)" }
        Write-Host ""
    }

    function Run-Test([string]$name) {
        Write-Host "=== Running $name ==="
        & ".\$name.exe"
        if ($LASTEXITCODE -ne 0) { throw "$name FAILED (exit code $LASTEXITCODE)" }
        Write-Host ""
    }

    Build-Test "VectorTest"
    Build-Test "MatrixTest"
    Run-Test   "VectorTest"
    Run-Test   "MatrixTest"

    Write-Host "=== All builds and tests succeeded ==="
}
finally {
    Pop-Location
}
