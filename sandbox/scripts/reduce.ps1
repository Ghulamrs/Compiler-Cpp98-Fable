# reduce.ps1 - makes a failing random program small: it takes one function of a program of sandbox\random's
# generators and removes lines and brace blocks from it while the failure stays. It starts no candidate after
# -Seconds (120); the one under way ends first.
#   -Source prog.cpp   the program (random.ps1 keeps a failure's in out\random\w<n>)
#   -Function 3        the function, f3 (random.ps1 names the functions whose lines differ); without it the first
#                      function that fails alone, else the first
#   -Opt -O2           cppparse's level     -Eh sjlj  its exception model (default: the compiler's)
#   -Exe <compiler>    default sandbox\cppparse.exe
#   -Kind diff         the failure kept: the program built by cppparse writes other output or ends with another exit
#                      code than cl /Od's build of the same text (default); "compile": cppparse does not compile
#                      what cl compiles
#   -Out file.cpp      where the reduced program is written (default: beside the source, <name>.reduced.cpp)
# First the function is tried alone, with a main that calls only it; where the failure needs the other functions
# (they change the globals it reads) they stay and only the one is reduced. A candidate counts only when cl
# compiles it and cl's program ends with 0 within its limits, so no candidate that removes a declaration, and none
# cl's program fails on, is taken; a return statement is never removed; and a candidate whose cppparse-built program
# hangs or cannot be started does not count as failing (the failure kept is other output, not another failure).
# The result is an aid, not a minimum: one pass over the lines, repeated while it removes something. It may differ
# from the program's failure in which line of output differs. Every compile by cppparse and every program runs
# under Invoke-Guarded (guard.ps1).
# Prints the reduced function, the lines left and the time; "not reproduced" when the program as given does not fail.
param([string]$Source, [string]$Function = "", [string]$Opt = "-O2", [string]$Eh = "", [string]$Exe = "", [string]$Kind = "diff", [int]$Seconds = 120, [string]$Out = "", [string]$Linker = "")
$compiler = $Exe; $where = $Out
. "$PSScriptRoot\toolset.ps1"
. "$PSScriptRoot\guard.ps1"
$ErrorActionPreference = "Continue"
if ($Source -eq "" -or -not (Test-Path $Source)) { Write-Host "reduce: no program '$Source' (-Source prog.cpp)"; exit 1 }
if ($Kind -ne "diff" -and $Kind -ne "compile") { Write-Host "reduce: -Kind diff or compile"; exit 1 }
if ($compiler -eq "") { $compiler = "$Sandbox\cppparse.exe" }
$unit = (Resolve-Path $Source).Path
if ($where -eq "") { $where = [IO.Path]::ChangeExtension($unit, ".reduced.cpp") }
$w = "$Sandbox\out\reduce\$PID"   # a folder of this run's own: two reductions at once do not meet
New-Item -ItemType Directory -Force $w | Out-Null
function Leave([int]$code) { Remove-Item $w -Recurse -Force -ErrorAction SilentlyContinue; exit $code }
$rt = "$w\cppparse_rt.obj"
Remove-Item $rt -ErrorAction SilentlyContinue
$msg = & $cl /nologo /c /EHsc /W3 "/Fo$rt" "$RepositoryRoot\runtime\cppparse_rt.cpp" 2>&1 | Out-String
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $rt)) { Write-Host "reduce: cl could not compile runtime\cppparse_rt.cpp"; Leave 1 }
# the program's parts: what stands before the first function, each function f<n> (from its first line to the brace
# that closes its body: rnda.py and rndt.py do not indent, so column one says nothing), what stands between and
# behind them, and main
$lines = @(([IO.File]::ReadAllText($unit) -replace "`r", "") -split "`n")
$start = '^(static u32|int) f(\d+)\('
$parts = New-Object System.Collections.ArrayList   # @{ Fn = "" or the number; Lines = ... }
$cur = @{ Fn = ""; Lines = New-Object System.Collections.ArrayList }; $inFn = $false; $depth = 0; $opened = $false
foreach ($l in $lines) {
    if (-not $inFn -and $l -match $start) { $null = $parts.Add($cur); $cur = @{ Fn = $Matches[2]; Lines = New-Object System.Collections.ArrayList }; $inFn = $true; $depth = 0; $opened = $false }
    $null = $cur.Lines.Add($l)
    if ($inFn) {
        $depth += ([regex]::Matches($l, '\{')).Count - ([regex]::Matches($l, '\}')).Count
        if ($l.Contains("{")) { $opened = $true }
        if ($opened -and $depth -le 0) { $null = $parts.Add($cur); $cur = @{ Fn = ""; Lines = New-Object System.Collections.ArrayList }; $inFn = $false }
    }
}
$null = $parts.Add($cur)
$fns = @($parts | Where-Object { $_.Fn -ne "" })
if ($fns.Count -eq 0) { Write-Host "reduce: no function f<n> found in $unit"; Leave 1 }
$search = ($Function -eq "")
if ($search) { $Function = $fns[0].Fn }
$Function = $Function.TrimStart('f')
$mine = @($fns | Where-Object { $_.Fn -eq $Function })
if ($mine.Count -ne 1) { Write-Host "reduce: no function f$Function in $unit"; Leave 1 }
# the program's text with the function's lines replaced by $body; alone: the other functions left out, and the
# lines behind them that name another function (main's calls)
function Text([string[]]$body, [bool]$alone) {
    $sb = New-Object System.Collections.ArrayList
    foreach ($p in $parts) {
        if ($p.Fn -eq $Function) { $null = $sb.AddRange($body); continue }
        if ($p.Fn -ne "") { if (-not $alone) { $null = $sb.AddRange($p.Lines) }; continue }
        foreach ($l in $p.Lines) {
            if ($alone) { $named = @([regex]::Matches($l, '\bf(\d+)\b') | ForEach-Object { $_.Groups[1].Value }); if ($named.Count -ne 0 -and $named -notcontains $Function) { continue } }
            $null = $sb.Add($l)
        }
    }
    return ($sb -join "`n") + "`n"
}
function Run-Program([string]$Program) {
    $null = Invoke-Guarded $Program @() 1GB 10 50
    return @{ Out = $script:guardOut; Err = $script:guardErr; Code = $script:guardRc }
}
$tries = 0; $endedFirst = $null
# does the candidate fail as the program did?
function Fails([string[]]$body, [bool]$alone) {
    $script:tries++
    [IO.File]::WriteAllText("$w\t.cpp", (Text $body $alone))
    Remove-Item "$w\t_cl.obj", "$w\t_cl.exe", "$w\t6.obj", "$w\t.exe" -ErrorAction SilentlyContinue
    $m = & $cl /nologo /c /EHsc /W0 /Od "/Fo$w\t_cl.obj" "$w\t.cpp" 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { return $false }
    $a = @("--compile6", $Opt, "--obj", "--msvc-mangling", "-q"); if ($Eh -ne "") { $a += "--eh=$Eh" }
    $null = Invoke-Guarded $compiler ($a + @("-I", "$RepositoryRoot\include", "-o", $w, "-n", "t", "$w\t.cpp")) 3GB 60 50
    $built = ($script:guardRc -eq 0 -and (Test-Path "$w\t6.obj"))
    if ($Kind -eq "compile") {
        # the failure kept is the program's: a refusal stays a refusal, a compile the guard ended stays one; a
        # compiler that could not be started is no failure of the candidate
        if ($built -or $script:guardRc -eq $GuardNotStarted) { return $false }
        $ended = ($script:guardRc -eq $GuardKilled)
        if ($null -eq $script:endedFirst) { $script:endedFirst = $ended }
        return ($ended -eq $script:endedFirst)
    }
    if (-not $built) { return $false }
    $m = Link-Program @("$w\t_cl.obj") "$w\t_cl.exe" | Out-String
    if ($LASTEXITCODE -ne 0) { return $false }
    $want = Run-Program "$w\t_cl.exe"
    if ($want.Code -ne 0) { return $false }
    $m = Link-Program @("$w\t6.obj", $rt) "$w\t.exe" | Out-String
    if ($LASTEXITCODE -ne 0) { return $false }
    $got = Run-Program "$w\t.exe"
    if ($got.Code -eq $GuardKilled -or $got.Code -eq $GuardNotStarted) { return $false }
    return -not ($got.Out -ceq $want.Out -and $got.Err -ceq $want.Err -and $got.Code -eq $want.Code)
}
# no function named: the first that fails alone (the search counts for the time)
$sw = [Diagnostics.Stopwatch]::StartNew()
if ($search) {
    foreach ($f in $fns) { if ($sw.Elapsed.TotalSeconds -ge $Seconds) { break }; $Function = $f.Fn; $endedFirst = $null; if (Fails @($f.Lines) $true) { $mine = @($f); break } }
    $Function = $mine[0].Fn; $endedFirst = $null
}
$kept = @($mine[0].Lines)
$had = $kept.Count
$alone = $true
if (-not (Fails $kept $true)) {
    $alone = $false
    if (-not (Fails $kept $false)) { Write-Host "reduce: not reproduced: f$Function of $unit at $Opt$(if ($Eh) { " --eh=$Eh" }) with $compiler does not fail ($Kind)"; Leave 1 }
}
$again = $true
while ($again -and $sw.Elapsed.TotalSeconds -lt $Seconds) {
    $again = $false
    # from the last statement up; the first two lines (the head and its brace) and the last stay
    for ($k = $kept.Count - 2; $k -ge 2 -and $sw.Elapsed.TotalSeconds -lt $Seconds; $k--) {
        if ($k -ge $kept.Count - 1) { continue }
        # the group: a line, or a brace block to its matching close
        $d = 0; $e = $k
        do { $d += ([regex]::Matches($kept[$e], '\{')).Count - ([regex]::Matches($kept[$e], '\}')).Count; $e++ } while ($d -gt 0 -and $e -lt $kept.Count - 1)
        if ($d -ne 0) { continue }
        if ($kept[$k] -match '^\s*\}') { continue }   # "} else {", "} catch (...) {": part of the block above
        $group = $kept[$k..($e - 1)] -join "`n"
        if ($group -match '\breturn\b') { continue }   # a function without its return may do anything
        $c = @($kept[0..($k - 1)]) + @($kept[$e..($kept.Count - 1)])
        if (Fails $c $alone) { $kept = $c; $again = $true; continue }
        # the block's first and last line alone: its body stays
        if ($e -gt $k + 2 -and $kept[$k] -match '\{\s*$' -and $kept[$e - 1] -match '^\s*\}\s*$') {
            $c = @($kept[0..($k - 1)]) + @($kept[($k + 1)..($e - 2)]) + @($kept[$e..($kept.Count - 1)])
            if (Fails $c $alone) { $kept = $c; $again = $true }
        }
    }
}
[IO.File]::WriteAllText($where, (Text $kept $alone))
$kept | ForEach-Object { Write-Host $_ }
Write-Host ("reduce: f{0} at {1}{2}: {3} of {4} lines left, {5}; {6} candidates in {7:N0} s; written to {8}" -f $Function, $Opt, $(if ($Eh) { " --eh=$Eh" } else { "" }), $kept.Count, $had, $(if ($alone) { "the function alone" } else { "with the other functions, which it needs" }), $tries, $sw.Elapsed.TotalSeconds, $where)
Leave 0
