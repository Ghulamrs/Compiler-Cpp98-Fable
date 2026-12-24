// sample-guard (scripts\guardcheck.ps1, the harness's check "guard"): a program that does what a compiler in a
// loop does, so that the guard can be shown to hold. cl compiles this unit. What it does is its first argument:
//   (none)     takes memory without end, 16 MB at a time, and writes to it; says where malloc refused and returns 7
//   untouched  the same without writing to it: the memory is committed and no page of it is used
//   slow       as (none), with a pause of 50 ms after every 16 MB, for a guard that looks every so often
//   new        takes it with operator new and catches nothing: the refusal is an exception nobody handles
//   big        asks for 1 GB at once and says whether it was refused (returns 7) or given (returns 0)
//   loop       runs for ever and takes nothing
//   fault      writes through a null pointer: an access violation nobody handles
//   abort      calls abort()
//   limit      prints the limit per process of the job it runs in and the job's limit flags
//   code       prints a line to stdout and one to stderr and returns 42
// A program that reaches 8 GB says that no limit held and returns 9.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static const size_t kStep = 16u << 20;
static volatile unsigned sink;   // what is written is read, so that no compiler drops the writing

int main(int argc, char** argv)
{
    const char* what = argc > 1 ? argv[1] : "";
    if (strcmp(what, "loop") == 0) { volatile unsigned long long n = 0; for (;;) ++n; }
    if (strcmp(what, "code") == 0) { printf("runaway: to stdout\n"); fprintf(stderr, "runaway: to stderr\n"); return 42; }
    if (strcmp(what, "limit") == 0) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION info;
        memset(&info, 0, sizeof info);
        if (!QueryInformationJobObject(0, JobObjectExtendedLimitInformation, &info, sizeof info, 0)) { printf("in no job\n"); return 0; }
        if ((info.BasicLimitInformation.LimitFlags & JOB_OBJECT_LIMIT_PROCESS_MEMORY) == 0) { printf("in a job without a limit per process\n"); return 0; }
        printf("job limit %u MB per process, flags 0x%x\n", (unsigned)(info.ProcessMemoryLimit >> 20), (unsigned)info.BasicLimitInformation.LimitFlags);
        return 0;
    }
    if (strcmp(what, "abort") == 0) abort();
    if (strcmp(what, "fault") == 0) { volatile int* nowhere = 0; *nowhere = 1; return 0; }
    if (strcmp(what, "big") == 0) {
        void* p = malloc((size_t)1 << 30);
        printf(p ? "1 GB given\n" : "1 GB refused\n");
        return p ? 0 : 7;
    }
    const bool touch = strcmp(what, "untouched") != 0;
    const bool slow = strcmp(what, "slow") == 0;
    const bool byNew = strcmp(what, "new") == 0;
    for (int mb = 16; ; mb += 16) {
        char* p = byNew ? new char[kStep] : (char*)malloc(kStep);
        if (!p) { printf("allocation refused after %d MB\n", mb - 16); fflush(stdout); return 7; }
        if (touch) { memset(p, 1, kStep); sink += (unsigned char)p[kStep - 1]; }
        if (slow) Sleep(50);
        if (mb >= 8192) { printf("took 8 GB: no limit held\n"); return 9; }
    }
}
