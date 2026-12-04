// object-call.cpp - operator() called on a class object that an expression names (row G51): "(*b)(1)" with b a
// pointer to a base, "r(1)" with r a reference to a base, "arr[i](1)", "(*this)(1)". Such a call is a member
// call as "b->operator()(1)" is: through the vftable when the operator is virtual, with this at the subobject of
// the operator's class. Before the row the call was bound to the function of the static type (B::operator()
// where cl calls D's), a pure virtual operator() was referenced and did not link, this was not moved to a base
// at an offset (a non-virtual operator() of a second base read the first base's members), and inside a member
// function "(*other)(1)" and "arr[1](1)" were called on this instead of on the object named.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: o1 the row's shape and the ways to write it; o2 the operator in a second base; o3 a non-virtual
// operator() of a second base; o4 a virtual base; o5 a const operator(), overloads, a class result, a temporary,
// a pointer and a reference member; o6 (*this)(x) in a member function, the constructor and the destructor; o7 a
// class template and a function template; o8 a pure virtual operator(); o9 another object's operator() inside a
// member function; o10 a functor member used inside member functions, globals, a static member, a template that
// holds a reference; o11 the other operators and a conversion function through a reference (right before the row);
// o12 a class value made by a cast and called at once.
// Strict C++98.
#include <cstdio>

namespace o1 {   // the row's shape
struct B { virtual int operator()(int x) { return x + 1; } virtual ~B() {} };
struct D : B { int operator()(int x) { return x + 10; } };
void run()
{
    D d; B* b = &d; B& r = d;
    std::printf("o1 %d %d %d %d %d\n", (*b)(1), r(1), b->operator()(1), d(1), (d)(1));
    std::printf("o1 qualified %d %d %d\n", b->B::operator()(1), r.B::operator()(1), (*b).operator()(1));
    B& rr = *b;
    std::printf("o1 reference %d %d\n", rr(2), (rr)(2));
    B* arr[2]; arr[0] = &d; arr[1] = b;
    std::printf("o1 element %d %d\n", (*arr[0])(3), (*arr[1])(3));
}
}

namespace o2 {   // the operator in a second base: this at an offset
struct A { int a; virtual int f() { return 1; } };
struct B { int b; virtual int operator()(int x) { return x + 1; } };
struct D : A, B { int d; int operator()(int x) { return x + 20 + d; } D() : d(5) {} };
void run()
{
    D d; B* b = &d; B& r = d;
    std::printf("o2 %d %d %d %d\n", (*b)(1), r(1), d(1), b->operator()(1));
    D* pd = &d; D& rd = d;
    std::printf("o2 derived %d %d\n", (*pd)(1), rd(1));
}
}

namespace o3 {   // a non-virtual operator() of a second base: this moved to the base
struct A { int a; A() : a(1) {} };
struct B { int b; B() : b(7) {} int operator()(int x) { return x + b; } };
struct D : A, B { int d; D() : d(3) {} };
void run()
{
    D d; D* p = &d; D& r = d;
    std::printf("o3 %d %d %d %d\n", d(1), (*p)(1), r(1), (d)(1));
}
}

namespace o4 {   // a virtual base
struct V { int v; V() : v(2) {} virtual int operator()(int x) { return x + v; } };
struct D : virtual V { int d; D() : d(30) {} int operator()(int x) { return x + d; } };
struct E : D { int e; E() : e(40) {} int operator()(int x) { return x + e; } };
void run()
{
    E e; V* v = &e; V& r = e; D& rd = e;
    std::printf("o4 %d %d %d %d %d\n", (*v)(1), r(1), rd(1), e(1), (*(D*)&e)(1));
}
}

namespace o5 {   // a const operator(), overloads, a class result, a temporary, a pointer and a reference member
struct R { int v; R(int x) : v(x) {} };
struct B { virtual int operator()(int x) const { return x + 1; } virtual int operator()(double) const { return 100; } virtual R operator()(int, int) const { return R(1); } virtual ~B() {} };
struct D : B { int operator()(int x) const { return x + 50; } R operator()(int a, int b) const { return R(a * b); } };
D make() { return D(); }
struct H { B* p; B& ref; H(B* q) : p(q), ref(*q) {} };
void run()
{
    D d; const B& r = d; const B* b = &d;
    std::printf("o5 %d %d %d %d %d\n", r(1), (*b)(1), r(1.5), r(3, 4).v, (*b)(5, 6).v);
    std::printf("o5 temporary %d\n", make()(1));
    H h(&d);
    std::printf("o5 members %d %d\n", (*h.p)(2), h.ref(2));
}
}

namespace o6 {   // (*this)(x) in a member function, the constructor and the destructor
int seen = 0;
struct B {
    B() { seen = (*this)(1); }
    virtual ~B() { seen += (*this)(1000); }
    virtual int operator()(int x) { return x; }
    int call(int x) { return (*this)(x) + operator()(x) + this->operator()(x); }
};
struct D : B { D() { seen += (*this)(10); } int operator()(int x) { return x * 3; } };
void run()
{
    { D d; std::printf("o6 built %d call %d\n", seen, d.call(1)); B& r = d; std::printf("o6 reference %d\n", r.call(2)); }
    std::printf("o6 destroyed %d\n", seen);
}
}

namespace o7 {   // a class template and a function template
template <class T> struct B { virtual T operator()(T x) { return x; } virtual ~B() {} };
template <class T> struct D : B<T> { T operator()(T x) { return x + x; } };
template <class F> int apply(F& f, int x) { return f(x); }
void run()
{
    D<int> d; B<int>& r = d; B<int>* b = &d;
    std::printf("o7 %d %d %d\n", r(4), (*b)(4), apply(r, 4));
}
}

namespace o8 {   // a pure virtual operator() (no body to call: it did not link)
struct B { virtual int operator()(int) = 0; virtual ~B() {} };
struct D : B { int operator()(int x) { return x - 1; } };
int use(B& f) { return f(10); }
int use2(B* f) { return (*f)(20); }
void run()
{
    D d;
    std::printf("o8 %d %d\n", use(d), use2(&d));
}
}

namespace o9 {   // inside a member function: another object's operator() through a pointer, an element, a call, a cast
struct F { int k; F() : k(0) {} F(int x) : k(x) {} int operator()(int x) const { return x + k; } };
struct V { virtual int operator()(int x) const { return x; } virtual ~V() {} };
struct W : V { int operator()(int x) const { return x * 7; } };
struct G {
    int k; F* other; F arr[2]; V* pv; W w;
    G() : k(100), other(new F(5)), pv(&w) { arr[0] = F(1); arr[1] = F(2); }
    ~G() { delete other; }
    int operator()(int x) const { return x + k; }
    F self(int x) const { return F(x); }
    int run() const { return (*other)(1) * 1000 + arr[1](1) * 100 + self(3)(1) * 10 + (*this)(0) / 100; }
    int runv() const { return (*pv)(2) + ((const V&)w)(1) + static_cast<const V&>(w)(1); }
};
void run()
{
    G g;
    std::printf("o9 %d %d\n", g.run(), g.runv());
}
}

namespace o10 {   // a functor member used inside member functions, globals, a static member, a template holding a reference
struct B { virtual int operator()(int x) const { return x + 1; } virtual ~B() {} };
struct D : B { int operator()(int x) const { return x + 10; } };
D gd;
B& gr = gd;
B* gp = &gd;
struct H {
    const B& f; const B* p; D own; static const B* sp;
    H(const B& x) : f(x), p(&x) {}
    int g() const { return f(1) + (*p)(2) * 100 + own(3) * 10000; }
    int h() const { return (*sp)(4); }
};
const B* H::sp = &gd;
template <class T> struct Holder { T& t; Holder(T& x) : t(x) {} int call(int x) { return t(x); } };
struct A0 { int a0; A0() : a0(9) {} };
struct E : A0, D { int e; E() : e(1) {} };
void run()
{
    D d; H h(d);
    std::printf("o10 %d %d\n", h.g(), h.h());
    std::printf("o10 globals %d %d\n", gr(1), (*gp)(1));
    Holder<const B> hb(gd);
    std::printf("o10 template %d\n", hb.call(5));
    E e; B& eb = e; D& ed = e;
    std::printf("o10 second base %d %d %d %d\n", e(1), eb(1), ed(1), (*(B*)&e)(1));
}
}

namespace o11 {   // the other operators and a conversion function through a reference to a base
struct B { virtual int operator[](int x) const { return x + 2; } virtual int operator+(int x) const { return x + 3; } virtual operator int() const { return 4; } virtual ~B() {} };
struct D : B { int operator[](int x) const { return x + 20; } int operator+(int x) const { return x + 30; } operator int() const { return 40; } };
void run()
{
    D d; const B& r = d; const B* p = &d;
    std::printf("o11 %d %d %d %d\n", r[1], r + 1, int(r), (int)*p);
}
}

namespace o12 {   // a class value made by a cast, called at once (it had no address: the program crashed)
struct S { int k; S(int x) : k(x) {} int operator()(int a) const { return k * 10 + a; } };
struct F { int k; F(int x) : k(x) {} virtual int operator()(int a) const { return k + a; } virtual ~F() {} };
struct G : F { G(int x) : F(x) {} int operator()(int a) const { return 800 + k + a; } };
void run()
{
    S s(3); G g(1);
    std::printf("o12 %d %d %d %d\n", ((S)s)(1), static_cast<S>(s)(2), static_cast<F>(g)(7), ((const F&)g)(3));
}
}

int main()
{
    o1::run(); o2::run(); o3::run(); o4::run(); o5::run(); o6::run(); o7::run(); o8::run(); o9::run(); o10::run(); o11::run(); o12::run();
    return 0;
}
