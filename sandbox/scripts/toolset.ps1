# dot-sourced by the other scripts: locates MSVC and the Windows SDK, sets the environment, and defines
# $Sandbox, $Src, $Exe, $cl, $link; the linker setting $Linker with Link-Program, and where GRIDE is ($GrideRoot,
# $GrideLink, $GrideLib, Show-Gride)
$Sandbox = Split-Path $PSScriptRoot -Parent
$Src     = Split-Path $Sandbox -Parent
$Exe     = "$Sandbox\cppparse.exe"
# Visual Studio: the newest instance with the C++ x64 tools that vswhere (the installer's) finds; the old fixed folder
# only when there is no vswhere (2026-12-18: Visual Studio 2026 18.12 removed, 18.13 installed in another folder)
# $VsVersion: the Visual Studio versions the reference may come from, as vswhere's -version range (the pin)
$VsVersion = "[18.0,19.0)"
$VsRoot  = ""
$VsWhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $VsWhere) { $VsRoot = "$(& $VsWhere -latest -products * -version $VsVersion -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)".Trim() }
elseif (Test-Path "D:\Microsoft Visual Studio 2026\VC\Tools\MSVC") { $VsRoot = "D:\Microsoft Visual Studio 2026" }
if ($VsRoot -eq "" -or -not (Test-Path "$VsRoot\VC\Tools\MSVC")) { throw "no Visual Studio $VsVersion with the C++ x64 tools (vswhere finds none)" }
# the reference toolset is the one Visual Studio defaults to (VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt:
# the newest release toolset), not the folder with the highest number: Visual Studio 18.12 (2026-12-11) installs the
# preview toolset 14.53 beside 14.52, and cl 19.53 places a trailing empty base class otherwise than cl 19.52 (row
# G193). Without that file, or when it names a folder without cl.exe, the newest folder that holds cl.exe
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
# cppparse's source folders: the driver, shared support, the three stages of the compiler, the old pipeline and its reports
$SourceDirs = @("driver", "common", "frontend", "middle", "backend", "eh", "cv", "target", "analyzer", "analyzer\report")
$OwnSources = @(); foreach ($d in $SourceDirs) { $OwnSources += @(Get-ChildItem "$Src\cppparse\$d\*.cpp") }
# include options for compiling cppparse's own sources with cppparse: its folders, its library headers and the
# minimal Windows declarations of platform\ (only the self-build needs those)
$OwnIncludes = @(); foreach ($d in $SourceDirs) { $OwnIncludes += @("-I", "$Src\cppparse\$d") }
$OwnIncludes += @("-I", "$Src\include", "-I", "$Src\platform")
$cl   = "$Msvc\bin\Hostx64\x64\cl.exe"
$link = "$Msvc\bin\Hostx64\x64\link.exe"
New-Item -ItemType Directory -Force "$Sandbox\out\tmp" | Out-Null
$env:TMP  = "$Sandbox\out\tmp"
$env:TEMP = "$Sandbox\out\tmp"
# CPPPARSE_LIST (the listings a --compile6 writes, release 6.1.61) is not handed on from the caller's environment: the
# scripts read the listings of their own compiles, and name the kinds themselves where they want fewer
if ($env:CPPPARSE_LIST) { Write-Host "note: CPPPARSE_LIST=$($env:CPPPARSE_LIST) is set in the environment; the scripts' compiles write the listings they read, so the variable is not used here"; Remove-Item env:CPPPARSE_LIST }
# The error mode of this PowerShell, which every program it starts inherits: "no fault dialog" is added
# (SetErrorMode, SEM_NOGPFAULTERRORBOX). A test program that ends by abort() (cl's runtime: a fast fail, exit code
# 0xC0000409), as 64 programs of eh.ps1 do on purpose, then ends at once with the same exit code. Without it Windows
# Error Reporting handles each such end first: 3 to 7 seconds each on the reference machine, 20 where it cannot reach
# its server (release 6.1.60's first gate: eh.ps1 in 1,552 s in place of 370). PowerShell resets the mode when it
# starts, so no script can hand it to another: each sets it here. $ErrorModeBefore: what it was
if (-not ("Cppparse.ErrorMode" -as [type])) {
    Add-Type -Namespace Cppparse -Name ErrorMode -MemberDefinition '[DllImport("kernel32.dll")] public static extern uint SetErrorMode(uint mode); [DllImport("kernel32.dll")] public static extern uint GetErrorMode();'
}
$ErrorModeBefore = [Cppparse.ErrorMode]::GetErrorMode()
$null = [Cppparse.ErrorMode]::SetErrorMode($ErrorModeBefore -bor 3)

# GRIDE's tools (docs\design-selfhost.md, 4.6): the folder that holds link.exe and lib\x86_64-windows, GRIDE's runtime.
# It is looked for in this order, and the first place that names one counts:
#   1. the environment variable GRIDE_ROOT: that folder itself (an installed GRIDE, or GRIDEd\x64\Release of a
#      checkout), or the checkout of GRIDE3 above it. When the variable is set nothing else is looked at, so a
#      wrong value means "not found" and never another GRIDE than the one named
#   2. the development tree, My Documents\GRIDE3
#   3. the location GRIDE's Setup wrote: InstallDir under Software\G. R. Akhtar\GRIDE <version>\<outlook> in the
#      registry, the user's before the machine's, the highest version first
# $GrideRoot is "" where there is none; a script that needs GRIDE then prints "skipped: GRIDE not found" and exits
# with $GrideSkipCode, which harness.ps1 reports as a skip and not as a pass.
$GrideSkipCode = 77
function Find-Gride {
    function Holds([string]$dir) { return ($dir -ne "") -and (Test-Path "$dir\link.exe") -and (Test-Path "$dir\lib\x86_64-windows\kernel32.lib") }
    function InTree([string]$dir) {
        if (Holds $dir) { return $dir }
        if (Holds "$dir\GRIDEd\x64\Release") { return "$dir\GRIDEd\x64\Release" }
        return ""
    }
    if ($env:GRIDE_ROOT) { return @((InTree $env:GRIDE_ROOT.TrimEnd('\')), "GRIDE_ROOT") }
    $dev = InTree (Join-Path ([Environment]::GetFolderPath("MyDocuments")) "GRIDE3")
    if ($dev -ne "") { return @($dev, "the development tree") }
    foreach ($hive in @("HKCU:", "HKLM:")) {
        $products = @(Get-ChildItem "$hive\Software\G. R. Akhtar" -ErrorAction SilentlyContinue | Where-Object { $_.PSChildName -like "GRIDE *" } | Sort-Object { try { [version]($_.PSChildName.Substring(6)) } catch { [version]"0.0" } } -Descending)
        foreach ($p in $products) {
            foreach ($outlook in @(Get-ChildItem $p.PSPath -ErrorAction SilentlyContinue)) {
                $dir = "$((Get-ItemProperty $outlook.PSPath -ErrorAction SilentlyContinue).InstallDir)".TrimEnd('\')
                if (Holds $dir) { return @($dir, "installed, $($p.PSChildName)") }
            }
        }
    }
    return @("", "")
}
$GrideRoot, $GrideFrom = Find-Gride
$GrideLink = if ($GrideRoot -ne "") { "$GrideRoot\link.exe" } else { "" }
$GrideLib  = if ($GrideRoot -ne "") { "$GrideRoot\lib\x86_64-windows" } else { "" }
# what a check that uses GRIDE logs: where it is, the SHA-256 of link.exe and of each library of its runtime, and
# GRIDE3's commit where the folder lies in a checkout (the binaries there are built from the tree, so the commit says
# which sources were at hand, the hashes say which binaries ran)
function Show-Gride {
    if ($GrideRoot -eq "") { Write-Host "GRIDE: not found (GRIDE_ROOT, My Documents\GRIDE3, the registry's InstallDir)"; return }
    Write-Host "GRIDE: $GrideRoot ($GrideFrom)"
    $files = @(Get-Item "$GrideRoot\link.exe") + @(Get-ChildItem "$GrideLib\grt*.lib", "$GrideLib\kernel32.lib" | Sort-Object Name)
    foreach ($f in $files) { Write-Host ("  {0,-15} {1}  {2,9:N0} bytes  {3:yyyy-MM-dd HH:mm}" -f $f.Name, (Get-FileHash $f.FullName -Algorithm SHA256).Hash.ToLower(), $f.Length, $f.LastWriteTime) }
    $eap = $ErrorActionPreference; $ErrorActionPreference = "SilentlyContinue"
    $commit = ""; try { $commit = "$(& git -C $GrideRoot rev-parse --short HEAD 2>$null)".Trim() } catch { $commit = "" }
    $ErrorActionPreference = $eap
    if ($commit -ne "") { Write-Host "  a checkout, at commit $commit" } else { Write-Host "  not a checkout" }
}

# The linker of Link-Program: "ms", Microsoft's link (the default), or "gride", GRIDE's link. It comes from the
# including script's $Linker (its -Linker parameter) and, where that is empty, from the environment variable
# CPPPARSE_LINKER. Since stage 0b of row P1 every program the scripts link goes through Link-Program (or Build-Program,
# which compiles with cl /c first); what is known to differ under GRIDE's link is printed by Write-NotUnderGride.
if ("$Linker" -eq "") { $Linker = if ($env:CPPPARSE_LINKER) { $env:CPPPARSE_LINKER } else { "ms" } }
if ($Linker -ne "ms" -and $Linker -ne "gride") { throw "unknown linker '$Linker': ms (Microsoft's link) or gride (GRIDE's link)" }
# a script run with -Linker gride says which GRIDE it uses; where there is none it prints "skipped: GRIDE not found" and
# exits with $GrideSkipCode, which harness.ps1 reports as a skip
function Assert-Linker {
    if ($Linker -ne "gride") { return }
    Show-Gride
    if ($GrideRoot -eq "") { Write-Host "skipped: GRIDE not found"; exit $GrideSkipCode }
}
# a case of docs\design-selfhost.md 4.6's list, what is known to differ under GRIDE's link: one line "not under GRIDE's
# link: <where, what is done instead, why>", which harness.ps1 counts, and the script's own count, $KnownDifferences
$KnownDifferences = 0
function Write-NotUnderGride([string]$Reason) { $script:KnownDifferences++; Write-Host "not under GRIDE's link: $Reason" }
# the end of a script's last line: "" or "; <n> known difference(s) under GRIDE's link"
function Get-KnownDifferences { if ($KnownDifferences -eq 0) { return "" }; return "; $KnownDifferences known difference(s) under GRIDE's link" }
# links a console program from objects with the linker of $Linker, on Microsoft's libraries. GRIDE's link gets
# /timestamp:0 (its own option): the image is then a function of its input, where it would carry the time of the
# link. -Libraries: the libraries in place of Microsoft's static C runtime (an empty list: only those the objects name,
# as with cl /MD and /MTd); -With ms or gride: that linker, whatever $Linker says (a case of 4.6's list). Returns the
# linker's messages; $LASTEXITCODE is 0 when the output was written and the linker said so.
function Link-Program([string[]]$Objects, [string]$Output, [string[]]$Options = @(), [string[]]$Libraries = $null, [string]$With = "") {
    $ErrorActionPreference = "Continue"
    $libs = if ($null -eq $Libraries) { @("libucrt.lib", "libvcruntime.lib", "libcmt.lib", "kernel32.lib", "legacy_stdio_definitions.lib") } else { $Libraries }
    $which = if ($With -ne "") { $With } else { $Linker }
    if (Test-Path $Output) { Remove-Item $Output }
    if ($which -eq "gride") { $msg = @(& $GrideLink /nologo /SUBSYSTEM:CONSOLE /timestamp:0 @Options "/OUT:$Output" @Objects @libs 2>&1 | ForEach-Object { "$_" }) }
    else { $msg = @(& $link /nologo /SUBSYSTEM:CONSOLE @Options "/OUT:$Output" @Objects @libs 2>&1 | ForEach-Object { "$_" }) }
    if ($LASTEXITCODE -eq 0 -and -not (Test-Path $Output)) { $global:LASTEXITCODE = 1 }
    return $msg
}
# what "cl ... /Fe<program>" did in one call: cl /c with the given arguments (options, /Fo, sources), then Link-Program
# of the objects (which the caller names, as /Fo puts them). Returns cl's and the linker's messages; $LASTEXITCODE is
# 0 when both succeeded.
function Build-Program([string[]]$Compile, [string[]]$Objects, [string]$Output, [string[]]$Options = @(), [string[]]$Libraries = $null) {
    $ErrorActionPreference = "Continue"
    if (Test-Path $Output) { Remove-Item $Output }
    $msg = @(& $cl /nologo /c @Compile 2>&1 | ForEach-Object { "$_" })
    if ($LASTEXITCODE -ne 0) { return $msg }
    return @($msg + (Link-Program $Objects $Output $Options $Libraries))
}

# The runtime's object (runtime\cppparse_rt.cpp; row P1 stage 2, docs\design-selfhost.md 4.5): compiled by cl, the
# default, or by the compiler under test ($Exe) when the environment variable CPPPARSE_RT is "cppparse". One object
# per compiler: cppparse's has no exception model's mark, so it serves the table, sjlj and cl models alike. Returns
# the compiler's messages; $LASTEXITCODE is 0 when the object was written. ($RepositoryRoot, not $Src: the scripts
# name variables of their own $src, and PowerShell's names ignore case.)
$RepositoryRoot = $Src
function Build-Runtime([string]$Object, [string[]]$ClOptions = @("/EHsc", "/W3")) {
    if (Test-Path $Object) { Remove-Item $Object }
    if ($env:CPPPARSE_RT -eq "cppparse") {
        $dir = Split-Path $Object -Parent; if ($dir -eq "") { $dir = "." }
        $stem = [IO.Path]::GetFileNameWithoutExtension($Object) + "-rt"
        $msg = @(& $Exe --compile6 -O2 --obj --msvc-mangling --eh=table -q -I "$RepositoryRoot\include" -I "$RepositoryRoot\platform" -o $dir -n $stem "$RepositoryRoot\runtime\cppparse_rt.cpp" 2>&1 | ForEach-Object { "$_" })
        if (Test-Path "$dir\${stem}6.obj") { Move-Item -Force "$dir\${stem}6.obj" $Object }
    }
    elseif ($env:CPPPARSE_RT -and $env:CPPPARSE_RT -ne "cl") { throw "unknown CPPPARSE_RT '$env:CPPPARSE_RT': cl or cppparse" }
    else { $msg = @(& $cl /nologo /c @ClOptions "/Fo$Object" "$RepositoryRoot\runtime\cppparse_rt.cpp" 2>&1 | ForEach-Object { "$_" }) }
    $global:LASTEXITCODE = if (Test-Path $Object) { 0 } else { 1 }
    return ($msg -join "`n")
}