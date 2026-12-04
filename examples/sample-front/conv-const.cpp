// conv-const.cpp - a conversion function is chosen by the cv of its source object (row G67; 13.3.1.5, 13.3.1/4:
// the implied object argument of a conversion function is a reference to the class with the function's cv,
// 13.3.3.2/3: the binding to the less qualified type is better). "struct C { operator int(); operator int() const; };
// const C cc = C(); int i = cc;" called the non-const one: the candidates were chosen by their results only.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a the row's (a const object, a const reference, an argument, a cast, a return); b a member converted
// in a const and in a non-const member function; c conditions (if, a condition declaration, !, &&, ?:); d a non-const
// object prefers the non-const function over a const one with a better result; a const object takes a base's const
// one; e a class target; f virtual conversion functions through a const reference.
// Strict C++98.
#include <cstdio>
namespace a {   // the row's
struct C { operator int() { return 1; } operator int() const { return 2; } };
int take(int x) { return x; }
int ret(const C& c) { return c; }
}
namespace b {   // members
struct K { operator int() { return 6; } operator int() const { return 7; } };
struct H { a::C c; K k; int run() const { int x = c; int y = k; long l = c; return x * 100 + y * 10 + (int)l; }
           int runnc() { int x = c; int y = k; return x * 10 + y; } };
}
namespace c {   // conditions
struct N { operator bool() { std::printf("N::bool "); return false; } operator bool() const { std::printf("N::cbool "); return true; } };
}
namespace d {   // results against the object
struct M { operator int() { return 3; } operator double() const { return 4.5; } };
struct B { operator long() const { return 8; } };
struct D : B { operator int() { return 9; } };
}
namespace e {   // a class target
struct T { int v; T(int x) : v(x) {} };
struct S { operator T() { return T(10); } operator T() const { return T(20); } };
int get(T t) { return t.v; }
}
namespace f {   // virtual
struct V { virtual operator int() { return 30; } virtual operator int() const { return 31; } virtual ~V() {} };
struct W : V { operator int() { return 40; } operator int() const { return 41; } };
}
int main() {
    // a
    const a::C cc = a::C(); a::C nc;
    int i = cc; const a::C& rc = nc; int j = rc; int k = nc;
    std::printf("a1 %d %d %d\n", i, j, k);
    std::printf("a2 %d %d %d\n", a::take(cc), (int)cc, static_cast<int>(rc));
    std::printf("a3 %d %d\n", a::ret(nc), a::take(nc));
    // b
    b::H h; std::printf("b1 %d %d\n", h.run(), h.runnc());
    // c
    const c::N cn = c::N(); c::N nn;
    if (cn) std::printf("c1 yes\n"); else std::printf("c1 no\n");
    if (nn) std::printf("c2 yes\n"); else std::printf("c2 no\n");
    if (const c::N cd = c::N()) std::printf("c3 yes\n"); else std::printf("c3 no\n");
    std::printf("c4 %d %d\n", (int)!cn, (int)(cn && nn));
    std::printf("c5 %d\n", cn ? 1 : 0);
    // d
    d::M m; const d::M cm = d::M();
    double dm = m; double dcm = cm;
    std::printf("d1 %g %g\n", dm, dcm);
    d::D dd; const d::D cdd = d::D();
    int di = dd; long dl = cdd;
    std::printf("d2 %d %ld\n", di, dl);
    // e
    e::S s; const e::S cs = e::S();
    std::printf("e1 %d %d\n", e::get(s), e::get(cs));
    e::T t1 = s; e::T t2 = cs;
    std::printf("e2 %d %d\n", t1.v, t2.v);
    // f
    f::W w; const f::V& cv = w; f::V& v = w;
    int f1 = cv; int f2 = v;
    std::printf("f1 %d %d\n", f1, f2);
    return 0;
}
