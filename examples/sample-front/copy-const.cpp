// copy-const.cpp - copy-initialisation chooses the copy constructor by the cv of the object copied (row G68; 8.5/14,
// 13.3.1.3, 8.5.3/5: a non-const reference does not bind a const object or a temporary, 13.3.3.2/3: of a non-const
// object the binding to the less qualified reference is better). "struct V { V(V&); V(const V&); }; const V cv;
// V a = cv;" called V(V&): the code generator took the first copy constructor of the class for every copy, where
// direct initialisation "V b(cv)" (chosen by sema) was right.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a declarations with = (a const object, a non-const one, through a const reference, a pointer, an
// array element; V(V&) declared first and W(const W&) first); b by-value arguments; c returns (from a const and a
// non-const reference parameter, a member in a const and a non-const member function); d thrown objects; e ?: and a
// temporary; f direct initialisation (right before); g a polymorphic class.
// Strict C++98.
#include <cstdio>
struct V { int a; V() : a(1) {} V(V& o) : a(o.a + 10) { std::printf("V& "); } V(const V& o) : a(o.a + 20) { std::printf("cV& "); } };
struct W { int a; W() : a(2) {} W(const W& o) : a(o.a + 20) { std::printf("cW& "); } W(W& o) : a(o.a + 10) { std::printf("W& "); } };
int byv(V v) { return v.a; }
int byw(W w) { return w.a; }
V retc(const V& r) { return r; }
V retn(V& r) { return r; }
W retwc(const W& r) { return r; }
W retwn(W& r) { return r; }
V make() { return V(); }
struct T { V v; W w; T() {} V get() const { return v; } W getw() const { return w; } V getnc() { return v; } };
namespace g {   // a polymorphic class
struct P { int a; P() : a(5) {} P(P& o) : a(o.a + 10) { std::printf("P& "); } P(const P& o) : a(o.a + 20) { std::printf("cP& "); } virtual int f() const { return a; } virtual ~P() {} };
struct Q : P { Q() {} int f() const { return a + 100; } };
int byp(P p) { return p.f(); }
}
int main() {
    const V cv; V nv; const W cw; W nw;
    // a
    V a1 = cv; std::printf("a1 %d\n", a1.a);
    V a2 = nv; std::printf("a2 %d\n", a2.a);
    W a3 = cw; std::printf("a3 %d\n", a3.a);
    W a4 = nw; std::printf("a4 %d\n", a4.a);
    const V& rc = nv; V a5 = rc; std::printf("a5 %d\n", a5.a);
    const V* pc = &cv; V a6 = *pc; std::printf("a6 %d\n", a6.a);
    const V carr[2]; V a7 = carr[1]; std::printf("a7 %d\n", a7.a);
    // b
    std::printf("b1 %d %d %d %d\n", byv(cv), byv(nv), byw(cw), byw(nw));
    // c
    std::printf("c1 %d %d %d %d\n", retc(nv).a, retn(nv).a, retwc(nw).a, retwn(nw).a);
    T t; const T& ct = t; std::printf("c2 %d %d %d\n", ct.get().a, ct.getw().a, t.getnc().a);
    // d
    int k = 0;
    try { throw cv; } catch (V& x) { k = x.a; } std::printf("d1 %d\n", k);
    try { throw nv; } catch (V& x) { k = x.a; } std::printf("d2 %d\n", k);
    try { throw cw; } catch (W& x) { k = x.a; } std::printf("d3 %d\n", k);
    // e
    int c1 = 1; V e1 = c1 ? cv : nv; std::printf("e1 %d\n", e1.a);
    V e2 = make(); std::printf("e2 %d\n", e2.a);
    // f
    V f1(cv); V f2(nv); std::printf("f1 %d %d\n", f1.a, f2.a);
    // g
    const g::P cp; g::P np; g::Q q; const g::P& rq = q;
    g::P g1 = cp; g::P g2 = np; g::P g3 = rq;
    std::printf("g1 %d %d %d %d\n", g1.f(), g2.f(), g3.f(), g::byp(cp));
    return 0;
}
