// override-signature.cpp - whether two functions have the same signature, and whether one overrides another
// (row G49). The parameter types are compared as types with their top-level const and volatile left out (8.3.5/3):
// f(const CA) and f(const CB) with two classes (or two enumerations) are two functions, where before a parameter
// with a top-level cv-qualifier was held by its kind alone and the second was a redefinition (S110); k(int* const)
// and k(int*) are one, where before the pointer's own const kept them apart (two functions, a call ambiguous, no
// override). A conversion function overrides one that converts to the same type, however the type is written
// (VT::operator T and PT::operator T with two typedefs T were one name to the search for overrides; operator I1
// with I1 a typedef of int did not override operator int). A constructor overrides nothing (J : P1 { J(); } put the
// constructor into the table where P1::J was).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: s1 class and enumeration parameters with a top-level const, overloads and overriders; s2 conversion
// functions; s3 a constructor named like a base's virtual function; s4 a pointer's top-level const; t1 a class
// template's members defined out of line with const T, const T*, T* const; t2 a declaration with const and the
// definition without, and the other way round; t3 volatile parameters of class type, overriders without the cv;
// t4 conversion functions to cv-qualified types; t5 a class template's constructor; t6 pointers to functions and
// arrays as parameters.
// Strict C++98.
#include <cstdio>
namespace s1 {   // (1) a top-level const on a class or enumeration parameter: two overloads, two overriders
struct CA { int a; CA() : a(1) {} }; struct CB { int b; CB() : b(2) {} };
enum EA { ea = 3 }; enum EB { eb = 4 };
int f(const CA x) { return x.a + 10; }
int f(const CB x) { return x.b + 20; }
int h(const EA x) { return x + 30; }
int h(const EB x) { return x + 40; }
int k(const CA x) { return 50 + x.a; }
int k(CB x) { return 60 + x.b; }
struct B { virtual int f(const CA) { return 71; } virtual ~B() {} };
struct D : B { virtual int f(const CB) { return 72; } };
struct E : B { int f(CA) { return 73; } };
void run()
{
    CA a; CB b; D d; B* p = &d; E e; B* q = &e;
    std::printf("s1 %d %d %d %d %d %d\n", f(a), f(b), h(ea), h(eb), k(a), k(b));
    std::printf("s1 virtual %d %d %d %d\n", p->f(a), d.f(b), q->f(a), e.f(a));
}
}

namespace s2 {   // (2) conversion functions by the type they convert to
struct VT { typedef int T; virtual operator T() { return 1; } virtual ~VT() {} };
struct PT { typedef long T; virtual operator T() { return 2; } virtual ~PT() {} };
struct J : VT, PT { operator int() { return 3; } };
typedef int I1;
struct B { virtual operator int() { return 4; } virtual ~B() {} };
struct D : B { operator I1() { return 5; } };
void run()
{
    J j; VT* v = &j; PT* p = &j;
    D d; B* b = &d;
    std::printf("s2 %d %ld %d\n", (int)*v, (long)*p, (int)*b);
}
}

namespace s3 {   // (3) a constructor is no overrider of a base's function named like the class
struct P1 { virtual int J() { return 1; } virtual ~P1() {} };
struct J : P1 { J() {} };
struct K;
struct P2 { virtual int K() { return 2; } virtual ~P2() {} };
struct K : P2 { K(int) {} int k() { return 3; } };
void run()
{
    J j; P1* p = &j; K k(1); P2* q = &k;
    std::printf("s3 %d %d %d\n", p->J(), q->K(), k.k());
}
}

namespace s4 {   // (4) a pointer's own top-level const does not take part
struct B { virtual int k(int* const) { return 1; } virtual int m(int*) { return 2; } virtual ~B() {} };
struct D : B { int k(int*) { return 3; } int m(int* const) { return 4; } };
int g(int* const p);
int g(int* p) { return *p + 5; }
void run()
{
    int x = 1; D d; B* b = &d;
    std::printf("s4 %d %d %d\n", b->k(&x), b->m(&x), g(&x));
}
}

namespace t1 {   // out-of-line definitions of a class template's members with const T, const T*, T* const
template <class T> struct A {
    int f(const T x);
    int g(const T* p);
    int h(T* const p);
    int k(T x);
    virtual int v(const T x) { return (int)x + 100; }
    virtual ~A() {}
};
template <class T> int A<T>::f(const T x) { return (int)x + 1; }
template <class T> int A<T>::g(const T* p) { return (int)*p + 2; }
template <class T> int A<T>::h(T* const p) { return (int)*p + 3; }
template <class T> int A<T>::k(T x) { return (int)x + 4; }
template <class T> struct B : A<T> { int v(T x) { return (int)x + 200; } };
void run()
{
    A<int> a; int i = 5; B<int> b; A<int>* p = &b;
    std::printf("t1 %d %d %d %d %d %d\n", a.f(1), a.g(&i), a.h(&i), a.k(1), a.v(1), p->v(1));
}
}

namespace t2 {   // a declaration with const and the definition without; the other way round
struct CA { int a; CA() : a(6) {} };
int f(const CA x);
int f(CA x) { return x.a + 10; }
int g(CA x);
int g(const CA x) { return x.a + 20; }
enum E { e1 = 7 };
int h(const E x);
int h(E x) { return x + 30; }
struct S { int m(const CA x); int n(volatile int x); };
int S::m(CA x) { return x.a + 40; }
int S::n(int x) { return x + 50; }
void run()
{
    CA a; S s;
    std::printf("t2 %d %d %d %d %d\n", f(a), g(a), h(e1), s.m(a), s.n(1));
}
}

namespace t3 {   // volatile parameters of class type; overrides with a const or volatile parameter
struct CA { int a; CA() : a(1) {} }; struct CB { int b; CB() : b(2) {} };
struct B { virtual int f(volatile CA) { return 1; } virtual int f(const CB) { return 2; } virtual int g(int) { return 3; } virtual ~B() {} };
struct D : B { int f(CA) { return 4; } int f(CB) { return 5; } int g(const int) { return 6; } };
void run()
{
    D d; B* b = &d; CA a; CB c;
    std::printf("t3 %d %d %d\n", b->f(a), b->f(c), b->g(1));
}
}

namespace t4 {   // conversion functions to cv-qualified and other types: overrides only of the same type
struct B { virtual operator const char*() { return "B1"; } virtual operator char*() { static char s[] = "B2"; return s; } virtual operator long() { return 7; } virtual ~B() {} };
typedef const char* CP;
struct D : B { operator CP() { return "D1"; } operator int() { return 8; } };
void run()
{
    D d; B& b = d;
    const char* x = b; char* y = b; long z = b; int w = d;
    std::printf("t4 %s %s %ld %d\n", x, y, z, w);
}
}

namespace t5 {   // a class template's constructor and a base's function of the template's name
struct P { virtual int W() { return 1; } virtual ~P() {} };
template <class T> struct W : P { W() {} T t; };
void run()
{
    W<int> w; P* p = &w;
    std::printf("t5 %d\n", p->W());
}
}

namespace t6 {   // pointers to functions and arrays as parameters, with a top-level const
struct B { virtual int f(int (* const fp)(int)) { return fp(1); } virtual int g(int a[3]) { return a[0]; } virtual ~B() {} };
int twice(int x) { return 2 * x; }
struct D : B { int f(int (*fp)(int)) { return fp(10); } int g(int* const a) { return a[1]; } };
void run()
{
    D d; B* b = &d; int arr[3] = { 4, 5, 6 };
    std::printf("t6 %d %d\n", b->f(twice), b->g(arr));
}
}

int main()
{
    s1::run(); s2::run(); s3::run(); s4::run();
    t1::run(); t2::run(); t3::run(); t4::run(); t5::run(); t6::run();
    return 0;
}
