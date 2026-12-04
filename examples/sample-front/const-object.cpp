// const-object.cpp - the const of the object chooses between a const and a non-const member function (row G52).
// A named object called with operator() ("const F cx; cx(2)", "const F& r; r(3)") chose the non-const operator,
// since the callee's type was the operator's function type and the overload resolution saw no cv of the object; a
// data member named alone in a const member function was not const ("f(1)", "f.m(1)", "pick(f)", "f[1]" chose the
// non-const overloads); and a member function called alone in a const member function ("g()") chose the
// non-const one. Now the object's type goes to the overload resolution, a member named alone is this->m with the
// const of this (9.3.2/1, 5.2.5/4; mutable members and references apart), and so is the implicit this of a call.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: c1 named objects, references and a template's parameter called with operator(); c2 members named
// alone in a const and a non-const member function (operator(), a member call, an overload taking the member,
// operator[], operator+, a qualified name, parentheses, mutable, reference and static members); c3 const volatile
// and volatile objects; c4 a class template's members; c5 virtual const and non-const operators through a
// reference; c6 the implicit this of a call in const and non-const member functions, in a base too; c7 the same where the
// first candidate is a member template or a static function.
// Strict C++98.
#include <cstdio>
namespace c1 {   // (1) a named object called with operator()
struct F {
    int k;
    F(int x) : k(x) {}
    int operator()(int a) const { return k + a + 500; }
    int operator()(int a) { return k + a + 400; }
};
template<class T> int callT(const T& t) { return t(20); }
template<class T> int callN(T& t) { return t(21); }
void run()
{
    F x(9);
    const F cx(8);
    const F& r = x;
    F& nr = x;
    static const F scx(5);
    const F* p = &x;
    std::printf("c1 %d %d %d %d %d %d\n", x(1), cx(2), r(3), nr(4), scx(5), (*p)(6));
    std::printf("c1 templates %d %d %d\n", callT(x), callN(x), callN(cx));
}
}

namespace c2 {   // (2) members named alone in a member function
struct F {
    int k;
    F(int x) : k(x) {}
    int operator()(int a) const { return k + a + 500; }
    int operator()(int a) { return k + a + 400; }
    int m(int a) const { return k + a + 300; }
    int m(int a) { return k + a + 200; }
    int operator[](int a) const { return k + a + 5000; }
    int operator[](int a) { return k + a + 4000; }
    int operator+(int a) const { return k + a + 7000; }
    int operator+(int a) { return k + a + 6000; }
};
int pick(F&) { return 1; }
int pick(const F&) { return 2; }
int pickp(int*) { return 3; }
int pickp(const int*) { return 4; }
struct H {
    F f;
    mutable F mf;
    F& rf;
    static F sf;
    int n;
    H(F& r) : f(1), mf(2), rf(r), n(3) {}
    void c() const {
        std::printf("c2 const %d %d %d %d\n", f(1), mf(2), rf(3), sf(4));
        std::printf("c2 const %d %d %d %d\n", f.m(5), mf.m(6), pick(f), pick(mf));
        std::printf("c2 const %d %d %d %d\n", f[10], f + 11, H::f(12), (f)(13));
        std::printf("c2 const %d %d\n", pickp(&n), pick(rf));
    }
    void nc() {
        std::printf("c2 %d %d %d %d %d\n", f(1), pick(f), f.m(4), f[5], pickp(&n));
    }
};
F H::sf(7);
void run()
{
    F x(9);
    H h(x);
    h.c();
    h.nc();
    const H ch(x);
    ch.c();
}
}

namespace c3 {   // (3) const volatile and volatile objects
struct V {
    int k;
    V(int x) : k(x) {}
    int operator()(int a) volatile { return k + a + 700; }
    int operator()(int a) const volatile { return k + a + 600; }
    int m(int a) volatile { return k + a + 900; }
    int m(int a) const volatile { return k + a + 800; }
};
void run()
{
    const volatile V cv(1);
    volatile V vv(2);
    const volatile V* pcv = &cv;
    std::printf("c3 %d %d %d %d %d\n", cv(2), vv(3), cv.m(1), (*pcv)(6), pcv->m(7));
}
}

namespace c4 {   // (4) a class template's members
template<class T> struct Holder {
    T t;
    Holder() : t(3) {}
    int c() const { return t(30) + t.m(1); }
    int n() { return t(31) + t.m(2); }
};
void run()
{
    Holder<c2::F> hf;
    const Holder<c2::F>& chf = hf;
    std::printf("c4 %d %d\n", chf.c(), hf.n());
}
}

namespace c5 {   // (5) virtual const and non-const operators
struct B {
    virtual int operator()(int a) const { return a + 10; }
    virtual int operator()(int a) { return a + 20; }
    virtual ~B() {}
};
struct D : B {
    int operator()(int a) const { return a + 30; }
    int operator()(int a) { return a + 40; }
};
struct W { D d; int c() const { return d(1); } int n() { return d(2); } };
void run()
{
    D d;
    const B& cr = d;
    B& r = d;
    const D cd;
    W w;
    const W& cw = w;
    std::printf("c5 %d %d %d %d %d\n", cr(1), r(2), cd(3), cw.c(), w.n());
}
}

namespace c6 {   // (6) the implicit this of a call
struct A {
    int g() const { return 11; }
    int g() { return 10; }
};
struct C : A {
    int h() const { return 21; }
    int h() { return 20; }
    int c() const { return g() * 100 + h(); }
    int n() { return g() * 100 + h(); }
    static int s(const C& x) { return x.g(); }
};
void run()
{
    C x;
    const C& cx = x;
    std::printf("c6 %d %d %d\n", cx.c(), x.n(), C::s(x));
}
}

namespace c7 {   // (7) the implicit this where the first candidate is a member template or a static function
struct F { template<class T> int operator()(T) { return 1; } template<class T> int operator()(T) const { return 2; } };
struct S {
    F fn;
    template<class T> int t(T) { return 1; }
    template<class T> int t(T) const { return 2; }
    template<class T> int u(T) const { return 2; }
    int u(int) { return 1; }
    static int w(double) { return 1; }
    int w(int) { return 3; }
    int w(int) const { return 2; }
    int c() const { return fn(1) * 10000 + t(1) * 1000 + t<int>(1) * 100 + u(1) * 10 + w(1); }
    int n() { return fn(1) * 10000 + t(1) * 1000 + t<int>(1) * 100 + u(1) * 10 + w(1); }
};
void run()
{
    S s;
    std::printf("c7 %d %d\n", s.c(), s.n());
}
}

int main()
{
    c1::run();
    c2::run();
    c3::run();
    c4::run();
    c5::run();
    c6::run();
    c7::run();
    return 0;
}
