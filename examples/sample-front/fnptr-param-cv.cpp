// fnptr-param-cv.cpp - a function type inside a type has no top-level cv on its parameters (row G60; 8.3.5/3):
// "int (*fp)(const int)" and "int (*fp)(int)" are one type, and so are "int (*)(int* const)" and "int (*)(int*)".
// They were two (TypeTable::function interned the parameters as written), so D::f(int (*)(int)) did not override
// B::f(int (*)(const int)) (cl: ?f@D@@UEAAHP6AHH@Z@Z in the slot), b->f(one) with int one(int) was S107, and a
// declaration and a definition with the other spelling were two functions. The names stay cl's: a parameter of
// such a type is decorated with the cv it was written with (P6AHQEAH@Z for "int (*)(int* const)"), a template
// argument with none (W<int (*)(int* const)> is ?$W@P6AHPEAH@Z, one class with W<int (*)(int*)>).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, every
// vftable of the -O0 listing with the tables of cl's listing, and the decorated names of the listing with cl's.
// The groups: redeclarations with the other spelling (pointers, references, member pointers, two parameters with
// a back-reference, nested function types, typedefs of function types); overrides; variables and a function
// returning such a pointer; a class template's argument and function templates deduced from such types; functions
// declared with a typedef of a function type; a non-template function preferred to a template's specialisation.
// Strict C++98.
#include <cstdio>
int one(int x) { return x; }
int pone(int* p) { return p ? *p : 7; }
int cpone(const int* p) { return p ? *p : 8; }
int vone(volatile int x) { return x + 1; }
struct S { int k; S() : k(3) {} int m(const int a) { return a + k; } int mp(int* const p) { return *p + k; } };
// redeclarations with the other spelling: one function
int f1(int (*fp)(const int));
int f1(int (*fp)(int)) { return fp(10); }
int f2(int (*fp)(int* const));
int f2(int (*fp)(int*)) { int v = 11; return fp(&v); }
int f3(int (&fr)(const volatile int));
int f3(int (&fr)(int)) { return fr(12); }
int f4(int (S::*pm)(const int), S& s) { return (s.*pm)(13); }
int f5(int (S::*pm)(int* const), S& s) { int v = 14; return (s.*pm)(&v); }
int f6(int (*fp)(int* const), int (*fq)(int*)) { int v = 15; return fp(&v) + fq(&v); }
int f7(int (*fp)(int (*)(const int))) { return fp(one); }
int f8(int (*fp)(const int* const)) { int v = 16; return fp(&v); }
typedef int FT(const int);
typedef int PT(int* const);
int f9(FT* p, PT* q) { int v = 17; return p(1) + q(&v); }
int takesFp(int (*g)(int)) { return g(20); }
// overrides with the other spelling
struct B { virtual int f(int (*fp)(const int)) { return fp(20) + 1000; } virtual int g(int (*fp)(int* const)) { int v = 21; return fp(&v) + 1000; } virtual int h(int (S::*pm)(const int), S& s) { return 1000; } virtual ~B() {} };
struct D : B { int f(int (*fp)(int)) { return fp(30); } int g(int (*fp)(int*)) { int v = 31; return fp(&v); } int h(int (S::*pm)(int), S& s) { return (s.*pm)(32); } };
// variables of such types
int (*gv1)(const int) = one;
int (*gv2)(int* const) = pone;
int (*ret1(int))(int* const) { return pone; }
template<class T> struct W { static int w() { static int n = 0; return ++n; } };
template<class T> int deduce(int (*fp)(const T)) { return fp(40); }
template<class T> int deduce2(int (*fp)(T* const)) { return fp(0); }
// a function declared with a typedef of a function type keeps its parameters' cv in its name (?a1@@YAHQEAH@Z)
typedef int FN(int* const);
FN a1;
int a1(int* p) { return p ? *p + 70 : 70; }
struct T { static FN s; FN m; };
int T::s(int* const p) { return p ? 71 : 0; }
int T::m(int* p) { return p ? 72 : 0; }
// a non-template function is preferred to a template's specialisation for an address (13.4/4)
template<class T> int tu(T) { return 100; }
int tu(int* const) { return 1; }
int main() {
    S s;
    std::printf("1 %d %d %d\n", f1(one), f2(pone), f3(one));
    std::printf("2 %d %d %d\n", f4(&S::m, s), f5(&S::mp, s), f6(pone, pone));
    std::printf("3 %d %d %d\n", f7(takesFp), f8(cpone), f9(one, pone));
    D d; B* b = &d;
    std::printf("4 %d %d %d\n", b->f(one), b->g(pone), b->h(&S::m, s));
    std::printf("5 %d %d %d\n", gv1(50), gv2(0), ret1(0)(0));
    std::printf("6 %d %d %d\n", W<int(*)(int* const)>::w(), W<int(*)(int*)>::w(), W<int(const int)>::w() + W<int(int)>::w());
    std::printf("7 %d %d\n", deduce(one), deduce2(pone));
    int (*l1)(const int) = one; int (*l2)(int) = l1;
    std::printf("8 %d %d %d\n", l2(60), vone(61), l1 == l2);
    T t; int v = 9; int (*u)(int* const) = tu; int (*u2)(int*) = &tu;
    std::printf("9 %d %d %d %d %d\n", a1(&v), T::s(&v), t.m(&v), u(0), u2(0));
    return 0;
}
