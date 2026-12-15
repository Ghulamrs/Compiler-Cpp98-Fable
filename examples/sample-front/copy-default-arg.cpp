// copy-default-arg.cpp - a copy constructor with default arguments called by an implicit copy constructor gets them
// (row G107; 12.8/2, 8.3.6): "struct DA { DA(const DA& o, int k = 7); }; struct HD { DA d; }; HD h2 = h;" passed no
// k, so DA's constructor read garbage for it.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a an int, a double and a pointer default of a member's and a base's copy constructor, an array member;
// b a default that calls a function (evaluated for each copy), one that is a class temporary (destroyed after its
// call, for each element of an array member), two defaults; c a class with a virtual base and a polymorphic member, a
// default that builds an object of a class with a virtual base in the copy of a base; d the copies of the source
// itself: a copy-initialisation, a direct one, an argument by value, a new-expression.
// Strict C++98.
#include <cstdio>
static int calls = 0;
int counter() { return ++calls * 100; }
struct Z { int z; Z(int v) : z(v) {} ~Z() { std::printf("~Z(%d) ", z); } };
struct DA { int a; DA() : a(1) {} DA(const DA& o, int k = 7) : a(o.a + k) {} };
struct DD { double d; DD() : d(1.5) {} DD(const DD& o, double k = 0.25, const char* s = "s") : d(o.d + k + (s[0] == 's' ? 1 : 0)) {} };
struct DC { int a; DC() : a(2) {} DC(const DC& o, int k = counter()) : a(o.a + k) {} };
struct DT { int a; DT() : a(3) {} DT(const DT& o, const Z& z = Z(40)) : a(o.a + z.z) { std::printf("DT "); } };
struct HD : DA { DA d; DD e; DA arr[2]; int n; HD() : n(5) {} };
struct HC { DC c1; DC c2; };
struct HT { DT t; int m; HT() : m(9) {} };
struct HT2 { DT t[2]; };
struct VB { int v; VB() : v(4) {} VB(const VB& o, int k = 30) : v(o.v + k) {} };
struct M1 : virtual VB { DA d; };
struct M2 : virtual VB { int x; M2() : x(6) {} };
struct MD : M1, M2 { };
struct P { DA d; virtual int f() const { return d.a; } virtual ~P() {} };
struct PD : P { int f() const { return d.a + 1000; } };
struct W : virtual VB { int w; W() : w(9) { std::printf("W(%d) ", v); } };
struct B1 { int b; B1() : b(1) {} B1(const B1& o, const W& w = W()) : b(o.b + w.w) {} };
struct D1 : B1 { };
int take(DT t) { return t.a; }
int takeA(DA a) { return a.a; }
int main() {
    // a
    HD h; HD h2 = h;
    std::printf("a1 %d %d %.2f %d %d %d\n", h2.a, h2.d.a, h2.e.d, h2.arr[0].a, h2.arr[1].a, h2.n);
    const HD ch; HD h3 = ch; std::printf("a2 %d %d\n", h3.a, h3.arr[1].a);
    // b
    HC c; HC c2 = c; std::printf("b1 %d %d %d\n", c2.c1.a, c2.c2.a, calls);
    HT t; HT t2 = t; std::printf("\nb2 %d %d\n", t2.t.a, t2.m);
    HT2 u; HT2 u2 = u; std::printf("\nb3 %d %d\n", u2.t[0].a, u2.t[1].a);
    // c
    MD m; MD m2 = m; std::printf("c1 %d %d %d\n", m2.v, m2.d.a, m2.x);
    PD p; PD p2 = p; const P& rp = p2; std::printf("c2 %d\n", rp.f());
    D1 e; D1 e2 = e; std::printf("\nc3 %d\n", e2.b);
    // d
    DT a; DT b = a; std::printf("d1 %d\n", b.a);
    DT b2(a); std::printf("d2 %d\n", b2.a);
    std::printf("d3 %d\n", take(a));
    DA x; DA y = x; std::printf("d4 %d %d\n", y.a, takeA(x));
    DA* q = new DA(x); std::printf("d5 %d\n", q->a); delete q;
    return 0;
}
