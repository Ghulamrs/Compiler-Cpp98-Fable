// copy-implicit.cpp - the copies row G68 left to the first copy constructor declared choose it by the cv of the object
// copied (row G92; 12.8/5, 12.8/8, 15.3/16): the bases and members an implicit copy constructor copies (from a const
// source when it takes a const reference, from a non-const one when a member's copy constructor takes a non-const
// reference), the handler's copy of a catch by value and the copy function of a thrown object's ThrowInfo (from the
// exception object as a const one). "struct S { V v; }; S b = s;" called V(V&), cl V(const V&).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models (cl's /Od
// build: its /O2 builds of programs that throw such objects stop with an access violation), and every vftable of the
// -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a members and bases of an implicit copy constructor, with either copy constructor declared first, an
// array member, a mutable member, a nested class; b a member whose copy constructor takes a non-const reference
// makes the implicit one take S& (the others copied as non-const); c catch by value of a thrown const object, a
// non-const one, a temporary, a rethrow; d a polymorphic class.
// Strict C++98.
#include <cstdio>
struct V {
    int a;
    V() : a(1) {}
    V(V& o) : a(o.a + 10) { std::printf("V& "); }
    V(const V& o) : a(o.a + 20) { std::printf("cV& "); }
    ~V() {}
};
struct W {   // the const one declared first
    int a;
    W() : a(2) {}
    W(const W& o) : a(o.a + 20) { std::printf("cW& "); }
    W(W& o) : a(o.a + 10) { std::printf("W& "); }
};
struct N { int a; N() : a(3) {} N(N& o) : a(o.a + 10) { std::printf("N& "); } };
struct S { V v; W w; int k; S() : k(3) {} };
struct D : V { int z; D() : z(5) {} };
struct Arr { V x[2]; };
struct Mut { mutable V m; V c; };
struct Outer { S s; D d; };
struct SN { N n; V v; SN() {} };
struct DN : V { N n; };
struct Poly : V { virtual int f() const { return a; } virtual ~Poly() {} };
struct PolyD : Poly { int f() const { return a + 1000; } };
V make() { return V(); }
int main() {
    // a
    S s; const S cs;
    S a1 = s; S a2 = cs; std::printf("a1 %d %d %d %d\n", a1.v.a, a1.w.a, a2.v.a, a2.w.a);
    D d; const D cd; D a3 = d; D a4 = cd; std::printf("a2 %d %d\n", a3.a, a4.a);
    Arr ar; Arr a5 = ar; std::printf("a3 %d %d\n", a5.x[0].a, a5.x[1].a);
    Mut mu; Mut a6 = mu; std::printf("a4 %d %d\n", a6.m.a, a6.c.a);
    Outer o; Outer a7 = o; std::printf("a5 %d %d\n", a7.s.v.a, a7.d.a);
    // b
    SN sn; SN b1 = sn; std::printf("b1 %d %d\n", b1.n.a, b1.v.a);
    DN dn; DN b2 = dn; std::printf("b2 %d %d\n", b2.a, b2.n.a);
    // c
    const V cv; V nv; const W cw; W nw;
    int k = 0;
    try { throw cv; } catch (V x) { k = x.a; } std::printf("c1 %d\n", k);
    try { throw nv; } catch (V x) { k = x.a; } std::printf("c2 %d\n", k);
    try { throw cw; } catch (W x) { k = x.a; } std::printf("c3 %d\n", k);
    try { throw nw; } catch (const W x) { k = x.a; } std::printf("c4 %d\n", k);
    try { throw make(); } catch (V x) { k = x.a; } std::printf("c5 %d\n", k);
    try { try { throw cv; } catch (V&) { throw; } } catch (V x) { k = x.a; } std::printf("c6 %d\n", k);
    try { throw s; } catch (S x) { k = x.v.a * 1000 + x.w.a; } std::printf("c7 %d\n", k);
    // d
    PolyD pd; const Poly& rp = pd;
    try { throw pd; } catch (Poly x) { k = x.f(); } std::printf("d1 %d %d\n", k, rp.f());
    Poly p2 = pd; std::printf("d2 %d\n", p2.f());
    return 0;
}
