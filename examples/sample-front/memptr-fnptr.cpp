// memptr-fnptr.cpp - a call through a pointer to a data member of function pointer type (row G79; 5.5: h.*pm is
// the member, a function pointer, and the call is through its value, 5.2.2/1). "struct H { int (*S)(int*); };
// int (*H::*pm)(int*) = &H::S; (h.*pm)(&x)" stopped with an access violation: the call was taken for one through
// a pointer to a member function, with no function address and the member's address as this.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a the row's, with .* and ->*, an object expression with a side effect; b a class result, a variadic
// function; c a data member that is a pointer to a member function, called through the pointer to it; d a member of a
// base, of a virtual base, through a const object; e the member assigned, read into a pointer; f a member of a
// polymorphic class.
// Strict C++98.
#include <cstdio>
int o(int* p) { std::printf("o %d\n", *p); return *p; }
int twice(int* p) { return 2 * *p; }
int sum(int n, ...) { return n; }
struct R { int a, b, c; R(int x) : a(x), b(x + 1), c(x + 2) {} };
R mk(int x) { std::printf("mk %d\n", x); return R(x); }
struct A { int k; A() : k(5) {} int m(int x) { return k + x; } };
struct H { int pad; int (*S)(int*); R (*M)(int); int (*V)(int, ...); int (A::*pa)(int); };
H* side(H* h) { std::printf("side\n"); return h; }
namespace d {   // a base, a virtual base
struct B1 { int z; B1() : z(1) {} };
struct D : B1, H { int w; };
struct VB : virtual H { int q; };
}
namespace f {   // a polymorphic class
struct P { int (*cb)(int*); P() : cb(o) {} virtual int run(int* p) { return cb(p) + 100; } virtual ~P() {} };
struct Q : P { int run(int* p) { int (*P::*m)(int*) = &P::cb; return (this->*m)(p) + 200; } };
}
int main() {
    int x = 3;
    H h; h.pad = 0; h.S = o; h.M = mk; h.V = sum; h.pa = &A::m;
    // a: the row's
    int (*H::*pm)(int*) = &H::S;
    std::printf("a1 %d\n", (h.*pm)(&x));
    H* hp = &h;
    std::printf("a2 %d\n", (hp->*pm)(&x));
    std::printf("a3 %d\n", (side(hp)->*pm)(&x));
    // b: a class result, a variadic function
    R (*H::*pr)(int) = &H::M;
    R r = (h.*pr)(7); std::printf("b1 %d %d %d\n", r.a, r.b, r.c);
    std::printf("b2 %d\n", (h.*pr)(8).c);
    int (*H::*pv)(int, ...) = &H::V;
    std::printf("b3 %d\n", (h.*pv)(4, 1.5, 2));
    // c: a pointer to a member function held in a data member
    int (A::*H::*pp)(int) = &H::pa;
    A a; std::printf("c1 %d\n", (a.*(h.*pp))(10));
    // d: a base, a virtual base, a const object
    d::D dd; dd.S = twice;
    int (*d::D::*pd)(int*) = pm;
    std::printf("d1 %d\n", (dd.*pd)(&x));
    d::D* dp = &dd; std::printf("d2 %d\n", (dp->*pm)(&x));
    d::VB vb; vb.S = o;
    std::printf("d3 %d\n", (vb.*pm)(&x));
    const H& ch = h; std::printf("d4 %d\n", (ch.*pm)(&x));
    // e: the member assigned and read
    h.*pm = twice; std::printf("e1 %d\n", (h.*pm)(&x));
    int (*fp)(int*) = h.*pm; std::printf("e2 %d\n", fp(&x));
    // f: a polymorphic class
    f::Q q; f::P& rp = q; std::printf("f1 %d\n", rp.run(&x));
    return 0;
}
