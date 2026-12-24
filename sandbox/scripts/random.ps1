# random.ps1 - the random differential run (the harness's check "random"): programs made by the generators of
# sandbox\random are built by cl /Od, the reference, and by cppparse at -O0, -O1, -O2 and -O3; every program runs,
# and what cppparse's programs write to stdout and to stderr and their exit codes must be cl's, to the letter.
# The generators: gen.py (integers of every width, pointers, references, a struct, a union, bit-fields, a class
# iterator, loops, switch, try and throw, a destructor) and lane wrong-code-12's rnd.py (classes of one word),
# rndi.py and rndp.py (plain ints, pointers), rnda.py and rndt.py (moving pointers, overlapping members, addresses,
# handlers), rndm.py (guarded divisions, unions, volatile objects, loop shapes) and rndg.py (goto, switch, counters
# that wrap, handlers that throw again). Each file says which forms it uses on purpose that C++98 leaves to the
# implementation or undefined and for which cppparse promises cl's result.
# Two sets:
#   fixed   seeds 1 to 60 of gen.py (10 functions each) and seeds 1 to 4 of each of the others (30 to 60 functions):
#           the same programs in every run. The seeds 1 to 60 of gen.py are also built at -O2 with --eh=sjlj.
#   new     120 seeds of gen.py and two of each of the others, numbered from the commit the tree is built on: the
#           first six hex digits of `git rev-parse HEAD`. While a release is being made that is the release
#           before it, so every run and every gate of one release meets the same programs, also after a seed it
#           found was entered in known.txt, and the next release meets new ones. Outside a git checkout: of the
#           CRC32 of crc32.txt. The log names every seed.
# The script names no exception model for them (but the setjmp builds above): the compiler takes its default or
# CPPPARSE_EH, so `harness.ps1 -Eh cl` runs the whole check in cl's model.
#   -Set fixed|new|all (default all)     -Exe <compiler> (default sandbox\cppparse.exe)
#   -Seeds gen:17,rndi:11193046001       only these programs, at the four levels; <generator>:<seed>:<model>:<levels
#                                        as digits> (gen:17:sjlj:2) is one build of the fixed set. A failure's line
#                                        ends with the -Seeds that repeats it
#   -Commit <hex>                        the new set of another commit (its first six hex digits or more), in
#                                        place of HEAD's
#   -Workers 4                           the processes that share the programs
#   -NoReduce                            does not reduce the failures     -Keep  keeps every program's files
#   -ReduceOracle                        reduces a program on which cl /Od stands alone too (not in the gate: it
#                                        takes a minute and such a program is no failure)
# Every compile by cppparse runs under Invoke-Guarded (guard.ps1; 3 GB, 120 s), every program too (1 GB, 20 s).
# The run starts only when no bench run is timing (guard.ps1, Wait-BenchAlone): its four workers would spoil it.
# A program FAILS when cppparse's build at a level writes other output or ends with another exit code than cl's
# ("DIFF", with the level and the numbers of the functions whose lines differ); when cppparse refuses it or the
# guard ends the compile ("COMPILE"); when its program is ended by the guard ("GUARD"); when it does not link
# ("LINK"); and when cl refuses the program or cl's own program fails ("GENERATOR": a fault of the generator).
# When cppparse's four levels agree with one another and only cl /Od differs, cl /O2 is asked as a second oracle
# and the line says which it sides with. "DIFF" at every level: cl /O2 prints what cl /Od prints (or a third
# output), and the program fails. "ORACLE": cl /O2 prints what cppparse prints at all four levels, so cl /Od stands
# alone: a fault of cl /Od, or a form outside what the two compilers promise in common. Such a program does not
# fail the check; it is printed, counted on the last line and reduced, and it wants a look: a fault of cl gets a
# line in known.txt, a form of the generator is mended there. sandbox\random\known.txt lists seeds that fail
# through an open row of docs\next-targets.md, each with the kind of its failure and its levels, and seeds where
# cl /Od stands alone (tag cl-Od): they are part of the fixed set, and a failure of the kind and at the levels the
# line names is printed as known and fails nothing; any other failure of the seed fails. A known seed that passes
# is named, so that the list shrinks. The first failure of each generator (a real one; an "ORACLE" program only
# with -ReduceOracle) is reduced by reduce.ps1 (it starts no
# candidate after 120 s) and the result printed; the files of every failure stay in out\random.
# The last line is "random: all programs as cl's" with exit code 0, or "random FAILED" with exit code 1.
param([string]$Exe = "", [string]$Set = "all", [string[]]$Seeds = @(), [string]$Commit = "", [int]$Workers = 4, [switch]$NoReduce, [switch]$ReduceOracle, [switch]$Keep, [string]$Linker = "",
      [string]$Jobs = "", [string]$Result = "")   # -Jobs, -Result: a worker's share and where it writes (the script starts its workers itself)
$compiler = $Exe
. "$PSScriptRoot\toolset.ps1"
. "$PSScriptRoot\guard.ps1"
$ErrorActionPreference = "Continue"
if ($compiler -eq "") { $compiler = "$Sandbox\cppparse.exe" }
$gens = "$Sandbox\random"
$out = "$Sandbox\out\random"
$rt = "$out\cppparse_rt.obj"
# a generator's functions per program, and how its programs are made (gen.py writes the file itself)
$kinds = [ordered]@{ gen = 10; rnd = 30; rndi = 60; rndp = 60; rnda = 40; rndt = 40; rndm = 40; rndg = 40 }

# ---- a worker: the programs of -Jobs, one line per program in -Result ----
# a line of -Jobs: generator, seed, set, levels (digits), model ("" or sjlj)
function Lines([string]$text) { return @(($text -replace "`r", "") -split "`n") }
# the functions whose lines differ: the first word of a line is the function's name or number
function Differing([string]$want, [string]$got) {
    $w = Lines $want; $g = Lines $got; $names = @()
    for ($i = 0; $i -lt [Math]::Max($w.Count, $g.Count); $i++) {
        if ($i -lt $w.Count -and $i -lt $g.Count -and $w[$i] -ceq $g[$i]) { continue }
        $line = if ($i -lt $w.Count -and $w[$i] -ne "") { $w[$i] } elseif ($i -lt $g.Count) { $g[$i] } else { "" }
        $n = (($line -split '[ :]')[0]).TrimStart('f')
        if ($n -ne "" -and $names -notcontains $n) { $names += $n }
    }
    if ($names.Count -gt 12) { return (($names | Select-Object -First 12) -join ' ') + " and $($names.Count - 12) more" }
    return ($names -join ' ')
}
# a program's file name: the generator and the seed, the model and the levels where they are not the usual ones, so
# that two builds of one seed never share their files
function Program-Name([string]$gen, [string]$seed, [string]$model, [string]$levels) {
    return "${gen}_$seed$(if ($model -ne '') { "_$model" })$(if ($levels -ne '0123') { "_L$levels" })"
}
function Run-Program([string]$Program) {
    $null = Invoke-Guarded $Program @() 1GB 20 50
    return @{ Out = $script:guardOut; Err = $script:guardErr; Code = $script:guardRc; Why = $script:guardWhy }
}
function Same($a, $b) { return ($a.Out -ceq $b.Out -and $a.Err -ceq $b.Err -and $a.Code -eq $b.Code) }
function Run-Job([string]$gen, [string]$seed, [string]$set, [string]$levels, [string]$model, [string]$dir) {
    $name = Program-Name $gen $seed $model $levels
    $src = "$dir\$name.cpp"
    $failures = @()
    if ($gen -eq "gen") { $msg = & python "$gens\gen.py" $seed $kinds[$gen] $src 2>&1 | Out-String }
    else { $text = & python "$gens\$gen.py" $seed $kinds[$gen] 2>&1 | Out-String; [IO.File]::WriteAllText($src, $text) }
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $src)) { return @("GENERATOR|-|python could not run $gen.py") }
    $msg = & $cl /nologo /c /EHsc /W0 /Od "/Fo$dir\${name}_cl.obj" $src 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { return @("GENERATOR|-|cl refuses the program: " + ((Lines $msg | Where-Object { $_ -match 'error' } | Select-Object -First 1) -replace '\|', '/')) }
    $lo = Link-Program @("$dir\${name}_cl.obj") "$dir\${name}_cl.exe" | Out-String
    if ($LASTEXITCODE -ne 0) { return @("GENERATOR|-|cl's object does not link") }
    $want = Run-Program "$dir\${name}_cl.exe"
    if ($want.Code -ne 0) { return @("GENERATOR|-|cl's program ends with $($want.Code)$(if ($want.Why) { " ($($want.Why))" })") }
    $got = @{}
    foreach ($l in $levels.ToCharArray()) {
        $nm = "${name}_O$l"
        $a = @("--compile6", "-O$l", "--obj", "--msvc-mangling", "-q"); if ($model -ne "") { $a += "--eh=$model" }
        $c6 = Invoke-Guarded $compiler ($a + @("-I", "$RepositoryRoot\include", "-o", $dir, "-n", $nm, $src)) 3GB 120 50
        if ($script:guardRc -ne 0 -or -not (Test-Path "$dir\${nm}6.obj")) {
            $first = (Lines $c6 | Where-Object { $_ -match 'error|internal|RUNAWAY' } | Select-Object -First 1) -replace '\|', '/'
            $failures += "COMPILE|-O$l|exit code $($script:guardRc): $first"; continue
        }
        $lo = Link-Program @("$dir\${nm}6.obj", $rt) "$dir\$nm.exe" | Out-String
        if ($LASTEXITCODE -ne 0) { $failures += "LINK|-O$l|" + ((Lines $lo | Where-Object { $_ -match 'error' } | Select-Object -First 1) -replace '\|', '/'); continue }
        $r = Run-Program "$dir\$nm.exe"; $got["$l"] = $r
        if ($r.Code -eq $GuardKilled) { $failures += "GUARD|-O$l|the program was ended ($($r.Why))"; continue }
        if (-not (Same $r $want)) {
            [IO.File]::WriteAllText("$dir\$nm.want.txt", $want.Out + $want.Err); [IO.File]::WriteAllText("$dir\$nm.got.txt", $r.Out + $r.Err)
            $failures += "DIFF|-O$l|cl exit $($want.Code), cppparse exit $($r.Code); functions $(Differing ($want.Out + $want.Err) ($r.Out + $r.Err))"
        }
    }
    # cppparse's levels agree with one another and only cl /Od differs: cl /O2 as a second oracle
    $diffs = @($failures | Where-Object { $_ -like "DIFF|*" })
    if ($levels.Length -gt 1 -and $diffs.Count -eq $levels.Length -and $failures.Count -eq $diffs.Count) {
        $first = $got[$levels.Substring(0, 1)]; $agree = $true
        foreach ($l in $levels.ToCharArray()) { if (-not (Same $got["$l"] $first)) { $agree = $false } }
        if ($agree) {
            $second = "cl /O2 could not be asked"
            $msg = & $cl /nologo /c /EHsc /W0 /O2 "/Fo$dir\${name}_cl2.obj" $src 2>&1 | Out-String
            if ($LASTEXITCODE -eq 0) {
                $lo = Link-Program @("$dir\${name}_cl2.obj") "$dir\${name}_cl2.exe" | Out-String
                if ($LASTEXITCODE -eq 0) {
                    $o2 = Run-Program "$dir\${name}_cl2.exe"
                    if (Same $o2 $first) { return @("ORACLE|all|cl /Od alone differs: cl /O2 prints what cppparse prints at every level; $(($diffs[0] -split '\|')[2])") }
                    $second = if (Same $o2 $want) { "cl /O2 prints what cl /Od prints" } else { "cl /O2 prints a third output" }
                }
            }
            return @("DIFF|all|cppparse's levels agree with one another and differ from cl /Od; $second; $(($diffs[0] -split '\|')[2])")
        }
    }
    if ($failures.Count -eq 0 -and -not $Keep) { Remove-Item "$dir\$name*" -ErrorAction SilentlyContinue }
    return $failures
}
# a line of -Result; tried again when the file is held for a moment, so that no program's line is lost
function Put([string]$line) {
    for ($i = 0; $i -lt 20; $i++) { try { Add-Content $Result $line -ErrorAction Stop; return } catch { Start-Sleep -Milliseconds 100 } }
    Write-Host "random: could not write to $Result"; exit 3
}
if ($Jobs -ne "") {
    $dir = Split-Path $Result -Parent
    foreach ($j in Get-Content $Jobs) {
        $gen, $seed, $which, $levels, $mod = $j -split ','
        $sw = [Diagnostics.Stopwatch]::StartNew()
        $f = @(Run-Job $gen $seed $which $levels $mod $dir)
        $secs = "{0:N1}" -f $sw.Elapsed.TotalSeconds
        if ($f.Count -eq 0) { Put "same|$j|$secs" } else { foreach ($x in $f) { Put "$x|$j|$secs" } }
    }
    Put "end"
    exit 0
}

# ---- the run ----
function Stop-Run([string]$why) { Write-Host "random: $why"; Write-Host "random FAILED"; exit 1 }
if (-not (Test-Path $compiler)) { Stop-Run "no compiler $compiler" }
$null = Wait-BenchAlone
$compiler = (Resolve-Path $compiler).Path
if ($Set -notin @("fixed", "new", "all")) { Stop-Run "-Set fixed, new or all" }
$started = Get-Date
Remove-Item $out -Recurse -Force -ErrorAction SilentlyContinue
if (Test-Path $out) { Stop-Run "$out could not be emptied (a program of an earlier run still holds a file?)" }
New-Item -ItemType Directory -Force $out | Out-Null
$msg = & $cl /nologo /c /EHsc /W3 "/Fo$rt" "$RepositoryRoot\runtime\cppparse_rt.cpp" 2>&1 | Out-String
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $rt)) { Write-Host $msg; Stop-Run "cl could not compile runtime\cppparse_rt.cpp" }
# the number of the new set
$from = "-Commit $Commit"; $number = ""
if ($Commit -match '^[0-9a-fA-F]{6,40}$') { $number = $Commit.Substring(0, 6) }
elseif ($Commit -ne "") { Stop-Run "-Commit wants a commit's hash, its first six hex digits or more" }
else {
    $eap = $ErrorActionPreference; $ErrorActionPreference = "SilentlyContinue"
    $t = ""; try { $t = "$(& git -C $RepositoryRoot rev-parse HEAD 2>$null)".Trim() } catch { $t = "" }
    $ok = ($LASTEXITCODE -eq 0 -and $t -match '^[0-9a-f]{40}$')
    $ErrorActionPreference = $eap
    if ($ok) { $number = $t.Substring(0, 6); $from = "git rev-parse HEAD, $t" }
    else {
        $t = "$(& python -c "import sys, zlib; print('%08x' % (zlib.crc32(open(sys.argv[1], 'rb').read()) & 0xffffffff))" "$RepositoryRoot\crc32.txt" 2>$null)".Trim()
        if ($t -match '^[0-9a-f]{8}$') { $number = $t.Substring(0, 6); $from = "no git commit here: the CRC32 of crc32.txt, $t" }
    }
}
if ($number -notmatch '^[0-9a-fA-F]{6}$') { Stop-Run "no number for the new set (git rev-parse HEAD fails and crc32.txt cannot be read; -Commit <hash> names one)" }
$base = [Convert]::ToInt64($number, 16) * 1000
if ($base -eq 0) { $base = 16777216000 }   # commit 000000: its seeds would be the fixed set's
# known.txt: seeds that fail through an open row, or where cl /Od stands alone. A line: generator, seed, the row or
# "cl-Od", the kind of failure, its levels ("all", or -O1,-O2,-O3), then where wanted the exception model the line
# is for (sjlj) and f=<the functions that differ, with commas>. A cl-Od line needs no more: its kind is ORACLE at
# "all". A seed may have several lines (a DIFF at some levels, a GUARD at others). Only a failure of a line's kind
# at one of its levels in its model, and where the line names functions in no other function, is known; any other
# failure of the seed fails as it would without the line
$known = @{}; $n = 0
foreach ($l in @(Get-Content "$gens\known.txt" -ErrorAction SilentlyContinue)) {
    $n++
    if ($l -match '^\s*(#|$)') { continue }
    $f = @($l.Trim() -split '\s+')
    if ($f.Count -ge 3 -and $f[2] -eq "cl-Od" -and $f.Count -eq 3) { $f += @("ORACLE", "all") }
    $m = ""; $fnList = $null; $odd = $false
    foreach ($x in @($f | Select-Object -Skip 5)) { if ($x -match '^f=(\d+(,\d+)*)$') { $fnList = @($Matches[1] -split ',') } elseif ($m -eq "" -and $x -match '^[a-z]+$') { $m = $x } else { $odd = $true } }
    if ($f.Count -lt 5 -or $odd -or -not $kinds.Contains($f[0]) -or $f[1] -notmatch '^\d+$' -or $f[3] -notin @("DIFF", "COMPILE", "GUARD", "LINK", "ORACLE")) { Stop-Run "known.txt line ${n}: '<generator> <seed> <row> <DIFF|COMPILE|GUARD|LINK> <levels> [<model>] [f=<functions>]' or '<generator> <seed> cl-Od' wanted" }
    $key = "$($f[0]):$($f[1]):$m"
    if (-not $known.ContainsKey($key)) { $known[$key] = @() }
    $known[$key] += @{ Tag = $f[2]; Kind = $f[3]; Levels = @($f[4] -split ','); Functions = $fnList }
}
# the programs: generator, seed, set, levels (digits), model
$programs = New-Object System.Collections.ArrayList
function Add-Program([string]$g, $n, [string]$which, [string]$levels, [string]$mod) {
    foreach ($p in $programs) { $q = $p -split ','; if ($q[0] -eq $g -and $q[1] -eq "$n" -and $q[3] -eq $levels -and $q[4] -eq $mod) { return } }
    $null = $programs.Add("$g,$n,$which,$levels,$mod")
}
if ($Seeds.Count -ne 0) {
    foreach ($s in @($Seeds | ForEach-Object { $_ -split ',' } | Where-Object { $_ })) {
        $g, $n, $m, $lv = $s -split ':'
        if (-not $kinds.Contains("$g") -or "$n" -notmatch '^\d+$' -or ("$lv" -ne "" -and "$lv" -notmatch '^[0-3]+$')) { Stop-Run "-Seeds wants <generator>:<seed>[:<model>[:<levels as digits>]], the generators are $($kinds.Keys -join ', ') ('$s')" }
        Add-Program $g $n "named" $(if ("$lv" -ne "") { $lv } else { "0123" }) "$m"
    }
    Write-Host "=== random: $($programs.Count) program(s) named by -Seeds, compiler $compiler ==="
} else {
    if ($Set -ne "new") {
        foreach ($n in 1..60) { Add-Program "gen" $n "fixed" "0123" "" }
        foreach ($g in @($kinds.Keys | Where-Object { $_ -ne "gen" })) { foreach ($n in 1..4) { Add-Program $g $n "fixed" "0123" "" } }
        foreach ($n in 1..60) { Add-Program "gen" $n "fixed" "2" "sjlj" }
        foreach ($k in @($known.Keys | Sort-Object)) { $g, $n, $m = $k -split ':'; Add-Program $g $n "fixed" "0123" $m }   # (a model's line: all four levels in that model)
    }
    if ($Set -ne "fixed") {
        foreach ($n in 1..120) { Add-Program "gen" ($base + $n) "new" "0123" "" }
        foreach ($g in @($kinds.Keys | Where-Object { $_ -ne "gen" })) { foreach ($n in 1..2) { Add-Program $g ($base + $n) "new" "0123" "" } }
    }
    Write-Host "=== random: $($programs.Count) programs, compiler $compiler ==="
    if ($Set -ne "new") { Write-Host "fixed set: gen 1 to 60 (also at -O2 --eh=sjlj); $(@($kinds.Keys | Where-Object { $_ -ne 'gen' }) -join ', ') 1 to 4 each; the $($known.Count) seed(s) of known.txt" }
    if ($Set -ne "fixed") {
        Write-Host "new set ($from): gen $($base + 1) to $($base + 120); the others $($base + 1) and $($base + 2) each. -Commit $number runs this set again, -Seeds <generator>:<seed> one program"
    }
}
if ($programs.Count -eq 0) { Stop-Run "no program to run" }
$model = if ($env:CPPPARSE_EH) { $env:CPPPARSE_EH } else { "the compiler's default" }
Write-Host "exception model: $model (CPPPARSE_EH); levels -O0 to -O3 against cl /Od"
# the workers: the programs dealt out in turn, so that each gets its share of the large ones
$Workers = [Math]::Max(1, [Math]::Min($Workers, $programs.Count))
$procs = @()
for ($w = 0; $w -lt $Workers; $w++) {
    $dir = "$out\w$w"; New-Item -ItemType Directory -Force $dir | Out-Null
    $mine = @(); for ($i = $w; $i -lt $programs.Count; $i += $Workers) { $mine += $programs[$i] }
    Set-Content -Encoding ascii "$dir\jobs.txt" $mine
    $al = "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`" -Exe `"$compiler`" -Jobs `"$dir\jobs.txt`" -Result `"$dir\result.txt`"" + $(if ($Keep) { " -Keep" } else { "" }) + $(if ($Linker -ne "") { " -Linker $Linker" } else { "" })
    $p = Start-Process -FilePath "powershell.exe" -ArgumentList $al -NoNewWindow -PassThru -RedirectStandardOutput "$dir\worker.txt" -RedirectStandardError "$dir\worker.err.txt"
    $null = $p.Handle; $procs += $p
}
foreach ($p in $procs) { $p.WaitForExit() }
# the results: every program must have its line
$same = @{}; $bad = @(); $knownBad = @(); $knownGood = @(); $incomplete = @(); $alone = @()
foreach ($g in $kinds.Keys) { $same[$g] = 0 }
$reduce = @{}   # a generator's first failure that can be reduced: a real one before one where cl /Od stands alone
$seen = @{}
for ($w = 0; $w -lt $Workers; $w++) {
    $lines = @(Get-Content "$out\w$w\result.txt" -ErrorAction SilentlyContinue)
    if ($lines.Count -eq 0 -or $lines[-1] -ne "end") { $incomplete += "worker $w did not finish ($(@(Get-Content "$out\w$w\worker.err.txt", "$out\w$w\worker.txt" -ErrorAction SilentlyContinue | Select-Object -First 2) -join ' '))" }
    foreach ($l in $lines) {
        if ($l -eq "end") { continue }
        $f = $l -split '\|'
        $job = if ($f[0] -eq "same") { $f[1] } else { $f[3] }
        $gen, $seed, $which, $levels, $mod = $job -split ','
        if (-not $kinds.Contains("$gen")) { $incomplete += "worker ${w}: a line that is no result: $l"; continue }
        $seen[$job] = 1
        $key = "${gen}:${seed}:$mod"
        if ($f[0] -eq "same") { $same[$gen]++; if ($known.ContainsKey($key) -and $levels -eq "0123") { $knownGood += "$gen $seed ($($known[$key][0].Tag))" }; continue }
        $again = "${gen}:$seed$(if ($mod -ne '' -or $levels -ne '0123') { ":${mod}:$levels" })"
        $text = "{0,-9} {1} seed {2} ({3} set{4}) {5}: {6}  (-Seeds {7})" -f $f[0], $gen, $seed, $which, $(if ($mod) { ", --eh=$mod" } else { "" }), $f[1], $f[2], $again
        $tag = ""
        if ($known.ContainsKey($key)) {
            # the functions of this failure, where its line tells them all
            $fns = if ($f[2] -match 'functions ((\d+ ?)+)$') { @($Matches[1].Trim() -split ' ') } else { $null }
            foreach ($k in $known[$key]) {
                if ($k.Kind -ne $f[0] -or $k.Levels -notcontains $f[1]) { continue }
                if ($k.Functions) { if ($null -eq $fns -or @($fns | Where-Object { $k.Functions -notcontains $_ }).Count -ne 0) { continue } }
                $tag = $k.Tag; break
            }
        }
        if ($tag -ne "") { $knownBad += "$text  [known.txt: $tag]"; continue }
        if ($f[0] -eq "ORACLE") { $alone += $text } else { $bad += $text }
        if ($f[0] -in @("DIFF", "COMPILE") -and (-not $reduce.ContainsKey($gen) -or $reduce[$gen].Kind -eq "ORACLE") -or ($f[0] -eq "ORACLE" -and $ReduceOracle -and -not $reduce.ContainsKey($gen))) { $reduce[$gen] = @{ Seed = $seed; Model = $mod; Levels = $levels; Kind = $f[0]; Level = $f[1]; Detail = $f[2]; Dir = "$out\w$w" } }
    }
}
foreach ($p in $programs) { if (-not $seen.ContainsKey($p)) { $incomplete += "no result for the program $p" } }
$total = 0; foreach ($g in $kinds.Keys) { $total += $same[$g] }
Write-Host ("programs as cl's at every level asked: {0} of {1} ({2})" -f $total, $programs.Count, (($kinds.Keys | Where-Object { $same[$_] -ne 0 } | ForEach-Object { "$_ $($same[$_])" }) -join ", "))
foreach ($x in $knownBad) { Write-Host "  known $x" }
foreach ($x in $knownGood) { Write-Host "  note a seed of known.txt passes: $x; when its row is fixed, take the line out" }
foreach ($x in $alone) { Write-Host "  cl   $x" }
foreach ($x in $bad) { Write-Host "  FAIL $x" }
foreach ($x in $incomplete) { Write-Host "  FAIL $x" }
# the first failure of each generator that can be reduced
if (-not $NoReduce) {
    foreach ($g in @($reduce.Keys | Sort-Object { $reduce[$_].Kind -eq "ORACLE" })) {
        $j = $reduce[$g]
        $lvl = if ($j.Level -eq "all") { "-O0" } else { $j.Level }
        $fn = if ($j.Detail -match 'functions (\d+)') { $Matches[1] } else { "" }
        $name = Program-Name $g $j.Seed $j.Model $j.Levels
        $a = @("-NoProfile", "-ExecutionPolicy", "Bypass", "-File", "$PSScriptRoot\reduce.ps1", "-Source", "$($j.Dir)\$name.cpp", "-Opt", $lvl, "-Exe", $compiler, "-Kind", $(if ($j.Kind -eq "COMPILE") { "compile" } else { "diff" }), "-Seconds", "120", "-Out", "$out\reduced-$name.cpp")
        if ($fn -ne "") { $a += @("-Function", $fn) }
        if ($j.Model -ne "") { $a += @("-Eh", $j.Model) }
        Write-Host "--- reduced: $g seed $($j.Seed) $lvl$(if ($fn -ne '') { ", function $fn" }) (out\random\reduced-$name.cpp) ---"
        & powershell @a | ForEach-Object { Write-Host "    $_" }
    }
}
$secs = ((Get-Date) - $started).TotalSeconds
if ($bad.Count -ne 0 -or $incomplete.Count -ne 0) { Write-Host ("random FAILED: {0} failure(s) in {1} program(s); {2:N0} s; the files are in {3}" -f ($bad.Count + $incomplete.Count), $programs.Count, $secs, $out); exit 1 }
Write-Host ("random: all programs as cl's ({0} programs{1}{2}; {3:N0} s)" -f $programs.Count, $(if ($knownBad.Count) { ", $($knownBad.Count) line(s) of known seeds" } else { "" }), $(if ($alone.Count) { ", $($alone.Count) where cl /Od stands alone: look at them" } else { "" }), $secs)
exit 0
