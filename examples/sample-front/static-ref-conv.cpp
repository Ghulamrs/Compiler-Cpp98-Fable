// static-ref-conv.cpp - a reference or an object of namespace scope initialised through a conversion function that
// returns a class by value (row G121; 8.5.3/5: the function's result is the temporary the reference is bound to,
// 12.2/5: it lives as long as the reference). "const R& r = xx;" with "X::operator R() const" never called the
// function and read a zeroed R: sema took the initialiser of a reference to a class for a constructor call of the
// class, and the node that calls the conversion function was lost; "R g = xx;" passed xx's own bytes to R's copy
// constructor for the same reason. The result is built in the reference's static temporary now.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a namespace-scope references (a conversion function, a conversion function template, a scalar);
// b namespace-scope objects, copy- and direct-initialised; c a static local reference and a static local object;
// d static data members; e a class with virtual functions.
// Strict C++98.
#include <cstdio>
struct R { int v; R(int x) : v(x) { std::printf("R(%d) ", v); } R(const R& o) : v(o.v + 100) { std::printf("Rc(%d) ", v); } ~R() { std::printf("~R(%d) ", v); } };
struct X { int k; operator R() const { std::printf("X->R "); return R(k); } };
struct T { int k; template <class U> operator U() const { std::printf("T->U "); return U(k); } };
struct VB { int n; VB(int x) : n(x) {} virtual ~VB() {} virtual int get() const { return n; } };
struct VD : VB { VD(int x) : VB(x) {} int get() const { return n * 2; } };
struct XV { int k; operator VD() const { return VD(k); } };
X xx = { 6 }; T tt = { 8 }; XV xv = { 9 };
// a
const R& a1 = xx;
const R& a2 = tt;
const int& a3 = tt;
// b
R b1 = xx;
R b2(xx);
// d
struct C { static const R& r; static R obj; };
const R& C::r = xx;
R C::obj = xx;
// e
const VD& e1 = xv;
VD e2 = xv;
// c
static int f(int k) { X x = { k }; static const R& s = x; return s.v; }
static int g(int k) { X x = { k }; static R s = x; return s.v; }
int main() {
    std::printf("\nmain %d %d %d a\n", a1.v, a2.v, a3);
    std::printf("%d %d b\n", b1.v, b2.v);
    std::printf("%d ", f(20)); std::printf("%d c1\n", f(30));
    std::printf("%d ", g(40)); std::printf("%d c2\n", g(50));
    std::printf("%d %d d\n", C::r.v, C::obj.v);
    std::printf("%d %d e\n", e1.get(), e2.get());
    return 0;
}
