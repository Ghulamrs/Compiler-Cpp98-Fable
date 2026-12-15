// comma-ref.cpp - a comma expression bound to a reference or used as an lvalue evaluates its left operand once (row
// G103; 5.18): "const S& r = (std::printf("c3 "), static_cast<S>(x));" printed c3 twice, its right operand being a
// class prvalue that is no lvalue; a scalar prvalue on the right ("const int& k = (f(), 5);") alike.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// cl copies a class prvalue on the right into the temporary it binds (8.5.3/5 and 12.8/15 permit either), so the
// classes of groups a and d have no copy constructor or destructor of their own.
// The groups: a references bound to a comma whose right operand is a class prvalue: a cast through a conversion
// function, a constructor's temporary, a function's result; b references to scalars: a prvalue, a converted lvalue,
// an lvalue; c a comma as an lvalue: assigned to, incremented, a member of its class result, its address; d a
// polymorphic temporary.
// Strict C++98.
#include <cstdio>
static int calls = 0;
int f(const char* w) { std::printf("%s ", w); return ++calls; }
struct S {
    int m;
    S(int v) : m(v) { std::printf("S(%d) ", v); }
    S(const S& o) : m(o.m + 100) { std::printf("Scopy "); }
    ~S() { std::printf("~S(%d) ", m); }
};
struct T { int m; T(int v) : m(v) { std::printf("T(%d) ", v); } };
struct X { int v; X(int a) : v(a) {} operator T() const { std::printf("X->T "); return T(v); } };
S make(int v) { return S(v); }
T makeT(int v) { return T(v); }
struct P { int k; P(int v) : k(v) {} virtual int g() const { return k; } };
struct Q : P { Q(int v) : P(v) {} int g() const { return k + 1000; } };
int main() {
    X x(3);
    // a
    { const T& r = (f("a1"), static_cast<T>(x)); std::printf("a1 %d\n", r.m); }
    { const T& r = (f("a2"), (T)x); std::printf("a2 %d\n", r.m); }
    { const T& r = (f("a3"), T(1)); std::printf("a3 %d\n", r.m); }
    { const T& r = (f("a4"), makeT(2)); std::printf("a4 %d\n", r.m); }
    // b
    int i = 7;
    const int& k1 = (f("b1"), 5); std::printf("b1 %d\n", k1);
    const double& k2 = (f("b2"), i); std::printf("b2 %.1f\n", k2);
    int& k3 = (f("b3"), i); k3 = 8; std::printf("b3 %d\n", i);
    const long& k4 = (f("b4"), i + 1); std::printf("b4 %ld\n", k4);
    // c
    int j = 1;
    (f("c1"), j) = 4; std::printf("c1 %d\n", j);
    ++(f("c2"), j); std::printf("c2 %d\n", j);
    std::printf("c3 %d\n", (f("c3"), make(9)).m);
    std::printf("\n");
    int* pj = &(f("c4"), j); std::printf("c4 %d\n", *pj);
    // d
    { const P& r = (f("d1"), Q(6)); std::printf("d1 %d\n", r.g()); }
    std::printf("end %d\n", calls);
    return 0;
}
