// float-pun.cpp - an int member written through a float or double pointer in a loop that reads it. C++ gives no such
// program a meaning (3.10/15), cl compiles it as it is written, and so does cppparse up to -O2 (row G313: the read was moved
// out of the loop); -O3 goes by the type rule, but for p16 and p17, whose cast says it (float-shown.cpp has more such)
#include <cstdio>
#include <cstring>
struct Own { int k; int i; long long l; Own(int a) : k(a), i(a), l(a) {} ~Own() {} }; typedef float* PF; struct F1 { float f; }; struct F2 { float a, b; }; struct D1 { double d; };
#define L(st, rd) int s = 0; for (int j = 0; j < n; ++j) { st; s = s * 3 + (rd); } return s;
int p1(Own& o, int n) { void* v = &o.i; float* p = (float*)v; L(*p = (float)(j + 1), (o.i >> 20) + o.k) }
int p2(Own& o, int n) { float* p = static_cast<float*>(static_cast<void*>(&o.i)); L(*p = (float)(j + 1), (o.i >> 20)) }
int p3(Own& o, int n) { F1* p = (F1*)&o.i; L(p->f = (float)(j + 1), (o.i >> 20)) }
int p4(Own& o, int n) { F2* p = (F2*)&o; L(p->b = (float)(j + 1), (o.i >> 20)) }
int p5(Own& o, int n) { float* p = PF(&o.i); L(*p = (float)(j + 1), (o.i >> 20)) }
int p6(Own& o, int n) { float* p = (float*)(unsigned long long)&o.i; L(*p = (float)(j + 1), (o.i >> 20)) }
int p7(Own& o, int n) { float (&a)[2] = (float (&)[2])o.i; L(a[0] = (float)(j + 1), (o.i >> 20)) }
int p8(Own& o, int n) { float (*a)[1] = (float (*)[1])&o.i; L((*a)[0] = (float)(j + 1), (o.i >> 20)) }
int p9(Own& o, int n) { int* q = &o.i; float* p; *(int**)&p = q; L(*p = (float)(j + 1), (o.i >> 20)) }
int p10(Own& o, int n) { union { int* i; float* f; } u; u.i = &o.i; L(*u.f = (float)(j + 1), (o.i >> 20)) }
int p11(Own& o, int n) { D1& d = reinterpret_cast<D1&>(o.l); L(d.d = j + 1, (int)(o.l >> 50)) }
int p12(Own& o, int n) { float* p; std::memcpy(&p, new Own*(&o), 8); p += 1; L(*p = (float)(j + 1), (o.i >> 20)) }
Own go(3); float* gf = (float*)&go.i; int p13(Own& o, int n) { float* p = gf; L(*p = (float)(j + 1), (o.i >> 20)) }
struct Holder { float* p; Holder(void* v) : p((float*)v) {} void set(float x) { *p = x; } }; int p14(Own& o, int n) { Holder h(&o.i); L(h.set((float)(j + 1)), (o.i >> 20)) }
void* addr(Own& o) { return &o.i; } int p15(Own& o, int n) { float* p = (float*)addr(o); L(*p = (float)(j + 1), (o.i >> 20)) }
int p16(Own& o, int n) { float* p = (float*)((char*)&o + 4); L(*p = (float)(j + 1), (o.i >> 20)) }
int p17(Own& o, int n) { float volatile* p = (volatile float*)&o.i; L(*p = (float)(j + 1), (o.i >> 20)) }
int main()
{
#define P(f) { Own o(3); std::printf(#f " %d\n", f(o, 3)); }
    P(p1) P(p2) P(p3) P(p4) P(p5) P(p6) P(p7) P(p8) P(p9) P(p10) P(p11) P(p12) std::printf("p13 %d\n", p13(go, 3)); P(p14) P(p15) P(p16) P(p17)
}
