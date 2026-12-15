// assign-implicit.cpp - the implicit copy assignment operator chooses the copy assignment operator of each base and
// member by the cv of its source, as the implicit copy constructor chooses the copy constructor (row G108; 12.8/10,
// 12.8/13): "struct VA { VA& operator=(VA&); VA& operator=(const VA&); }; struct HA { VA v; }; q = p;" called
// operator=(VA&), the first declared; HA's implicit operator=(const HA&) assigns v from a const VA (cl calls the
// const one). When a base's or a member's copy assignment operator takes a non-const reference, the implicit one
// takes S& and assigns the others from non-const sources.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a members and bases with either operator declared first, from a non-const and a const object; b an
// array member, a two-dimensional one, a mutable member, a nested class, a virtual base; c a member whose operator=
// takes only a non-const reference; d a polymorphic class.
// Strict C++98.
#include <cstdio>
struct VA {
    int a;
    VA() : a(1) {}
    VA& operator=(VA& o) { a = o.a + 100; std::printf("=VA& "); return *this; }
    VA& operator=(const VA& o) { a = o.a + 200; std::printf("=cVA& "); return *this; }
};
struct WA {   // the const one declared first
    int a;
    WA() : a(2) {}
    WA& operator=(const WA& o) { a = o.a + 200; std::printf("=cWA& "); return *this; }
    WA& operator=(WA& o) { a = o.a + 100; std::printf("=WA& "); return *this; }
};
struct NA { int a; NA() : a(3) {} NA& operator=(NA& o) { a = o.a + 100; std::printf("=NA& "); return *this; } };
struct S { VA v; WA w; int k; S() : k(1) {} };
struct D : VA { WA w; };
struct Arr { VA x[2]; WA y[2][1]; };
struct Mut { mutable VA m; VA c; };
struct Outer { S s; D d; };
struct VB : virtual VA { int z; VB() : z(4) {} };
struct VD : VB { WA w; };
struct SN { NA n; VA v; WA w; };
struct DN : VA { NA n; };
struct P : VA { virtual int f() const { return a; } virtual ~P() {} };
struct PD : P { WA w; int f() const { return a + w.a * 1000; } };
int main() {
    // a
    S s1, s2; const S cs;
    s1 = s2; std::printf("a1 %d %d\n", s1.v.a, s1.w.a);
    s1 = cs; std::printf("a2 %d %d\n", s1.v.a, s1.w.a);
    D d1, d2; const D cd;
    d1 = d2; std::printf("a3 %d %d\n", d1.a, d1.w.a);
    d1 = cd; std::printf("a4 %d %d\n", d1.a, d1.w.a);
    // b
    Arr r1, r2; r1 = r2; std::printf("b1 %d %d %d\n", r1.x[0].a, r1.x[1].a, r1.y[1][0].a);
    Mut m1, m2; m1 = m2; std::printf("b2 %d %d\n", m1.m.a, m1.c.a);
    Outer o1, o2; o1 = o2; std::printf("b3 %d %d %d\n", o1.s.v.a, o1.d.a, o1.d.w.a);
    VD v1, v2; v1 = v2; std::printf("b4 %d %d %d\n", v1.a, v1.z, v1.w.a);
    // c
    SN n1, n2; n1 = n2; std::printf("c1 %d %d %d\n", n1.n.a, n1.v.a, n1.w.a);
    DN e1, e2; e1 = e2; std::printf("c2 %d %d\n", e1.a, e1.n.a);
    // d
    PD p1, p2; p1 = p2; const P& rp = p1; std::printf("d1 %d\n", rp.f());
    return 0;
}
