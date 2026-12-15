// op-result-ref.cpp - a const reference bound to the result an overloaded operator returns by value (row G126;
// 8.5.3/5, 5.2.2/10: a call is an lvalue only if its result type is a reference). "const int& r = v[2];" with
// "int operator[](int) const", "take(v[0])" with "take(const int&)" and "const int& r = (v = 8);" with
// "int operator=(int)" stopped with an access violation: operator[]'s result was taken for an address whatever its
// type, and every user-declared assignment operator's result was an lvalue.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a local references (operator[], =, +=, the comma before them); b arguments; c results of other
// types (double, a pointer, bool, an enumeration, long long); d a reference member, a function's result, a static
// and a namespace-scope reference; e a conditional of two results; f operators that return a reference or a class
// stay what they were; g a virtual operator, a class template's.
// Strict C++98.
#include <cstdio>
static int calls = 0;
static int f() { ++calls; std::printf("f%d ", calls); return calls; }
enum Col { Red = 3, Blue = 5 };
struct V {
    int a[3];
    int operator[](int i) const { std::printf("idx "); return a[i]; }
    int operator=(int x) { std::printf("asg "); a[0] = x; return x + 100; }
    int operator+=(int x) { std::printf("add "); a[0] += x; return a[0]; }
    int operator*() const { return a[1]; }
    double operator/(int d) const { return a[2] / (double)d; }
    double operator-=(double d) { a[2] -= (int)d; return a[2] + 0.5; }
    const int* operator<<=(int i) { return &a[i]; }
    bool operator|=(int m) { return (a[0] & m) != 0; }
    Col operator^=(int) { return Blue; }
    long long operator%=(int m) { return 10000000000LL + a[0] % m; }
};
struct R {
    int a[3];
    int& operator[](int i) { return a[i]; }
    R& operator=(int x) { a[0] = x; return *this; }
    R& operator+=(int x) { a[0] += x; return *this; }
};
struct C { int m; C(int m) : m(m) {} C operator=(int x) { m = x; return C(x + 1); } C operator[](int i) const { return C(m + i); } int get() const { return m; } };
static void take(const int& x) { std::printf("take%d ", x); }
static void taked(const double& x) { std::printf("take%g ", x); }
static int both(const int& x, const int& y) { return x * 100 + y; }
struct H { const int& k; const double& d; H(V& v) : k(v[1]), d(v / 4) { std::printf("H %d %g ", k, d); } };
static const int& pass(const int& x) { return x; }
struct VB { virtual ~VB() {} virtual int operator[](int i) const { return i; } virtual int operator=(int x) { return x; } };
struct VD : VB { int operator[](int i) const { return i * 10; } int operator=(int x) { return x * 10; } };
template <class T> struct Arr { T e[2]; T operator[](int i) const { return e[i]; } T operator=(T x) { e[0] = x; return e[0]; } };
V gv;
const int& gr = (gv = 3);
const int& gi = gv[0];
static int stat(V& v) { static const int& s = v[1]; return s; }
int main() {
    V v; v.a[0] = 4; v.a[1] = 5; v.a[2] = 6;
    // a
    { const int& r = v[2]; std::printf("r%d a1\n", r); }
    { const int& r = (f(), v[1]); std::printf("r%d a2\n", r); }
    { const int& r = (v = 8); std::printf("r%d a3\n", r); }
    { const int& r = (f(), v = 7); std::printf("r%d a4\n", r); }
    { const int& r = (v += 2); const int& q = v += 1; std::printf("r%d q%d a5\n", r, q); }
    { const int& r = (f(), *v); const int& r2 = *v; std::printf("r%d %d a6\n", r, r2); }
    // b
    take(v[0]); take((f(), v[0])); take(v = 9); take((f(), v = 10)); take(v += 1); std::printf("b1\n");
    std::printf("%d b2\n", both(v[1], v = 2));
    std::printf("%d b3\n", pass(v[2]) + pass(v = 1));
    // c
    { const double& d = v / 4; const double& e = (v -= 1.0); std::printf("%g %g c1\n", d, e); taked(v / 8); taked(v -= 1.0); std::printf("c2\n"); }
    { const int* const& p = (v <<= 1); std::printf("%d c3\n", *p); }
    { const bool& b = (v |= 1); const Col& c = (v ^= 0); const long long& l = (v %= 7); std::printf("%d %d %d c4\n", (int)b, (int)c, (int)(l - 10000000000LL)); }
    // d
    { H h(v); std::printf("%d %g d1\n", h.k, h.d); }
    std::printf("%d %d d2\n", stat(v), stat(v));
    std::printf("%d %d d3\n", gr, gi);
    // e
    { bool t = calls > 0; const int& r = t ? v[1] : (v = 5); const int& q = !t ? v[1] : (v = 6); std::printf("%d %d e1\n", r, q); }
    // f
    R x; x.a[0] = 1; x.a[1] = 2; x.a[2] = 3;
    { int& r = x[1]; r = 20; const int& q = x[1]; (x = 7) = 8; (x += 1) += 1; x[2] = 30; std::printf("%d %d %d %d f1\n", x.a[0], x.a[1], x.a[2], &q == &x.a[1]); }
    { C c(1); const C& r = (c = 5); const C& q = c[2]; std::printf("%d %d %d %d f2\n", r.get(), q.get(), (c = 7).get(), c[1].get()); }
    // g
    { VD vd; VB& vb = vd; const int& r = vb[3]; const int& q = (vb = 4); std::printf("%d %d g1\n", r, q); }
    { Arr<int> ai; ai.e[0] = 1; ai.e[1] = 2; const int& r = ai[1]; const int& q = (ai = 9); Arr<double> ad; ad.e[1] = 2.5; const double& d = ad[1]; const double& e = (ad = 1.5); std::printf("%d %d %g %g g2\n", r, q, d, e); }
    std::printf("end c%d\n", calls);
    return 0;
}
