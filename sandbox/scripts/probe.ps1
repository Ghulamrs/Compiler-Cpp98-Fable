# probe.ps1 - one source file built by cl and by cppparse, both programs run, and what they write to stdout, what
# to stderr and their exit codes compared, to the letter: the way to try a piece of C++ against the reference
# outside the test suite. Every compile by cppparse and every program runs under the guard (guard.ps1,
# Invoke-Guarded): the compiler is ended above -GuardMB (3072) MB or after -GuardSec (120) seconds, a program above
# -RunMB (1024) MB or after -RunSec (20) seconds, as wrong code may loop for ever. Never start cppparse.exe or a
# program it compiled by hand outside this script, Invoke-Guarded or the harness. The exception runtime linked to
# cppparse's objects is cl's object of runtime\cppparse_rt.cpp, built anew in every run.
#   -Source file.cpp   the unit: a whole program
#   -Exe <compiler>    the cppparse to try (default sandbox\cppparse.exe)
#   -Opts "-O0,-O2"    the levels (default -O0). cl's reference is built once per level: /Od, /O1, /O2 and, for -O3,
#                      /O2; with -ClOd always /Od
#   -Ehs table,sjlj,cl the exception models (default table)
#   -Lib               links libcpp\iostream.cpp, built by the same compiler with the same options
#   -Tables            at -O0 in the first model: the vftables of both listings, slot by slot, where they differ
#                      (those of namespace std apart: cl's library and cppparse's are two)
#   -Show              prints cl's output once
#   -Quiet             counts the differing lines and does not print them
#   -Root <tree>       another tree for include\ and libcpp\ than this repository (a development copy)
# One line per build: "same  <name> <level> --eh=<model> (...)" or "DIFF  ..." with the lines that differ (the two
# outputs, stdout and then stderr, are kept beside the program in out\probe as .want.txt and .got.txt); the last line is "ALL SAME <name>" or
# "NOT SAME <name>", and the exit code 0 or 1.
param([string]$Source, [string]$Exe = "", [string[]]$Opts = @("-O0"), [string[]]$Ehs = @("table"), [switch]$Lib, [switch]$Tables, [switch]$Show, [switch]$Quiet, [switch]$ClOd,
      [int]$GuardMB = 3072, [int]$GuardSec = 120, [int]$RunMB = 1024, [int]$RunSec = 20, [string]$Root = "", [string]$Linker = "")
$compiler = $Exe
# with powershell -File a list arrives as one argument, "-O0,-O2": taken apart at the commas
$Opts = @($Opts | ForEach-Object { $_ -split ',' } | Where-Object { $_ })
$Ehs = @($Ehs | ForEach-Object { $_ -split ',' } | Where-Object { $_ })
. "$PSScriptRoot\toolset.ps1"
. "$PSScriptRoot\guard.ps1"
$ErrorActionPreference = "Continue"
if ($Source -eq "" -or -not (Test-Path $Source)) { Write-Host "probe: no source file '$Source' (-Source file.cpp)"; exit 1 }
$unit = (Resolve-Path $Source).Path
if ($compiler -eq "") { $compiler = "$Sandbox\cppparse.exe" }
if (-not (Test-Path $compiler)) { Write-Host "probe: no compiler $compiler (build-cppparse.ps1 -NoTests builds it)"; exit 1 }
$compiler = (Resolve-Path $compiler).Path
if ($Root -eq "") { $Root = $RepositoryRoot }
$out = "$Sandbox\out\probe"
New-Item -ItemType Directory -Force $out | Out-Null
$rt = "$out\cppparse_rt.obj"
Remove-Item $rt -ErrorAction SilentlyContinue
$msg = & $cl /nologo /c /EHsc /W3 "/Fo$rt" "$RepositoryRoot\runtime\cppparse_rt.cpp" 2>&1 | Out-String
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $rt)) { Write-Host "probe: cl could not compile runtime\cppparse_rt.cpp:"; Write-Host $msg; exit 1 }
$name = [IO.Path]::GetFileNameWithoutExtension($unit)
# the vftables of a listing: name -> the functions of its slots (the RTTI entry in front left out)
function VfTables([string]$asm) {
    $t = New-Object System.Collections.Hashtable; $cur = $null   # the names differ by case too
    foreach ($l in (Get-Content $asm)) {
        if ($l -match '^\s*(\?\?_7\S+)\s+DQ\s+(?:FLAT:|OFFSET\s+)?(\S+)') { $cur = $Matches[1]; $t[$cur] = New-Object System.Collections.ArrayList; if ($Matches[2] -notmatch '^\?\?_R4') { $null = $t[$cur].Add($Matches[2]) }; continue }
        if ($cur -and $l -match '^\s+DQ\s+(?:FLAT:|OFFSET\s+)?(\S+)') { if ($Matches[1] -notmatch '^\?\?_R4') { $null = $t[$cur].Add($Matches[1]) }; continue }
        if ($l -match '^\s*(\?\?_7\S+)\s*(LABEL|DQ|$)') { $cur = $Matches[1]; if (-not $t.ContainsKey($cur)) { $t[$cur] = New-Object System.Collections.ArrayList }; continue }
        if ($l.Trim() -ne "" -and $l -notmatch '^\s*;') { $cur = $null }
    }
    return $t
}
# a program under the guard: what it wrote to stdout and to stderr, without carriage returns, with a line between
# them that tells the two apart, and a line that says for what the guard ended it; $script:runRc is its exit code
function Run-Program([string]$Program) {
    $null = Invoke-Guarded $Program @() ([long]$RunMB * 1MB) $RunSec
    $script:runRc = $script:guardRc
    $text = $script:guardOut
    if ($script:guardErr -ne "") { $text += "`n--- stderr ---`n" + $script:guardErr }
    if ($script:guardRc -eq $GuardKilled) { $text += "`n--- ended by the guard: $script:guardWhy ---`n" }
    return ($text -replace "`r", "")
}
$clOpt = @{ "-O0" = "/Od"; "-O1" = "/O1"; "-O2" = "/O2"; "-O3" = "/O2" }
$allSame = $true
foreach ($o in $Opts) {
    if (-not $clOpt.ContainsKey($o)) { Write-Host "probe: unknown level '$o' (-O0, -O1, -O2, -O3)"; $allSame = $false; continue }
    $clExe = "$out\${name}_cl$o.exe"
    Remove-Item $clExe, "$out\${name}_cl$o.obj" -ErrorAction SilentlyContinue
    $msg = & $cl /nologo /c /EHsc /W3 $(if ($ClOd) { "/Od" } else { $clOpt[$o] }) /FAs "/Fa$out\${name}_cl$o.asm" "/Fo$out\${name}_cl$o.obj" $unit 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) {
        Write-Host "cl FAILED ($o):"
        Write-Host ((($msg -split "`n") | Where-Object { $_ -match '\): (fatal )?error' } | Select-Object -First 10 | ForEach-Object { $_.Substring(0, [Math]::Min(260, $_.Length)) }) -join "`n")
        $allSame = $false; continue
    }
    $lo = Link-Program @("$out\${name}_cl$o.obj") $clExe | Out-String
    if ($LASTEXITCODE -ne 0) { Write-Host "link FAILED (cl's object, $o): $lo"; $allSame = $false; continue }
    $want = Run-Program $clExe; $wantRc = $script:runRc
    foreach ($e in $Ehs) {
        $nm = "${name}_$($o.TrimStart('-'))_$e"
        Remove-Item "$out\${nm}6.obj", "$out\${nm}6.asm", "$out\$nm.exe", "$out\$nm.want.txt", "$out\$nm.got.txt" -ErrorAction SilentlyContinue
        $c6 = Invoke-Guarded $compiler @("--compile6", $o, "--eh=$e", "--obj", "--msvc-mangling", "-I", "$Root\include", "-o", $out, "-n", $nm, $unit) ([long]$GuardMB * 1MB) $GuardSec
        if ($script:guardRc -ne 0 -or -not (Test-Path "$out\${nm}6.obj")) {
            Write-Host "cppparse FAILED ($o $e, exit code $script:guardRc):"
            Write-Host (($c6 -split "`n" | Where-Object { $_ -match 'error [SC]|: error|internal|RUNAWAY|COMDAT' } | Select-Object -First 6) -join "`n")
            $allSame = $false; continue
        }
        $objs = @("$out\${nm}6.obj")
        if ($Lib) {
            $ln = "iostream_$($o.TrimStart('-'))_$e"
            Remove-Item "$out\${ln}6.obj" -ErrorAction SilentlyContinue
            $null = Invoke-Guarded $compiler @("--compile6", $o, "--eh=$e", "--obj", "--msvc-mangling", "-q", "-I", "$Root\include", "-o", $out, "-n", $ln, "$Root\libcpp\iostream.cpp") ([long]$GuardMB * 1MB) $GuardSec
            if ($script:guardRc -ne 0 -or -not (Test-Path "$out\${ln}6.obj")) { Write-Host "cppparse FAILED on libcpp\iostream.cpp ($o $e, exit code $script:guardRc)"; $allSame = $false; continue }
            $objs += "$out\${ln}6.obj"
        }
        $lo = Link-Program ($objs + $rt) "$out\$nm.exe" | Out-String
        if ($LASTEXITCODE -ne 0) { Write-Host "link FAILED ($o $e): $lo"; $allSame = $false; continue }
        $got = Run-Program "$out\$nm.exe"; $gotRc = $script:runRc
        if ($got -ceq $want -and $gotRc -eq $wantRc) { Write-Host "same  $name $o --eh=$e (exit $gotRc, $(($want -split "`n" | Where-Object { $_ }).Count) lines)" }
        else {
            $allSame = $false
            Write-Host "DIFF  $name $o --eh=$e (cl exit $wantRc, cppparse exit $gotRc)"
            [IO.File]::WriteAllText("$out\$nm.want.txt", $want); [IO.File]::WriteAllText("$out\$nm.got.txt", $got)
            $w = $want -split "`n"; $g = $got -split "`n"
            $shown = 0
            for ($i = 0; $i -lt [Math]::Max($w.Count, $g.Count); $i++) { if ($w[$i] -cne $g[$i]) { if (-not $Quiet -and $shown -lt 30) { Write-Host "   cl : $($w[$i])"; Write-Host "   our: $($g[$i])" }; $shown++ } }
            if ($Quiet -or $shown -gt 30) { Write-Host "   $shown line(s) differ" }
        }
        if ($Show -and $o -eq $Opts[0] -and $e -eq $Ehs[0]) { Write-Host $want }
        if ($Tables -and $o -eq "-O0" -and $e -eq $Ehs[0]) {
            $a = VfTables "$out\${name}_cl$o.asm"; $b = VfTables "$out\${nm}6.asm"
            $nd = 0
            foreach ($k in ($a.Keys | Sort-Object)) {
                if ($k -match '@std@@') { continue }
                if (-not $b.ContainsKey($k)) { Write-Host "   table $k : not in cppparse's listing"; $nd++; continue }
                $x = $a[$k] -join ' '; $y = $b[$k] -join ' '
                if ($x -cne $y) { $nd++; Write-Host "   table $k differs:"; Write-Host "      cl : $x"; Write-Host "      our: $y" }
            }
            foreach ($k in ($b.Keys | Sort-Object)) { if ($k -match '@std@@') { continue }; if (-not $a.ContainsKey($k)) { Write-Host "   table $k : only in cppparse's listing"; $nd++ } }
            Write-Host "   vftables: cl $($a.Count), cppparse $($b.Count), $nd differ"
            if ($nd) { $allSame = $false }
        }
    }
}
if ($allSame) { Write-Host "ALL SAME $name"; exit 0 }
Write-Host "NOT SAME $name"
exit 1
