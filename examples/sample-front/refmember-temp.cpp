// refmember-temp.cpp - a reference member of class type bound in a mem-initialiser (rows G128 and G146; 8.5.3/5,
// 12.2/5: a temporary bound to a reference member in a constructor's ctor-initializer persists until the
// constructor exits). "const S& a; H() : a(5)" with a converting constructor S(int) took the 5 for the object's
// address (an access violation); "b(x)" through X::operator S() and "t(mk(3)), k(5)" bound a temporary destroyed
// before the constructor's body; "Q& rq; H1(X& x) : rq(x)" through "operator M&()" with "struct M : P, Q" bound
// the M object's own address, not its Q. The member is bound as a local reference is now; its temporary is the
// constructor's object. cl's build never destroys such a temporary, so the classes bound here have no destructor
// that prints: the bodies read the members after other initialisers have run.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a temporaries of a converting constructor and of a conversion function; b class prvalues (a call,
// an operator's result, a constructor call) before other initialisers; c a derived temporary bound to its base;
// d a conversion function's reference result adjusted to a base (row G146); e lvalues bound directly; f a class
// template; g a class with virtual functions, a conditional.
// Strict C++98.
#include <cstdio>
struct S { int m; S(int v) : m(v) { std::printf("S(%d) ", v); } S(const S& o) : m(o.m + 100) { std::printf("Sc "); } ~S() { m = -777; } };
struct X { int v; X() : v(20) {} operator S() const { std::printf("X->S "); return S(v); } };
struct T { int m; T(int v) : m(v) {} };
struct Str { const char* p; int n; Str(const char* s) : p(s), n(0) { while (s[n]) ++n; } };
struct A { int n; S operator[](int i) const { return S(i); } S operator+(int i) const { return S(n + i); } };
static S mk(int i) { return S(i); }
static int clobber(int a, int b, int c) { int z[16]; for (int i = 0; i < 16; ++i) z[i] = a + b + c + i; return z[3] + z[12]; }
// a
struct H { const S& a; const S& b; int k; H(X& x) : a(5), b(x), k(clobber(1, 2, 3)) { std::printf("in %d %d %d ", a.m, b.m, k); } };
struct H2 { const T& t; const Str& s; H2() : t(6), s("four") { std::printf("H2 %d %d %s ", t.m, s.n, s.p); } };
// b
struct N1 { const S& t; int k; N1(A& a) : t(a[1]), k(clobber(2, 3, 4)) { std::printf("N1 %d %d ", t.m, k); } };
struct N2 { const S& t; int k; const S& u; N2(A& a) : t(mk(3)), k(clobber(3, 4, 5)), u(a + 2) { std::printf("N2 %d %d %d ", t.m, k, u.m); } };
struct N3 { S c; const S& t; int& r; N3(A& a) : c(mk(70)), t(S(7)), r(a.n) { std::printf("N3 %d %d %d ", c.m, t.m, r); } };
// c
struct B0 { int b0; B0(int v) : b0(v) {} };
struct B1 { int b1; B1(int v) : b1(v) {} };
struct D : B0, B1 { int d; D(int v) : B0(v), B1(v + 1), d(v + 2) {} };
struct HB { const B1& rb; int k; HB() : rb(D(40)), k(clobber(4, 5, 6)) { std::printf("HB %d %d ", rb.b1, k); } };
struct HL { const B1& rb; HL(D& d) : rb(d) {} };
// d
struct P { int p; P() : p(11) {} };
struct Q { int q; Q() : q(22) {} };
struct M : P, Q { int m; M() : m(33) {} };
struct V { int v; V() : v(44) {} };
struct W : virtual V { int w; W() : w(55) {} };
M gm; W gw;
struct XM { operator M&() { std::printf("XM::M& "); return gm; } operator W&() { std::printf("XM::W& "); return gw; } };
struct H1 { Q& rq; H1(XM& x) : rq(x) {} };
struct H3 { const V& rv; H3(XM& x) : rv(x) {} };
struct H5 { M& rm; H5(XM& x) : rm(x) {} };
// e
struct E { const S& r; const S& q; const S& c; E(S& s, S* p, S* arr, bool t) : r(s), q(*p), c(t ? s : arr[1]) {} };
// f
template <class U> struct HT { const U& r; int k; HT(int v) : r(U(v)), k(clobber(v, v, v)) { std::printf("HT %d %d ", r.m, k); } };
// g
struct VB { int vb; VB(int v) : vb(v) {} virtual int get() const { return vb; } };
struct VD : VB { VD(int v) : VB(v) {} int get() const { return vb * 2; } };
struct HV { const VB& v; const VB& w; int k; HV(bool t) : v(VD(30)), w(t ? VB(8) : VB(9)), k(clobber(5, 6, 7)) { std::printf("HV %d %d %d ", v.get(), w.get(), k); } };
int main() {
    X x; A a; a.n = 50;
    { H h(x); std::printf("a1\n"); }
    { H2 h2; std::printf("a2\n"); }
    { N1 n(a); std::printf("b1\n"); }
    { N2 n(a); std::printf("b2\n"); }
    { N3 n(a); std::printf("b3\n"); }
    { HB h; std::printf("c1\n"); }
    { D d(60); HL h(d); std::printf("%d %d c2\n", h.rb.b1, &h.rb == static_cast<B1*>(&d)); }
    XM xm;
    { H1 h(xm); std::printf("%d %d d1\n", h.rq.q, &h.rq == static_cast<Q*>(&gm)); }
    { H3 h(xm); std::printf("%d %d d2\n", h.rv.v, &h.rv == static_cast<V*>(&gw)); }
    { H5 h(xm); std::printf("%d %d d3\n", h.rm.m, &h.rm == &gm); }
    { S s(1); S arr[2] = { S(2), S(3) }; E e(s, &s, arr, false); std::printf("%d %d %d e1\n", &e.r == &s, &e.q == &s, &e.c == &arr[1]); }
    { HT<S> h(9); HT<T> g(10); std::printf("f1\n"); }
    { HV h(true); HV g(false); std::printf("g1\n"); }
    return 0;
}
