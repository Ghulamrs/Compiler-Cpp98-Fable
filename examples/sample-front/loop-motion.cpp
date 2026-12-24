// Rows G301 to G303 (from -O2): what the optimiser may not take out of a loop. A division or remainder stays where the
// source tests its divisor, or in a loop that never runs (G301); a union's integer is read again after its float or
// double was written, through the union, a reference, a pointer, an anonymous union or an inlined function (G302); a
// volatile object is read and written every time (G303: a loop that waits for another thread never ended). d9: a constant
// division that would overflow, in a branch not taken, is no reason for the compiler to end (G305, from -O1).
#include <cstdio>
int d1(int a, int d, int n) { int s = 0; for (int i = 0; i < n; ++i) s += a / d + i; return s; }
int d2(int a, int d, int n) { int s = 0; for (int i = 0; i < n; ++i) { if (d != 0) s += a % d; s += i; } return s; }
int d3(int a, int d, int n) { int s = 0; for (int i = 0; i < n; ++i) s = s * 2 + (d ? a / d : 7); return s; }
unsigned d4(unsigned a, unsigned d, int n) { unsigned s = 0; for (int i = 0; i < n; ++i) { if (d == 0) break; s += a / d + a % d + i; } return s; }
int d5(int d, int n) { int s = 0; while (n-- > 0) { if (!d) continue; s += 100 / d; } return s; }
long long d6(long long a, long long d, int n) { long long s = 0; for (int i = 0; i < n; ++i) { if (d) s += a / d; s += a / 7 + a % -5; } return s; }
int d7(int a, int d, int n) { int s = 0; for (int i = 0; i < n; ++i) if (d != -1) s += a / d; else s += 3; return s; }
template <class T> T d8(T a, T d, int n) { T s = 0; for (int i = 0; i < n; ++i) { if (n > 2 && d) s = (T)(s + a / d); s = (T)(s + 1); } return s; }
long long d10() { long long a = -2147483647 - 1; return -a; }   // no loop: folded as 32 bits (G310)
int d9(int c) { int a = -2147483647 - 1, b = -1; return c ? 3 : a / b + a % b; }

union U { float f; int i; unsigned u; };
union D { double d; long long l; struct { int lo, hi; } s; };
union G { float f; int i; } gu;
struct M { union { float f; int i; }; int k; int run(int n) { int s = 0; for (int j = 0; j < n; ++j) { f = f * 3 + 1; s = s * 3 + (i >> 20) + k; } return s; } };
int m1(U& u, int n) { int s = 0; for (int i = 0; i < n; ++i) { u.f = u.f + 1.0f; s ^= u.i >> 20; s = s * 3 + i; } return s; }
int m2(D& u, int n) { int s = 0; for (int i = 0; i < n; ++i) { u.d = u.d * 3.0; s = s * 3 + (u.s.hi >> 16); } return s; }
int m3(int n) { U u; u.f = 1; int s = 0; for (int i = 0; i < n; ++i) { u.f = u.f + 1.0f; s = s * 3 + (u.i >> 20); } return s; }
int m4(int n) { D u; u.d = 1; int s = 0; for (int i = 0; i < n; ++i) { u.d = u.d + 1; s = s * 3 + (int)(u.l >> 48); } return s; }
int m5(int n) { M m; m.f = 1; m.k = 2; return m.run(n); }
int m6(int n) { int x = 1; int* p = &x; int s = 0; float f = 1; for (int i = 0; i < n; ++i) { s += *p; f = f * 2; if (i & 1) *p = i; } return s + (int)f; }
int m7(int n) { gu.f = 1; int s = 0; for (int i = 0; i < n; ++i) { gu.f = gu.f + 1; s = s * 3 + (gu.i >> 20); } return s; }
int m8(U* u, int n) { int s = 0; for (int i = 0; i < n; ++i) { s = s * 3 + (u->i >> 20); u->f = u->f * 2 + 1; } return s; }
int bits(float f) { U u; u.f = f; return u.i; }
int m9(int n) { int s = 0; for (int i = 0; i < n; ++i) s = s * 3 + (bits((float)i * 1.5f) >> 18); return s; }
float unbits(int i) { U u; u.i = i; return u.f; }
int m10(int n) { float s = 0; for (int i = 0; i < n; ++i) s += unbits(0x3F800000 + (i << 20)); return (int)(s * 16); }
unsigned long long dbits(double d) { union { double d; unsigned long long u; } x; x.d = d; return x.u; }
int m11(int n) { int s = 0; for (int i = 0; i < n; ++i) { double q = i * 0.5; s = s * 3 + (int)(dbits(q) >> 48); } return s; }
int m12(int& r, float& f, int n) { int s = 0; for (int i = 0; i < n; ++i) { f = f + 1; s = s * 3 + (r >> 20); } return s; }   // both one union's
struct H { int lo, hi; }; union HD { double d; H h; };
int m14(H& h, double& d, int n) { int s = 0; for (int i = 0; i < n; ++i) { d = d + 1; s = s * 3 + (h.hi >> 16); } return s; }   // a struct in a union
struct Own { int k; int i; Own(int a) : k(a), i(a) {} ~Own() {} };
int m15(Own& o, int n) { float* p = (float*)&o.i; int s = 0; for (int i = 0; i < n; ++i) { *p = (float)(i + 1); s = s * 3 + (o.i >> 20) + o.k; } return s; }
int m16(Own& o, int n) { int s = 0; for (int i = 0; i < n; ++i) { reinterpret_cast<float&>(o.i) = (float)(i + 1); s = s * 3 + (o.i >> 20) + o.k; } return s; }
struct Vec { int n; double* d; Vec(double* p, int m) : n(m), d(p) {} ~Vec() {} int size() const { return n; } double& at(int i) { return d[i]; } };
double m17(Vec& v) { double s = 0; for (int j = 0; j < 3; ++j) for (int i = 0; i < v.size(); ++i) { v.at(i) = v.at(i) * 0.5 + j; s += v.at(i); } return s; }
struct Mat { int r, c; double* d; int cols() const { return c; } };
double m13(Mat& m, int n) { double s = 0; for (int i = 0; i < n; ++i) for (int j = 0; j < m.cols(); ++j) { m.d[i * m.cols() + j] = s; s = s * 0.5 + j; } return s + m.d[1] + m.c; }

// a pointer or reference with a value on one way only, or to less than what is read: the read stays behind its test
struct Two { int v, w; };
int r1(int c, int n) { Two x = { n, 2 }; Two* p; if (c) p = &x; int s = 0; for (int i = 0; i < n; ++i) { if (c) s += p->w; s += i; } return s; }
int r2(int c, int n) { int z; int* p; int s = 0; if (c) { z = 4; p = &z; } for (int i = 0; i < n; ++i) { if (!c) { ++s; continue; } s += *p; } return s; }
struct Part { int kind; }; struct Whole : Part { int more[1200]; int last; };
int r3(Part& b, int n) { int s = 0; for (int i = 0; i < n; ++i) { if (b.kind) s += static_cast<Whole&>(b).last; s += i; } return s; }
void may(int at, int k) { if (at == k) throw k; }   // the first call throws before the pointer is set
int r4(int c, int n, int k) { Two x = { 1, 5 }; Two* p; int s = 0; try { may(1, k); p = &x; may(2, k); s = 1; } catch (int e) { for (int i = 0; i < n; ++i) { if (e != 1) s += p->w; s += i; } } return s + c; }
void junk(long long a) { volatile long long b[16]; for (int i = 0; i < 16; ++i) b[i] = a; }
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, unsigned long long, unsigned long, unsigned long);

extern "C" __declspec(dllimport) void* __stdcall CreateThread(void*, unsigned long long, unsigned long (__stdcall*)(void*), void*, unsigned long, unsigned long*);
extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long);
struct Job { volatile int done; double t; };
unsigned long __stdcall worker(void* p) { Sleep(50); ((Job*)p)->done = 5; return 0; }
int waitRef(volatile int& f) { int v; while ((v = f) == 0) { } return v; }
int waitJob(Job& j) { double k = 0; while (j.done == 0) { k += 1; } return k < 0 ? -1 : j.done; }
int waitTwice(volatile int* p) { int n = 0; while (*p == 0 || *p == 1) { ++n; } return n < 0 ? -1 : *p; }
struct Flags { volatile unsigned ready : 1; unsigned rest : 31; }; struct Plain { int done : 4; unsigned rest : 28; };
unsigned long __stdcall flagger(void* p) { Sleep(50); ((Flags*)p)->ready = 1; return 0; }
unsigned long __stdcall marker(void* p) { Sleep(50); ((volatile Plain*)p)->done = 5; return 0; }
int waitBit(Flags* p) { int n = 0; while (!p->ready) { ++n; } return n < 0 ? -1 : (int)p->ready; }
int waitBits(volatile Plain& r) { double k = 0; while (r.done == 0) { k += 1; } return k < 0 ? -1 : r.done; }
struct Mail { int data; volatile int full; };   // the data is read behind the flag that says it is there
unsigned long __stdcall poster(void* p) { Sleep(50); ((Mail*)p)->data = 77; ((Mail*)p)->full = 1; return 0; }
int waitMail(Mail& m, int k) { int a = m.data, r = 0; while (r == 0) { if (m.full != 0) r = m.data + k; } return r * 10 + (a > 0); }
int v1(int a) { volatile int x = a; int s = 0; for (int i = 0; i < 3; ++i) { s = s * 3 + x; x = x + 1; } return s * 10 + x; }

int main()
{
    std::printf("d1 %d %d\n", d1(10, 3, 4), d1(10, 0, 0)); std::printf("d2 %d %d\n", d2(10, 3, 4), d2(10, 0, 4)); std::printf("d3 %d %d\n", d3(10, 3, 4), d3(10, 0, 4));
    std::printf("d4 %u %u\n", d4(10, 3, 4), d4(10, 0, 4)); std::printf("d5 %d %d\n", d5(7, 4), d5(0, 4)); std::printf("d6 %lld %lld\n", d6(100, 3, 4), d6(100, 0, 4));
    std::printf("d7 %d %d\n", d7(-2147483647 - 1, -1, 2), d7(12, 5, 2)); std::printf("d8 %d %u %lld\n", d8<int>(9, 0, 3), d8<unsigned>(9, 0, 3), d8<long long>(9, 0, 3)); std::printf("d9 %d\n", d9(1)); std::printf("d10 %lld\n", d10());
    U u; D d;
    for (int n = 0; n < 6; n += 2) {
        u.f = 1; std::printf("m1 %d\n", m1(u, n)); d.d = 1; std::printf("m2 %d\n", m2(d, n));
        std::printf("m3 %d\nm4 %d\nm5 %d\nm6 %d\nm7 %d\n", m3(n), m4(n), m5(n), m6(n), m7(n));
        u.f = 1; std::printf("m8 %d\nm9 %d\nm10 %d\nm11 %d\n", m8(&u, n), m9(n), m10(n), m11(n));
        u.f = 1; std::printf("m12 %d\n", m12(u.i, u.f, n));
    }
    for (int n = 0; n < 4; ++n) { HD hd; hd.d = 1; Own o(3); std::printf("m14 %d\n", m14(hd.h, hd.d, n)); std::printf("m15 %d %d\n", m15(o, n), m16(o, n)); }
    double row[4] = { 1, 2, 3, 4 }; Vec v(row, 4); std::printf("m17 %d\n", (int)(m17(v) * 1000));
    double cells[6] = { 0 }; Mat m = { 2, 3, cells }; std::printf("m13 %d\n", (int)(m13(m, 2) * 1000));
    junk(0x1234567812345678LL); std::printf("r1 %d %d\n", r1(1, 5), r1(0, 5)); junk(0x1234567812345678LL); std::printf("r1 %d\n", r1(0, 5));
    junk(0x5555555512345678LL); std::printf("r2 %d\n", r2(1, 3)); junk(0x5555555512345678LL); std::printf("r2 %d\n", r2(0, 3));
    Part* e1 = reinterpret_cast<Part*>(static_cast<char*>(VirtualAlloc(0, 4096, 0x3000, 4)) + 4092); e1->kind = 0;   // at the end of its page
    Whole all; all.kind = 1; all.last = 6; std::printf("r3 %d %d\n", r3(*e1, 4), r3(all, 4));
    for (int k = 0; k < 3; ++k) { junk(0x5555555512345678LL); std::printf("r4 %d\n", r4(0, 4, k)); }
    Job a, b, c; a.done = b.done = c.done = 0;
    CreateThread(0, 0, worker, &a, 0, 0); std::printf("w1 %d\n", waitRef(a.done));
    CreateThread(0, 0, worker, &b, 0, 0); std::printf("w2 %d\n", waitJob(b));
    CreateThread(0, 0, worker, &c, 0, 0); std::printf("w3 %d\n", waitTwice(&c.done));
    Flags e; e.ready = 0; e.rest = 7; Plain g; g.done = 0; g.rest = 9;
    CreateThread(0, 0, flagger, &e, 0, 0); std::printf("w4 %d\n", waitBit(&e));
    CreateThread(0, 0, marker, &g, 0, 0); std::printf("w5 %d\n", waitBits(g));
    Mail h; h.data = 1; h.full = 0;
    CreateThread(0, 0, poster, &h, 0, 0); std::printf("w6 %d\n", waitMail(h, 1));
    std::printf("v1 %d %d\n", v1(1), v1(4));
    return 0;
}
