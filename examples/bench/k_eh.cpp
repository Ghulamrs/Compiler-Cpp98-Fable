// k_eh.cpp (review A): exceptions on the path that does not throw (and one kernel that throws, for scale)
#include "bench.h"
#include <stdexcept>
#include <string>
static int A[4096];
static int mayThrow(int v) { if (v < 0) throw std::runtime_error("negative"); return v + 1; }
static int (*volatile pMay)(int) = mayThrow;
struct Guard { int* p; Guard(int* q) : p(q) { ++*p; } ~Guard() { --*p; } };
static int Depth;

int k_plain_call(int n) { int s = 0; for (int i = 0; i < n; ++i) s += pMay(A[i]); return s; }
int k_try_in_loop(int n) { int s = 0; for (int i = 0; i < n; ++i) { try { s += pMay(A[i]); } catch (const std::exception&) { s -= 1; } } return s; }
int k_try_outside(int n) { int s = 0; try { for (int i = 0; i < n; ++i) s += pMay(A[i]); } catch (const std::exception&) { s = -1; } return s; }
int k_dtor_in_loop(int n) { int s = 0; for (int i = 0; i < n; ++i) { Guard g(&Depth); s += pMay(A[i]) + Depth; } return s; }
int k_two_dtors(int n) { int s = 0; for (int i = 0; i < n; ++i) { Guard g(&Depth); s += pMay(A[i]); Guard h(&Depth); s += pMay(Depth); } return s; }
static int level3(int v) { Guard g(&Depth); return pMay(v) + 1; }
static int level2(int v) { Guard g(&Depth); return level3(v) + 1; }
static int level1(int v) { try { return level2(v); } catch (const std::logic_error&) { return 0; } }
static int (*volatile pLevel1)(int) = level1;
int k_nested_frames(int n) { int s = 0; for (int i = 0; i < n; ++i) s += pLevel1(A[i]); return s; }
static int nothrowFn(int v) throw() { return v * 3; }
static int (*volatile pNothrow)(int) = nothrowFn;
int k_throw_spec(int n) { int s = 0; for (int i = 0; i < n; ++i) { Guard g(&Depth); s += pNothrow(A[i]); } return s; }
int k_throw_catch(int n) { int s = 0; for (int i = 0; i < n; ++i) { try { s += pMay(-1 - i); } catch (const std::runtime_error&) { s += 2; } } return s; }
int k_string_local(int n) { int s = 0; for (int i = 0; i < n; ++i) { std::string t("abc"); s += pMay(A[i]) + (int)t.size(); } return s; }

static void setup() { unsigned x = 3; for (int i = 0; i < 4096; ++i) { x = x * 1103515245u + 12345u; A[i] = (int)((x >> 8) & 0xffff); } }
static const Kernel table[] = {
    { "eh.plain_call", k_plain_call, 4096 }, { "eh.try_in_loop", k_try_in_loop, 4096 }, { "eh.try_outside", k_try_outside, 4096 },
    { "eh.dtor_in_loop", k_dtor_in_loop, 4096 }, { "eh.two_dtors", k_two_dtors, 4096 }, { "eh.nested_frames", k_nested_frames, 4096 },
    { "eh.throw_spec", k_throw_spec, 4096 }, { "eh.string_local", k_string_local, 1000 }, { "eh.throw_catch", k_throw_catch, 20 },
};
BENCH_MAIN(table)
