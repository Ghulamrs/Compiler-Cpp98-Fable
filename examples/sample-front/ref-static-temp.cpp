// ref-static-temp.cpp - a temporary bound to a reference of namespace scope, a static data member reference or a
// static local reference lives as long as the reference (row G112; 12.2/5): "const R& r = R(1);" destroyed the R
// at the end of the unit's initialiser, before main, and main read a dead object.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a namespace-scope references bound to a constructor's temporary, a function's result and a derived
// class's temporary (polymorphic, destroyed as the derived class), in a namespace too, among other globals (their
// destruction after main in reverse order of construction); b a static data member reference, a class template's
// static data member reference, a static local reference built on the first call only; c the result of an
// overloaded operator, member and not, and of a call through a function pointer, built in the reference's storage.
// Strict C++98.
#include <cstdio>
int tr(const char* w, int v) { std::printf("%s ", w); return v; }
struct R {
    int v;
    R(int x) : v(x) { std::printf("R%d ", v); }
    R(const R& o) : v(o.v + 100) { std::printf("Rc%d ", v); }
    virtual ~R() { std::printf("~R%d ", v); }
    virtual int g() const { return v; }
};
struct D : R { D(int x) : R(x) {} ~D() { std::printf("~D "); } int g() const { return v + 1000; } R operator-() const { return R(-v); } };
R operator+(const R& a, const R& b) { return R(a.v + b.v); }
R make(int k) { return R(k); }
R g0(tr("g0", 10));
const R& r1 = R(1);
const R& r2 = make(tr("make", 2));
const R& r3 = D(3);
namespace N { const R& nr = R(tr("nr", 4)); }
R g1(tr("g1", 11));
struct S { static const R& sr; };
const R& S::sr = R(5);
template<class T> struct TS { static const R& tr; };
template<class T> const R& TS<T>::tr = R(sizeof(T));
int f(int k) { static const R& s = R(k); return s.v; }
R (*fp)(int) = make;
const R& c1 = R(40) + R(2);
const R& c2 = -D(43);
const R& c3 = fp(44);
int main() {
    std::printf("\nmain\n");
    // a
    std::printf("a1 %d %d %d %d\n", r1.v, r2.v, r3.g(), N::nr.v);
    std::printf("a2 %d %d\n", g0.v, g1.v);
    // b
    std::printf("b1 %d %d\n", S::sr.v, TS<double>::tr.v);
    std::printf("b2 %d\n", f(20));
    std::printf("b3 %d\n", f(30));
    // c
    std::printf("c1 %d %d %d\n", c1.v, c2.v, c3.v);
    return 0;
}
