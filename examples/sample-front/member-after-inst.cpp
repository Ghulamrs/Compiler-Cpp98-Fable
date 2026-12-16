// member-after-inst.cpp - a member function of a class template defined out of class after the template was
// instantiated (row G134; 14.7.1: the definition of a member is instantiated when it is used, wherever in the unit
// it stands). "template <class A> struct P1 { int m() const; }; P1<char> early; template <class A> int
// P1<A>::m() const { ... }" and "early.m()" did not link (LNK2019 P1<char>::m): an out-of-class definition was
// declared with the instantiations made after it only. A static data member's and a member template's were
// declared with the earlier ones already.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a member functions (const, static, an operator, a conversion function, a constructor and a
// destructor); b virtual member functions, called through a base and listed in the vftables; c an explicit
// specialisation of the member before and after; d a nested class's member, a member template; e a partial
// specialisation's members; f instantiations before, between and after the definitions; g a class in a namespace;
// h members never used whose bodies would instantiate the template again without end (a member function of an
// instantiation is instantiated where it is used, 14.7.1/1, /9), and a nested class's member explicitly specialised
// before the template's definition of it.
// Strict C++98.
#include <cstdio>
// a
template <class A> struct P1 {
    A v;
    P1();
    ~P1();
    int m() const;
    static int s(int k);
    P1& operator+=(int k);
    operator int() const;
};
P1<char> early;
P1<long>* pl = 0;
int useEarly() { P1<short> local; local += 3; return local.m() + P1<short>::s(1) + (int)local; }
template <class A> P1<A>::P1() : v(7) { std::printf("P1(%d) ", (int)sizeof(A)); }
template <class A> P1<A>::~P1() { std::printf("~P1(%d) ", (int)sizeof(A)); }
template <class A> int P1<A>::m() const { return 6000 + (int)sizeof(A) + v; }
template <class A> int P1<A>::s(int k) { return k * 100 + (int)sizeof(A); }
template <class A> P1<A>& P1<A>::operator+=(int k) { v = (A)(v + k); return *this; }
template <class A> P1<A>::operator int() const { return v * 2; }
// b
struct VBase { virtual ~VBase() {} virtual int get() const = 0; virtual int twice() const { return 2 * get(); } };
template <class A> struct V1 : VBase { A a; V1(A x) : a(x) {} int get() const; int twice() const; virtual int own(int k) const; };
V1<int> gv(5);
VBase* gp = &gv;
template <class A> int V1<A>::get() const { return (int)a + 10; }
template <class A> int V1<A>::twice() const { return 3 * get(); }
template <class A> int V1<A>::own(int k) const { return k + (int)sizeof(A); }
// c
template <class A> struct S1 { int f() const; int g() const; };
S1<int> si; S1<char> sc;
template <> int S1<int>::f() const { return 111; }
template <class A> int S1<A>::f() const { return 100 + (int)sizeof(A); }
template <class A> int S1<A>::g() const { return 200 + (int)sizeof(A); }
template <> int S1<double>::g() const { return 222; }
// d
template <class A> struct Out { struct In { int n; int twice() const; }; template <class U> int conv(U u) const; In in; };
Out<int> oi;
template <class A> int Out<A>::In::twice() const { return n * 2 + (int)sizeof(A); }
template <class A> template <class U> int Out<A>::conv(U u) const { return (int)u + (int)sizeof(A) * 10 + (int)sizeof(U); }
// e
template <class A> struct Q1 { int id() const; };
template <class A> struct Q1<A*> { int id() const; int ptr() const; };
Q1<int> qi; Q1<int*> qp;
template <class A> int Q1<A>::id() const { return 1; }
template <class A> int Q1<A*>::id() const { return 2; }
template <class A> int Q1<A*>::ptr() const { return 20 + (int)sizeof(A); }
// f
template <class A> struct F1 { int a() const; int b() const; int c() const; };
F1<char> f1;
template <class A> int F1<A>::a() const { return 1000 + (int)sizeof(A); }
F1<short> f2;
template <class A> int F1<A>::b() const { return 2000 + (int)sizeof(A) + a(); }
F1<int> f3;
template <class A> int F1<A>::c() const { return 3000 + b(); }
F1<double> f4;
// g
namespace N { template <class A> struct W { int k; W() : k(3) {} int get() const; }; W<int> gw; }
namespace N { template <class A> int W<A>::get() const { return k + (int)sizeof(A); } }
// h
template <class A> struct H1 { A v; H1() : v() {} int depth() const; int wrap() const; int nest() const; };
H1<int> h1i;
template <class A> int H1<A>::depth() const { return 1; }
template <class A> int H1<A>::wrap() const { H1<H1<A> > w; H1<A*> p; return w.depth() + p.depth() * 10; }
template <class A> int H1<A>::nest() const { return (int)sizeof(H1<H1<H1<A> > >) * 100 + depth(); }
template <class A> struct O2 { struct In { int n; int twice() const; }; In in; };
template <> int O2<int>::In::twice() const { return 1111; }
template <class A> int O2<A>::In::twice() const { return n * 2 + (int)sizeof(A); }
int main() {
    std::printf("\n%d %d a1\n", early.m(), P1<char>::s(2));
    early += 1; std::printf("%d %d a2\n", (int)early, useEarly());
    std::printf("%d a3\n", pl ? pl->m() : -1);
    std::printf("\n%d %d %d b1\n", gp->get(), gp->twice(), gv.own(1));
    { V1<char> vc('a'); VBase& r = vc; std::printf("%d %d b2\n", r.get(), r.twice()); }
    std::printf("%d %d %d %d c1\n", si.f(), sc.f(), si.g(), sc.g());
    { S1<double> sd; std::printf("%d %d c2\n", sd.f(), sd.g()); }
    oi.in.n = 4; std::printf("%d %d %d d1\n", oi.in.twice(), oi.conv(1), oi.conv('a'));
    std::printf("%d %d %d e1\n", qi.id(), qp.id(), qp.ptr());
    std::printf("%d %d %d f1\n", f1.a(), f1.b(), f1.c());
    std::printf("%d %d %d f2\n", f2.c(), f3.c(), f4.c());
    std::printf("%d g1\n", N::gw.get());
    std::printf("%d %d %d h1\n", h1i.depth(), h1i.wrap(), h1i.nest());
    { O2<int> a; O2<char> b; a.in.n = 4; b.in.n = 4; std::printf("%d %d h2\n", a.in.twice(), b.in.twice()); }
    return 0;
}
