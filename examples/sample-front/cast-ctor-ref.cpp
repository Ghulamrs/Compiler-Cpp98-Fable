// cast-ctor-ref.cpp - a cast of a class object to a const reference through a converting constructor (row G147;
// 5.2.9/2: static_cast<T>(e) is the initialisation "T t(e);" of a temporary, for a reference 8.5.3/5: a const
// reference to a class the operand converts to by a constructor refers to a temporary that constructor builds).
// "static_cast<const SU&>(u)" with "SU(const U&)" read u's own bytes as an SU: the cast of a class object to a
// reference took a conversion function or reinterpreted the object.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a the cast as a value, an argument and a bound reference (the temporary lives as long as a local
// reference); b the C-style and the functional notation, a derived operand, a class with virtual functions;
// c what stays as it was: a derived-to-base cast, a conversion function, a cast down; d templates; e an operand
// that is no class (an int, a literal, a string literal, a double).
// Strict C++98.
#include <cstdio>
struct U { int u; U() : u(43) {} };
struct SU { int v; SU(const U& x) : v(x.u) { std::printf("SU(U) "); } SU(const SU& o) : v(o.v + 100) { std::printf("SU(SU) "); } ~SU() { std::printf("~SU%d ", v); v = -1; } };
struct DU : U { DU() { u = 44; } };
struct W { int w; W(const U& x) : w(x.u * 2) {} virtual ~W() {} virtual int get() const { return w; } };
struct W2 : W { W2(const U& x) : W(x) {} int get() const { return w + 1; } };
struct B { int b; B() : b(1) {} };
struct D : B { int d; D() : d(2) {} };
struct T { int t; T() : t(42) {} operator SU() const { std::printf("T->SU "); U x; x.u = t; return SU(x); } };
struct S { int v; S(int x) : v(x) { std::printf("S(int) "); } S(const char* p) : v(p[0]) { std::printf("S(str) "); } ~S() { std::printf("~S%d ", v); } };
static int take(const SU& s) { return s.v; }
static int takeS(const S& s) { return s.v; }
template <class To, class From> int viaCast(const From& f) { return static_cast<const To&>(f).v; }
int main() {
    U u; DU du;
    // a
    std::printf("%d a1\n", static_cast<const SU&>(u).v);
    std::printf("%d a2\n", take(static_cast<const SU&>(u)));
    { const SU& r = static_cast<const SU&>(u); std::printf("in %d ", r.v); } std::printf("a3\n");
    { int k = static_cast<const SU&>(u).v + static_cast<const SU&>(du).v; std::printf("%d a4\n", k); }
    // b
    std::printf("%d b1\n", ((const SU&)u).v);
    std::printf("%d b2\n", static_cast<const SU&>(du).v);
    std::printf("%d %d b3\n", static_cast<const W&>(u).get(), static_cast<const W2&>(u).get());
    { const W& r = static_cast<const W2&>(u); std::printf("%d b4\n", r.get()); }
    // c
    D d; T t;
    std::printf("%d %d c1\n", static_cast<const B&>(d).b, &static_cast<const B&>(d) == &d);
    B& br = d;
    std::printf("%d c2\n", static_cast<const D&>(br).d);
    std::printf("%d c3\n", static_cast<const SU&>(t).v);
    // d
    std::printf("%d d1\n", viaCast<SU, U>(u));
    std::printf("%d d2\n", viaCast<SU, DU>(du));
    // e
    int i = 5; double dd = 2.5;
    std::printf("%d e1\n", static_cast<const S&>(i).v);
    std::printf("%d e2\n", static_cast<const S&>(7).v);
    std::printf("%d e3\n", ((const S&)i).v);
    std::printf("%d e4\n", static_cast<const S&>("abc").v);
    std::printf("%d e5\n", takeS(static_cast<const S&>(dd)));
    { const S& r = static_cast<const S&>(i); std::printf("in %d ", r.v); } std::printf("e6\n");
    return 0;
}
