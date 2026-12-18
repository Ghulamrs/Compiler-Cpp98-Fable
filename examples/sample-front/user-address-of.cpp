// Row G174: a user-declared unary operator& of a complete class, a member or a non-member, is called for &x (5.3.1/4,
// 13.3.1.2, 13.5.1): its result is the expression's value, whatever its type, bound to a const reference, passed on;
// it was ignored and the address taken. A class without one, or with a binary operator& only, takes the built-in &,
// and so does &C::m, which names a member; a base's operator& is inherited; inside a template the operator of the
// argument's class is called; one found by argument-dependent lookup in a class's namespace is called too.
#include <cstdio>
struct U { int a; int* operator&() { return &a; } };
struct W { int a; int operator&() const { return a + 1; } };
struct X { int a; };
static long operator&(X& x) { return x.a + 2L; }
struct Y { int a; Y* self() { return this; } };
struct M { int f(int) { return 3; } int g; };
struct BinAnd { int v; int operator&(int k) const { return v & k; } };
struct Base { int b; Base* operator&() { std::printf("Base& "); return this; } };
struct Der : Base { int d; };
template <class T> const void* addr(T& t) { return &t; }
template <class T> struct Holder { T t; const void* where() { return &t; } };
namespace ns { struct Z { int z; }; Z* operator&(Z& z) { std::printf("ns::& "); return reinterpret_cast<Z*>(&z.z); } }
static void takep(int* const& p) { std::printf("p%d ", *p); }
static void take(const int& x) { std::printf("t%d ", x); }
int main()
{
    U u; u.a = 3; W w; w.a = 4; X x; x.a = 5; Y y; y.a = 6; BinAnd ba; ba.v = 6; Der der; der.b = 1;
    { int* p = &u; *p = 10; std::printf("%d z1\n", u.a); }
    { int i = &w; long l = &x; std::printf("%d %ld z2\n", i, l); }
    { int* const& p = &u; const int* const& q = &u; *p = 11; std::printf("%d %d z3\n", u.a, p == q); }
    { const int& r = &w; const long& l = &x; const double& d = &w; std::printf("%d %ld %g z4\n", r, l, d); }
    takep(&u); take(&w); take(*&u); std::printf("z5\n");
    { Y* py = &y; std::printf("%d z6\n", py == y.self()); }
    { int (M::*pf)(int) = &M::f; int M::* pg = &M::g; M m; m.g = 8; std::printf("%d %d z7\n", (m.*pf)(1), m.*pg); }
    { BinAnd* pb = &ba; std::printf("%d %d z8\n", pb->v, ba & 3); }
    { Base* pb = &der; std::printf("%d z9\n", pb->b); }
    { std::printf("%d %d z10\n", addr(u) == static_cast<const void*>(&u.a), addr(y) == static_cast<const void*>(y.self())); }
    { Holder<U> h; std::printf("%d z11\n", h.where() == static_cast<const void*>(&h.t.a)); }
    { ns::Z z; z.z = 1; ns::Z* pz = &z; std::printf("%d z12\n", pz->z); }
    { const W cw = w; std::printf("%d z13\n", &cw); }
    return 0;
}
