// member-array2d.cpp - a member that is an array of arrays of a class type is built by the constructor of its class
// (row G106; 12.6.2/4): "struct A { V x[2][2]; }; A a;" left every V unbuilt (the implicit constructor and a
// user-declared one without a mem-initialiser for x), so a copy of a printed garbage.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a the implicit default constructor, the implicit copy constructor and copy assignment of a
// two-dimensional member; b a user-declared constructor without its mem-initialiser, a three-dimensional member, a
// const one, one beside a base; c the order of the elements' constructors and destructors, and a constructor that
// throws midway (the elements built so far destroyed, newest first); d a polymorphic element.
// Strict C++98.
#include <cstdio>
struct V {
    int a;
    V() : a(1) {}
    V(const V& o) : a(o.a + 20) {}
};
struct A { V x[2][2]; };
struct B { int n; V y[2][3]; B() : n(4) {} };
struct C { V z[2][2][2]; };
struct D : V { const V k[1][2]; int m; D() : m(6) {} };
static int next = 0, limit = 100;
struct T {
    int id;
    T() : id(++next) { if (id == limit) throw 7; std::printf("+%d ", id); }
    ~T() { std::printf("-%d ", id); }
};
struct E { T t[2][2]; };
struct P { virtual int f() const { return 5; } virtual ~P() {} };
struct Q : P { int f() const { return 6; } };
struct F { Q q[2][1]; };
int main() {
    // a
    A a; std::printf("a1 %d %d %d %d\n", a.x[0][0].a, a.x[0][1].a, a.x[1][0].a, a.x[1][1].a);
    a.x[1][1].a = 7; A c = a; std::printf("a2 %d %d\n", c.x[0][0].a, c.x[1][1].a);
    A d; d.x[0][1].a = 9; c = d; std::printf("a3 %d %d %d\n", c.x[0][1].a, c.x[1][1].a, c.x[1][0].a);
    // b
    B b; std::printf("b1 %d %d %d\n", b.n, b.y[0][2].a, b.y[1][1].a);
    C cc; std::printf("b2 %d %d\n", cc.z[0][0][0].a, cc.z[1][1][1].a);
    C cc2 = cc; std::printf("b3 %d %d\n", cc2.z[0][1][0].a, cc2.z[1][1][1].a);
    D dd; std::printf("b4 %d %d %d %d\n", dd.a, dd.k[0][0].a, dd.k[0][1].a, dd.m);
    // c
    { E e; std::printf("\nc1 %d\n", e.t[1][0].id); }
    std::printf("\n");
    next = 0; limit = 3;
    try { E e2; std::printf("c2 no\n"); } catch (int k) { std::printf("\nc2 caught %d\n", k); }
    // d
    F f; std::printf("d1 %d %d\n", f.q[0][0].f(), f.q[1][0].f());
    const P& rp = f.q[1][0]; std::printf("d2 %d\n", rp.f());
    return 0;
}
