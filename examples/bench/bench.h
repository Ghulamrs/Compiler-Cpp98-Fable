// bench.h (review A): one harness for every kernel file. A kernel is int f(int n) and returns a checksum that
// does not depend on how often it was called before. It is called through a volatile pointer so that neither
// compiler inlines it into the harness or specialises it for its argument. Timing: QueryPerformanceCounter; the
// repetition count is calibrated so that one sample takes about 20 ms; nine samples; the best and the median
// are printed in microseconds per call, with the checksum.
#ifndef BENCH_H
#define BENCH_H
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" {
__declspec(dllimport) int __stdcall QueryPerformanceCounter(long long*);
__declspec(dllimport) int __stdcall QueryPerformanceFrequency(long long*);
}
typedef int (*KernelFn)(int);
struct Kernel { const char* name; KernelFn fn; int arg; };
static KernelFn volatile g_fn;
static double g_usPerTick;
static double now_us() { long long c; QueryPerformanceCounter(&c); return (double)c * g_usPerTick; }
static int run_kernels(const Kernel* ks, int count, int argc, char** argv)
{
    long long f; QueryPerformanceFrequency(&f); g_usPerTick = 1e6 / (double)f;
    const char* only = argc > 1 ? argv[1] : 0;
    double sampleUs = 20000.0;
    if (argc > 2) sampleUs = std::atof(argv[2]) * 1000.0;
    for (int k = 0; k < count; ++k) {
        if (only && std::strcmp(only, "all") != 0 && std::strcmp(only, ks[k].name) != 0) continue;
        g_fn = ks[k].fn;
        int arg = ks[k].arg;
        int sum = g_fn(arg);                       // warm up, and the checksum
        long reps = 1;
        for (;;) {                                 // calibrate
            double t0 = now_us();
            for (long r = 0; r < reps; ++r) sum = g_fn(arg);
            double t = now_us() - t0;
            if (t >= sampleUs / 4 || reps >= 100000000L) { if (t > 0) { double want = reps * (sampleUs / t); reps = want < 1 ? 1 : (long)want; } break; }
            reps *= 4;
        }
        double s[9];
        for (int i = 0; i < 9; ++i) {
            double t0 = now_us();
            for (long r = 0; r < reps; ++r) sum = g_fn(arg);
            s[i] = (now_us() - t0) / (double)reps;
        }
        for (int i = 1; i < 9; ++i) { double v = s[i]; int j = i - 1; while (j >= 0 && s[j] > v) { s[j + 1] = s[j]; --j; } s[j + 1] = v; }
        std::printf("%-22s %12.4f us  med %12.4f  sum %d\n", ks[k].name, s[0], s[4], sum);
        std::fflush(stdout);
    }
    return 0;
}
#define BENCH_MAIN(table) int main(int argc, char** argv) { setup(); return run_kernels(table, (int)(sizeof(table) / sizeof(table[0])), argc, argv); }
#endif
