# guard.ps1 - dot-sourced: the memory and time guard of the scripts. A compiler fault once took 39 GB and brought the
# machine down; since then no cppparse.exe and no compiled test program is started outside a guard. Two guards:
#
#   Invoke-Guarded <program> <arguments> [-MaxBytes 3GB] [-MaxSeconds 120] [-PollMs 250] [-Affinity 0]
#       runs one program and ends it when its private bytes pass -MaxBytes or after -MaxSeconds, looking every
#       -PollMs milliseconds. It returns the program's output (stdout, then stderr; each alone in $script:guardOut
#       and $script:guardErr) and sets $script:guardRc to the exit code ($GuardKilled, -998: ended by the guard,
#       and $script:guardWhy says for what; $GuardNotStarted, -997: the program could not be started), $script:guardPeak to the highest private bytes
#       seen and $script:guardSeconds to the time it ran. When it ends a program it prints a line "RUNAWAY (<why>):
#       killed <command line>" and adds it to out\runaway.log. It looks only every -PollMs, so a program can pass
#       the limit by what it takes in that time; the job below cannot be passed.
#       -Affinity <mask>, for a timing (bench.ps1): the program runs at high priority on the logical processors of
#       the mask, set as soon as it has started ($script:guardPinned is false where the system refused that).
#       $script:guardLife is the time from the program's start to its end as the system recorded them, in seconds
#       (0 where it does not say), without what PowerShell needs to start it and to see its end.
#
#   a timing is alone (the bench check): bench.ps1 holds a mutex of the machine while it times, and harness.ps1
#   and random.ps1 wait for it before each check, so that no check of another run starts beside a timing.
#       Enter-BenchAlone [-Seconds 1800]  takes the mutex; false when another bench run still holds it after
#                                      -Seconds. Leave-BenchAlone gives it back
#       Wait-BenchAlone [-Seconds 3600]   waits while a bench run holds the mutex, and says so once; returns the
#                                      seconds it waited (it goes on after -Seconds, whoever holds it)
#
#   a job: a Windows job object, a group of processes with limits that the system itself enforces. A process started
#   by a process of the job is in the job, so a script that knows nothing of the guard is held with all it starts.
#       New-GuardJob [-MaxBytes 3GB] [-MaxJobBytes 0]
#                                      a job whose every process may commit at most -MaxBytes, and all its processes
#                                      together -MaxJobBytes (0: no limit for the whole): the system refuses the
#                                      allocation that would pass either (malloc returns 0, operator new throws).
#                                      A process of it that ends by an exception nobody handles ends at once, with
#                                      the exception's code as its exit code and no dialog (die on unhandled
#                                      exception), and when the job's last handle is closed every process still in
#                                      it is ended (kill on job close)
#       Add-GuardJobProcess <job> <process handle>   puts a process into the job; returns "" or why it could not.
#                                      The process may be in a job already: the new job is then nested in that one
#       Get-GuardJobPeak <job>         the highest committed memory of one process of the job so far, in bytes
#       Get-GuardJobTotal <job>        the highest committed memory of all its processes together so far
#       Get-GuardJobRefused <job>      how often the system has refused a process of the job memory at a limit
#                                      since the last call (the job's own messages, so it counts the refusals
#                                      themselves, also of a process that was far below the limit and asked for
#                                      much at once). Where jobs lie in one another the system tells the
#                                      outermost job whose limit it was: ask each job of the chain. The system
#                                      does not promise to deliver every such message, so a count of 0 is no
#                                      proof; the highest memory stands beside it
#       Get-GuardJobActive <job>       the number of processes in the job now
#       Stop-GuardJob <job>            ends every process of the job (exit code 998); false where the system
#                                      refused. A job has time limits of its own, but they count processor time,
#                                      which a program that waits never spends: the wall-clock limit is the
#                                      caller's own wait followed by this
#       Close-GuardJob <job>           closes the handle (and so ends what is left in the job)
#       Get-GuardJobLimit              the limit per process of the job this PowerShell is in, in bytes; 0 where it
#                                      is in no job or the job has no such limit. Get-GuardJobTotalLimit: its
#                                      limit for all its processes together. Get-GuardJobFlags: that job's
#                                      limit flags (0x100 memory per process, 0x200 memory of the whole job, 0x400
#                                      die on unhandled exception, 0x2000 kill on job close)
#   The job's "die on unhandled exception" does not cover a program that ends by abort() (cl's runtime: a fast
#   fail, 0xC0000409): Windows Error Reporting handles that end first. toolset.ps1 sees to it (the error mode).
#   harness.ps1 puts itself into such a job before its first check and each check into a nested one; its check
#   "guard" (guardcheck.ps1) shows that both guards hold.
# The job functions compile a small C# class on first use (about a second); Invoke-Guarded needs none of it.
$GuardSandbox    = Split-Path $PSScriptRoot -Parent
$GuardLog        = "$GuardSandbox\out\runaway.log"
$GuardKilled     = -998
$GuardNotStarted = -997
# one argument as the C runtime's command line takes it apart again: quoted when it is empty or holds a blank or a
# quote; a quote gets a backslash, and the backslashes in front of a quote (or of the closing one) are doubled
function Format-GuardArg([string]$a) {
    if ($a -ne "" -and $a -notmatch '[\s"]') { return $a }
    $b = [regex]::Replace($a, '(\\*)"', '$1$1\"')
    $b = [regex]::Replace($b, '(\\+)$', '$1$1')
    return '"' + $b + '"'
}
function Format-GuardArgs([string[]]$Arguments) { return (@($Arguments | ForEach-Object { Format-GuardArg $_ }) -join ' ') }
function Write-Runaway([string]$Why, [string]$What) {
    $msg = "RUNAWAY ($Why): killed $What"
    Write-Host $msg
    New-Item -ItemType Directory -Force (Split-Path $GuardLog -Parent) | Out-Null
    Add-Content $GuardLog "$(Get-Date -Format s) $msg"
    return $msg
}
# a file another process may still hold open for writing
function Read-GuardText([string]$Path) {
    if (-not (Test-Path $Path)) { return "" }
    try {
        $fs = New-Object IO.FileStream($Path, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::ReadWrite)
        try { $r = New-Object IO.StreamReader($fs); return $r.ReadToEnd() } finally { $fs.Close() }
    } catch { return "" }
}
function Invoke-Guarded([string]$Program, [string[]]$Arguments = @(), [long]$MaxBytes = 3GB, [int]$MaxSeconds = 120, [int]$PollMs = 250, [long]$Affinity = 0) {
    $so = [IO.Path]::GetTempFileName(); $se = [IO.Path]::GetTempFileName()
    $al = Format-GuardArgs $Arguments
    $sp = @{ FilePath = $Program; NoNewWindow = $true; PassThru = $true; RedirectStandardOutput = $so; RedirectStandardError = $se }
    if ($al -ne "") { $sp.ArgumentList = $al }
    $script:guardRc = $GuardNotStarted; $script:guardPeak = 0; $script:guardSeconds = 0; $script:guardOut = ""; $script:guardErr = ""; $script:guardWhy = ""; $script:guardLife = 0; $script:guardPinned = $true
    $p = $null
    try { $p = Start-Process @sp -ErrorAction Stop } catch { $script:guardErr = "Invoke-Guarded: could not start $Program ($_)" }
    if ($null -eq $p) { Remove-Item $so, $se -ErrorAction SilentlyContinue; return $script:guardErr }
    $null = $p.Handle
    if ($Affinity -ne 0) { try { $p.PriorityClass = 'High'; $p.ProcessorAffinity = [IntPtr]$Affinity } catch { $script:guardPinned = $false } }
    $sw = [Diagnostics.Stopwatch]::StartNew(); $why = ""
    while (-not $p.WaitForExit($PollMs)) {
        $mem = 0
        try { $p.Refresh(); $mem = $p.PrivateMemorySize64 } catch {}
        if ($mem -gt $script:guardPeak) { $script:guardPeak = $mem }
        if ($mem -gt $MaxBytes) { $why = "private bytes $([int]($mem / 1MB)) MB" }
        elseif ($sw.Elapsed.TotalSeconds -gt $MaxSeconds) { $why = "$MaxSeconds s" }
        if ($why -ne "") { try { $p.Kill() } catch {}; $null = $p.WaitForExit(30000); break }
    }
    $script:guardSeconds = $sw.Elapsed.TotalSeconds
    try { $script:guardLife = ($p.ExitTime - $p.StartTime).TotalSeconds } catch { $script:guardLife = 0 }
    $script:guardOut = Read-GuardText $so; $script:guardErr = Read-GuardText $se
    Remove-Item $so, $se -ErrorAction SilentlyContinue
    $text = $script:guardOut + $script:guardErr
    $script:guardWhy = $why
    if ($why -ne "") { $script:guardRc = $GuardKilled; return $text + "`n" + (Write-Runaway $why "$Program $al") }
    $script:guardRc = $p.ExitCode
    return $text
}
# the mutex of a timing: one for the machine, whoever runs the scripts (it is made so that every user's shell,
# with or without an administrator's rights, may wait for it). A holder that ended without giving it back has left
# it free (the system says "abandoned", which counts as taken here)
$BenchAloneName = "Global\cppparse-bench"
$script:benchAlone = $null
function Open-BenchMutex {
    $rule = New-Object Security.AccessControl.MutexAccessRule((New-Object Security.Principal.SecurityIdentifier([Security.Principal.WellKnownSidType]::WorldSid, $null)), ([Security.AccessControl.MutexRights]"Synchronize, Modify"), ([Security.AccessControl.AccessControlType]::Allow))
    $security = New-Object Security.AccessControl.MutexSecurity
    $security.AddAccessRule($rule)
    $made = $false
    return New-Object Threading.Mutex($false, $BenchAloneName, [ref]$made, $security)
}
function Enter-BenchAlone([int]$Seconds = 1800) {
    if ($null -ne $script:benchAlone) { return $true }
    $m = $null
    try { $m = Open-BenchMutex } catch { Write-Host "note: the mutex $BenchAloneName cannot be had ($_); the timing goes on without it"; return $true }
    $got = $false
    try { $got = $m.WaitOne([TimeSpan]::FromSeconds($Seconds)) } catch [Threading.AbandonedMutexException] { $got = $true }
    if ($got) { $script:benchAlone = $m } else { $m.Close() }
    return $got
}
function Leave-BenchAlone {
    if ($null -eq $script:benchAlone) { return }
    try { $script:benchAlone.ReleaseMutex() } catch {}
    $script:benchAlone.Close(); $script:benchAlone = $null
}
function Wait-BenchAlone([int]$Seconds = 3600) {
    $m = $null
    try { $m = Open-BenchMutex } catch { Write-Host "note: the mutex $BenchAloneName cannot be had ($_); a bench run of another shell is not waited for"; return 0 }
    $sw = [Diagnostics.Stopwatch]::StartNew(); $got = $false
    try {
        $got = $m.WaitOne(0)
        if (-not $got) {
            Write-Host "a bench run is timing (bench.ps1 holds the mutex $BenchAloneName): waiting for it"
            $got = $m.WaitOne([TimeSpan]::FromSeconds($Seconds))
        }
    } catch [Threading.AbandonedMutexException] { $got = $true }
    if ($got) { try { $m.ReleaseMutex() } catch {} }
    $m.Close()
    return [int]$sw.Elapsed.TotalSeconds
}

function Use-GuardJob {
    if ("CppparseGuardJob" -as [type]) { return }
    Add-Type -TypeDefinition @"
using System; using System.Collections.Generic; using System.Runtime.InteropServices;
public static class CppparseGuardJob {
    [StructLayout(LayoutKind.Sequential)] public struct Basic { public long PerProcessUserTimeLimit; public long PerJobUserTimeLimit; public uint LimitFlags; public UIntPtr MinimumWorkingSetSize; public UIntPtr MaximumWorkingSetSize; public uint ActiveProcessLimit; public UIntPtr Affinity; public uint PriorityClass; public uint SchedulingClass; }
    [StructLayout(LayoutKind.Sequential)] public struct IoCounters { public ulong a, b, c, d, e, f; }
    [StructLayout(LayoutKind.Sequential)] public struct Extended { public Basic Basic; public IoCounters Io; public UIntPtr ProcessMemoryLimit; public UIntPtr JobMemoryLimit; public UIntPtr PeakProcessMemoryUsed; public UIntPtr PeakJobMemoryUsed; }
    [StructLayout(LayoutKind.Sequential)] public struct Accounting { public long TotalUserTime; public long TotalKernelTime; public long ThisPeriodTotalUserTime; public long ThisPeriodTotalKernelTime; public uint TotalPageFaultCount; public uint TotalProcesses; public uint ActiveProcesses; public uint TotalTerminatedProcesses; }
    [StructLayout(LayoutKind.Sequential)] public struct Port { public IntPtr CompletionKey; public IntPtr CompletionPort; }
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] static extern IntPtr CreateJobObject(IntPtr attributes, string name);
    [DllImport("kernel32.dll", SetLastError = true)] static extern bool SetInformationJobObject(IntPtr job, int infoClass, ref Extended info, int length);
    [DllImport("kernel32.dll", SetLastError = true)] static extern bool SetInformationJobObject(IntPtr job, int infoClass, ref Port info, int length);
    [DllImport("kernel32.dll", SetLastError = true)] static extern bool QueryInformationJobObject(IntPtr job, int infoClass, out Extended info, int length, IntPtr returned);
    [DllImport("kernel32.dll", SetLastError = true)] static extern bool QueryInformationJobObject(IntPtr job, int infoClass, out Accounting info, int length, IntPtr returned);
    [DllImport("kernel32.dll", SetLastError = true)] static extern bool AssignProcessToJobObject(IntPtr job, IntPtr process);
    [DllImport("kernel32.dll", SetLastError = true)] static extern bool TerminateJobObject(IntPtr job, uint exitCode);
    [DllImport("kernel32.dll", SetLastError = true)] static extern IntPtr CreateIoCompletionPort(IntPtr file, IntPtr existing, UIntPtr key, uint threads);
    [DllImport("kernel32.dll", SetLastError = true)] static extern bool GetQueuedCompletionStatus(IntPtr port, out uint bytes, out UIntPtr key, out IntPtr overlapped, uint milliseconds);
    [DllImport("kernel32.dll", SetLastError = true)] static extern bool CloseHandle(IntPtr handle);
    const int BasicAccountingInformation = 1, AssociateCompletionPortInformation = 7, ExtendedLimitInformation = 9;
    const uint ProcessMemory = 0x100, JobMemory = 0x200, DieOnUnhandledException = 0x400, KillOnJobClose = 0x2000;
    const uint MsgProcessMemoryLimit = 9, MsgJobMemoryLimit = 10;
    static readonly Dictionary<IntPtr, IntPtr> ports = new Dictionary<IntPtr, IntPtr>();   // a job's completion port
    // a job with a limit of committed memory for each process and, where bytesWholeJob is not 0, for all together;
    // throws where the system refuses it
    public static IntPtr Create(long bytesPerProcess, long bytesWholeJob) {
        if (IntPtr.Size == 4 && (bytesPerProcess > uint.MaxValue || bytesWholeJob > uint.MaxValue)) throw new Exception("a limit of 4 GB or more needs a 64-bit PowerShell");
        IntPtr job = CreateJobObject(IntPtr.Zero, null);
        if (job == IntPtr.Zero) throw new Exception("CreateJobObject failed, error " + Marshal.GetLastWin32Error());
        Extended e = new Extended();
        e.Basic.LimitFlags = ProcessMemory | DieOnUnhandledException | KillOnJobClose | (bytesWholeJob != 0 ? JobMemory : 0);
        e.ProcessMemoryLimit = (UIntPtr)(ulong)bytesPerProcess;
        e.JobMemoryLimit = (UIntPtr)(ulong)bytesWholeJob;
        if (!SetInformationJobObject(job, ExtendedLimitInformation, ref e, Marshal.SizeOf(typeof(Extended)))) {
            int error = Marshal.GetLastWin32Error(); CloseHandle(job);
            throw new Exception("SetInformationJobObject failed, error " + error);
        }
        // the job's messages: the system posts one for each allocation it refuses at a limit
        IntPtr port = CreateIoCompletionPort(new IntPtr(-1), IntPtr.Zero, UIntPtr.Zero, 1);
        if (port == IntPtr.Zero) { int error = Marshal.GetLastWin32Error(); CloseHandle(job); throw new Exception("CreateIoCompletionPort failed, error " + error); }
        Port p = new Port(); p.CompletionKey = job; p.CompletionPort = port;
        if (!SetInformationJobObject(job, AssociateCompletionPortInformation, ref p, Marshal.SizeOf(typeof(Port)))) {
            int error = Marshal.GetLastWin32Error(); CloseHandle(port); CloseHandle(job);
            throw new Exception("the job's messages could not be had (SetInformationJobObject, error " + error + ")");
        }
        ports[job] = port;
        return job;
    }
    public static string Assign(IntPtr job, IntPtr process) { return AssignProcessToJobObject(job, process) ? "" : ("AssignProcessToJobObject failed, error " + Marshal.GetLastWin32Error()); }
    // the highest committed memory of one process of the job, and of all together; -1 where the system does not say
    public static long Peak(IntPtr job) {
        Extended e;
        if (!QueryInformationJobObject(job, ExtendedLimitInformation, out e, Marshal.SizeOf(typeof(Extended)), IntPtr.Zero)) return -1;
        return (long)(ulong)e.PeakProcessMemoryUsed;
    }
    public static long Total(IntPtr job) {
        Extended e;
        if (!QueryInformationJobObject(job, ExtendedLimitInformation, out e, Marshal.SizeOf(typeof(Extended)), IntPtr.Zero)) return -1;
        return (long)(ulong)e.PeakJobMemoryUsed;
    }
    // the refusals at a memory limit since the last call; -1 for a job this class did not make
    public static int Refused(IntPtr job) {
        IntPtr port;
        if (!ports.TryGetValue(job, out port)) return -1;
        int n = 0; uint message; UIntPtr key; IntPtr value;
        while (GetQueuedCompletionStatus(port, out message, out key, out value, 0)) if (message == MsgProcessMemoryLimit || message == MsgJobMemoryLimit) ++n;
        return n;
    }
    public static int Active(IntPtr job) {
        Accounting a;
        if (!QueryInformationJobObject(job, BasicAccountingInformation, out a, Marshal.SizeOf(typeof(Accounting)), IntPtr.Zero)) return -1;
        return (int)a.ActiveProcesses;
    }
    // the limit per process, the limit for the whole job and the limit flags of the job (IntPtr.Zero: the job of
    // the calling process); 0: no job, or no such limit
    public static long Limit(IntPtr job) {
        Extended e;
        if (!QueryInformationJobObject(job, ExtendedLimitInformation, out e, Marshal.SizeOf(typeof(Extended)), IntPtr.Zero)) return 0;
        return (e.Basic.LimitFlags & ProcessMemory) != 0 ? (long)(ulong)e.ProcessMemoryLimit : 0;
    }
    public static long TotalLimit(IntPtr job) {
        Extended e;
        if (!QueryInformationJobObject(job, ExtendedLimitInformation, out e, Marshal.SizeOf(typeof(Extended)), IntPtr.Zero)) return 0;
        return (e.Basic.LimitFlags & JobMemory) != 0 ? (long)(ulong)e.JobMemoryLimit : 0;
    }
    public static uint Flags(IntPtr job) {
        Extended e;
        if (!QueryInformationJobObject(job, ExtendedLimitInformation, out e, Marshal.SizeOf(typeof(Extended)), IntPtr.Zero)) return 0;
        return e.Basic.LimitFlags;
    }
    public static bool Kill(IntPtr job) { return TerminateJobObject(job, 998); }
    public static void Close(IntPtr job) {
        IntPtr port;
        if (ports.TryGetValue(job, out port)) { ports.Remove(job); CloseHandle(port); }
        CloseHandle(job);
    }
}
"@
}
function New-GuardJob([long]$MaxBytes = 3GB, [long]$MaxJobBytes = 0) { Use-GuardJob; return [CppparseGuardJob]::Create($MaxBytes, $MaxJobBytes) }
function Add-GuardJobProcess([IntPtr]$Job, [IntPtr]$Process) { Use-GuardJob; return [CppparseGuardJob]::Assign($Job, $Process) }
function Get-GuardJobPeak([IntPtr]$Job) { Use-GuardJob; return [CppparseGuardJob]::Peak($Job) }
function Get-GuardJobTotal([IntPtr]$Job) { Use-GuardJob; return [CppparseGuardJob]::Total($Job) }
function Get-GuardJobRefused([IntPtr]$Job) { Use-GuardJob; return [CppparseGuardJob]::Refused($Job) }
function Get-GuardJobActive([IntPtr]$Job) { Use-GuardJob; return [CppparseGuardJob]::Active($Job) }
function Stop-GuardJob([IntPtr]$Job) { Use-GuardJob; return [CppparseGuardJob]::Kill($Job) }
function Close-GuardJob([IntPtr]$Job) { Use-GuardJob; [CppparseGuardJob]::Close($Job) }
function Get-GuardJobLimit { Use-GuardJob; return [CppparseGuardJob]::Limit([IntPtr]::Zero) }
function Get-GuardJobTotalLimit { Use-GuardJob; return [CppparseGuardJob]::TotalLimit([IntPtr]::Zero) }
function Get-GuardJobFlags { Use-GuardJob; return [CppparseGuardJob]::Flags([IntPtr]::Zero) }
