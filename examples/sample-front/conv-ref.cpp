// conv-ref.cpp - a reference bound through a conversion function (row G83's reference part; 8.5.3/5, 13.3.1.6): a
// class object binds a reference directly to the lvalue its conversion function's reference result names when that
// type is the referenced one (or a class derived from it) with no more cv-qualifiers, template or not; only then
// does a const reference get a temporary, copy-initialised as the unqualified type. "int& r = d;" with "operator
// int&()" was refused (S105), so were reference arguments, results and mem-initialisers, a conversion function
// template in all of them, and a const reference bound a temporary copy of the result. A conversion function
// template deduces from the whole reference: "const int& r = g;" with "operator U&()" is U = const int.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a non-template conversion functions to a reference; b templates; c base classes; d const objects;
// e casts; f mem-initialisers; g a class bound to a const reference; h a virtual conversion function.
// Strict C++98.
#include <cstdio>
int gi = 3; double gd = 1.5; long gl = 9;
struct S { int m; S() : m(5) {} };
struct T : S { int t; T() : t(6) {} };
S gs; T gt;
struct D { operator int&() { std::printf("D::int& "); return gi; } };
struct DC { operator const int&() const { std::printf("DC::const int& "); return gi; } operator int&() { std::printf("DC::int& "); return gi; } };
int byI(int& i) { return i; }
int byCI(const int& i) { return &i == &gi; }
double byCD(const double& d) { return d; }
int& retI(D& d) { return d; }
const int& retCI(const DC& d) { return d; }
struct G { template <class U> operator U&() const { std::printf("G->U& %d ", (int)sizeof(U)); return get((U*)0); }
    static int& get(int*) { return gi; } static double& get(double*) { return gd; } static long& get(long*) { return gl; }
    static const int& get(const int*) { return gi; } static const double& get(const double*) { return gd; } };
struct V { template <class U> operator U() const { std::printf("V->U %d ", (int)sizeof(U)); return U(7); } };
struct Q { operator T&() const { std::printf("Q::T& "); return gt; } };
struct B { template <class U> operator U&() const { std::printf("B->U& %d ", (int)sizeof(U)); return *(U*)&gs; } };
struct BD : B { };
struct N { operator int() const { std::printf("N::int "); return 5; } template <class U> operator U&() { std::printf("N->U& "); return *(U*)&gi; } };
struct Z { operator int&() { std::printf("Z::int& "); return gi; } };
struct Holder { int& i; const int& c; Holder(D& d, const DC& k) : i(d), c(k) {} };
struct GS { template <class U> operator U&() const { std::printf("GS->U& %d ", (int)sizeof(U)); return get((U*)0); }
    static S& get(S*) { return gs; } static const S& get(const S*) { return gs; } };
struct W { virtual ~W() {} virtual operator int&() { std::printf("W::int& "); return gi; } };
struct W2 : W { operator int&() { std::printf("W2::int& "); return *(int*)&gl; } };
int main() {
    // a
    D d;
    int& a1 = d; std::printf("a1 %d\n", &a1 == &gi);
    const int& a2 = d; std::printf("a2 %d\n", &a2 == &gi);
    std::printf("a3 %d %d\n", byI(d), byCI(d));
    std::printf("a4 %d\n", &retI(d) == &gi);
    // b
    G g;
    int& b1 = g; std::printf("b1 %d\n", &b1 == &gi);
    const int& b2 = g; std::printf("b2 %d\n", &b2 == &gi);
    std::printf("b3 %d %d %g\n", byI(g), byCI(g), byCD(g));
    long& b4 = g; std::printf("b4 %ld\n", b4);
    V v;
    const int& b5 = v; std::printf("b5 %d\n", b5);
    const double& b6 = v; std::printf("b6 %g\n", b6);
    // c
    Q q;
    S& c1 = q; std::printf("c1 %d\n", &c1 == &gt);
    const S& c2 = q; std::printf("c2 %d\n", c2.m);
    BD bd;
    int& c3 = bd; std::printf("c3 %d\n", c3);
    // d
    DC dc; const DC& cdc = dc;
    int& d1 = dc; const int& d2 = dc; const int& d3 = cdc; std::printf("d1 %d %d %d\n", &d1 == &gi, &d2 == &gi, &d3 == &gi);
    std::printf("d4 %d\n", &retCI(dc) == &gi);
    // e
    N n;
    const int& e1 = (const int&)n; std::printf("e1 %d\n", &e1 == &gi);
    int e2 = static_cast<int>(n); std::printf("e2 %d\n", e2);
    Z z;
    const double& e3 = static_cast<const double&>(z); std::printf("e3 %g\n", e3);
    int& e4 = static_cast<int&>(z); std::printf("e4 %d\n", &e4 == &gi);
    // f
    Holder h(d, dc); std::printf("f1 %d %d\n", &h.i == &gi, &h.c == &gi);
    // g
    GS gsv;
    const S& g1 = gsv; std::printf("g1 %d\n", &g1 == &gs);
    S g2(gsv); std::printf("g2 %d\n", g2.m);
    // h
    W2 w2; W& w = w2;
    int& h1 = w; std::printf("h1 %d\n", &h1 == (int*)&gl);
    return 0;
}
