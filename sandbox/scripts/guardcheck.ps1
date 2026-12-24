# guardcheck.ps1 - the harness's first check, "guard": do the guards of guard.ps1 hold? It builds
# examples\sample-guard\runaway.cpp with cl, a program that takes memory without end or runs for ever, and tries:
#   1. a job with a limit of 512 MB per process around a PowerShell that knows nothing of the guard and starts the
#      program, as a check of the harness starts a compiler: malloc must be refused below the limit, the job's
#      highest memory must say so, and the job must have counted the refusal
#   2. the same with operator new and no handler: the program must reach the limit and end by its unhandled
#      exception (cl's runtime ends it with 0xC0000409); and a program that writes through a null pointer must end
#      at once with the fault's code, 0xC0000005: no dialog may hold a check whose program faults (that the job
#      has the flag for it is part 7's; this case shows the outcome)
#   3. a program that asks for 1 GB at once in that job: it must be refused and the job must count it, though the
#      program's memory never came near the limit; and a job of 512 MB per process and 300 MB for all its processes
#      together: malloc must be refused below 300 MB
#   4. the program that runs for ever, in a job that is ended after five seconds (the wall-clock limit of a check):
#      nothing may be left running
#   5. the same, the job's handle closed and nothing else: what is in the job must end with it
#   5a. the error mode toolset.ps1 sets for the programs a script starts ("no fault dialog"): a program that ends
#      by abort() must end with 0xC0000409, and at once (the time is printed; Windows Error Reporting would hold
#      it for seconds, as it holds the program of case 2, which a PowerShell of its own starts)
#   6. Invoke-Guarded: a program that ends gives its output, stdout and stderr apart, and its exit code; one that
#      takes memory is ended above 256 MB, one that runs for ever after three seconds, each with exit code -998 and
#      a RUNAWAY line in out\runaway.log; a program that does not exist gives -997
#   7. the job this script itself runs in. harness.ps1 puts every check into a job (-InJobMB and -InJobTotalMB tell
#      the limits it set, in MB): the limits must be those, the job must have the flags "die on unhandled
#      exception" and "kill on job close", a program started here must be in the job, and its memory must be
#      refused at the limit per process (committed and not written to, so that no page of it is
#      used). The last is not tried above 4 GB, nor when the system has less commit free than the limit and 1 GB
#      more: the system would refuse before the job does. Run by hand outside a job this part is a note, not a test.
#      What is not tried is a line "  note ..." and is counted on the last line.
# The cases' own jobs lie inside the check's. The system tells a refusal to the outermost job whose limit it is, so
# the harness's limit per process must be above the cases' 512 MB, or the cases do not see their refusals.
# The last line is "guard: all checks passed", or "guard FAILED" with exit code 1; harness.ps1 then stops, since it
# would start everything else under a guard that does not hold.
param([int]$InJobMB = 0, [int]$InJobTotalMB = 0, [string]$Linker = "")
. "$PSScriptRoot\toolset.ps1"
. "$PSScriptRoot\guard.ps1"
$ErrorActionPreference = "Continue"
$out = "$Sandbox\out\guard"
New-Item -ItemType Directory -Force $out | Out-Null
$failed = 0; $passed = 0; $notes = 0
function Note([string]$what) { $script:notes++; Write-Host "  note $what" }
function Verdict([string]$case, [bool]$ok, [string]$got) {
    if ($ok) { $script:passed++; Write-Host "  ok   $case ($got)" } else { $script:failed++; Write-Host "  FAIL $case ($got)" }
}
# the program: cl's, linked by Microsoft's link whatever CPPPARSE_LINKER says (the guard is not a test of a linker)
$prog = "$out\runaway.exe"
Remove-Item $prog, "$out\runaway.obj" -ErrorAction SilentlyContinue
$msg = @(& $cl /nologo /c /O2 /EHsc /W4 /WX "/Fo$out\runaway.obj" "$RepositoryRoot\examples\sample-guard\runaway.cpp" 2>&1 | ForEach-Object { "$_" })
if ($LASTEXITCODE -eq 0) { $msg = @(Link-Program @("$out\runaway.obj") $prog -With "ms") }
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $prog)) { Write-Host "  FAIL cl's build of sample-guard\runaway.cpp"; $msg | Select-Object -First 10 | ForEach-Object { Write-Host "  | $_" }; Write-Host "guard FAILED"; exit 1 }
# what stands for a check: a PowerShell of its own that starts the program with "&" and knows no guard
$child = "$out\child.ps1"
Set-Content -Encoding ascii $child @'
param([string]$Program, [string]$What = "")
if ($What -ne "") { & $Program $What } else { & $Program }
exit $LASTEXITCODE
'@
# the copies of the program that still run (ours: by the path), after waiting up to five seconds for them to end
function Get-Left {
    for ($i = 0; $i -lt 20; $i++) {
        $left = @(Get-Process runaway -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $prog })
        if ($left.Count -eq 0) { break }
        Start-Sleep -Milliseconds 250
    }
    return $left.Count
}
# ends what a case that failed left running: the child, and the copies of the program this script started
function Stop-Left($Process) {
    if ($Process -and -not $Process.HasExited) { try { $Process.Kill() } catch {} }
    Get-Process runaway -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $prog } | ForEach-Object { try { $_.Kill() } catch {} }
}
# starts the child in a new job, as harness.ps1 starts a check, and waits -MaxSeconds; past them the job is ended
# (-CloseOnly: its handle is closed and nothing else)
function Run-InJob([string]$What, [long]$Limit, [int]$MaxSeconds, [long]$Whole = 0, [switch]$CloseOnly) {
    $log = "$out\child.txt"; $err = "$out\child.err.txt"
    Remove-Item $log, $err -ErrorAction SilentlyContinue
    $job = New-GuardJob $Limit $Whole
    $argLine = "-NoProfile -ExecutionPolicy Bypass -File `"$child`" -Program `"$prog`"" + $(if ($What -ne "") { " -What $What" } else { "" })
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $p = Start-Process -FilePath "powershell.exe" -ArgumentList $argLine -NoNewWindow -PassThru -RedirectStandardOutput $log -RedirectStandardError $err
    $null = $p.Handle
    $why = Add-GuardJobProcess $job $p.Handle
    $ended = $false; $peak = -1; $total = -1; $refused = -1; $open = $true
    if (-not $p.WaitForExit($MaxSeconds * 1000)) {
        $ended = $true
        if ($CloseOnly) { Close-GuardJob $job; $open = $false } else { $null = Stop-GuardJob $job }
        $null = $p.WaitForExit(10000)
    }
    if ($open) { $peak = Get-GuardJobPeak $job; $total = Get-GuardJobTotal $job; $refused = Get-GuardJobRefused $job; Close-GuardJob $job }
    $exited = $p.HasExited
    $code = if ($exited) { $p.ExitCode } else { "none" }
    $left = Get-Left
    if (-not $exited -or $left -ne 0) { Stop-Left $p }
    $text = "$(Get-Content $log -Raw -ErrorAction SilentlyContinue)$(Get-Content $err -Raw -ErrorAction SilentlyContinue)"
    return @{ Assign = $why; Exited = $exited; Code = $code; Ended = $ended; Peak = $peak; Total = $total; Refused = $refused; Left = $left; Seconds = $sw.Elapsed.TotalSeconds; Text = $text }
}
function Refused([string]$text) { if ($text -match 'allocation refused after (\d+) MB') { return [int]$Matches[1] }; return -1 }

Write-Host "=== guard: a job of 512 MB per process around a script that knows no guard ==="
$r = Run-InJob "" 512MB 60
$at = Refused $r.Text
Verdict "malloc is refused below the limit" ($r.Assign -eq "" -and -not $r.Ended -and $r.Code -eq 7 -and $at -ge 384 -and $at -le 512) ("refused after $at MB, exit code $($r.Code), {0:N1} s{1}" -f $r.Seconds, $(if ($r.Assign) { ", $($r.Assign)" } else { "" }))
Verdict "the job tells its highest memory" ($r.Peak -ge ([long]$at * 1MB) -and $r.Peak -le 512MB -and $r.Total -ge $r.Peak) ("one process {0:N0} MB, all together {1:N0} MB" -f ($r.Peak / 1MB), ($r.Total / 1MB))
Verdict "the job counts the refusal" ($r.Refused -ge 1) ("$($r.Refused)")
$r = Run-InJob "new" 512MB 60
Verdict "operator new without a handler: the program ends by its unhandled exception" ($r.Assign -eq "" -and -not $r.Ended -and $r.Code -eq -1073740791 -and $r.Text -notmatch 'no limit held' -and $r.Peak -ge 384MB -and $r.Peak -le 512MB -and $r.Refused -ge 1) ("exit code $(if ($r.Exited) { "0x{0:X8}" -f [int]$r.Code } else { "none" }), {0:N1} s, highest memory {1:N0} MB, refused $($r.Refused)" -f $r.Seconds, ($r.Peak / 1MB))
$r = Run-InJob "fault" 512MB 60
Verdict "a write through a null pointer ends the program at once with the fault's code" ($r.Assign -eq "" -and -not $r.Ended -and $r.Code -eq -1073741819) ("exit code $(if ($r.Exited) { "0x{0:X8}" -f [int]$r.Code } else { "none" }), {0:N1} s" -f $r.Seconds)
$r = Run-InJob "big" 512MB 60
Verdict "1 GB asked for at once is refused and counted, far below the limit" ($r.Assign -eq "" -and -not $r.Ended -and $r.Code -eq 7 -and $r.Text -match '1 GB refused' -and $r.Refused -ge 1 -and $r.Peak -ge 0 -and $r.Peak -lt 256MB) ("exit code $($r.Code), refused $($r.Refused), highest memory {0:N0} MB" -f ($r.Peak / 1MB))
$r = Run-InJob "" 512MB 60 300MB
$at = Refused $r.Text
Verdict "a limit of 300 MB for the whole job: malloc is refused below it" ($r.Assign -eq "" -and -not $r.Ended -and $r.Code -eq 7 -and $at -ge 128 -and $at -lt 300 -and $r.Total -ge ([long]$at * 1MB) -and $r.Total -le 316MB -and $r.Refused -ge 1) ("refused after $at MB, exit code $($r.Code), highest memory of all {0:N0} MB, refused $($r.Refused)" -f ($r.Total / 1MB))
$r = Run-InJob "loop" 512MB 5
Verdict "a program that runs for ever ends with its job" ($r.Assign -eq "" -and $r.Ended -and $r.Exited -and $r.Code -eq 998 -and $r.Left -eq 0) ("the job was ended after {0:N1} s, exit code $($r.Code), $($r.Left) still running" -f $r.Seconds)
$r = Run-InJob "loop" 512MB 3 -CloseOnly
Verdict "closing the job's handle ends what is in it" ($r.Assign -eq "" -and $r.Ended -and $r.Exited -and $r.Left -eq 0) ("exit code $($r.Code), $($r.Left) still running")

Write-Host "=== guard: the error mode of the programs a script starts (toolset.ps1) ==="
$mode = [Cppparse.ErrorMode]::GetErrorMode()
$t = Invoke-Guarded $prog @("abort") 1GB 60 50
Verdict "a program that ends by abort() is not held by Windows Error Reporting" (($mode -band 2) -ne 0 -and $script:guardRc -eq -1073740791) ("error mode 0x{0:x}, before toolset.ps1 0x{1:x}; exit code 0x{2:X8}, {3:N1} s{4}" -f $mode, $ErrorModeBefore, [int]$script:guardRc, $script:guardSeconds, $(if ($script:guardSeconds -gt 2) { ": slow, was it held after all?" } else { "" }))
Write-Host "=== guard: Invoke-Guarded ==="
$t = Invoke-Guarded $prog @("code")
Verdict "a program that ends: its output and exit code" ($script:guardRc -eq 42 -and $script:guardOut -match '^runaway: to stdout\s*$' -and $script:guardErr -match '^runaway: to stderr\s*$' -and $t -match 'to stdout' -and $t -match 'to stderr') ("exit code $script:guardRc")
$t = Invoke-Guarded $prog @("slow") 256MB 60 100
$logged = "$(Get-Content $GuardLog -Tail 1 -ErrorAction SilentlyContinue)"
$left = Get-Left
Verdict "a program that takes memory is ended above 256 MB" ($script:guardRc -eq $GuardKilled -and $t -match 'RUNAWAY \(private bytes \d+ MB\)' -and $script:guardPeak -gt 256MB -and $script:guardPeak -lt 1GB -and $logged -match 'RUNAWAY \(private bytes' -and $left -eq 0) ("exit code $script:guardRc, highest memory seen {0:N0} MB, {1:N1} s" -f ($script:guardPeak / 1MB), $script:guardSeconds)
$t = Invoke-Guarded $prog @("loop") 3GB 3
$logged = "$(Get-Content $GuardLog -Tail 1 -ErrorAction SilentlyContinue)"
$left = Get-Left
Verdict "a program that runs for ever is ended after 3 s" ($script:guardRc -eq $GuardKilled -and $t -match 'RUNAWAY \(3 s\)' -and $logged -match 'RUNAWAY \(3 s\)' -and $left -eq 0) ("exit code $script:guardRc, {0:N1} s" -f $script:guardSeconds)
if ($left -ne 0) { Stop-Left $null }
$t = Invoke-Guarded "$out\no-such-program.exe" @("x")
Verdict "a program that does not exist" ($script:guardRc -eq $GuardNotStarted -and $t -match 'could not start') ("exit code $script:guardRc")

Write-Host "=== guard: the job this check runs in ==="
$limit = Get-GuardJobLimit
if ($InJobMB -ne 0) { Verdict "this check is in a job with the harness's limit of $InJobMB MB per process" ($limit -eq ([long]$InJobMB * 1MB)) ("{0:N0} MB" -f ($limit / 1MB)) }
if ($InJobTotalMB -ne 0) { $whole = Get-GuardJobTotalLimit; Verdict "and of $InJobTotalMB MB for all its processes together" ($whole -eq ([long]$InJobTotalMB * 1MB)) ("{0:N0} MB" -f ($whole / 1MB)) }
if ($limit -eq 0) { Note "this PowerShell is in no job with a limit per process: what a check inherits from harness.ps1 is not tested here" }
else {
    $mb = [int]($limit / 1MB)
    $flags = Get-GuardJobFlags
    Verdict "the job ends a process at an unhandled exception and ends with its handle" (($flags -band 0x400) -ne 0 -and ($flags -band 0x2000) -ne 0) ("flags 0x{0:x}" -f $flags)
    $t = & $prog limit 2>&1 | Out-String
    $own = if ($t -match "job limit $mb MB per process, flags 0x([0-9a-f]+)") { [Convert]::ToInt32($Matches[1], 16) } else { 0 }
    Verdict "a program started here is in the job, with those flags" (($own -band 0x2500) -eq 0x2500) ($t.Trim())
    $free = [int]((Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory / 1024)
    if ($limit -gt 4GB) { Note "the limit of $mb MB is above 4 GB: it is not tried by allocation" }
    elseif ($free -lt $mb + 1024) { Note "the system has $free MB of commit free, less than the limit of $mb MB and 1 GB more: the limit is not tried by allocation" }
    else {
        $t = & $prog untouched 2>&1 | Out-String
        $code = $LASTEXITCODE; $at = Refused $t
        Verdict "its memory is refused at the job's limit" ($code -eq 7 -and $at -ge ($mb - 64) -and $at -le $mb) ("refused after $at MB, exit code $code; the system had $free MB of commit free")
    }
}
if ($failed -ne 0) { Write-Host "guard FAILED: $failed of $($passed + $failed) check(s)"; exit 1 }
Write-Host "guard: all checks passed ($passed)$(if ($notes -ne 0) { "; $notes not tried, see the note(s) above" })"
exit 0
