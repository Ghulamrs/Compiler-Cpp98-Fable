// comma-ref-temp.cpp - a reference bound to a comma expression keeps the temporary its right operand is (row G124;
// 12.2/5, 5.18: the comma's value is its right operand). "const S& r = (f(), static_cast<const S&>(x));" with
// "X::operator S()" destroyed the S at the end of the full-expression, "(f(), c ? S(1) : S(2))" kept one arm's
// temporary only, and "(f(), W(6).in)" bound a member of a destroyed W: the search for the bound temporary did not
// look through the comma. cl's build copies a class prvalue on the right of a comma into the bound temporary (row
// G103), so the classes here have destructors that mark the object and print nothing: a reference to a destroyed
// object reads -777.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a casts through a conversion function; b class prvalues, a conditional, nested commas; c members of
// class prvalues; d a reference member's mem-initialiser; e a class with virtual functions.
// Strict C++98.
#include <cstdio>
static int calls = 0;
static int f() { return ++calls; }
static int clobber(int a) { int z[24]; for (int i = 0; i < 24; ++i) z[i] = a + i; return z[5] + z[20]; }
struct S { int v; S(int x) : v(x) {} S(const S& o) : v(o.v) {} ~S() { v = -777; } };
struct X { int k; operator S() const { return S(k); } };
struct W { S in; int n; W(int x) : in(x), n(x + 1) {} ~W() { n = -777; } };
static S mk(int x) { return S(x); }
struct H { const S& r; int k; H(int x) : r((f(), mk(x))), k(clobber(x)) { std::printf("%d %d ", r.v, k); } };
struct VB { int n; VB(int x) : n(x) {} VB(const VB& o) : n(o.n) {} virtual ~VB() { n = -777; } virtual int get() const { return n; } };
struct VD : VB { VD(int x) : VB(x) {} VD(const VD& o) : VB(o) {} int get() const { return n * 2; } };
int main() {
    X x = { 5 }; bool t = true, u = false;
    // a
    { const S& r = (f(), static_cast<const S&>(x)); int c = clobber(1); std::printf("%d %d a1\n", r.v, c); }
    { const S& r = (f(), (const S&)x); int c = clobber(2); std::printf("%d %d a2\n", r.v, c); }
    // b
    { const S& r = (f(), S(4)); int c = clobber(3); std::printf("%d %d b1\n", r.v, c); }
    { const S& r = (f(), t ? S(1) : S(2)); const S& q = (f(), u ? S(1) : S(2)); int c = clobber(4); std::printf("%d %d %d b2\n", r.v, q.v, c); }
    { const S& r = (f(), f(), mk(3)); int c = clobber(5); std::printf("%d %d b3\n", r.v, c); }
    { const S& r = t ? (f(), S(5)) : (f(), S(6)); const S& q = ((f(), mk(7))); int c = clobber(6); std::printf("%d %d %d b4\n", r.v, q.v, c); }
    // c
    { const S& r = (f(), W(6).in); int c = clobber(7); std::printf("%d %d c1\n", r.v, c); }
    { const int& k = (f(), W(7).n); int c = clobber(8); std::printf("%d %d c2\n", k, c); }
    // d
    { H h(8); std::printf("d1\n"); }
    // e
    { const VB& r = (f(), VD(9)); int c = clobber(9); std::printf("%d %d e1\n", r.get(), c); }
    std::printf("calls %d\n", calls);
    return 0;
}
