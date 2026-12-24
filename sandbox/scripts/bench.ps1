# bench.ps1 - the benchmark check (the harness's check "bench"): is the code cppparse writes slower, or larger, than
# the code the release before wrote; and is the compiler itself, built by itself, slower. It compares a build with
# sandbox\bench\baseline.txt and says "bench: passed", or what was lost, or that the baseline is stale.
#
# What is measured
#   1. Kernel times. examples\bench holds twelve programs of small kernels (179 in all; bench.h times one: the least
#      of nine samples of 20 ms). Fifteen kernels out of ten of the programs are the gate set (below): each stands
#      for a loss a later phase means to mend, or for something that is good today and must stay so. cl /O2 builds
#      each program once; its kernel runs twelve times and the least time stands for the machine's speed on that
#      kernel. cppparse builds the program at -O2 --eh=table, and its kernel is timed at sixteen
#      places: the kernel function's body is moved by 0, 4, 8 and 12 bytes (nops.py puts nops behind the prologue in
#      the listing, cppparse's own assembler makes the object), and each of the four objects is linked behind a pad
#      of 0, 16, 32 and 48 bytes of code. One run at each place, the least counts. Where a tight loop lies changes
#      its time by up to a half; the least of sixteen places takes that out for all but two kernels of the set.
#      A kernel's figure is r = cppparse's least time / cl's least time. Every run's checksum must be cl's.
#      The timing goes in four rounds over the set, one shift a round (a visit: cl's program three times, then the
#      four pads), so that a kernel's runs are spread over the whole of it. The processor steps down by 3, 6 or 9 %
#      while another core works, for a run or for a minute, and the least time is the full speed only when some
#      run of each program had it: a visit in which cl's program stayed more than 2.5 % above its best is made
#      again, at most twice. cl's program is the same bytes in every run, so its time tells what the machine did.
#   2. Code bytes: the code sections of the ten kernel objects cppparse writes. These are exact.
#   3. The compiler as a program: sandbox\cppparse.exe (built by cl /O2) and out\selfhost\cppparse-self.exe (built
#      by itself at -O2: selfhost.ps1 -Lvl 2 leaves it) compile sandbox\bench\unit.i at -O2 with --listing=none,
#      three times in turn. unit.i is one unit, frozen: what cppparse -E prints for cppparse\middle\Optimizer.cpp of
#      release 6.1.58 (it has the extension .i so that a folder scan does not read it). q = the self-built
#      compiler's least time / the cl-built one's; the two objects must be the same bytes. Beside it the size of
#      the two exes' .text sections, as a ratio.
#   The shift moves the kernel's own function. Where a kernel's time is in a function of a section of its own (the
#   library's templates: str.copy_buf's copy, str.sort, cont.map_insert), that function lies where the pads and the
#   16 bytes a shifted object may grow put it: four places, not sixteen.
#   Every timed program runs alone on one logical processor at high priority: the last physical core, found from
#   the machine (a program that could not be put there is a failure). The script holds a mutex of the machine while it times (guard.ps1), which harness.ps1 and random.ps1
#   wait for before a check, and it first waits, ten minutes at most, until no cppparse, cl or link runs and less than
#   one processor is busy. A machine that stays busy makes the check "skipped: machine busy", which is not a pass.
#   The variables CPPPARSE_VERIFY, CPPPARSE_LIST, CPPPARSE_G, CPPPARSE_EH and CPPPARSE_RT are taken out of the
#   script's environment: it times one build, the same in every run.
#
# The rule, with d(k) = r(k) now / r(k) in the baseline and D the geometric mean of d over the set
#   A loss (the check fails): D above 1.02; one d(k) above 1.12; the code bytes of the ten objects together more
#       than 2 % up, or of one object more than 10 %; q more than 4 % up; the .text ratio more than 3 % up.
#   A gain (the check fails with "the baseline is stale"): the same margins the other way. A loss could otherwise
#       hide behind an earlier gain. `bench.ps1 -Write` then writes the figures that moved, and the baseline goes
#       into the commit that brings the gain. Inside the harness the check only compares.
#   A second look before either: a kernel outside its margin is measured again at 64 places (its body moved by 0
#       to 15 bytes, behind each pad) against 32 runs of cl's program, and counts only when it is still outside the
#       baseline's figure for 64 places; the set is measured a second time and each kernel's least of both counts;
#       q gets five more rounds. Code bytes are exact and get none.
#   Else it passes and the baseline stays: small steps add up against one baseline until they cross a margin.
#   A differing checksum, a failed build or run, a kernel the baseline does not know: a failure, each with its line.
#   A baseline written on another processor makes the check "skipped: baseline of <processor>" (exit code 77, as
#   a check that needs GRIDE where there is none); -RequireBench makes every skip a failure: the gate of the
#   machine the baseline was written on. A baseline written with another cl is a failure: cl is pinned.
#
# The baseline: sandbox\bench\baseline.txt, written by -Write only. A line per kernel (r at the sixteen places and
# at all 64, the two least times in microseconds, the checksum), per object (its code bytes), one for q and one
# for the .text ratio; each line ends with the release that wrote it. -Write rewrites only what moved beyond a
# gain margin: a kernel that gained (and, when the set gained, every kernel with d below 0.98 at the sixteen places
# and at the 64), the objects that became smaller when the bytes fell, q, the .text ratio. Every other line keeps its figure, so that a rewrite
# for one gain does not accept a small loss elsewhere. -Write refuses while there is a loss beyond the rule, and
# when the build would be outside the baseline with the new lines in it; it then writes nothing. A
# loss is accepted only on the user's word, and its line then names the row of docs\next-targets.md that
# records the decision: -Accept <kernel>,..|set|bytes|q|text -Row G<n>. -Write -Anew writes every line (the first
# baseline, another machine, another cl).
#
#   -Exe <compiler>      the cl-built compiler (default sandbox\cppparse.exe). A compiler of before release 6.1.61
#                        (no --listing) can be named: its listings are then written and not read
#   -Self <compiler>     the self-built one (default out\selfhost\cppparse-self.exe, which must be the -O2 build of
#                        the same release). With -Exe and no -Self the compiler as a program is not timed
#   -NoUnit              does not time the compiler as a program (no verdict then)
#   -Only <kernel>,..    these kernels of the set only (no verdict; for a look by hand)
#   -Level <n>           the kernels at -O<n> in place of -O2 (by hand; the table shows them against the baseline
#                        of -O2, nothing is judged)
#   -All                 every kernel of the twelve programs, twice behind each of the four pads, against eight
#                        runs of cl's program: the ratio of each, the geometric mean and the median of each group
#                        and of all; out\bench\all.csv. No baseline, no verdict: the finer measure at the end of
#                        a phase (the kernels' bodies are not moved, so a single kernel's figure has its place in it)
#   -SelfTest            runs the check, then the rule on changed copies of the baseline (a kernel 20 % above and
#                        one 20 % below, the set 3 % above, 1 % and 3 % below, an object's bytes, all bytes, q both
#                        ways, the .text ratio, a checksum, a kernel the set has not, another processor) and
#                        requires each to be found, and that a process the script starts sees none of the
#                        variables above. Not covered: -Write itself, the skips' exit code, -RequireBench
#   -Keep                keeps the programs of the places (out\bench\place)
# Every cppparse.exe and every program runs under Invoke-Guarded (guard.ps1: 3 GB and 120 s a compile, 300 s the
# unit; 1 GB a program). The last line is "bench: passed ..." with exit code 0, "bench FAILED: ..." with 1, or
# "skipped: ..." with 77. A commit that changes the optimiser, the back end or the library quotes the line
# "bench: passed ..." in its message.
param([string]$Exe = "", [string]$Self = "", [switch]$Write, [switch]$Anew, [string[]]$Accept = @(), [string]$Row = "", [switch]$All, [int]$Level = 2,
      [switch]$SelfTest, [switch]$RequireBench, [string]$Baseline = "", [string[]]$Only = @(), [switch]$NoUnit, [switch]$Keep)
$compiler = $Exe; $selfBuilt = $Self; $baseFile = $Baseline
$Linker = "ms"   # Microsoft's link, whatever CPPPARSE_LINKER says: the pads and the check of them are made for it
if ($SelfTest) { $env:CPPPARSE_VERIFY = "1"; $env:CPPPARSE_LIST = "all" }   # the script must take them out again
. "$PSScriptRoot\toolset.ps1"
. "$PSScriptRoot\guard.ps1"
$ErrorActionPreference = "Continue"
$inv = [Globalization.CultureInfo]::InvariantCulture
$root = $RepositoryRoot
$kdir = "$root\examples\bench"
$w = "$Sandbox\out\bench"
$unit = "$Sandbox\bench\unit.i"
if ($baseFile -eq "") { $baseFile = "$Sandbox\bench\baseline.txt" }
$named = ($compiler -ne "")
if ($compiler -eq "") { $compiler = "$Sandbox\cppparse.exe" }
$selfDefault = ($selfBuilt -eq "")
if ($selfDefault) { $selfBuilt = "$Sandbox\out\selfhost\cppparse-self.exe" }
$Only = @($Only | ForEach-Object { $_ -split ',' } | Where-Object { $_ })
$Accept = @($Accept | ForEach-Object { $_ -split ',' } | Where-Object { $_ })
# the gate set: kernel, the function that holds it. struct.copy16 stands for block copies; struct.swap, which the
# design named, is not in the set: cppparse's code swaps through a temporary on the stack, and whether a store
# there meets a load of the array (their addresses the same in the low twelve bits) depends on where the system
# puts the stack of that process. Its time against cl's was 7.0 or 7.5 from one run of the check to the next
$gateSet = [ordered]@{
    "int.sum_index" = "k_sum_index"; "int.crc32" = "k_crc32"; "int.divmod" = "k_divmod"; "fp.horner" = "k_horner"; "fp.matmul_ijk" = "k_matmul_ijk"
    "call.small_class" = "k_small_class"; "call.fib" = "k_fib"; "struct.copy16" = "k_copy16"; "br.switch_dense" = "k_switch_dense"; "virt.mixed" = "k_virt_mixed"
    "str.copy_buf" = "k_copy_buf"; "str.sort" = "k_sort"; "cont.map_insert" = "k_map_insert"; "eh.dtor_in_loop" = "k_dtor_in_loop"; "mix.dm_mul" = "k_dm_mul"
}
$stemOf = [ordered]@{ int = "k_int"; fp = "k_fp"; call = "k_call"; virt = "k_virt"; struct = "k_struct"; br = "k_branch"; str = "k_str"; cont = "k_cont"; mem = "k_mem"; eh = "k_eh"; mix = "k_mix"; io = "k_io" }
function Get-Stem([string]$kernel) { return $stemOf[($kernel -split '\.')[0]] }
$pads = @(0, 16, 32, 48)
$shifts16 = @(0, 4, 8, 12); $clRuns16 = 12
$shifts64 = @(0..15);       $clRuns64 = 32
$unitRounds = 3; $unitMore = 5
$sampleMs = "20"
$lim = @{ Set = 0.02; Kernel = 0.12; Bytes = 0.02; Object = 0.10; Q = 0.04; Text = 0.03 }
$busyLimit = 1.0      # processors busy before the timing: more is "machine busy"
$quietSeconds = 600   # how long the script waits for a quiet machine
$problems = @()       # failed builds and runs, differing checksums: each a failure
$unpinned = 0         # timed programs that could not be put on the timing processor at high priority

function Stop-Bench([string]$why) { Write-Host "bench FAILED: $why"; Leave-BenchAlone; exit 1 }
function Skip-Bench([string]$why) {
    if ($RequireBench) { Stop-Bench "-RequireBench, and the check cannot run: $why" }
    Write-Host "skipped: $why"; Leave-BenchAlone; exit 77
}
function Num([string]$s) { return [double]::Parse($s, $inv) }
function Txt([double]$x, [string]$form = "F4") { return $x.ToString($form, $inv) }
function GeoMean($values) { $s = 0.0; $n = 0; foreach ($x in $values) { $s += [Math]::Log($x); $n++ }; if ($n -eq 0) { return 1.0 }; return [Math]::Exp($s / $n) }
function Median($values) { $a = @($values | Sort-Object); if ($a.Count -eq 0) { return 0.0 }; $m = [int][Math]::Floor($a.Count / 2); if ($a.Count % 2) { return $a[$m] }; return ($a[$m - 1] + $a[$m]) / 2 }
# the bytes of an object's code sections; the size of an image's .text section
function Get-ObjCode([string]$path) {
    $b = [IO.File]::ReadAllBytes($path)
    $n = [BitConverter]::ToUInt16($b, 2); $at = 20 + [BitConverter]::ToUInt16($b, 16); $sum = 0
    for ($i = 0; $i -lt $n; $i++) { $o = $at + 40 * $i; if ([BitConverter]::ToUInt32($b, $o + 36) -band 0x20) { $sum += [BitConverter]::ToUInt32($b, $o + 16) } }
    return $sum
}
# the SHA-1 of the bytes of an object's code sections
function Get-ObjCodeSha([string]$path) {
    $b = [IO.File]::ReadAllBytes($path)
    $n = [BitConverter]::ToUInt16($b, 2); $at = 20 + [BitConverter]::ToUInt16($b, 16)
    $sha = [Security.Cryptography.SHA1]::Create()
    for ($i = 0; $i -lt $n; $i++) {
        $o = $at + 40 * $i
        if ([BitConverter]::ToUInt32($b, $o + 36) -band 0x20) { $null = $sha.TransformBlock($b, [int][BitConverter]::ToUInt32($b, $o + 20), [int][BitConverter]::ToUInt32($b, $o + 16), $null, 0) }
    }
    $null = $sha.TransformFinalBlock($b, 0, 0)
    return ([BitConverter]::ToString($sha.Hash) -replace '-', '')
}
function Get-ExeText([string]$path) {
    $b = [IO.File]::ReadAllBytes($path)
    $pe = [BitConverter]::ToInt32($b, 0x3c); $n = [BitConverter]::ToUInt16($b, $pe + 6); $at = $pe + 24 + [BitConverter]::ToUInt16($b, $pe + 20)
    for ($i = 0; $i -lt $n; $i++) { $o = $at + 40 * $i; if ([Text.Encoding]::ASCII.GetString($b, $o, 8).TrimEnd([char]0) -ceq ".text") { return [long][BitConverter]::ToUInt32($b, $o + 8) } }
    return 0
}

# ---- the machine ----
foreach ($name in @("CPPPARSE_VERIFY", "CPPPARSE_LIST", "CPPPARSE_G", "CPPPARSE_EH", "CPPPARSE_RT")) {
    if (Test-Path "env:$name") { Write-Host "note: $name is set in the environment; the bench check times one build, so the variable is not used here"; Remove-Item "env:$name" }
}
$processors = @(Get-CimInstance Win32_Processor)
$cpuName = ("$($processors[0].Name)".Trim() -replace '\s+', ' ')
$logical = [Environment]::ProcessorCount
$cores = 0; foreach ($p in $processors) { $cores += $p.NumberOfCores }
$bit = if ($cores -gt 0 -and $logical -eq 2 * $cores) { $logical - 2 } else { $logical - 1 }
if ($bit -gt 62) { $bit = 62 }
$affinity = ([long]1) -shl $bit
$clVersion = if ((& $cl 2>&1 | Out-String) -match 'Version (\d+\.\d+\.\d+)') { $Matches[1] } else { "?" }
if (-not (Test-Path $compiler)) { Stop-Bench "no compiler $compiler" }
$compiler = (Resolve-Path $compiler).Path
$version = if ((Invoke-Guarded $compiler @("--version") 1GB 30 50) -match '(\d+\.\d+\.\d+)') { $Matches[1] } else { "?" }
$helpText = Invoke-Guarded $compiler @("--help") 1GB 30 50
$knowsListing = ($helpText -match '--listing=')
$listAsm = if ($knowsListing) { @("--listing=asm") } else { @() }
$listNone = if ($knowsListing) { @("--listing=none") } else { @() }
if (-not ("Cppparse.CpuTimes" -as [type])) {
    Add-Type -Namespace Cppparse -Name CpuTimes -MemberDefinition '[DllImport("kernel32.dll")] public static extern bool GetSystemTimes(out long idle, out long kernel, out long user);'
}
# how many processors' worth of work the machine does, over -Ms milliseconds
function Get-BusyProcessors([int]$Ms = 2000) {
    $i0 = [long]0; $k0 = [long]0; $u0 = [long]0; $i1 = [long]0; $k1 = [long]0; $u1 = [long]0
    $null = [Cppparse.CpuTimes]::GetSystemTimes([ref]$i0, [ref]$k0, [ref]$u0)
    Start-Sleep -Milliseconds $Ms
    $null = [Cppparse.CpuTimes]::GetSystemTimes([ref]$i1, [ref]$k1, [ref]$u1)
    $total = ($k1 - $k0) + ($u1 - $u0)
    if ($total -le 0) { return 0.0 }
    return (1.0 - ($i1 - $i0) / $total) * $logical
}
# "" when the machine is quiet, else what keeps it busy after -Seconds
function Wait-Quiet([int]$Seconds) {
    $sw = [Diagnostics.Stopwatch]::StartNew(); $said = $false
    while ($true) {
        # compilers and linkers at work (they end with their job; an MSBuild node or a language server that only
        # waits is not looked for by name: what it does shows in the processors' work)
        $others = @(Get-Process cppparse*, cl, link -ErrorAction SilentlyContinue | Where-Object { $_.Id -ne $PID })
        $why = ""
        if ($others.Count -ne 0) { $why = "$($others.Count) compiler or linker process(es) running ($((@($others | ForEach-Object { $_.ProcessName } | Sort-Object -Unique)) -join ', '))" }
        else { $busy = Get-BusyProcessors 2000; $script:busySeen = $busy; if ($busy -gt $busyLimit) { $why = ("{0:N1} processors busy" -f $busy) } }
        if ($why -eq "") { return "" }
        if ($sw.Elapsed.TotalSeconds -gt $Seconds) { return $why }
        if (-not $said) { Write-Host "waiting for a quiet machine: $why"; $said = $true }
        Start-Sleep -Seconds 5
    }
}

# ---- the baseline ----
function Pairs($fields, [int]$from) { $h = @{}; for ($i = $from; $i + 1 -lt $fields.Count; $i += 2) { $h[$fields[$i]] = $fields[$i + 1] }; return $h }
function Read-Baseline([string]$path) {
    if (-not (Test-Path $path)) { return $null }
    $b = @{ Machine = ""; Cl = ""; K = [ordered]@{}; Bytes = [ordered]@{}; Unit = $null; Text = $null }
    $n = 0
    foreach ($l in @(Get-Content $path)) {
        $n++
        if ($l -match '^\s*(#|$)') { continue }
        $f = @($l.Trim() -split '\s+')
        try {
            if ($f[0] -ceq "machine") { $b.Machine = ($l.Trim() -replace '^machine\s+', '') }
            elseif ($f[0] -ceq "cl") { $b.Cl = $f[1] }
            elseif ($f[0] -ceq "kernel") { $h = Pairs $f 2; $b.K[$f[1]] = @{ R16 = (Num $h.r16); R64 = (Num $h.r64); Cl = (Num $h.cl); Own = (Num $h.own); Sum = "$($h.sum)"; At = "$($h.at)"; Row = "$($h.row)" } }
            elseif ($f[0] -ceq "bytes") { $h = Pairs $f 2; $b.Bytes[$f[1]] = @{ Code = [long]$h.code; At = "$($h.at)"; Row = "$($h.row)" } }
            elseif ($f[0] -ceq "unit") { $h = Pairs $f 1; $b.Unit = @{ Q = (Num $h.q); Ref = (Num $h.ref); Own = (Num $h.self); At = "$($h.at)"; Row = "$($h.row)" } }
            elseif ($f[0] -ceq "text") { $h = Pairs $f 1; $b.Text = @{ Ratio = (Num $h.ratio); Ref = [long]$h.ref; Own = [long]$h.self; At = "$($h.at)"; Row = "$($h.row)" } }
            else { throw "unknown line" }
        } catch { Stop-Bench "$path line ${n}: '$l' cannot be read ($_)" }
    }
    return $b
}
function Tail($x) { return "at $($x.At)" + $(if ($x.Row) { " row $($x.Row)" } else { "" }) }
function Write-Baseline($b, [string]$path) {
    $t = @()
    $t += "# sandbox\bench\baseline.txt - the figures scripts\bench.ps1 compares a build with. Written by bench.ps1 -Write only:"
    $t += "# a line is rewritten when its figure gained beyond the margin, or lost on the user's word (it then names the row)."
    $t += "# kernel: r16, r64 = the kernel's time by cppparse -O2 over cl /O2's, the least of 16 and of 64 places; cl, own ="
    $t += "# the two least times of the 64 in microseconds; sum = its checksum. bytes: the code bytes of a kernel object."
    $t += "# unit: q = the self-built compiler's time on bench\unit.i over the cl-built one's, and the two in seconds."
    $t += "# text: the .text bytes of the two compilers and their ratio. at: the release that wrote the line."
    $t += "machine $($b.Machine)"
    $t += "cl $($b.Cl)"
    foreach ($k in $b.K.Keys) { $x = $b.K[$k]; $t += ("kernel {0} r16 {1} r64 {2} cl {3} own {4} sum {5} {6}" -f $k, (Txt $x.R16), (Txt $x.R64), (Txt $x.Cl), (Txt $x.Own), $x.Sum, (Tail $x)) }
    foreach ($s in $b.Bytes.Keys) { $x = $b.Bytes[$s]; $t += ("bytes {0} code {1} {2}" -f $s, $x.Code, (Tail $x)) }
    if ($b.Unit) { $x = $b.Unit; $t += ("unit q {0} ref {1} self {2} {3}" -f (Txt $x.Q), (Txt $x.Ref "F3"), (Txt $x.Own "F3"), (Tail $x)) }
    if ($b.Text) { $x = $b.Text; $t += ("text ratio {0} ref {1} self {2} {3}" -f (Txt $x.Ratio), $x.Ref, $x.Own, (Tail $x)) }
    [IO.File]::WriteAllText($path, (($t -join "`r`n") + "`r`n"), (New-Object Text.ASCIIEncoding))
}
function Copy-Baseline($b) {
    $c = @{ Machine = $b.Machine; Cl = $b.Cl; K = [ordered]@{}; Bytes = [ordered]@{}; Unit = $null; Text = $null }
    foreach ($k in $b.K.Keys) { $c.K[$k] = $b.K[$k].Clone() }
    foreach ($s in $b.Bytes.Keys) { $c.Bytes[$s] = $b.Bytes[$s].Clone() }
    if ($b.Unit) { $c.Unit = $b.Unit.Clone() }
    if ($b.Text) { $c.Text = $b.Text.Clone() }
    return $c
}
# "" or why this machine cannot be judged by the baseline (a skip); a baseline of another cl is a failure
function Test-Machine($b) {
    if ($b.Machine -cne $cpuName) { return "baseline of $($b.Machine) (this machine: $cpuName); bench.ps1 -Write -Anew writes one for it" }
    return ""
}

# ---- building ----
function Lines([string]$text) { return @(($text -replace "`r", "") -split "`n") }
# the sources of a program and its include folders
function Get-Sources([string]$stem) {
    $s = @{ Sources = @("$kdir\$stem.cpp"); Include = @($kdir) }
    if ($stem -eq "k_mix") { $s.Sources += "$root\examples\sample-matrix\matrix.cpp"; $s.Include += $root }
    return $s
}
$built = @{}   # a program's objects by cppparse: Main, Asm, Extra; and cl's program: Ref
function Build-Stem([string]$stem) {
    if ($built.Contains($stem)) { return }
    $s = Get-Sources $stem
    $b = @{ Main = "$w\${stem}6.obj"; Asm = "$w\${stem}6.asm"; Extra = @(); Ref = "$w\${stem}_cl.exe"; Ok = $true }
    # cl /O2
    $objects = @(); $i = 0
    foreach ($src in $s.Sources) {
        $nm = if ($i -eq 0) { "${stem}_cl" } else { "${stem}_cl_x$i" }; $i++
        $incs = @(); foreach ($x in $s.Include) { $incs += "/I$x" }
        $msg = & $cl /nologo /c /EHsc /W3 /O2 @incs "/Fo$w\$nm.obj" $src 2>&1 | Out-String
        if ($LASTEXITCODE -ne 0) { $script:problems += "cl refuses ${src}: $((Lines $msg | Where-Object { $_ -match 'error' } | Select-Object -First 1))"; $b.Ok = $false }
        $objects += "$w\$nm.obj"
    }
    if ($b.Ok) { $lo = Link-Program $objects $b.Ref | Out-String; if ($LASTEXITCODE -ne 0) { $script:problems += "cl's objects of $stem do not link: $((Lines $lo | Where-Object { $_ -match 'error' } | Select-Object -First 1))"; $b.Ok = $false } }
    # cppparse; its library's compiled part where the program uses streams
    $sources = @($s.Sources); if ($stem -eq "k_io") { $sources += "$root\libcpp\iostream.cpp" }
    $i = 0
    foreach ($src in $sources) {
        $nm = if ($i -eq 0) { $stem } else { "${stem}_x$i" }; $i++
        $incs = @("-I", "$root\include"); foreach ($x in $s.Include) { $incs += @("-I", $x) }
        Remove-Item "$w\${nm}6.obj", "$w\${nm}6.asm" -ErrorAction SilentlyContinue
        $msg = Invoke-Guarded $compiler (@("--compile6", "-O$Level", "--eh=table", "--obj", "--msvc-mangling", "-q") + $listAsm + $incs + @("-o", $w, "-n", $nm, $src)) 3GB 120 50
        if ($script:guardRc -ne 0 -or -not (Test-Path "$w\${nm}6.obj") -or -not (Test-Path "$w\${nm}6.asm")) {
            $script:problems += "cppparse does not compile $src (exit code $($script:guardRc)): $((Lines $msg | Where-Object { $_ -match 'error|internal|RUNAWAY' } | Select-Object -First 1))"; $b.Ok = $false
        }
        if ($i -gt 1) { $b.Extra += "$w\${nm}6.obj" }
    }
    $built[$stem] = $b
}
# the kernel's object with its body moved by -Shift bytes: the listing with nops, assembled
function New-Place([string]$stem, [string]$fn, [int]$shift) {
    $nm = "${fn}_b$shift"
    $obj = "$w\place\${nm}6.obj"
    if (Test-Path $obj) { return $obj }
    $msg = & python "$PSScriptRoot\nops.py" $built[$stem].Asm "$w\place\$nm.asm" $fn $shift 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { $script:problems += "nops.py: $($msg.Trim())"; return "" }
    $msg = Invoke-Guarded $compiler @("--compile6", "--obj", "-q", "-o", "$w\place", "-n", $nm, "$w\place\$nm.asm") 3GB 120 50
    Remove-Item "$w\place\$nm.asm" -ErrorAction SilentlyContinue
    if ($script:guardRc -ne 0 -or -not (Test-Path $obj)) { $script:problems += "the listing of $stem with $shift nops in $fn does not assemble (exit code $($script:guardRc)): $((Lines $msg | Where-Object { $_.Trim() } | Select-Object -First 1))"; return "" }
    # the nops are in it: other code than the compiler's, and what follows the kernel begins where it began or one
    # alignment step (16 bytes) later; without nops the very bytes of the compiler's code
    $code = Get-ObjCode $obj; $was = Get-ObjCode $built[$stem].Main
    $same = ((Get-ObjCodeSha $obj) -ceq (Get-ObjCodeSha $built[$stem].Main))
    if ($shift -eq 0 -and -not $same) { $script:problems += "the listing of $stem assembles to other code than the compiler wrote ($code and $was bytes)" }
    if ($shift -ne 0 -and ($same -or ($code -ne $was -and $code -ne $was + 16))) { $script:problems += "the listing of $stem with $shift nops in ${fn}: $code code bytes, the compiler wrote $was$(if ($same) { ', and the code is the same' })" }
    return $obj
}
# runs a program of kernels on the timing processor; name -> Us (the least of its samples), Sum. The guard looks
# every 250 ms only: a PowerShell that wakes fifty times a second beside the program costs it speed
function Run-Kernels([string]$program, [string]$which, [int]$seconds = 120) {
    $r = @{}
    $null = Invoke-Guarded $program @($which, $sampleMs) 1GB $seconds 250 $affinity
    if (-not $script:guardPinned) { $script:unpinned++ }
    if ($script:guardRc -ne 0) { $script:problems += "$(Split-Path $program -Leaf) $which ends with $($script:guardRc)$(if ($script:guardWhy) { " ($($script:guardWhy))" })"; return $r }
    foreach ($line in (Lines $script:guardOut)) { if ($line -match '^(\S+)\s+([\d.]+) us\s+med\s+([\d.]+)\s+sum (-?\d+)') { $r[$Matches[1]] = @{ Us = [double]$Matches[2]; Sum = $Matches[4] } } }
    return $r
}
# A kernel's timing is made of visits. A visit: cl's program some times, then cppparse's code with its body moved by
# one shift, behind each pad. The processor does not run at one speed: with another core at work it steps down by
# 3, 6 or 9 % for a run or for a minute (measured: a quarter to a third of single runs on a quiet machine). The
# least time finds the full speed only when some run of cl's program and some run of cppparse's code had it. So
# a visit in which cl's program stayed more than 2.5 % above its best of the timing is made again, at most twice
# ($redone counts them): cl's program is the same bytes in every run and tells what the machine did. (At full
# speed its runs lie within 2 % of one another; the first step down is 2.9 %.)
$slowAbove = 1.025
$redone = 0
function New-Timing { return @{ Cl = [double]::MaxValue; Own = [double]::MaxValue; R = 0.0; Sum = ""; Visits = @(); Slow = 0 } }
# cppparse's code moved by a shift, behind one pad: linked, run once; the place's least time so far in $v.Us
function Run-Place($m, $v, [string]$kernel, [int]$pad, [switch]$Map) {
    $stem = Get-Stem $kernel; $fn = $gateSet[$kernel]; $b = $built[$stem]
    $obj = New-Place $stem $fn $v.Shift
    if ($obj -eq "") { return }
    $objects = @(); if ($pad -ne 0) { $objects += "$w\pad$pad.obj" }; $objects += $obj; $objects += $b.Extra; $objects += $rt
    $program = "$w\place\${fn}_b$($v.Shift)_p$pad.exe"
    $options = @(); if ($Map) { $options = @("/MAP:$w\place\pad$pad.map") }
    $lo = Link-Program $objects $program $options | Out-String
    if ($LASTEXITCODE -ne 0) { $script:problems += "$kernel at $($v.Shift) bytes behind pad ${pad}: no link: $((Lines $lo | Where-Object { $_ -match 'error' } | Select-Object -First 1))"; return }
    $r = Run-Kernels $program $kernel
    if (-not $Keep) { Remove-Item $program -ErrorAction SilentlyContinue }
    if (-not $r.Contains($kernel)) { $script:problems += "$kernel at $($v.Shift) bytes behind pad ${pad}: no line"; return }
    if ($r[$kernel].Sum -cne $m.Sum) { $script:problems += "$kernel at $($v.Shift) bytes behind pad ${pad}: checksum $($r[$kernel].Sum), cl's program has $($m.Sum)" }
    if (-not $v.Us.Contains($pad) -or $r[$kernel].Us -lt $v.Us[$pad]) { $v.Us[$pad] = $r[$kernel].Us }
}
function Add-Visit($m, [string]$kernel, [int]$shift, [int]$clRuns, $again = $null, [switch]$CheckPads) {
    $stem = Get-Stem $kernel; $fn = $gateSet[$kernel]; $b = $built[$stem]
    $v = $again
    if ($null -eq $v) { $v = @{ Shift = $shift; Cl = [double]::MaxValue; Us = @{} }; $m.Visits += $v }
    if (-not $b.Ok) { return }
    for ($i = 0; $i -lt $clRuns; $i++) {
        $r = Run-Kernels $b.Ref $kernel
        if (-not $r.Contains($kernel)) { $script:problems += "cl's program of $stem prints no line for $kernel"; continue }
        if ($m.Sum -eq "") { $m.Sum = $r[$kernel].Sum } elseif ($m.Sum -cne $r[$kernel].Sum) { $script:problems += "$kernel, cl's program: checksum $($r[$kernel].Sum), before $($m.Sum)" }
        if ($r[$kernel].Us -lt $v.Cl) { $v.Cl = $r[$kernel].Us }
    }
    foreach ($pad in $pads) { Run-Place $m $v $kernel $pad -Map:$CheckPads }
    if ($CheckPads) {
        # the kernel's address in each link's map
        $address = @{}
        foreach ($pad in $pads) {
            foreach ($l in @(Get-Content "$w\place\pad$pad.map" -ErrorAction SilentlyContinue)) { if ($l -match ('^\s*[0-9a-f]{4}:[0-9a-f]{8}\s+\?' + [regex]::Escape($fn) + '@@\S*\s+([0-9a-f]{16})\s')) { $address[$pad] = [Convert]::ToInt64($Matches[1], 16); break } }
        }
        $moved = @(); foreach ($pad in $pads) { $moved += $(if ($address.Contains($pad) -and $address.Contains(0)) { $address[$pad] - $address[0] } else { -1 }) }
        if (($moved -join ' ') -cne ($pads -join ' ')) { $script:problems += "the pads do not move the code as meant: $fn lies $($moved -join ', ') bytes later behind the pads of $($pads -join ', ') (the link maps)" }
        else { Write-Host "the pads move the code by $($pads -join ', ') bytes ($fn in the link maps)" }
    }
}
function Get-BestCl($m) { $best = [double]::MaxValue; foreach ($v in $m.Visits) { if ($v.Cl -lt $best) { $best = $v.Cl } }; return $best }
# the visits of these timings (kernel -> timing) in which cl's program stayed below its speed, made again
function Redo-Slow($timings, [int]$clRuns) {
    for ($pass = 0; $pass -lt 2; $pass++) {
        $n = 0
        foreach ($k in @($timings.Keys)) {
            $m = $timings[$k]; $best = Get-BestCl $m
            if ($best -eq [double]::MaxValue) { continue }
            foreach ($v in @($m.Visits)) { if ($v.Cl -gt $slowAbove * $best) { if ($pass -eq 1 -and $n -eq 0) { Start-Sleep -Seconds 15 }; Add-Visit $m $k $v.Shift $clRuns $v; $n++ } }
        }
        if ($n -eq 0) { break }
        $script:redone += $n
    }
}
# the kernel's figure, when every place was timed
function Close-Timing($m, [string]$kernel) {
    $places = 0
    foreach ($v in $m.Visits) { $places += $v.Us.Count; if ($v.Cl -lt $m.Cl) { $m.Cl = $v.Cl }; foreach ($us in $v.Us.Values) { if ($us -lt $m.Own) { $m.Own = $us } } }
    $m.Slow = @($m.Visits | Where-Object { $_.Cl -gt $slowAbove * $m.Cl }).Count
    if ($places -ne $m.Visits.Count * $pads.Count -or $m.Cl -eq [double]::MaxValue -or $m.Own -eq [double]::MaxValue) { $script:problems += "$kernel was timed at $places of $($m.Visits.Count * $pads.Count) places" }
    else { $m.R = $m.Own / $m.Cl }
}
# one kernel at the given shifts (the second look at 64 places): a visit for each shift
function Measure-Kernel([string]$kernel, [int[]]$shifts, [int]$clRuns) {
    $m = New-Timing
    $each = [int][Math]::Ceiling($clRuns / $shifts.Count)
    foreach ($s in $shifts) { Add-Visit $m $kernel $s $each }
    Redo-Slow @{ $kernel = $m } $each
    Close-Timing $m $kernel
    return $m
}
# the set at the sixteen places: four rounds over all its kernels, one shift a round, so that a kernel's visits are
# spread over the whole timing and a minute in which the machine does something else meets one or two of them
function Measure-Set([switch]$CheckPads) {
    $t = [ordered]@{}; foreach ($k in $set) { $t[$k] = New-Timing }
    $first = [bool]$CheckPads
    $each = [int]($clRuns16 / $shifts16.Count)
    foreach ($s in $shifts16) {
        foreach ($k in $set) { Add-Visit $t[$k] $k $s $each -CheckPads:$first; $first = $false }
    }
    Redo-Slow $t $each
    foreach ($k in $set) { Close-Timing $t[$k] $k }
    return $t
}
# the compiler as a program: -Rounds more rounds of both on the unit; the least of all rounds counts
$unitTime = @{ ref = [double]::MaxValue; self = [double]::MaxValue }; $unitHash = @{}; $unitSame = $true
function Measure-Unit([int]$rounds) {
    $programs = @{ ref = $compiler; self = $selfBuilt }
    for ($r = 0; $r -lt $rounds; $r++) {
        foreach ($c in @("ref", "self")) {
            $dir = "$w\unit-$c"; New-Item -ItemType Directory -Force $dir | Out-Null; Remove-Item "$dir\*" -ErrorAction SilentlyContinue
            $msg = Invoke-Guarded $programs[$c] (@("--compile6", "-O2", "--eh=table", "--obj", "--msvc-mangling", "-q") + $listNone + @("-o", $dir, "-n", "unit", $unit)) 3GB 300 250 $affinity
            if (-not $script:guardPinned) { $script:unpinned++ }
            if ($script:guardRc -ne 0 -or -not (Test-Path "$dir\unit6.obj")) { $script:problems += "the unit does not compile with $($programs[$c]) (exit code $($script:guardRc)): $((Lines $msg | Where-Object { $_.Trim() } | Select-Object -First 1))"; continue }
            $secs = if ($script:guardLife -gt 0) { $script:guardLife } else { $script:guardSeconds }
            if ($secs -lt $unitTime[$c]) { $unitTime[$c] = $secs }
            $hash = (Get-FileHash "$dir\unit6.obj" -Algorithm SHA256).Hash
            if (-not $unitHash.Contains("ref")) { $unitHash["ref"] = $hash } elseif ($unitHash["ref"] -cne $hash) { $script:unitSame = $false }
        }
    }
}

# ---- the start ----
Write-Host "=== bench: cppparse $version ($compiler) against cl $clVersion; $cpuName, logical processor $bit of $logical at high priority ==="
if (-not (Test-Path "$kdir\bench.h")) { Stop-Bench "no kernels in $kdir" }
$base = $null
if (-not $All) {
    $base = Read-Baseline $baseFile
    if ($null -eq $base -and -not $Write -and $Only.Count -eq 0) { Stop-Bench "no baseline $baseFile (bench.ps1 -Write -Anew writes the first)" }
    if ($null -ne $base -and -not ($Write -and $Anew)) {
        $why = Test-Machine $base
        if ($why -ne "") { Skip-Bench $why }
        if ($base.Cl -cne $clVersion) { Stop-Bench "the baseline was written with cl $($base.Cl), the reference is cl ${clVersion}: bench.ps1 -Write -Anew writes a new one" }
    }
    if ($Accept.Count -ne 0 -and ($Row -notmatch '^G\d+$' -or -not $Write)) { Stop-Bench "-Accept goes with -Write and -Row G<n>, the row of docs\next-targets.md that records the user's decision" }
    foreach ($k in $Only) { if (@($gateSet.Keys) -cnotcontains $k) { Stop-Bench "-Only: $k is no kernel of the gate set ($($gateSet.Keys -join ', '))" } }
    foreach ($a in $Accept) { if (@($gateSet.Keys) -cnotcontains $a -and @("set", "bytes", "q", "text") -cnotcontains $a) { Stop-Bench "-Accept: $a is no kernel of the set, nor set, bytes, q or text" } }
    if ($Only.Count -ne 0 -and ($Write -or $SelfTest)) { Stop-Bench "-Only gives no verdict: not with -Write or -SelfTest" }
}
$timeUnit = (-not $All) -and (-not $NoUnit) -and ($Only.Count -eq 0) -and ($Level -eq 2) -and (-not ($named -and $selfDefault))
if ($timeUnit) {
    if (-not (Test-Path $unit)) { Stop-Bench "no unit $unit" }
    if (-not (Test-Path $selfBuilt)) { Stop-Bench "no self-built compiler $selfBuilt (scripts\selfhost.ps1 -Lvl 2 -Linker ms builds it; -NoUnit goes without)" }
    $selfBuilt = (Resolve-Path $selfBuilt).Path
    if ($selfDefault) {
        $stamp = if (Test-Path "$Sandbox\out\selfobj\selfhost-level.txt") { "$(Get-Content "$Sandbox\out\selfobj\selfhost-level.txt" -TotalCount 1)".Trim() } else { "(no selfhost-level.txt)" }
        if ($stamp -cne "-O2") { Stop-Bench "out\selfhost holds the compiler built as '$stamp', the check times the -O2 build: scripts\selfhost.ps1 -Lvl 2 -Linker ms first" }
    }
    $selfVersion = if ((Invoke-Guarded $selfBuilt @("--version") 1GB 30 50) -match '(\d+\.\d+\.\d+)') { $Matches[1] } else { "?" }
    if ($selfVersion -cne $version) { Stop-Bench "the self-built compiler $selfBuilt is release $selfVersion, the compiler is ${version}: scripts\selfhost.ps1 -Lvl 2 -Linker ms first" }
}
elseif (-not $All -and $Only.Count -eq 0) { Write-Host "note: the compiler as a program is not timed$(if ($Level -ne 2) { ' (-Level)' } elseif ($NoUnit) { ' (-NoUnit)' } else { ' (-Exe without -Self)' }); no verdict" }
$started = Get-Date
if (-not (Enter-BenchAlone 1800)) { Skip-Bench "machine busy: another bench run holds the mutex $BenchAloneName for more than 30 minutes" }
$why = Wait-Quiet $quietSeconds
if ($why -ne "") { Skip-Bench "machine busy: $why, after $quietSeconds s of waiting" }
Write-Host ("the machine is quiet: {0:N2} processors busy" -f $script:busySeen)
Remove-Item $w -Recurse -Force -ErrorAction SilentlyContinue
if (Test-Path $w) { Stop-Bench "$w could not be emptied (a program of an earlier run still holds a file?)" }
New-Item -ItemType Directory -Force $w, "$w\place" | Out-Null
$rt = "$w\cppparse_rt.obj"
$msg = & $cl /nologo /c /EHsc /W3 "/Fo$rt" "$root\runtime\cppparse_rt.cpp" 2>&1 | Out-String
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $rt)) { Write-Host $msg; Stop-Bench "cl could not compile runtime\cppparse_rt.cpp" }
# the pads: a function of nops that nothing calls, in the section cppparse's code is in (cl's own is .text$mn, which
# the linker puts behind it), first on the link line
foreach ($pad in $pads) {
    if ($pad -eq 0) { continue }
    Set-Content -Encoding ascii "$w\pad$pad.c" ("#include <intrin.h>`n#pragma code_seg(`".text`")`nvoid bench_pad$pad(void) { " + ("__nop(); " * ($pad - 8)) + "}`n")
    $msg = & $cl /nologo /c /Od "/Fo$w\pad$pad.obj" "$w\pad$pad.c" 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { Write-Host $msg; Stop-Bench "cl could not compile the pad of $pad bytes" }
}

# ---- -All: every kernel, once behind each pad ----
if ($All) {
    $names = [ordered]@{}   # kernel -> stem, in the programs' order
    foreach ($stem in $stemOf.Values) { foreach ($x in [regex]::Matches((Get-Content "$kdir\$stem.cpp" -Raw), '\{\s*"([a-z]+\.[A-Za-z0-9_]+)"\s*,')) { $names[$x.Groups[1].Value] = $stem } }
    $t = @{}; $sums = @{}
    foreach ($stem in $stemOf.Values) { Build-Stem $stem }
    # two rounds over the programs: in each, cl's program and cppparse's behind each pad, in turn
    foreach ($round in 1..2) {
      foreach ($stem in $stemOf.Values) {
        $b = $built[$stem]; if (-not $b.Ok) { continue }
        foreach ($pad in $pads) {
            $r = Run-Kernels $b.Ref "all" 300
            foreach ($k in $r.Keys) { if (-not $t.Contains("$k|cl") -or $r[$k].Us -lt $t["$k|cl"]) { $t["$k|cl"] = $r[$k].Us }; if (-not $sums.Contains($k)) { $sums[$k] = $r[$k].Sum } elseif ($sums[$k] -cne $r[$k].Sum) { $problems += "$k, cl's program: checksum $($r[$k].Sum), before $($sums[$k])" } }
            $objects = @(); if ($pad -ne 0) { $objects += "$w\pad$pad.obj" }; $objects += $b.Main; $objects += $b.Extra; $objects += $rt
            $program = "$w\place\${stem}_p$pad.exe"
            $lo = Link-Program $objects $program | Out-String
            if ($LASTEXITCODE -ne 0) { $problems += "$stem behind pad ${pad}: no link: $((Lines $lo | Where-Object { $_ -match 'error' } | Select-Object -First 1))"; continue }
            $r = Run-Kernels $program "all" 300
            if (-not $Keep) { Remove-Item $program -ErrorAction SilentlyContinue }
            foreach ($k in $r.Keys) { if (-not $t.Contains("$k|own") -or $r[$k].Us -lt $t["$k|own"]) { $t["$k|own"] = $r[$k].Us }; if ($sums.Contains($k) -and $sums[$k] -cne $r[$k].Sum) { $problems += "$k behind pad ${pad}: checksum $($r[$k].Sum), cl's program has $($sums[$k])" } }
        }
        if ($round -eq 2) { Write-Host ("timed {0,-9} {1,3} kernels" -f $stem, @($names.Keys | Where-Object { $names[$_] -eq $stem }).Count) }
      }
    }
    $csv = @("kernel,cl_us,cppparse_us,ratio"); $ratios = [ordered]@{}
    foreach ($k in $names.Keys) {
        if (-not $t.Contains("$k|cl") -or -not $t.Contains("$k|own") -or $t["$k|cl"] -le 0) { $problems += "$k was not timed"; continue }
        $ratios[$k] = $t["$k|own"] / $t["$k|cl"]
        $csv += ("{0},{1},{2},{3}" -f $k, (Txt $t["$k|cl"]), (Txt $t["$k|own"]), (Txt $ratios[$k]))
    }
    Set-Content -Encoding ascii "$w\all.csv" $csv
    Write-Host ("{0,-8} {1,7} {2,15} {3,8} {4,9} {5,9}   cppparse -O$Level : cl /O2, the least of {6} runs of each behind {7} pads; below 1: ahead of cl" -f "group", "kernels", "geometric mean", "median", "least", "most", (2 * $pads.Count), $pads.Count)
    foreach ($g in $stemOf.Keys) {
        $v = @($ratios.Keys | Where-Object { ($_ -split '\.')[0] -eq $g } | ForEach-Object { $ratios[$_] })
        if ($v.Count -eq 0) { continue }
        Write-Host ("{0,-8} {1,7} {2,15:N3} {3,8:N3} {4,9:N3} {5,9:N3}" -f $g, $v.Count, (GeoMean $v), (Median $v), ($v | Measure-Object -Minimum).Minimum, ($v | Measure-Object -Maximum).Maximum)
    }
    $v = @($ratios.Values)
    if ($v.Count -ne 0) { Write-Host ("{0,-8} {1,7} {2,15:N3} {3,8:N3} {4,9:N3} {5,9:N3}" -f "all", $v.Count, (GeoMean $v), (Median $v), ($v | Measure-Object -Minimum).Minimum, ($v | Measure-Object -Maximum).Maximum) }
    Leave-BenchAlone
    foreach ($x in $problems) { Write-Host "  FAIL $x" }
    $secs = ((Get-Date) - $started).TotalSeconds
    if ($problems.Count -ne 0) { Write-Host ("bench FAILED: -All: {0} failure(s); {1:N0} s" -f $problems.Count, $secs); exit 1 }
    Write-Host ("bench: -All: {0} kernels, geometric mean of cppparse -O$Level : cl /O2 {1:N3}, median {2:N3}; out\bench\all.csv; {3:N0} s" -f $v.Count, (GeoMean $v), (Median $v), $secs)
    exit 0
}

# ---- the gate set ----
$set = @($gateSet.Keys | Where-Object { $Only.Count -eq 0 -or $Only -ccontains $_ })
$stems = @($set | ForEach-Object { Get-Stem $_ } | Select-Object -Unique)
$now = @{ K = [ordered]@{}; K2 = [ordered]@{}; Bytes = [ordered]@{}; Unit = $null; Text = $null }
$sw = [Diagnostics.Stopwatch]::StartNew()
foreach ($stem in $stems) { Build-Stem $stem; if ($built[$stem].Ok) { $now.Bytes[$stem] = [long](Get-ObjCode $built[$stem].Main) } }
Write-Host ("built {0} programs with cl /O2 and with cppparse -O$Level --eh=table: {1:N0} s" -f $stems.Count, $sw.Elapsed.TotalSeconds)
# the assembler makes the compiler's code again from the listing, byte for byte (New-Place checks it): the places
# are then the compiler's code, moved
foreach ($stem in $stems) { if ($built[$stem].Ok) { $null = New-Place $stem $gateSet[@($set | Where-Object { (Get-Stem $_) -eq $stem })[0]] 0 } }
$sw.Restart()
$now.K = Measure-Set -CheckPads
Write-Host ("  {0,-18} {1,11} {2,12} {3,8} {4,9} {5,7}" -f "kernel", "cl /O2, us", "cppparse, us", "ratio", "baseline", "d")
foreach ($k in $set) {
    $m = $now.K[$k]
    $known = ($null -ne $base -and $base.K.Contains($k))
    if ($m.R -gt 0) { Write-Host ("  {0,-18} {1,11:N4} {2,12:N4} {3,8:N3} {4,9} {5,7}" -f $k, $m.Cl, $m.Own, $m.R, $(if ($known) { "{0:N3}" -f $base.K[$k].R16 } else { "-" }), $(if ($known) { "{0:N3}" -f ($m.R / $base.K[$k].R16) } else { "-" })) }
    else { Write-Host ("  {0,-18} not timed" -f $k) }
}
$ratios = @($now.K.Values | Where-Object { $_.R -gt 0 } | ForEach-Object { $_.R })
Write-Host ("the set: {0} kernels at {1} places each, cl's programs {2} times: {3:N0} s; cppparse -O$Level : cl /O2, geometric mean {4:N3}, median {5:N3}" -f $ratios.Count, ($shifts16.Count * $pads.Count), $clRuns16, $sw.Elapsed.TotalSeconds, (GeoMean $ratios), (Median $ratios))
$slow = 0; foreach ($m in $now.K.Values) { $slow += $m.Slow }
if ($redone -ne 0 -or $slow -ne 0) { Write-Host ("the machine: {0} visit(s) of {1} were made again, cl's program ran more than {2:N1} % above its best time in them; {3} stayed so" -f $redone, ($set.Count * $shifts16.Count), (100 * ($slowAbove - 1)), $slow) }
if ($null -ne $base) {
    $speed = @($set | Where-Object { $base.K.Contains($_) -and $now.K[$_].R -gt 0 -and $base.K[$_].Cl -gt 0 } | ForEach-Object { $now.K[$_].Cl / $base.K[$_].Cl })
    if ($speed.Count -ne 0) { Write-Host ("the machine: cl's programs take {0:N3} to {1:N3} of their times in the baseline" -f ($speed | Measure-Object -Minimum).Minimum, ($speed | Measure-Object -Maximum).Maximum) }
}
$total = 0; foreach ($s in $now.Bytes.Keys) { $total += $now.Bytes[$s] }
Write-Host ("code bytes: {0}; together {1:N0}" -f ((@($now.Bytes.Keys | ForEach-Object { "$_ $($now.Bytes[$_])" })) -join ", "), $total)
if ($timeUnit) {
    $sw.Restart()
    Measure-Unit $unitRounds
    if ($unitTime.ref -lt [double]::MaxValue -and $unitTime.self -lt [double]::MaxValue) {
        $now.Unit = @{ Q = $unitTime.self / $unitTime.ref; Ref = $unitTime.ref; Own = $unitTime.self }
        $tr = Get-ExeText $compiler; $ts = Get-ExeText $selfBuilt
        if ($tr -le 0 -or $ts -le 0) { $problems += "no .text section in $compiler or $selfBuilt" } else { $now.Text = @{ Ratio = $ts / $tr; Ref = $tr; Own = $ts } }
        if (-not $unitSame) { $problems += "the two compilers write different objects for the unit (out\bench\unit-ref, unit-self)" }
        Write-Host ("the compiler as a program: bench\unit.i at -O2, {0} rounds: built by cl {1:N3} s, by itself {2:N3} s, q = {3:N4}; .text {4:N0} and {5:N0} bytes, ratio {6:N4}; the objects are {7}; {8:N0} s" -f $unitRounds, $unitTime.ref, $unitTime.self, $now.Unit.Q, $tr, $ts, $(if ($now.Text) { $now.Text.Ratio } else { 0 }), $(if ($unitSame) { "the same bytes" } else { "DIFFERENT" }), $sw.Elapsed.TotalSeconds)
    }
}

# ---- the second looks, each made once ----
$look64 = @{}
function Look-Again([string]$kernel) {
    if (-not $look64.Contains($kernel)) {
        $t = [Diagnostics.Stopwatch]::StartNew()
        $look64[$kernel] = Measure-Kernel $kernel $shifts64 $clRuns64
        Write-Host ("  second look: {0} at {1} places, cl's program {2} times: cl {3:N4} us, cppparse {4:N4} us, ratio {5:N3}; {6:N0} s" -f $kernel, ($shifts64.Count * $pads.Count), $clRuns64, $look64[$kernel].Cl, $look64[$kernel].Own, $look64[$kernel].R, $t.Elapsed.TotalSeconds)
    }
    return $look64[$kernel]
}
function Set-Again {
    if ($now.K2.Count -ne 0) { return }
    $t = [Diagnostics.Stopwatch]::StartNew()
    $second = Measure-Set
    foreach ($k in $set) {
        $a = $now.K[$k]; $m = $second[$k]
        $c = [Math]::Min($a.Cl, $m.Cl); $o = [Math]::Min($a.Own, $m.Own)
        $now.K2[$k] = @{ Cl = $c; Own = $o; R = $(if ($a.R -gt 0 -and $m.R -gt 0) { $o / $c } else { 0.0 }); Sum = $a.Sum }
    }
    Write-Host ("  second look: the set timed a second time, each kernel's least of both counts; {0:N0} s" -f $t.Elapsed.TotalSeconds)
}
$unitLooked = $false
function Unit-Again {
    if ($script:unitLooked) { return }
    $script:unitLooked = $true
    Measure-Unit $unitMore
    $now.Unit = @{ Q = $unitTime.self / $unitTime.ref; Ref = $unitTime.ref; Own = $unitTime.self }
    Write-Host ("  second look: {0} more rounds of the unit: built by cl {1:N3} s, by itself {2:N3} s, q = {3:N4}" -f $unitMore, $unitTime.ref, $unitTime.self, $now.Unit.Q)
}
function Pct([double]$x) { return ("{0:+0.0;-0.0} %" -f (100 * ($x - 1))) }
# the rule: what is lost and what is gained against a baseline. Id names each finding (kernel:<name>, set,
# bytes, bytes:<object>, q, text, missing:<what>); Rewrite: the lines a gain rewrites; SetGain: the kernels below
# the set's margin when the set gained, which -Write rewrites where the 64 places say the same
function Judge($b) {
    $v = @{ Loss = @(); Gain = @(); Note = @(); LossId = @(); GainId = @(); D = 1.0; Dk = [ordered]@{}; Rewrite = @(); SetGain = @() }
    # the kernels' figures: the first timing, or the least of both once the set was timed twice
    $twice = ($now.K2.Count -ne 0)
    $figures = if ($twice) { $now.K2 } else { $now.K }
    foreach ($k in $figures.Keys) {
        if ($figures[$k].R -le 0) { continue }
        if (-not $b.K.Contains($k)) { $v.Loss += "the baseline has no kernel $k (bench.ps1 -Write -Anew)"; $v.LossId += "missing:$k"; continue }
        if ($b.K[$k].Sum -cne $figures[$k].Sum) { $v.Loss += "the checksum of $k is $($figures[$k].Sum), the baseline has $($b.K[$k].Sum): the kernel is not the one the baseline timed (bench.ps1 -Write -Anew)"; $v.LossId += "missing:sum:$k"; continue }
        $v.Dk[$k] = $figures[$k].R / $b.K[$k].R16
    }
    if ($Only.Count -eq 0) {
        foreach ($k in $b.K.Keys) { if (-not $figures.Contains($k)) { $v.Loss += "the baseline has a kernel $k that the set has not (bench.ps1 -Write -Anew)"; $v.LossId += "missing:set:$k" } }
        foreach ($s in $b.Bytes.Keys) { if (-not $now.Bytes.Contains($s)) { $v.Loss += "the baseline has an object $s that the set has not (bench.ps1 -Write -Anew)"; $v.LossId += "missing:set:$s" } }
    }
    foreach ($k in @($v.Dk.Keys)) {
        $dk = $v.Dk[$k]
        if ($dk -le 1 + $lim.Kernel -and $dk -ge 1 - $lim.Kernel) { continue }
        $m = Look-Again $k
        if ($m.R -le 0) { continue }
        $d64 = $m.R / $b.K[$k].R64
        $text = "{0}: {1:N3} against {2:N3} at 16 places (d = {3:N3}), {4:N3} against {5:N3} at 64 (d = {6:N3})" -f $k, $figures[$k].R, $b.K[$k].R16, $dk, $m.R, $b.K[$k].R64, $d64
        if ($dk -gt 1 -and $d64 -gt 1 + $lim.Kernel) { $v.Loss += "$text; the margin is $(100 * $lim.Kernel) %"; $v.LossId += "kernel:$k" }
        elseif ($dk -lt 1 -and $d64 -lt 1 - $lim.Kernel) { $v.Gain += "$text; the margin is $(100 * $lim.Kernel) %"; $v.GainId += "kernel:$k"; $v.Rewrite += "kernel:$k" }
        else { $v.Note += "${text}: inside the margin at 64 places" }
    }
    if ($v.Dk.Count -ne 0) { $v.D = GeoMean $v.Dk.Values }
    if ($v.D -gt 1 + $lim.Set -or $v.D -lt 1 - $lim.Set) {
        $once = $v.D
        if (-not $twice) {
            Set-Again
            foreach ($k in @($v.Dk.Keys)) { if ($now.K2[$k].R -gt 0) { $v.Dk[$k] = $now.K2[$k].R / $b.K[$k].R16 } }
            $v.D = GeoMean $v.Dk.Values
        }
        $text = "the set: D = {0:N4}{1}" -f $v.D, $(if (-not $twice) { " (timed once: {0:N4})" -f $once } else { "" })
        if ($once -gt 1 -and $v.D -gt 1 + $lim.Set) { $v.Loss += "$text; the margin is $(100 * $lim.Set) %"; $v.LossId += "set" }
        elseif ($once -lt 1 -and $v.D -lt 1 - $lim.Set) {
            $v.Gain += "$text; the margin is $(100 * $lim.Set) %"; $v.GainId += "set"
            foreach ($k in $v.Dk.Keys) { if ($v.Dk[$k] -lt 1 - $lim.Set -and $v.Rewrite -cnotcontains "kernel:$k") { $v.SetGain += $k } }
        }
        else { $v.Note += "${text}: inside the margin when timed twice" }
    }
    # code bytes: exact
    $was = 0; $is = 0
    foreach ($s in $now.Bytes.Keys) {
        if (-not $b.Bytes.Contains($s)) { $v.Loss += "the baseline has no object $s"; $v.LossId += "missing:$s"; continue }
        $was += $b.Bytes[$s].Code; $is += $now.Bytes[$s]
        $x = $now.Bytes[$s] / $b.Bytes[$s].Code
        if ($x -gt 1 + $lim.Object) { $v.Loss += "the code of ${s}: $($now.Bytes[$s]) bytes against $($b.Bytes[$s].Code) ($(Pct $x)); the margin is $(100 * $lim.Object) %"; $v.LossId += "bytes:$s" }
        elseif ($x -lt 1 - $lim.Object) { $v.Gain += "the code of ${s}: $($now.Bytes[$s]) bytes against $($b.Bytes[$s].Code) ($(Pct $x)); the margin is $(100 * $lim.Object) %"; $v.GainId += "bytes:$s"; $v.Rewrite += "bytes:$s" }
    }
    $v.B = if ($was -gt 0) { $is / $was } else { 1.0 }
    if ($v.B -gt 1 + $lim.Bytes) { $v.Loss += "the code bytes of the objects together: $is against $was ($(Pct $v.B)); the margin is $(100 * $lim.Bytes) %"; $v.LossId += "bytes" }
    elseif ($v.B -lt 1 - $lim.Bytes) {
        $v.Gain += "the code bytes of the objects together: $is against $was ($(Pct $v.B)); the margin is $(100 * $lim.Bytes) %"; $v.GainId += "bytes"
        foreach ($s in $now.Bytes.Keys) { if ($b.Bytes.Contains($s) -and $now.Bytes[$s] -lt $b.Bytes[$s].Code -and $v.Rewrite -cnotcontains "bytes:$s") { $v.Rewrite += "bytes:$s" } }
    }
    # the compiler as a program
    $v.Q = 1.0; $v.T = 1.0
    if ($now.Unit) {
        if (-not $b.Unit) { $v.Loss += "the baseline has no line for the unit"; $v.LossId += "missing:unit" }
        else {
            $x = $now.Unit.Q / $b.Unit.Q
            if ($x -gt 1 + $lim.Q -or $x -lt 1 - $lim.Q) {
                $first = $now.Unit.Q
                Unit-Again
                $y = $now.Unit.Q / $b.Unit.Q
                $text = "the compiler as a program: q = {0:N4}, after {1} more rounds {2:N4}, against {3:N4} ({4})" -f $first, $unitMore, $now.Unit.Q, $b.Unit.Q, (Pct $y)
                if ($x -gt 1 -and $y -gt 1 + $lim.Q) { $v.Loss += "$text; the margin is $(100 * $lim.Q) %"; $v.LossId += "q" }
                elseif ($x -lt 1 -and $y -lt 1 - $lim.Q) { $v.Gain += "$text; the margin is $(100 * $lim.Q) %"; $v.GainId += "q"; $v.Rewrite += "q" }
                else { $v.Note += "${text}: inside the margin" }
                $x = $y
            }
            $v.Q = $x
        }
    }
    if ($now.Text) {
        if (-not $b.Text) { $v.Loss += "the baseline has no line for the .text ratio"; $v.LossId += "missing:text" }
        else {
            $v.T = $now.Text.Ratio / $b.Text.Ratio
            $text = "the .text ratio of the two compilers: {0:N4} against {1:N4} ({2}); the margin is {3} %" -f $now.Text.Ratio, $b.Text.Ratio, (Pct $v.T), (100 * $lim.Text)
            if ($v.T -gt 1 + $lim.Text) { $v.Loss += $text; $v.LossId += "text" }
            elseif ($v.T -lt 1 - $lim.Text) { $v.Gain += $text; $v.GainId += "text"; $v.Rewrite += "text" }
        }
    }
    return $v
}
function Show-Verdict($v) {
    foreach ($x in $v.Note) { Write-Host "  note $x" }
    foreach ($x in $v.Gain) { Write-Host "  GAIN $x" }
    foreach ($x in $v.Loss) { Write-Host "  LOSS $x" }
}
# the summary: D, the kernels' d from least to most, the bytes, q, the .text ratio, and the ratio to cl
function Summary($v) {
    $ds = @($v.Dk.Values)
    $least = if ($ds.Count) { ($ds | Measure-Object -Minimum).Minimum } else { 1.0 }; $most = if ($ds.Count) { ($ds | Measure-Object -Maximum).Maximum } else { 1.0 }
    $s = "D {0:N4}, d {1:N3} to {2:N3}, code bytes {3:N4}" -f $v.D, $least, $most, $v.B
    if ($now.Unit) { $s += ", q {0:N4}, .text {1:N4}" -f $v.Q, $v.T }
    return $s + ("; against cl /O2: geometric mean {0:N3}, median {1:N3} of {2} kernels" -f (GeoMean $ratios), (Median $ratios), $ratios.Count)
}
function The-Line([string]$k) { $x = if ($now.K2.Contains($k)) { $now.K2[$k] } else { $now.K[$k] }; $m = Look-Again $k; return @{ R16 = $x.R; R64 = $m.R; Cl = $m.Cl; Own = $m.Own; Sum = $m.Sum; At = $version; Row = "" } }
function End-Bench([int]$code) { Leave-BenchAlone; exit $code }
function Show-Problems { foreach ($x in $script:problems) { Write-Host "  FAIL $x" } }

if ($unpinned -ne 0) { $problems += "$unpinned timed program(s) could not be put on logical processor $bit at high priority" }
# ---- -Only, -Level: a look, no verdict ----
if ($Only.Count -ne 0 -or $Level -ne 2) {
    Show-Problems
    Write-Host ("bench: {0}, no verdict; {1:N0} s" -f $(if ($Level -ne 2) { "the kernels at -O$Level against the baseline of -O2" } else { "part of the set ($($set.Count) of $($gateSet.Count) kernels)" }), ((Get-Date) - $started).TotalSeconds)
    End-Bench $(if ($problems.Count) { 1 } else { 0 })
}
if ($problems.Count -ne 0) { Show-Problems; Stop-Bench ("{0} failure(s) in building and timing; nothing is judged" -f $problems.Count) }

# ---- -Write ----
if ($Write) {
    if (-not $timeUnit) { Stop-Bench "-Write wants the whole check (no -NoUnit, no -Level, -Exe only with -Self)" }
    $new = $null; $changed = @()
    if ($null -eq $base -or $Anew) {
        $new = @{ Machine = $cpuName; Cl = $clVersion; K = [ordered]@{}; Bytes = [ordered]@{}; Unit = $null; Text = $null }
        foreach ($k in $set) { $new.K[$k] = The-Line $k }
        foreach ($s in $now.Bytes.Keys) { $new.Bytes[$s] = @{ Code = $now.Bytes[$s]; At = $version; Row = "" } }
        Unit-Again
        $new.Unit = @{ Q = $now.Unit.Q; Ref = $now.Unit.Ref; Own = $now.Unit.Own; At = $version; Row = "" }
        $new.Text = @{ Ratio = $now.Text.Ratio; Ref = $now.Text.Ref; Own = $now.Text.Own; At = $version; Row = "" }
        $changed += "every line: $($new.K.Count) kernels, $($new.Bytes.Count) objects, q, the .text ratio ($(if ($null -eq $base) { 'there was no baseline' } else { '-Anew' }))"
    } else {
        $v = Judge $base
        Show-Verdict $v
        $open = @($v.LossId | Where-Object { $id = $_; $name = ($id -split ':', 2)[-1]; ($id -like "missing:*") -or -not ($Accept -ccontains $name -or $Accept -ccontains $id -or ($id -like "bytes:*" -and $Accept -ccontains "bytes")) })
        if ($open.Count -ne 0) { Show-Problems; Stop-Bench "-Write: a loss beyond the rule ($($open -join ', ')): the baseline is not rewritten to pass. On the user's word: -Accept <kernel>,..|set|bytes|q|text -Row G<n>" }
        $new = Copy-Baseline $base
        $lines = @($v.Rewrite)
        # the set gained: a kernel below the set's margin gets a new line when its 64 places say the same, so that
        # no kernel is rewritten for one low timing
        foreach ($k in $v.SetGain) {
            $m = Look-Again $k; $d64 = $m.R / $base.K[$k].R64
            if ($m.R -gt 0 -and $d64 -lt 1 - $lim.Set) { $lines += "kernel:$k" }
            else { Write-Host ("  kept {0}: d = {1:N3} at 16 places, {2:N3} at 64: its line stays" -f $k, $v.Dk[$k], $d64) }
        }
        foreach ($a in $Accept) {
            if (@($gateSet.Keys) -ccontains $a) { $lines += "kernel:$a" }
            elseif ($a -ceq "set") { foreach ($k in $v.Dk.Keys) { if ($v.Dk[$k] -gt 1 + $lim.Set) { $lines += "kernel:$k" } } }
            elseif ($a -ceq "bytes") { foreach ($s in $now.Bytes.Keys) { if ($now.Bytes[$s] -gt $base.Bytes[$s].Code) { $lines += "bytes:$s" } } }
            elseif ($a -ceq "q" -or $a -ceq "text") { $lines += $a }
        }
        foreach ($id in @($lines | Select-Object -Unique)) {
            $kind, $name = $id -split ':', 2
            $lost = ($v.Rewrite -cnotcontains $id)
            if ($kind -ceq "kernel") { $was = $new.K[$name]; $new.K[$name] = The-Line $name; if ($lost) { $new.K[$name].Row = $Row }; $changed += ("{0}: r16 {1:N3} to {2:N3}, r64 {3:N3} to {4:N3}{5}" -f $name, $was.R16, $new.K[$name].R16, $was.R64, $new.K[$name].R64, $(if ($lost) { " (a loss, row $Row)" } else { "" })) }
            elseif ($kind -ceq "bytes") { $was = $new.Bytes[$name].Code; $new.Bytes[$name] = @{ Code = $now.Bytes[$name]; At = $version; Row = $(if ($lost) { $Row } else { "" }) }; $changed += "the code of ${name}: $was to $($now.Bytes[$name]) bytes$(if ($lost) { " (a loss, row $Row)" })" }
            elseif ($kind -ceq "q") { $was = $new.Unit.Q; $new.Unit = @{ Q = $now.Unit.Q; Ref = $now.Unit.Ref; Own = $now.Unit.Own; At = $version; Row = $(if ($lost) { $Row } else { "" }) }; $changed += ("q: {0:N4} to {1:N4}{2}" -f $was, $now.Unit.Q, $(if ($lost) { " (a loss, row $Row)" } else { "" })) }
            elseif ($kind -ceq "text") { $was = $new.Text.Ratio; $new.Text = @{ Ratio = $now.Text.Ratio; Ref = $now.Text.Ref; Own = $now.Text.Own; At = $version; Row = $(if ($lost) { $Row } else { "" }) }; $changed += ("the .text ratio: {0:N4} to {1:N4}{2}" -f $was, $now.Text.Ratio, $(if ($lost) { " (a loss, row $Row)" } else { "" })) }
        }
        # what stays above its recorded figure (the commit message lists these)
        foreach ($k in $v.Dk.Keys) { if ($v.Dk[$k] -gt 1 + $lim.Set -and $lines -cnotcontains "kernel:$k") { Write-Host ("  kept {0}: d = {1:N3} (above 1.02, inside the margin; its line stays)" -f $k, $v.Dk[$k]) } }
    }
    if ($problems.Count -ne 0) { Show-Problems; Stop-Bench ("{0} failure(s) in timing; nothing is written" -f $problems.Count) }
    if ($changed.Count -eq 0) { Write-Host ("bench: the baseline stands, nothing moved beyond a margin ({0}); {1:N0} s" -f (Summary $v), ((Get-Date) - $started).TotalSeconds); End-Bench 0 }
    # the build against the new lines, before anything is written: what is rewritten for a gain must not leave a
    # loss, or another gain, standing
    $after = Judge $new
    if ($after.Loss.Count -ne 0 -or $after.Gain.Count -ne 0) {
        Show-Verdict $after
        foreach ($x in $changed) { Write-Host "  not written: $x" }
        Stop-Bench "-Write: with these lines the build would still be outside the baseline ($((@($after.LossId) + @($after.GainId)) -join ', ')); nothing is written"
    }
    Write-Baseline $new $baseFile
    foreach ($x in $changed) { Write-Host "  written $x" }
    Write-Host ("bench: baseline written ({0}); {1}; {2:N0} s" -f $baseFile, (Summary $after), ((Get-Date) - $started).TotalSeconds)
    End-Bench 0
}

# ---- the verdict ----
$v = Judge $base
Show-Verdict $v
Show-Problems
$secs = ((Get-Date) - $started).TotalSeconds
$verdict = 0
if ($problems.Count -ne 0) { Write-Host ("bench FAILED: {0} failure(s) in timing ({1}); {2:N0} s" -f $problems.Count, (Summary $v), $secs); $verdict = 1 }
elseif ($v.Loss.Count -ne 0) { Write-Host ("bench FAILED: {0} loss(es) beyond the rule: {1} ({2}); {3:N0} s" -f $v.Loss.Count, ($v.LossId -join ', '), (Summary $v), $secs); $verdict = 1 }
elseif (-not $timeUnit) { Write-Host ("bench: {0}, the compiler as a program was not timed: no verdict ({1}); {2:N0} s" -f $(if ($v.Gain.Count -ne 0) { "$($v.Gain.Count) gain(s) beyond the margin ($($v.GainId -join ', ')), no loss" } else { "the kernels are inside the baseline" }), (Summary $v), $secs) }
elseif ($v.Gain.Count -ne 0) { Write-Host ("bench FAILED: the baseline is stale, {0} gain(s) beyond the margin: {1} ({2}); {3:N0} s. Run scripts\bench.ps1 -Write and put sandbox\bench\baseline.txt into the commit" -f $v.Gain.Count, ($v.GainId -join ', '), (Summary $v), $secs); $verdict = 1 }
else { Write-Host ("bench: passed ({0}; baseline of {1}; {2:N0} s)" -f (Summary $v), (@($base.K.Values | ForEach-Object { $_.At } | Sort-Object -Unique) -join ', '), $secs) }
if (-not $SelfTest) { End-Bench $verdict }

# ---- -SelfTest: the rule on changed copies of the baseline ----
$bad = 0
function Case([string]$what, [bool]$ok, [string]$got = "") { if ($ok) { Write-Host "  ok   $what" } else { Write-Host "  FAIL $what$(if ($got -ne '') { ": $got" })"; $script:bad++ } }
function Found($x) { return "loss: $($x.LossId -join ' '); gain: $($x.GainId -join ' ')" }
Write-Host "=== bench self-test ==="
Case "the build is inside its own baseline" ($verdict -eq 0 -and $v.Loss.Count -eq 0 -and $v.Gain.Count -eq 0) (Found $v)
# what a process the script starts finds in its environment (the script set the first two itself, before its start)
$seen = (& powershell -NoProfile -Command "@(`$env:CPPPARSE_VERIFY, `$env:CPPPARSE_LIST, `$env:CPPPARSE_G, `$env:CPPPARSE_EH, `$env:CPPPARSE_RT) -join ','" | Out-String).Trim()
Case "a process the script starts sees none of CPPPARSE_VERIFY, CPPPARSE_LIST, CPPPARSE_G, CPPPARSE_EH, CPPPARSE_RT" ($seen -ceq ",,,,") $seen
$d0 = $v.D   # the build's own D, so that the cases of the set do not hang on where it lies inside the margin
$c = Copy-Baseline $base; $c.K["fp.matmul_ijk"].R16 /= 1.2; $c.K["fp.matmul_ijk"].R64 /= 1.2
$x = Judge $c; Case "a kernel 20 % above its baseline is a loss on that kernel (fp.matmul_ijk)" (($x.LossId -ccontains "kernel:fp.matmul_ijk") -and $x.GainId.Count -eq 0) (Found $x)
$c = Copy-Baseline $base; $c.K["call.fib"].R16 /= 0.8; $c.K["call.fib"].R64 /= 0.8
$x = Judge $c; Case "a kernel 20 % below its baseline makes the baseline stale (call.fib), and -Write would rewrite its line" (($x.GainId -ccontains "kernel:call.fib") -and ($x.Rewrite -ccontains "kernel:call.fib") -and @($x.LossId | Where-Object { $_ -like "kernel:*" }).Count -eq 0) (Found $x)
$c = Copy-Baseline $base; foreach ($k in @($c.K.Keys)) { $c.K[$k].R16 *= $d0 / 1.03 }
$x = Judge $c; Case "the set 3 % above its baseline is a loss on the set" (($x.LossId -ccontains "set") -and $x.GainId.Count -eq 0) (Found $x)
$c = Copy-Baseline $base; foreach ($k in @($c.K.Keys)) { $c.K[$k].R16 *= $d0 / 0.99 }
$x = Judge $c; Case "the set 1 % below its baseline passes" ($x.LossId.Count -eq 0 -and $x.GainId.Count -eq 0) (Found $x)
$c = Copy-Baseline $base; foreach ($k in @($c.K.Keys)) { $c.K[$k].R16 *= $d0 / 0.97 }
$x = Judge $c; Case "the set 3 % below its baseline makes the baseline stale, and names the kernels below the set's margin for -Write to look at" (($x.GainId -ccontains "set") -and $x.SetGain.Count -ge 1 -and $x.LossId.Count -eq 0) "$(Found $x); $($x.SetGain.Count) kernels named"
$c = Copy-Baseline $base; $c.Bytes["k_fp"].Code = [long]($c.Bytes["k_fp"].Code / 1.2)
$x = Judge $c; Case "an object's code 20 % above its baseline is a loss on the object (k_fp)" ($x.LossId -ccontains "bytes:k_fp") (Found $x)
$c = Copy-Baseline $base; foreach ($s in @($c.Bytes.Keys)) { $c.Bytes[$s].Code = [long]($c.Bytes[$s].Code / 0.97) }
$x = Judge $c; Case "the code bytes 3 % below the baseline make it stale, and -Write would rewrite every object's line" (($x.GainId -ccontains "bytes") -and @($x.Rewrite | Where-Object { $_ -like "bytes:*" }).Count -eq $c.Bytes.Count) (Found $x)
$c = Copy-Baseline $base; $c.Unit.Q /= 1.1
$x = Judge $c; Case "q 10 % above its baseline is a loss on q, after five more rounds" (($x.LossId -ccontains "q") -and $unitLooked) (Found $x)
$c = Copy-Baseline $base; $c.Unit.Q /= 0.9
$x = Judge $c; Case "q 10 % below its baseline makes the baseline stale" (($x.GainId -ccontains "q") -and ($x.Rewrite -ccontains "q")) (Found $x)
$c = Copy-Baseline $base; $c.Text.Ratio /= 0.95
$x = Judge $c; Case "the .text ratio 5 % below its baseline makes it stale" ($x.GainId -ccontains "text") (Found $x)
$c = Copy-Baseline $base; $c.K["int.crc32"].Sum = "1"
$x = Judge $c; Case "a kernel whose checksum is not the baseline's fails, and -Accept does not take it" ($x.LossId -ccontains "missing:sum:int.crc32") (Found $x)
$c = Copy-Baseline $base; $c.K["struct.swap"] = $c.K["struct.copy16"].Clone()
$x = Judge $c; Case "a kernel in the baseline that the set has not fails" ($x.LossId -ccontains "missing:set:struct.swap") (Found $x)
$c = Copy-Baseline $base; $c.Machine = "another processor"
Case "a baseline of another processor is a skip" ((Test-Machine $c) -ne "" -and (Test-Machine $base) -eq "") (Test-Machine $c)
Show-Problems
$secs = ((Get-Date) - $started).TotalSeconds
if ($bad -ne 0 -or $problems.Count -ne 0) { Write-Host ("bench self-test FAILED: {0} case(s); {1:N0} s" -f ($bad + $problems.Count), $secs); End-Bench 1 }
Write-Host ("bench self-test: all cases as expected; {0:N0} s" -f $secs)
End-Bench 0
