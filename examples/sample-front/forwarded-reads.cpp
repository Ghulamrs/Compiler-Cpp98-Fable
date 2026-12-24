// Rows G296, G297, G298 (from -O1): a value read or written through a pointer or a reference stands for a later read
// through it only while nothing changed the object: the variable written by its name (l), its members (m), elements (e),
// a global (g), a parameter (p), in a loop or another block (b), a class with a pointer to its own member (t), a bit-field
// (f), a virtual call (v), ?: as an lvalue (x), members that overlap (u, k13); and only for a read of the same type (c, k).
#include <cstdio>
#include <cstring>
#include <algorithm>
struct S { int a, b; double d; int e[3]; short s1, s2; }; union Un { long long ll; struct { int lo, hi; } s; float f; int i; unsigned char c[8]; };
int g = 1; S gs; int ga[4]; static int st = 2; int cnt = 0;
void seti(int* p, int v) { *p = v; } void setg(int v) { g = v; } int rd(const int& r) { return r; }
#define R(n) int n(int a)
R(l1) { int x = a; int& r = x; int u = r; x += 5; return u * 1000 + r; }                       // by name, compound
R(l2) { int x = a; int& r = x; int u = r; ++x; int v = r; x--; x--; return (u * 100 + v) * 100 + r; }
R(l3) { int x = a; int* p = &x; *p = 7; x = a; return *p; }                                       // a store through, then by name
R(l4) { int x = a; int* p = &x; int u = *p; int y = x = a * 2; return u * 1000 + *p + y; }
R(l5) { int x = a, y = 3; int* p = &x; int* q = a & 1 ? &x : &y; int u = *p; *q = 50; return u * 1000 + *p + y; }   // another pointer
R(l6) { int x = a; int* p = &x; int u = *p; seti(&x, 9); return u * 1000 + *p; }                  // a call
R(l7) { int x = a; int* p = &x; int u = *p; std::memset(&x, 1, sizeof x); return u ^ *p; }
R(l8) { double x = a; double& r = x; double u = r; x *= 3; return (int)(u * 1000 + r); }
R(l9) { short x = (short)a; short& r = x; int u = r; x = (short)(a + 70000); return u * 1000 + r; }
R(l10) { bool x = a > 0; bool& r = x; int u = r; x = a > 100; return u * 10 + r; }
R(l11) { int x = a; int* p = &x; int** q = &p; int u = **q; int y = 40; p = &y; return u * 1000 + **q; }     // the pointer itself changed
R(l12) { int x = a, y = 8; int* p = &x; int* const& rp = p; int u = *rp; p = &y; return u * 1000 + *rp; }
R(m1) { S s; s.a = a; s.b = 2; int& r = s.a; int u = r; s.a += 4; return u * 1000 + r; }                // a member
R(m2) { S s; s.a = a; s.b = 2; int* p = &s.a; int u = *p; s.b = 9; int v = p[1]; return u * 1000 + v; }
R(m3) { S s; S* p = &s; p->a = a; p->b = 1; int u = p->a; s.a = 77; return u * 1000 + p->a; }
R(m4) { S s, t; t.a = 5; t.b = 6; s.a = a; s.b = 1; int* p = &s.a; int u = *p; s = t; return u * 1000 + *p; }        // class assignment
R(m5) { S s; s.s1 = (short)a; s.s2 = 2; int* w = (int*)&s.s1; (void)w; short* p = &s.s1; int u = *p; s.s1 = 11; return u * 1000 + *p; }
R(e1) { int t[4]; t[0] = a; t[1] = 2; int* p = t; int u = *p; t[0] = 6; return u * 1000 + *p; }            // an element
R(e2) { int t[4] = { a, 2, 3, 4 }; int* p = t + (a & 3); int u = *p; t[a & 3] += 6; return u * 1000 + *p; }
R(e3) { int t[4] = { a, 2, 3, 4 }; int& r = t[1]; int u = r; t[a % 3] = 60; t[1] += a; return u * 1000 + r; }
R(g1) { g = a; int* p = &g; int u = *p; g = a + 3; return u * 1000 + *p; }                               // a global
R(g2) { g = a; int* p = &g; *p = 12; int u = g; *p = 13; return u * 1000 + g; }
R(g3) { g = a; int* p = &g; int u = *p; setg(33); return u * 1000 + *p; }
R(g4) { gs.a = a; int* p = &gs.a; int u = *p; gs.a = 21; return u * 1000 + *p; }
R(g5) { ga[1] = a; int* p = ga + 1; int u = *p; ga[1] = 22; ga[2] = 5; return u * 1000 + *p; }
R(g6) { static int s = 0; s = a; int* p = &s; int u = *p; s = a + 1; int v = *p; st = a; int& q = st; int w = q; st++; return (u * 100 + v) * 10000 + w * 100 + q; }
R(p1) { int& r = a; int u = r; a = 14; return u * 1000 + r; }                                              // a parameter
R(p2) { int* p = &a; *p += 1; int u = a; a = 3; *p += 1; return u * 1000 + a; }
R(u1) { Un u; u.ll = a; int h1 = u.s.hi; u.ll = (long long)a << 33; return h1 * 1000 + u.s.hi; }            // overlapping members
R(u2) { Un u; u.s.lo = a; u.s.hi = 1; int x = u.s.hi; u.ll = 0x500000006LL; return x * 1000 + u.s.hi * 10 + u.s.lo; }
R(u3) { Un u; u.i = a; int x = u.i; u.f = 1.0f; return x ^ u.i; }
R(u4) { Un u; u.ll = 0; u.s.hi = a; int x = u.s.hi; u.c[4] = 9; return x * 1000 + u.s.hi; }
R(u5) { Un u; Un* p = &u; p->ll = 0; int x = p->s.hi; p->ll = (long long)(a + 1) << 32; int y = p->s.hi; p->s.lo = 4; return x + y * 100 + (int)(p->ll >> 32) * 10 + p->s.lo; }
R(c1) { int x = a * 1000; int* p = &x; *p = 300 + a; int u = *(unsigned char*)p; *(char*)p = 5; return u * 1000 + *p; }  // another type through one address
R(c2) { unsigned x = 0xFFFFFFF0u + a; unsigned* p = &x; *p = x + 1; long long y = *(int*)p; return (int)(y >> 1) + (int)(*p >> 4); }
R(c3) { float x = (float)a; float* p = &x; *p = x + 0.5f; int i = *(int*)p; *(int*)p = i + 0x800000; return (int)(*p * 2); }
R(b1) { int x = a, y = 0; int& r = x; for (int i = 0; i < 3; ++i) { y += r; x += 2; y += r; } return y; }       // in a loop
R(b2) { int x = a, y = 0; int& r = x; int u = r; if (a & 1) x = 30; else y = 1; return u * 1000 + r + y; }     // in another block
R(b3) { int x = a; int* p = &x; int s = 0; for (int i = 0; i < 4; ++i) { s = s * 10 + *p; if (i == 1) x = 5; if (i == 2) continue; x++; } return s + *p; }
R(b4) { double d = a; int n = a, s = 0; int* p = &n; double* q = &d; for (int i = 0; i < 3; ++i) { s += *p; *q = i; n = (int)d + 4; } return s; }
R(b5) { int x = a; int* p = &x; try { int u = *p; x = 8; if (a > 1) throw u; } catch (int e) { return e * 1000 + *p; } return *p; }
R(b6) { int x = a; int s = 0; int* p = &x; while (x < 40) { s += *p; x = x * 2 + 1; s ^= *p; } return s; }
struct T { int v; int* self; T(int x) : v(x), self(&v) {} void add(int n) { v += n; } int get() const { return *self; } }; R(t1) { T t(a); int u = t.get(); t.add(3); int w = t.get(); t.v = 1; return (u * 100 + w) * 100 + t.get(); }
R(t2) { T t(a); int& r = t.v; int u = r; t.add(2); return u * 1000 + r + *t.self; }
struct Bf { unsigned x : 4, y : 4; int z; }; R(f1) { Bf b; b.x = a; b.y = 2; b.z = 3; int u = b.x; b.x = a + 1; b.z = b.x; return (u * 100 + b.x) * 100 + b.y * 10 + b.z; }
struct A1 { virtual int f() { return 1; } int m; virtual ~A1() {} }; struct A2 : A1 { int f() { m = 70; return 2; } }; R(v1) { A2 o; o.m = a; A1* p = &o; int u = p->m; int k = p->f(); return u * 1000 + p->m + k; }
R(x1) { int x = a; int* p = &x; int u = *p; int v = (x = 6, *p); int w = rd(x) + (x = 9) * 0; return (u * 100 + v) * 100 + *p + w * 0; }
R(x2) { int x = a, y = 1; int s = (a ? x : y); x = 9; return s * 100 + (a ? x : y); } R(x3) { int x = a, y = 2; std::swap(x, y); int& r = y; int u = r; y = x; return u * 1000 + r; }
#define K(n) long long n(int a)
enum E { E0, E1 = 1000, E2 = 70000 }; struct Pt { int x; Pt* n; };
K(k1) { int x = a * 1000; int* p = &x; *p = 300 + a; return *(unsigned char*)p * 1000 + *(signed char*)p; }
K(k2) { unsigned char c = (unsigned char)(200 + a); unsigned char* p = &c; *p = (unsigned char)(250 + a); int s = *(signed char*)p; return s * 1000 + *p; }
K(k3) { short h = (short)a; short* p = &h; *p = (short)(a - 5); return *(unsigned short*)p * 10LL + *p; }
K(k4) { double d = a; double* p = &d; *p = d + 0.25; long long l = *(long long*)p; *(long long*)p = l + (1LL << 52); return l + (long long)(*p * 8); }
K(k5) { long long v = a; long long* p = &v; *p = 0x1FFFFFFFFLL + a; int lo = *(int*)p; unsigned u = *(unsigned*)p; return lo * 10LL + u; }
K(k6) { int v = a; int* p = &v; *p = -3 - a; unsigned u = *(unsigned*)p; long long w = u; return w + *p + (u >> 3); }
K(k7) { E e = E1; E* p = &e; *p = a ? E2 : E1; int i = *(int*)p; *(int*)p = E1; return i * 10LL + *p; }
K(k8) { Pt q; q.x = a; q.n = &q; Pt** p = &q.n; *p = 0; long long z = *(long long*)p; *p = &q; return z * 10 + (*(long long*)p == (long long)&q) + (*p)->x; }
K(k9) { bool b = a > 1; bool* p = &b; *p = a > 2; int c = *(char*)p; *(char*)p = 1; return c * 10 + *p; }
K(k10) { wchar_t w = (wchar_t)(65000 + a); wchar_t* p = &w; *p = (wchar_t)(65001 + a); return *(short*)p * 10LL + *p; }
K(k11) { float f = (float)a; float* p = &f; *p = -0.0f; unsigned u = *(unsigned*)p; *(unsigned*)p = 0x40000000u; return (long long)u + (long long)*p; }
K(k12) { char b[8]; std::memset(b, a, 8); int* p = (int*)b; *p = 0x01020304; short s = *(short*)p; *(short*)p = 9; return s * 100000LL + (*p >> 8) + *(int*)(b + 4); }
#pragma warning(disable: 4201)
struct An { union { long long ll; struct { int lo, hi; }; }; int z; }; K(k13) { An u; u.ll = a; int x = u.hi; u.ll = 0x700000003LL + a; int y = u.hi; u.lo = 9; return x * 100 + y * 10 + u.ll % 10; }
int gi; float* gf = (float*)&gi; K(k14) { gi = a; int* p = &gi; *p = 0x3F800000; float f = *(float*)p; *(float*)p = f + 1; return (long long)(f * 10) + *p; }
// a store to a constant address, here an object's own (G300); where that memory cannot be had, the values it would give
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, unsigned long long, unsigned long, unsigned long);
struct Reg { int ctl, st; };
int n1(int* p, int a) { *p = a; int u = *p; *(int*)0x20000000 = 7; return u * 1000 + *p; }
int n2(Reg* p, int a) { p->st = a; int u = p->st; Reg* r = (Reg*)0x20000000; r->st = 9; r->ctl = 1; return u * 1000 + p->st; }
// the end of a handler destroys the exception object, whose destructor writes what a pointer or a reference reads (G307)
struct Cn { int n; int* q; };
struct Ex { Cn* c; Ex(Cn* p) : c(p) { ++c->n; } Ex(const Ex& e) : c(e.c) { ++c->n; } ~Ex() { --c->n; *c->q = c->n; } };
int h1(Cn* c) { int u; try { throw Ex(c); } catch (Ex&) { u = c->n; } return u * 10 + c->n; }
int h2(Cn& c, int k) { int u = 0; try { if (k) throw Ex(&c); u = 5; } catch (const Ex&) { u = c.n; u = u * 10 + c.n; } return u * 10 + c.n; }
int h3(Cn* c) { int s = 0; for (int i = 0; i < 3; ++i) { try { throw Ex(c); } catch (Ex&) { s = s * 10 + c->n; } s = s * 10 + c->n; } return s; }
int main()
{
#define P(n) std::printf(#n " %d %d %d\n", n(2), n(3), n(0));
#define Q(n) std::printf(#n " %lld %lld %lld\n", n(2), n(3), n(0));
    P(l1) P(l2) P(l3) P(l4) P(l5) P(l6) P(l7) P(l8) P(l9) P(l10) P(l11) P(l12) P(m1) P(m2) P(m3) P(m4) P(m5) P(e1)
    P(e2) P(e3) P(g1) P(g2) P(g3) P(g4) P(g5) P(g6) P(p1) P(p2) P(u1) P(u2) P(u3) P(u4) P(u5) P(c1) P(c2) P(c3)
    P(b1) P(b2) P(b3) P(b4) P(b5) P(b6) P(t1) P(t2) P(f1) P(v1) P(x1) P(x2) P(x3)
    Q(k1) Q(k2) Q(k3) Q(k4) Q(k5) Q(k6) Q(k7) Q(k8) Q(k9) Q(k10) Q(k11) Q(k12) Q(k13) Q(k14)
    int z = 3; Cn c = { 0, &z }; std::printf("h %d", h1(&c)); std::printf(" %d %d", h2(c, 0), h2(c, 1)); std::printf(" %d %d\n", h3(&c), z);
    int* m = (int*)VirtualAlloc((void*)0x20000000, 4096, 0x3000, 4);
    if (m == (int*)0x20000000) std::printf("n %d %d\n", n1(m, 3), n2((Reg*)m, 3)); else std::printf("n 3007 3009\n");
    return 0;
}
