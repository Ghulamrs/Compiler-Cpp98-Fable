// cond-decl-conv.cpp - a condition that declares a variable of class type converts it as "if (x)" does (row G82;
// 6.4/2: the value of the declared variable converted to bool, 13.3.1.5: the conversion functions of the class and
// of its bases). "struct B { operator bool() const; }; struct D : B { }; if (D x = D())" took the else branch: the
// code generator looked for the first scalar conversion function among the class's own members only (none: the
// constant 0; with "operator double()" first that one, cl B::operator bool or the class's operator bool).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a the row's (a base's operator bool, beside an own operator double, an own operator double declared
// first); b a pointer conversion; c a virtual operator bool through a reference, a reference to a temporary; d while
// and for loops whose condition declares a class object (built, converted and destroyed on every pass).
// Strict C++98.
#include <cstdio>
namespace a {   // the row's
struct B { operator bool() const { std::printf("B::bool "); return true; } };
struct D : B { int v; D() : v(1) {} };
struct E : B { operator double() const { std::printf("E::double "); return 0.0; } };
struct F { operator double() const { std::printf("F::double "); return 0.0; } operator bool() const { std::printf("F::bool "); return true; } };
}
namespace b {   // a pointer conversion
struct P { int* p; P(int* q) : p(q) {} operator int*() const { std::printf("P::int* "); return p; } };
}
namespace c {   // virtual, references
struct V { virtual operator bool() const { std::printf("V::bool "); return false; } virtual ~V() {} };
struct W : V { operator bool() const { std::printf("W::bool "); return true; } };
}
namespace d {   // loops
struct C { int n; C(int k) : n(k) {} operator bool() const { return n > 0; } C(const C& o) : n(o.n) { std::printf("copy "); } ~C() { std::printf("~C%d ", n); } };
struct G : C { G(int k) : C(k) {} operator double() const { return 9.5; } };
int k = 0;
C next() { return C(3 - k++); }
G nextG() { return G(2 - k++); }
}
int main() {
    // a
    if (a::D x = a::D()) std::printf("a1 yes %d\n", x.v); else std::printf("a1 no\n");
    if (a::E y = a::E()) std::printf("a2 yes\n"); else std::printf("a2 no\n");
    if (a::F z = a::F()) std::printf("a3 yes\n"); else std::printf("a3 no\n");
    // b
    int i = 5;
    if (b::P p = b::P(&i)) std::printf("b1 yes %d\n", *(int*)p); else std::printf("b1 no\n");
    if (b::P q = b::P(0)) std::printf("b2 yes\n"); else std::printf("b2 no\n");
    // c
    c::W w;
    if (const c::V& r = w) std::printf("c1 yes\n"); else std::printf("c1 no\n");
    c::V v;
    if (const c::V& r2 = v) std::printf("c2 yes\n"); else std::printf("c2 no\n");
    if (const a::D& rd = a::D()) std::printf("c3 yes %d\n", rd.v); else std::printf("c3 no\n");
    // d
    int loops = 0;
    while (d::C cc = d::next()) { std::printf("d1 %d\n", cc.n); if (++loops > 5) break; }
    std::printf("\n");
    d::k = 0; loops = 0;
    for (int j = 0; d::C cc = d::next(); ++j) { std::printf("d2 %d %d\n", j, cc.n); if (++loops > 5) break; }
    std::printf("\n");
    d::k = 0; loops = 0;
    while (d::G g = d::nextG()) { std::printf("d3 %d\n", g.n); if (++loops > 5) break; }
    std::printf("\n");
    for (int j = 0; a::E e = a::E(); ++j) { std::printf("d4 %d\n", j); if (j == 1) break; }
    while (a::D dd = a::D()) { std::printf("d5 %d\n", dd.v); break; }
    return 0;
}
