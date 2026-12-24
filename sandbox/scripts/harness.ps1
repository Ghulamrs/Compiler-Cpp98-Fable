# harness.ps1 - the release checks of cppparse, in order, each as its own PowerShell process; one line per check
# ("PASS", "FAIL" or "SKIPPED", the seconds it took, its log) and exit code 0 only when every check that ran passed.
# The logs are in out\harness\<check>.txt; a failed check also prints the last lines of its log.
#   guard        guardcheck.ps1: the memory and time guard holds (below). It runs first, in every run, and when it
#                fails nothing else is started
#   suite        build-cppparse.ps1: builds sandbox\cppparse.exe with cl /W4 /permissive- and runs all test groups
#   random       random.ps1: random programs of sandbox\random's generators, built by cl /Od and by cppparse at -O0 to
#                -O3, must print the same; a fixed set of seeds and a new set numbered from the commit the tree is built on
#   selfhost-O0  selfhost.ps1 -Lvl 0: the own sources compiled by cppparse at -O0, generation two identical
#   selfhost-gride-O0  selfhost.ps1 -Lvl 0 -Linker gride -Relink: the objects selfhost-O0 left, both generations
#                linked by GRIDE's link with /timestamp:0; the two exes byte-identical (needs GRIDE)
#   selfhost-g-O0  selfhost.ps1 -Lvl 0 -G: both generations compile with -g (CodeView types and variables, row M10),
#                generation two identical; in folders of their own
#   selfhost-g2-O0  selfhost.ps1 -Lvl 0 -G2: the same with -g2 (the member functions in the classes too), generation two
#                identical
#   selfhost-O2  selfhost.ps1 -Lvl 2: the same at -O2 (leaves the -O2 compiler in out\selfhost and out\selfhost2,
#                which the following checks use)
#   selfhost-g-O2  selfhost.ps1 -Lvl 2 -G: both generations compile with -g at -O2, where the variables' places are
#                register and frame ranges that the object writer checks against the code (CvCheck); generation two
#                identical
#   selfhost-gride-O2  the same relink at -O2 (leaves the GRIDE-linked -O2 compiler in out\selfhost-gride; needs GRIDE)
#   suite-self-gride   build-cppparse.ps1 -Exe out\selfhost-gride\cppparse-self.exe: all test groups under the
#                self-built compiler as GRIDE's link made it (needs GRIDE). It runs before suite-self, so that the
#                checks after the two find what suite-self leaves in out\
#   suite-self   build-cppparse.ps1 -Exe out\selfhost\cppparse-self.exe: all test groups under the -O2 self-built compiler
#   bench        bench.ps1: fifteen kernels of examples\bench timed against cl /O2's code, the code bytes of their
#                objects, and the -O2 self-built compiler timed against the cl-built one on a frozen unit, all against
#                sandbox\bench\baseline.txt: a loss beyond the margins fails, and so does a gain (the baseline is
#                then stale: bench.ps1 -Write, before the gate). It needs the -O2 compiler in out\selfhost, so it
#                runs before selfhost-O3. Not with -Eh: the script names its model, the run would time the same
#                again. "SKIPPED" where the baseline is another processor's or the machine stays busy
#   mix          mix.ps1: cl's objects of the own sources swapped one at a time for cppparse's
#   maps         maps.ps1: the link maps of the reference and the self-built compiler
#   cprog        cprog.ps1: the C sample with cl and the three generations of cppparse
#   matrix       matrix.ps1: the matrix sample, strict C++98 under clang, against both oracles
#   strict98     strict98.ps1: the own sources under clang -std=c++98 -pedantic, no diagnostic but the documented ones
#   lib-O0/-O2   lib.ps1: the library sample with its native driver
#   life-O0/-O2  life.ps1: the lifetime sample with its native driver
#   eh           eh.ps1: exceptions and unwind tables at -O0..-O3
#   eh-rtself    eh.ps1 again with cppparse's object of the runtime in place of cl's (CPPPARSE_RT=cppparse, row P1)
#   target       target.ps1: what the Windows x64 target adds (row P1): thread-locals against ml64 and cl, in threads under
#                both linkers and on GRIDE's runtime, shared with cl's objects, the refusals (needs GRIDE)
#   replace      replace.ps1: replaceable definitions and libcpp's allocation functions under both linkers (needs GRIDE)
#   mapcompare   mapcompare.ps1: cppparse's object maps against link's
#   crc32        crc32.ps1: every tracked file against crc32.txt
#   selfhost-O3  with -SelfhostO3 only: selfhost.ps1 -Lvl 3, both generations at -O3, generation two identical. It runs
#                last, as it leaves the -O3 compiler in out\selfhost and out\selfhost2, where the checks before it
#                find the -O2 one. The gate of a release that gets both runs (the default model and -Eh cl) uses it
# -Eh <model> runs every check with that exception model wherever a script names none (the compiler takes its default
# from the environment variable CPPPARSE_EH): harness.ps1 -Eh cl is the whole harness in cl's own model.
# -Quick runs guard, the suite and selfhost-O0 only (also with -SelfhostO3). When the suite or a selfhost check fails, the checks after it are
# reported as not run (they would test a stale compiler).
# GRIDE (row P1, docs\design-selfhost.md 4.6): a check that needs GRIDE's tools logs which it used (the folder, the
# SHA-256 of link.exe and of the runtime's libraries, GRIDE3's commit). Where GRIDE is not found (toolset.ps1 says
# where it is looked for) such a check is "SKIPPED": it is named in the summary, it is not a pass, and the harness
# then says "every check that ran passed" and not "all checks passed". -RequireGride makes a skip a failure: that
# is the gate on a machine that has GRIDE. What a check finds different under GRIDE's link from Microsoft's, and is
# known (the script prints "not under GRIDE's link: ..."), is counted on its line and in the summary.
# -RequireBench: the check bench fails where it would be skipped (it is handed on to bench.ps1): the gate on the
# machine the baseline was written on. (-RequireGride makes every skip a failure, this one too.) Before each
# check the harness waits while a bench run of another shell
# is timing (guard.ps1, Wait-BenchAlone), so that no check starts beside a timing.
# The guard (guard.ps1; a compiler fault once took 39 GB and brought the machine down). Before its first check the
# harness puts its own process into a job, a group of processes whose limits the system enforces: each process may
# commit -GuardMB (3072) MB, and all of them together -GuardTotalMB (8192) MB, since the suite runs as many
# compilers at a time as there are processors. Every process a check starts, the compilers and the test programs
# with it, is then in the job from its first instruction, with no change to the check's script, and is refused the
# allocation that would pass a limit. Each check's process is put into a job of its own inside that one as soon as
# it has started. A check's line then tells the highest memory one process of it took (its own PowerShell counts)
# and the highest of all its processes together; a check is ended with all it started when it passes its time
# limit (sixty minutes, ninety for selfhost-O3: three times a check's usual time and more; the wait is the
# harness's own, by the clock); and what a check leaves running (cl's vctip.exe, a test program that hangs) is
# ended before the next check starts. A check FAILS when the system refused one of its processes memory at a
# limit, when a process came within 16 MB of the limit per process, when it passed its time limit, when it could
# not be put into its job, or when what it left running could not be ended. The refusals are the job's own
# messages, counted: so a refusal at the limit for all together shows, and one of a process far below its limit
# that asks for much at once. The system does not promise to deliver every such message; the 16 MB rule stands
# beside the count. The check guard is exempt from both: it goes to the limit to show that it holds, and the
# harness must have counted the refusal it met there. A process of the job that ends by an exception nobody
# handles ends at once with the exception's code: no dialog holds a check. A program that ends by abort() is not
# covered by that: Windows Error Reporting handles its end first, and how long that takes is the machine's affair
# (release 6.1.60's first gate ran the eh check in 1,552 s in place of 370: 64 such programs, 20 s each). Every
# check's script therefore sets the error mode "no fault dialog" for the programs it starts (toolset.ps1).
# The harness's process stays in its job, and when it ends every process it started ends with it. So run it as a
# process of its own, as the usage line does, not with "&" from a shell that is to go on.
# Usage: powershell -ExecutionPolicy Bypass -File cpp\sandbox\scripts\harness.ps1 [-Quick] [-Eh cl] [-RequireGride] [-RequireBench] [-SelfhostO3] [-GuardMB 3072] [-GuardTotalMB 8192]
param([switch]$Quick, [string]$Eh = "", [switch]$RequireGride, [switch]$RequireBench, [switch]$SelfhostO3, [int]$GuardMB = 3072, [int]$GuardTotalMB = 8192)
$ErrorActionPreference = "Stop"
$Sandbox = Split-Path $PSScriptRoot -Parent
$logDir = "$Sandbox\out\harness"
New-Item -ItemType Directory -Force $logDir | Out-Null
. "$PSScriptRoot\guard.ps1"
$guardBytes = [long]$GuardMB * 1MB
$guardTotal = [long]$GuardTotalMB * 1MB
$guardNear = 16MB        # a process this near to its limit: its next allocation of any size would have been refused
$minutesDefault = 60     # a check's time limit, where its entry names none (Minutes)

# name, script (relative to sandbox\), arguments, an extra test of the log (the scripts lib.ps1 and life.ps1 exit 0
# whatever their driver does, maps.ps1 too), whether a failure stops the run, whether the check needs GRIDE (its
# script then exits with 77 and "skipped: GRIDE not found" where there is none), whether it may skip for a reason
# of its own (Skips: exit code 77 and a line "skipped: <why>"), the check whose result it
# builds on (After: skipped when that one was skipped, not run when that one failed), its time limit in minutes
# where it is not $minutesDefault (Minutes), and whether it takes memory up to the limit on purpose (AtLimit: guard)
$checks = @(
    @{ Name = "guard";       Script = "scripts\guardcheck.ps1"; Args = "-InJobMB $GuardMB -InJobTotalMB $GuardTotalMB"; Stop = $true; AtLimit = $true; Want = "guard: all checks passed" },
    @{ Name = "suite";       Script = "build-cppparse.ps1";     Args = "";                                   Stop = $true; Want = "build and all tests succeeded" },
    @{ Name = "random";      Script = "scripts\random.ps1";     Args = "";                                   Want = "random: all programs as cl's" },
    @{ Name = "selfhost-O0"; Script = "scripts\selfhost.ps1";   Args = "-Lvl 0 -Linker ms";                  Stop = $true; Want = "bootstrap: generation two is identical to generation one" },
    @{ Name = "selfhost-gride-O0"; Script = "scripts\selfhost.ps1"; Args = "-Lvl 0 -Linker gride -Relink";   Gride = $true; Want = "GRIDE's link: cppparse-self.exe and cppparse-self2.exe are byte-identical" },
    @{ Name = "selfhost-g-O0"; Script = "scripts\selfhost.ps1"; Args = "-Lvl 0 -Linker ms -G";            Want = "bootstrap: generation two is identical to generation one" },
    @{ Name = "selfhost-g2-O0"; Script = "scripts\selfhost.ps1"; Args = "-Lvl 0 -Linker ms -G2";          Want = "bootstrap: generation two is identical to generation one" },
    @{ Name = "selfhost-O2"; Script = "scripts\selfhost.ps1";   Args = "-Lvl 2 -Linker ms";                  Stop = $true; Want = "bootstrap: generation two is identical to generation one" },
    @{ Name = "selfhost-g-O2"; Script = "scripts\selfhost.ps1"; Args = "-Lvl 2 -Linker ms -G";            Want = "bootstrap: generation two is identical to generation one" },
    @{ Name = "selfhost-gride-O2"; Script = "scripts\selfhost.ps1"; Args = "-Lvl 2 -Linker gride -Relink";   Gride = $true; Want = "GRIDE's link: cppparse-self.exe and cppparse-self2.exe are byte-identical" },
    @{ Name = "suite-self-gride"; Script = "build-cppparse.ps1"; Args = "-Exe `"$Sandbox\out\selfhost-gride\cppparse-self.exe`""; After = "selfhost-gride-O2"; Want = "build and all tests succeeded" },
    @{ Name = "suite-self";  Script = "build-cppparse.ps1";     Args = "-Exe `"$Sandbox\out\selfhost\cppparse-self.exe`""; Want = "build and all tests succeeded" },
    @{ Name = "bench";       Script = "scripts\bench.ps1";      Args = $(if ($RequireBench) { "-RequireBench" } else { "" }); Skips = $true; After = "selfhost-O2"; Want = "(?m)^bench: passed " },
    @{ Name = "mix";         Script = "scripts\mix.ps1";        Args = "";                                   Want = "mix: all builds linked and ran" },
    @{ Name = "maps";        Script = "scripts\maps.ps1";       Args = "";                                   Want = "cppparse symbols only in ours"; Refuse = "map files missing|LNK\d{4}" },
    @{ Name = "cprog";       Script = "scripts\cprog.ps1";      Args = "" },
    @{ Name = "matrix";      Script = "scripts\matrix.ps1";     Args = "";                                   Want = "matrix sample: all checks passed" },
    @{ Name = "strict98";    Script = "scripts\strict98.ps1";   Args = "";                                   Want = "strict98: passed" },
    @{ Name = "lib-O0";      Script = "scripts\lib.ps1";        Args = "-Lvl 0";                             Want = "(?m)^ALL OK\r?$"; Refuse = "(?m)driver exit code (?!0\r?$)" },
    @{ Name = "lib-O2";      Script = "scripts\lib.ps1";        Args = "-Lvl 2";                             Want = "(?m)^ALL OK\r?$"; Refuse = "(?m)driver exit code (?!0\r?$)" },
    @{ Name = "life-O0";     Script = "scripts\life.ps1";       Args = "-Lvl 0";                             Want = "(?m)^ALL OK\r?$"; Refuse = "(?m)driver exit code (?!0\r?$)" },
    @{ Name = "life-O2";     Script = "scripts\life.ps1";       Args = "-Lvl 2";                             Want = "(?m)^ALL OK\r?$"; Refuse = "(?m)driver exit code (?!0\r?$)" },
    @{ Name = "eh";          Script = "scripts\eh.ps1";         Args = "" },
    @{ Name = "eh-rtself";   Script = "scripts\eh.ps1";         Args = "";                                   Env = @{ CPPPARSE_RT = "cppparse" }; Want = "eh: all checks passed" },
    @{ Name = "target";      Script = "scripts\target.ps1";     Args = "";                                   Gride = $true; Want = "target: all checks passed" },
    @{ Name = "replace";     Script = "scripts\replace.ps1";    Args = "";                                   Gride = $true; Want = "replace: all checks passed" },
    @{ Name = "mapcompare";  Script = "scripts\mapcompare.ps1"; Args = "" },
    @{ Name = "crc32";       Script = "scripts\crc32.ps1";      Args = "" }
)
if ($SelfhostO3) { $checks += @{ Name = "selfhost-O3"; Script = "scripts\selfhost.ps1"; Args = "-Lvl 3 -Linker ms"; Minutes = 90; Want = "bootstrap: generation two is identical to generation one" } }
if ($Quick) { $checks = @($checks | Where-Object { $_.Name -eq "guard" -or $_.Name -eq "suite" -or $_.Name -eq "selfhost-O0" }) }
if ($Eh -ne "") { $checks = @($checks | Where-Object { $_.Name -ne "bench" }) }

if ($Eh -ne "") { $env:CPPPARSE_EH = $Eh; Write-Host "=== exception model: $Eh (CPPPARSE_EH) ===" }
$started = Get-Date
$failed = @(); $notRun = @(); $skipped = @(); $skippedGride = @(); $differences = @(); $stopped = $false
Write-Host ("=== harness: {0} check(s){1}, logs in {2} ===" -f $checks.Count, $(if ($Quick) { " (-Quick)" } else { "" }), $logDir)
# the harness's own job: from here on every process it starts is held to the limit. Its handle is never closed: the
# job ends with the harness
$ownJob = [IntPtr]::Zero; $ownWhy = ""
try { $ownJob = New-GuardJob $guardBytes $guardTotal; $ownWhy = Add-GuardJobProcess $ownJob ([Diagnostics.Process]::GetCurrentProcess().Handle) } catch { $ownWhy = "$_" }
if ($ownWhy -ne "") { Write-Host "harness FAILED: no guard: the harness could not put itself into a job ($ownWhy)"; exit 1 }
Write-Host ("=== guard: a process may commit {0:N0} MB, all together {1:N0} MB; on a check's line: the highest memory of one of its processes, and of all ===" -f $GuardMB, $GuardTotalMB)
foreach ($c in $checks) {
    if ($stopped -or ($c.After -and ($failed -contains $c.After -or $notRun -contains $c.After))) { $notRun += $c.Name; Write-Host ("NOT RUN {0}" -f $c.Name); continue }
    if ($c.After -and $skipped -contains $c.After) { $skipped += $c.Name; $skippedGride += $c.Name; Write-Host ("SKIPPED {0,-17}           (GRIDE not found: {1} was skipped)" -f $c.Name, $c.After); continue }
    $log = "$logDir\$($c.Name).txt"; $err = "$logDir\$($c.Name).err.txt"
    $null = Wait-BenchAlone
    $argLine = "-NoProfile -ExecutionPolicy Bypass -File `"$Sandbox\$($c.Script)`" $($c.Args)"
    $t = Get-Date
    # the check's own process only: Start-Process -Wait waits for every process it started as well, and cl leaves
    # vctip.exe (MSVC's telemetry) behind, which can outlive the check by many minutes. The handle is taken at once,
    # so that the exit code is kept after the process ends
    # a check's own environment variables (eh-rtself: CPPPARSE_RT), set for its process and removed after it
    if ($c.Env) { foreach ($k in $c.Env.Keys) { Set-Item "env:$k" $c.Env[$k] } }
    # the check's own job, inside the harness's: it tells the check's highest memory and what the system refused,
    # and ends the check with all it started at the time limit
    $job = New-GuardJob $guardBytes $guardTotal
    $minutes = if ($c.Minutes) { $c.Minutes } else { $minutesDefault }
    $p = Start-Process -FilePath "powershell.exe" -ArgumentList $argLine -WorkingDirectory $Sandbox -NoNewWindow -PassThru -RedirectStandardOutput $log -RedirectStandardError $err
    $null = $p.Handle
    $jobWhy = Add-GuardJobProcess $job $p.Handle
    $watch = [Diagnostics.Stopwatch]::StartNew(); $timedOut = $false; $notEnded = $false; $refused = 0
    while (-not $p.WaitForExit(5000)) {
        # the job's messages are taken as they come (one for every process that starts or ends, too)
        $n = Get-GuardJobRefused $job; if ($n -gt 0) { $refused += $n }
        if ($watch.Elapsed.TotalMinutes -lt $minutes) { continue }
        # past the time limit: the job is ended, and the check's process by itself where it is not in the job or the
        # system would not end the job (what that process started then runs on, held by the harness's job, until
        # the harness ends); the wait for that has an end too
        $timedOut = $true
        $ended = Stop-GuardJob $job
        if (-not $ended -or $jobWhy -ne "") { try { $p.Kill() } catch {} }
        if (-not $p.WaitForExit(60000)) { try { $p.Kill() } catch {}; if (-not $p.WaitForExit(60000)) { $notEnded = $true } }
        break
    }
    $peak = Get-GuardJobPeak $job; $total = Get-GuardJobTotal $job
    # what the check left running is ended, and gone, before the next check starts
    $null = Stop-GuardJob $job
    for ($i = 0; $i -lt 40 -and (Get-GuardJobActive $job) -gt 0; $i++) { Start-Sleep -Milliseconds 250 }
    $leftRunning = Get-GuardJobActive $job
    # the refusals: of the check's job and of the harness's own, which is told those at the limits the two share
    $uncounted = $false
    foreach ($j in @($job, $ownJob)) { $n = Get-GuardJobRefused $j; if ($n -gt 0) { $refused += $n } elseif ($n -lt 0) { $uncounted = $true } }
    Close-GuardJob $job
    if ($c.Env) { foreach ($k in $c.Env.Keys) { Remove-Item "env:$k" -ErrorAction SilentlyContinue } }
    $secs = ((Get-Date) - $t).TotalSeconds
    $mem = "{0} MB {1} MB" -f $(if ($peak -ge 0) { "{0,6:N0}" -f ($peak / 1MB) } else { "     ?" }), $(if ($total -ge 0) { "{0,6:N0}" -f ($total / 1MB) } else { "     ?" })
    if ($notEnded) { Write-Host ("FAIL    {0,-17} {1,6:N0} s {2}  (past its time limit of $minutes min, and its process {3} could not be ended; log {4})" -f $c.Name, $secs, $mem, $p.Id, $log); Write-Host "harness FAILED: $($c.Name) does not end"; exit 1 }
    $text = (Get-Content $log -Raw -ErrorAction SilentlyContinue) + (Get-Content $err -Raw -ErrorAction SilentlyContinue)
    if ($null -eq $text) { $text = "" }
    if ($c.Gride -and $p.ExitCode -eq 77 -and $text -match "(?m)^skipped: GRIDE not found") {
        $skipped += $c.Name; $skippedGride += $c.Name; Write-Host ("SKIPPED {0,-17} {1,6:N0} s {2}  (GRIDE not found; log {3})" -f $c.Name, $secs, $mem, $log); continue
    }
    if ($c.Skips -and $p.ExitCode -eq 77 -and $text -match "(?m)^skipped: (.+?)\r?$") {
        $skipped += $c.Name; Write-Host ("SKIPPED {0,-17} {1,6:N0} s {2}  ({3}; log {4})" -f $c.Name, $secs, $mem, $Matches[1], $log); continue
    }
    $why = @()
    if ($timedOut) { $why += "ended at its time limit of $minutes min" }
    if ($jobWhy -ne "") { $why += "not in its job: $jobWhy" }
    if ($peak -lt 0 -or $total -lt 0) { $why += "its job does not tell its memory" }
    if ($uncounted) { $why += "its job does not count what the system refuses" }
    if ($leftRunning -gt 0) { $why += "$leftRunning process(es) it left running could not be ended" }
    # guard goes to the limit per process where its log says so: the harness must then have counted that refusal,
    # which shows that it would count a compiler's
    if (-not $c.AtLimit) {
        if ($refused -gt 0) { $why += "the system refused memory at a limit $refused time(s)" }
        if ($peak -ge $guardBytes - $guardNear) { $why += "a process took {0:N0} MB, the limit is {1:N0} MB" -f ($peak / 1MB), $GuardMB }
    }
    elseif ($text -match "(?m)^  ok   its memory is refused at the job's limit" -and $refused -lt 1) { $why += "the harness's jobs did not count the refusal the check met at the limit" }
    if ($p.ExitCode -ne 0) { $why += "exit $($p.ExitCode)" }
    if ($c.Want -and $text -notmatch $c.Want) { $why += "no '$($c.Want)' in the log" }
    if ($c.Refuse -and $text -match $c.Refuse) { $why += "the log has '$($Matches[0])'" }
    $known = [regex]::Matches($text, "(?m)^not under GRIDE's link:").Count
    if ($known -ne 0) { $differences += "$($c.Name) $known" }
    $untried = if ($c.AtLimit -and $text -match "(?m)^guard: all checks passed \(\d+\); (\d+) not tried") { "  ($($Matches[1]) not tried, a note in the log)" } else { "" }
    # random: programs on which cl /Od stands alone against cl /O2 and cppparse do not fail the check, and want a look
    if ($c.Name -eq "random" -and $text -match "(?m)^random: all programs as cl's .*?(\d+) where cl /Od stands alone") { $untried = "  ($($Matches[1]) where cl /Od stands alone, in the log)" }
    if ($why.Count -eq 0) { Write-Host ("PASS    {0,-17} {1,6:N0} s {2}{3}{4}" -f $c.Name, $secs, $mem, $(if ($known -ne 0) { "  ($known not under GRIDE's link, in the log)" } else { "" }), $untried) }
    else {
        Write-Host ("FAIL    {0,-17} {1,6:N0} s {2}  ({3}; log {4})" -f $c.Name, $secs, $mem, ($why -join ", "), $log)
        ($text -split "`r?`n" | Where-Object { $_.Trim() } | Select-Object -Last 12) | ForEach-Object { Write-Host "        | $_" }
        $failed += $c.Name
        if ($c.Stop) { $stopped = $true }
    }
}
Write-Host ("=== harness: {0} passed, {1} failed{2}{3}, {4:N0} min ===" -f ($checks.Count - $failed.Count - $notRun.Count - $skipped.Count), $failed.Count, $(if ($notRun.Count) { ", $($notRun.Count) not run" } else { "" }), $(if ($skipped.Count) { ", $($skipped.Count) skipped" } else { "" }), ((Get-Date) - $started).TotalMinutes)
if ($differences.Count -ne 0) { Write-Host "known differences under GRIDE's link (docs\design-selfhost.md 4.6), by check: $($differences -join ', ')" }
if ($skippedGride.Count -ne 0) { Write-Host "skipped, which is not passed (GRIDE not found): $($skippedGride -join ', ')" }
if ($skipped.Count -ne $skippedGride.Count) { Write-Host "skipped, which is not passed (the reason is on its line): $(@($skipped | Where-Object { $skippedGride -notcontains $_ }) -join ', ')" }
if ($failed.Count -ne 0 -or $notRun.Count -ne 0) { Write-Host "harness FAILED: $($failed -join ', ')"; exit 1 }
if ($skipped.Count -ne 0) {
    if ($RequireGride) { Write-Host "harness FAILED: -RequireGride, and $($skipped.Count) check(s) skipped"; exit 1 }
    Write-Host "harness: every check that ran passed; $($skipped.Count) skipped"
    exit 0
}
Write-Host "harness: all checks passed"
exit 0
