// conv-template.cpp - conversion function templates (row G100; 14.5.2/5-6, 14.8.2.3): "template <class U> operator
// U&() const" called by static_cast<int&>(g) read g's own bytes, and every other use was refused (row G83). The
// specialisation is deduced from the type the conversion must produce, a cast's target with its reference and
// qualifiers ("static_cast<const int&>(g)" is operator<const int>), a value's without its top-level cv; one whose
// result does not convert to it is no candidate (14.8.2.3/4). Of two whose results convert equally well a
// non-template beats a specialisation, of two specialisations the more specialised template wins (13.3.3/1 in cl's
// order, CWG 495: the results first, then the template; 14.5.5.2/3: the templates ordered by their conversion types).
// A derived class's template hides its base's of the same conversion type (12.3.2/5), a non-template hides none.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, its
// vftables with cl's, and the decorated names of the specialisations (??$?B...) with cl's listing.
// The groups: a casts to a reference and to a value; b copy-initialisation, arguments, returns and conditions; c a
// template beside a non-template (a non-template that binds the object better wins whatever the results); d two
// templates ordered by their conversion types (of two references, the more cv-qualified); e const and non-const
// templates; f bases (hidden and not); g a class template, an out-of-class definition, class and array targets, a
// local static in a specialisation; h a virtual class.
// Strict C++98.
#include <cstdio>
int gi = 3; double gd = 1.5; long gl = 9; bool gb = true; short gs2 = 4;
struct S { int m; S() : m(5) {} };
struct T : S { int t; T() : t(6) {} };
S gs; T gt; int ga[3] = { 1, 2, 3 };
struct G {
    template <class U> operator U&() const { std::printf("G->U& %d ", (int)sizeof(U)); return get((U*)0); }
    static int& get(int*) { return gi; } static double& get(double*) { return gd; } static long& get(long*) { return gl; }
    static bool& get(bool*) { return gb; } static short& get(short*) { return gs2; }
    static const int& get(const int*) { return gi; } static const double& get(const double*) { return gd; }
};
struct V { int k; V() : k(7) {} template <class U> operator U() const { std::printf("V->U %d ", (int)sizeof(U)); return U(k); } };
long byL(long l) { return l; }
double byD(double d) { return d; }
long retL(const V& v) { return v; }
int takeS(S s) { return s.m; }
struct N { operator int() const { std::printf("N::int "); return 1; }
           template <class U> operator U() const { std::printf("N->U %d ", (int)sizeof(U)); return U(2); } };
struct P { template <class U> operator U*() const { std::printf("P->U* "); return 0; }
           template <class U> operator const U*() const { std::printf("P->const U* "); return 0; }
           template <class U> operator U() const { std::printf("P->U %d ", (int)sizeof(U)); return U(3); } };
struct NE { template <class U> operator U() { std::printf("NE->U nc "); return U(3); } operator int() const { std::printf("NE::int c "); return 4; } };
struct NF { template <class U> operator U() const { std::printf("NF->U c "); return U(5); } operator int() { std::printf("NF::int nc "); return 6; } };
struct RA { template <class U> operator U&() const { std::printf("RA->U& "); return *(U*)&gi; }
            template <class U> operator const U&() const { std::printf("RA->const U& "); return *(const U*)&gi; } };
struct R { template <class U> operator U*&() const { static U* p = 0; std::printf("R->U*& %d ", (int)sizeof(U)); return p; } };
struct K { template <class U> operator U&() { std::printf("K->U& nonconst "); static U u; return u; }
           template <class U> operator U&() const { std::printf("K->U& const "); static U u; return u; } };
struct B { template <class U> operator U() const { std::printf("B->U %d ", (int)sizeof(U)); return U(); } };
struct D : B { operator int() const { std::printf("D::int "); return 4; } };
struct E : B { template <class U> operator U() const { std::printf("E->U %d ", (int)sizeof(U)); return U(); } };
template <class X> struct H { X v; H() : v(X(8)) {} template <class U> operator U() const { std::printf("H->U %d ", (int)sizeof(U)); return U(v); } };
struct O { template <class U> operator U*() const; };
template <class U> O::operator U*() const { std::printf("O->U* %d ", (int)sizeof(U)); return 0; }
struct Q { template <class U> operator U&() const { std::printf("Q->U& %d ", (int)sizeof(U)); return get((U*)0); }
           static S& get(S*) { return gs; } static T& get(T*) { return gt; } static int (&get(int (*)[3]))[3] { return ga; } };
struct C { template <class U> operator U() const { static int calls = 0; ++calls; std::printf("C->U %d ", calls); return U(calls); } };
struct W { virtual ~W() {} virtual int f() const { return 1; } template <class U> operator U() const { return U(f() + 10); } };
struct W2 : W { int f() const { return 2; } };
int main() {
    // a
    G g;
    int& a1 = static_cast<int&>(g); std::printf("a1 %d\n", &a1 == &gi);
    double& a2 = (double&)g; std::printf("a2 %d\n", &a2 == &gd);
    const int& a3 = static_cast<const int&>(g); std::printf("a3 %d\n", &a3 == &gi);
    const double& a4 = (const double&)g; std::printf("a4 %d\n", &a4 == &gd);
    V v;
    std::printf("a5 %d\n", static_cast<int>(v));
    std::printf("a6 %g\n", (double)v);
    std::printf("a7 %ld\n", long(v));
    const int& a8 = static_cast<const int&>(v); std::printf("a8 %d\n", a8);
    // b
    long b1 = v; std::printf("b1 %ld\n", b1);
    const double b2 = v; std::printf("b2 %g\n", b2);
    std::printf("b3 %ld\n", byL(v));
    std::printf("b4 %g\n", byD(g));
    std::printf("b5 %ld\n", retL(v));
    if (g) std::printf("b6 yes\n");
    if (v) std::printf("b7 yes\n");
    int b8 = g; short b9 = g; std::printf("b8 %d %d\n", b8, b9);
    // c
    N n;
    int c1 = n; std::printf("c1 %d\n", c1);
    long c2 = n; std::printf("c2 %ld\n", c2);
    double c3 = n; std::printf("c3 %g\n", c3);
    std::printf("c4 %d\n", static_cast<int>(n));
    NE ne; NF nf;
    int c5 = ne; long c6 = ne; int c7 = nf; long c8 = nf; std::printf("c5 %d %ld %d %ld\n", c5, c6, c7, c8);
    // d
    P p;
    int* d1 = p; std::printf("d1 %d\n", d1 == 0);
    const int* d2 = p; std::printf("d2 %d\n", d2 == 0);
    int d3 = p; std::printf("d3 %d\n", d3);
    R r;
    const int* d4 = r; std::printf("d4 %d\n", d4 == 0);
    RA ra; int d5 = ra; std::printf("d5 %d\n", d5);
    // e
    K k; const K& ck = k;
    int e1 = k; int e2 = ck; std::printf("e1 %d %d\n", e1, e2);
    // f
    D dd;
    long f1 = dd; std::printf("f1 %ld\n", f1);
    int f2 = dd; std::printf("f2 %d\n", f2);
    E ee;
    int f3 = ee; std::printf("f3 %d\n", f3);
    // g
    H<double> h;
    int g1 = h; std::printf("g1 %d\n", g1);
    O o;
    char* g2 = o; std::printf("g2 %d\n", g2 == 0);
    Q q;
    S& g3 = static_cast<S&>(q); std::printf("g3 %d\n", &g3 == &gs);
    T& g4 = static_cast<T&>(q); std::printf("g4 %d\n", &g4 == &gt);
    int (&g5)[3] = static_cast<int (&)[3]>(q); std::printf("g5 %d\n", g5[2]);
    std::printf("g6 %d\n", takeS(q));
    C cc;
    int g7 = cc; int g8 = cc; std::printf("g7 %d %d\n", g7, g8);
    // h
    W2 w2; const W& w = w2;
    int h1 = w; std::printf("h1 %d\n", h1);
    return 0;
}
