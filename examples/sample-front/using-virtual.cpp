// using-virtual.cpp - a using-declaration that names a virtual function of a base (row G50). The function stays
// the base's: it overrides nothing (10.3/2), so the tables of the class keep what its bases hold, and a member
// function of the class with the same name and parameter types hides it and overrides as any member does
// (7.3.3/12). Before the row the using-declared function was taken for a member function declared in the class:
// J5 : Q1, Q2 { using Q2::f; } put Q2::f into Q1's table and wrote J5's slot and this adjustment into Q2::f
// itself, so a call through a Q2* to a plain Q2 went wrong too (with a virtual base the program crashed); a
// class whose function overrides a base's in a middle class got the base's function back into its table
// (C : B { using A::f; } with B::f over A::f); and a member hid nothing: J4 : P1 { using P1::f; int f(int); }
// made j.f(1) ambiguous (S106), for static and non-virtual functions too.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: u1 the row's shape; u2 the same with a virtual base, in both orders; u3 a member hides the
// using-declared function of its signature, declared after the using-declaration and before it, and a derived
// class overrides on; u4 the using-declaration among new virtual functions (the order of the table); u5 a const
// and a non-const function (not hidden); u6 the base's function through two levels, overridden in the middle;
// u7 two bases, a using-declaration of each; u8 a pure virtual function overridden in the middle; w1 the name's
// first declaration is the using-declaration (cl puts the new overloads there); w2 a constructor and a
// using-declaration of a virtual base's function (no vtordisp); w3 a class template; w4 static and non-virtual
// functions hidden; w5 a member overrides one overload, the using-declaration keeps the others; w6 the name in
// two polymorphic bases; x1 a parameter with a top-level const (only the same parameter types hide); x2 an
// instantiation given way to an explicit specialisation (the base's function keeps its body).
// Strict C++98.
#include <cstdio>

namespace u1 {   // the row's shape: J5 : Q1, Q2 { using Q2::f; }
struct Q1 { virtual int f(int) { return 1; } int q1; };
struct Q2 { virtual int f(int) { return 2; } virtual int f(double) { return 3; } int q2; };
struct J5 : Q1, Q2 { using Q2::f; int j; };
void run()
{
    J5 j; Q1* a = &j; Q2* b = &j; Q2 plain; Q2* c = &plain;
    std::printf("u1 %d %d %d %d %d %d\n", a->f(1), b->f(1), b->f(1.0), c->f(1), c->f(1.0), j.f(1.0));
}
}

namespace u2 {   // the same with a virtual base (it crashed)
struct Q1 { virtual int f(int) { return 11; } int q1; };
struct Q2 { virtual int f(int) { return 12; } virtual int f(double) { return 13; } int q2; };
struct J6 : virtual Q2, Q1 { using Q2::f; int j; };
struct J7 : Q1, virtual Q2 { using Q2::f; int j; };
void run()
{
    J6 j; Q1* a = &j; Q2* b = &j; Q2 plain; Q2* c = &plain;
    std::printf("u2 %d %d %d %d %d %d\n", a->f(1), b->f(1), b->f(1.0), c->f(1), c->f(1.0), j.f(1.0));
    J7 k; a = &k; b = &k;
    std::printf("u2 J7 %d %d %d %d\n", a->f(1), b->f(1), b->f(1.0), k.f(1.0));
}
}

namespace u3 {   // a member hides the using-declared function of its signature (7.3.3/12) and overrides it
struct P1 { virtual int f(int) { return 21; } virtual int f(double) { return 22; } virtual int f(char) { return 23; } };
struct J4 : P1 { using P1::f; int f(int) { return 24; } };
struct J8 : P1 { int f(int) { return 25; } using P1::f; };   // the member first
struct J9 : J4 { int f(char) { return 26; } };
void run()
{
    J4 j; P1* p = &j; J8 k; P1* q = &k; J9 m; P1* r = &m; J4* s = &m;
    std::printf("u3 %d %d %d %d %d\n", j.f(1), j.f(1.0), j.f('c'), p->f(1), p->f(1.0));
    std::printf("u3 J8 %d %d %d %d\n", k.f(1), k.f(1.0), q->f(1), q->f('c'));
    std::printf("u3 J9 %d %d %d %d\n", r->f(1), r->f('c'), s->f('c'), m.f('c'));
}
}

namespace u4 {   // the using-declaration among new virtual functions: the order of the table
struct B { virtual int f(int) { return 31; } virtual int g() { return 32; } };
struct D : B { virtual int a() { return 33; } using B::f; virtual int f(char) { return 34; } virtual int b() { return 35; } using B::g; virtual int g(int) { return 36; } };
struct E : D { int f(char) { return 37; } int b() { return 38; } int g(int) { return 39; } };
void run()
{
    E e; D* d = &e; B* b = &e;
    std::printf("u4 %d %d %d %d %d %d %d\n", d->a(), d->f('x'), d->f(1), d->b(), d->g(1), d->g(), b->f(1));
}
}

namespace u5 {   // a const and a non-const one: not hidden
struct B { virtual int h() { return 41; } virtual int h() const { return 42; } };
struct D : B { using B::h; int h() const { return 43; } };
void run()
{
    D d; const D& cd = d; B* b = &d; const B* cb = &d;
    std::printf("u5 %d %d %d %d\n", d.h(), cd.h(), b->h(), cb->h());
}
}

namespace u6 {   // the base's function through two levels, overridden in the middle
struct A { virtual int f(int) { return 51; } virtual int k(int) { return 52; } };
struct B : A { int f(int) { return 53; } };
struct C : B { using A::f; using A::k; };
struct D2 : C { int k(int) { return 54; } };
void run()
{
    C c; A* a = &c; D2 d; C* pc = &d;
    std::printf("u6 %d %d %d %d\n", c.f(1), a->f(1), c.k(1), pc->k(1));
}
}

namespace u7 {   // two bases, the using-declaration of the second's function and an override of the first's
struct Q1 { virtual int f(int) { return 61; } virtual int g() { return 62; } };
struct Q2 { virtual int f(int) { return 63; } virtual int g() { return 64; } };
struct J : Q1, Q2 { using Q1::f; using Q2::g; int f(int) { return 65; } };
void run()
{
    J j; Q1* a = &j; Q2* b = &j;
    std::printf("u7 %d %d %d %d %d\n", a->f(1), b->f(1), a->g(), b->g(), j.g());
}
}

namespace u8 {   // a pure virtual function overridden in the middle, named by a using-declaration below
struct B { virtual int f(int) = 0; virtual ~B() {} };
struct M : B { int f(int) { return 71; } };
struct D : M { using M::f; };
void run()
{
    D d; B* b = &d;
    std::printf("u8 %d %d\n", d.f(1), b->f(1));
}
}

namespace w1 {   // the name's first declaration is the using-declaration: the new overloads go there
struct B { virtual int f(int) { return 1; } virtual int g(int) { return 2; } };
struct D : B { virtual int a() { return 3; } using B::g; virtual int c() { return 4; } virtual int g(char) { return 5; } virtual int g(double) { return 6; } };
struct E : D { int a() { return 7; } int c() { return 8; } int g(char) { return 9; } int g(double) { return 10; } };
void run()
{
    E e; D* d = &e;
    std::printf("w1 %d %d %d %d %d\n", d->a(), d->c(), d->g('x'), d->g(1.0), d->g(1));
}
}

namespace w2 {   // a constructor and a using-declaration of a virtual base's function: no override, no vtordisp
struct V { virtual int f(int) { return 11; } int v; };
struct D : virtual V { D() : d(5) {} using V::f; int d; };
struct E : virtual V { E() : e(6) {} int f(int) { return 12; } int e; };
void run()
{
    D d; V* v = &d; E e; V* w = &e;
    std::printf("w2 %d %d %d %d %d\n", (int)sizeof(D), (int)sizeof(E), v->f(1), w->f(1), d.f(1));
}
}

namespace w3 {   // a class template
template <class T> struct B { virtual T f(T x) { return x; } virtual T f(T x, T y) { return x + y; } virtual ~B() {} };
template <class T> struct D : B<T> { using B<T>::f; T f(T x) { return x * 10; } };
void run()
{
    D<int> d; B<int>* b = &d;
    std::printf("w3 %d %d %d %d\n", d.f(2), d.f(2, 3), b->f(2), b->f(2, 3));
}
}

namespace w4 {   // static and non-virtual functions
struct B { static int s(int) { return 21; } int n(int) { return 22; } int n(double) { return 23; } int k() const { return 24; } };
struct D : B { using B::s; using B::n; using B::k; static int s(int) { return 25; } int n(int) { return 26; } int k() { return 27; } };
void run()
{
    D d; const D& cd = d;
    std::printf("w4 %d %d %d %d %d %d\n", d.s(1), D::s(1), d.n(1), d.n(1.0), d.k(), cd.k());
}
}

namespace w5 {   // a member overrides one overload, the using-declaration keeps the others; a derived class overrides one more
struct B { virtual int f(int) { return 31; } virtual int f(double) { return 32; } virtual int f(char) { return 33; } };
struct D : B { using B::f; int f(double) { return 34; } };
struct E : D { int f(char) { return 35; } };
void run()
{
    E e; B* b = &e; D* d = &e;
    std::printf("w5 %d %d %d %d %d %d\n", b->f(1), b->f(1.0), b->f('c'), d->f(1), d->f(1.0), e.f('c'));
}
}

namespace w6 {   // the name in two polymorphic bases: a using-declaration of the second's, a member over the first's
struct A { virtual int h() { return 41; } int a; };
struct C { virtual int h() { return 42; } virtual int h(int) { return 43; } int c; };
struct D : A, C { using C::h; int h() { return 44; } };
void run()
{
    D d; A* a = &d; C* c = &d;
    std::printf("w6 %d %d %d %d %d\n", d.h(), d.h(1), a->h(), c->h(), c->h(1));
}
}

namespace x1 {   // a parameter with a top-level const: the member hides only a function of the same parameter types
struct P1 {}; struct P2 { P2() {} P2(const P1&) {} };
enum E1 { e1 }; enum E2 { e2 };
struct B { int f(P1) { return 1; } int g(E1) { return 3; } };
struct D1 : B { using B::f; int f(const P2) { return 2; } using B::g; int g(const E2) { return 4; } };
struct D2 : B { int f(const P2) { return 12; } using B::f; };
void run()
{
    D1 d1; D2 d2;
    std::printf("x1 %d %d %d %d\n", d1.f(P1()), d1.g(e1), d2.f(P1()), d1.f(P2()));
}
}

namespace x2 {   // an instantiation given way to an explicit specialisation keeps the base's function a using-declaration named
struct Base { int f() { return 5; } };
template <class T> struct D : Base { using Base::f; };
D<int>* gp = 0;
template <> struct D<int> { int g() { return 6; } };
void run()
{
    Base b; D<int> d;
    std::printf("x2 %d %d\n", b.f(), d.g());
}
}

int main()
{
    u1::run(); u2::run(); u3::run(); u4::run(); u5::run(); u6::run(); u7::run(); u8::run();
    w1::run(); w2::run(); w3::run(); w4::run(); w5::run(); w6::run(); x1::run(); x2::run();
    return 0;
}
