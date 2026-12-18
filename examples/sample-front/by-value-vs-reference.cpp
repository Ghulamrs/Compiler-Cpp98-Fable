// Row G218: the cv-qualifiers a reference binding adds are no conversion (13.3.3.1.4/1); they count against another
// reference binding only (13.3.3.2/3). So a function template's specialisation that takes its argument by value and a
// non-template that takes a const reference convert the argument equally well, and the non-template is taken
// (13.3.3/1): it was the template, for functions, member functions and operator=, where `a = b` then copied nothing.
// Of two reference bindings the less qualified one is better, also to a base and beside a pointer's qualification
// conversion, also with volatile and for arrays (rows G69 and G120: a const T& does not bind a volatile T, 8.5.3/5).
// A constructor template is never instantiated to copy an object of its own class (12.8/3).
#include <cstdio>

struct S { int v; };
struct D : S { };
template <class U> int f(U) { return 1; }
int f(const S&) { return 2; }
template <class U> int fr(U&) { return 1; }
int fr(const S&) { return 2; }
template <class U> int fc(const U&) { return 1; }
int fc(const S&) { return 2; }
template <class U> int fn(U) { return 1; }
int fn(S&) { return 2; }
template <class T> int g(T) { return 1; }
int g(const int&) { return 2; }
template <class T> int gv(T) { return 1; }
int gv(const volatile int&) { return 2; }
template <class T> int gp(T) { return 1; }
int gp(int* const&) { return 2; }
int hb(S&) { return 1; }
int hb(const S&) { return 2; }
int hq(int* const&) { return 1; }
int hq(const int*) { return 2; }
int hc(const S&) { return 1; }
int hc(const volatile S&) { return 2; }
int ov(int&) { return 1; }                 // row G69: the four are ordered by the cv of the type referred to
int ov(const int&) { return 2; }
int ov(volatile int&) { return 3; }
int ov(const volatile int&) { return 4; }
int a2(const int (&)[2]) { return 1; }
int a2(const volatile int (&)[2]) { return 2; }
struct V2 {                                // row G120: a const V2& binds no volatile V2
    int v;
    V2& operator=(const volatile V2& o) { v = o.v; std::printf("=cv "); return *this; }
    V2& operator=(const V2& o) { v = o.v + 1; std::printf("=c "); return *this; }
    V2& operator=(V2& o) { v = o.v + 2; std::printf("=n "); return *this; }
};

struct A {
    int v;
    A() : v(0) {}
    template <class U> A& operator=(U) { std::printf("tpl "); return *this; }
    A& operator=(const A& o) { v = o.v; std::printf("ref "); return *this; }
};
struct B { int v; template <class U> B& operator=(U) { std::printf("tplB "); return *this; } };   // the implicit one wins
struct C {
    int v;
    template <class U> void m(U) { std::printf("tplm "); }
    void m(const C&) { std::printf("m "); }
    template <class U> void k(U) const { std::printf("tplk "); }
    void k(const C&) const { std::printf("k "); }
};
struct E {
    int v;
    E(int x) : v(x) { }
    E(const E& o) : v(o.v + 100) { std::printf("copy "); }
    template <class U> E(U) : v(7) { std::printf("tplctor "); }
};
struct F {
    int v;
    F(int x) : v(x) { }
    template <class U> F(U&) : v(8) { std::printf("tplref "); }   // F(F&) is a better match than F(const F&) for an F
    F(const F& o) : v(o.v + 100) { std::printf("copyF "); }
};
struct G { int v; G(int x) : v(x) { } template <class U> G(U) : v(9) { std::printf("tplG "); } };   // the implicit copy
S mk() { S s; s.v = 9; return s; }
E passE(E e) { return e; }

int main()
{
    S s = { 1 }; const S cs = { 2 }; D d; d.v = 3;
    std::printf("f %d %d %d %d\n", f(s), f(cs), f(mk()), f(d));
    std::printf("fr %d %d %d\n", fr(s), fr(cs), fr(mk()));
    std::printf("fc %d %d %d\n", fc(s), fc(cs), fc(mk()));
    std::printf("fn %d %d %d\n", fn(s), fn(cs), fn(mk()));
    int i = 1; const int ci = 2; volatile int vi = 3;
    std::printf("g %d %d %d %d\n", g(i), g(ci), g(5), g('c'));
    std::printf("gv %d %d %d\n", gv(i), gv(ci), gv(vi));
    int* p = &i;
    std::printf("gp %d %d\n", gp(p), gp(&i));
    std::printf("h %d %d %d %d %d\n", hb(s), hb(d), hb(cs), hq(p), hc(s));
    const volatile int cvi = 4; int ar[2] = { 1, 2 };
    std::printf("ov %d %d %d %d %d\n", ov(i), ov(ci), ov(vi), ov(cvi), a2(ar));
    V2 x, y; y.v = 10; const V2 cy = y; volatile V2 vy; vy.v = 20;
    x = y; std::printf("%d ", x.v); x = cy; std::printf("%d ", x.v); x = vy; std::printf("%d\n", x.v);
    A a, b; b.v = 3; const A ca; a = b; std::printf("%d ", a.v); a = ca; std::printf("%d ", a.v); a = A(); a = 5; std::printf("\n");
    B c, e; e.v = 4; c = e; std::printf("%d ", c.v); const B ce = e; c.v = 0; c = ce; std::printf("%d ", c.v); c = 1; std::printf("\n");
    C m; const C cm = C(); m.m(m); m.m(cm); m.m(C()); m.m(1); m.k(m); cm.k(cm); cm.k(2); std::printf("\n");
    E e1(1); E e2(e1); const E e3(2); E e4(e3); E e5 = e1; std::printf("%d %d %d ", e2.v, e4.v, e5.v);
    E e6 = passE(e1); E e7('x'); std::printf("%d %d\n", e6.v, e7.v);
    F f1(1); F f2(f1); const F f3(2); F f4(f3); std::printf("%d %d\n", f2.v, f4.v);
    G g1(1); G g2(g1); const G g3(2); G g4 = g3; G g5(2.5); std::printf("%d %d %d\n", g2.v, g4.v, g5.v);
    return 0;
}
