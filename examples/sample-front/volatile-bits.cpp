// volatile-bits.cpp - how often a volatile bit-field is read and written (row G303): its page is guarded, each access faults
// once, is counted and stepped over. An assignment's value is not read back from the field; an unused read is made
#include <stdio.h>
extern "C" { __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long); __declspec(dllimport) int __stdcall VirtualProtect(void*, size_t, unsigned long, unsigned long*);
__declspec(dllimport) void* __stdcall AddVectoredExceptionHandler(unsigned long, long (__stdcall*)(void*)); }
struct Rec { unsigned long code, flags; void* next; void* at; unsigned long n; unsigned long long info[15]; };
struct Ptrs { Rec* rec; unsigned char* ctx; };
void* g_page; int g_reads = 0, g_writes = 0;
void arm(unsigned long p) { unsigned long old; VirtualProtect(g_page, 4096, p, &old); }
long __stdcall handler(void* v)
{
    Ptrs* p = (Ptrs*)v; unsigned long* fl = (unsigned long*)(p->ctx + 0x44);
    if (p->rec->code == 0xC0000005ul && p->rec->info[1] / 4096 == (unsigned long long)g_page / 4096) { if (p->rec->info[0]) ++g_writes; else ++g_reads; arm(4); *fl |= 0x100; return -1; }
    if (p->rec->code == 0x80000004ul) { arm(1); return -1; }
    return 0;
}
struct S { volatile unsigned a : 3; volatile unsigned b : 5; }; struct W { volatile unsigned a; };
void f0(W* s) { s->a = 1; }
void f1(S* s) { s->a = 1; }
void f2(S* s) { ++s->a; }
void f3(S* s) { s->a++; }
void f4(S* s) { s->a += 2; }
void f5(S* s) { s->a |= 2; }
void f6(S* s) { s->a = 1; s->b = 2; }
int f7(S* s) { return s->a = 1; }
void f8(W* s) { s->a += 1; }
void f9(S* s) { s->a; }
#define T(f, X) { g_reads = g_writes = 0; arm(1); f((X*)g_page); arm(4); printf(#f " touched %d times\n", g_reads + g_writes); }
enum E { e0, e1, e2, e3 }; struct V { volatile int i : 3; volatile unsigned u : 4; volatile bool b : 1; volatile E e : 2; volatile long long l : 40; volatile int w : 32; };
void values(V& v, int k)   // the value of the assignment is the field's, cut to its width
{
    int a = v.i = k + 4, b = ++v.i, c = v.i -= 3, d = v.i--; printf("i %d %d %d %d %d\n", a, b, c, d, v.i);
    unsigned f = v.u = k + 20, g = v.u += 13, h = --v.u; printf("u %u %u %u %u\n", f, g, h, (unsigned)v.u);
    int m = v.b = k + 2, n = v.e = (E)(k + 3); long long q = v.l = (1LL << 39) + k, r = v.l <<= 1; int s = v.w = -k; printf("b %d %d %lld %lld %d\n", m, n, q, r, s);
}
int main() { g_page = VirtualAlloc(0, 4096, 0x3000, 4); AddVectoredExceptionHandler(1, handler);
    T(f0, W) T(f1, S) T(f2, S) T(f3, S) T(f4, S) T(f5, S) T(f6, S) T(f7, S) T(f8, W) T(f9, S) V v = { 0 }; values(v, 0); values(v, 1); return 0; }
