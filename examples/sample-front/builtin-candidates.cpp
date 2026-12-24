// Row G167: the built-in candidates of 13.6 take part in the overload resolution of an operator beside the member
// and non-member ones (13.3.1.2/3): a user-declared operator reached through worse conversions loses to the built-in
// operator, which then applies to the operands converted by their conversion functions; && and || chosen as built-in
// operators short-circuit; the conversion of every class operand to long the built-in operators took before is gone
// (a class operand reaches what its conversion functions return: double, bool, a pointer). Enumerations: a built-in
// comparison beats an operator template, a user-declared operator with the enumeration's parameter beats the built-in.
#include <cstdio>
struct L { int v; L(int x) : v(x) {} };
int operator||(const L&, int) { std::printf("L||int "); return 5; }
int operator+(const L&, int) { std::printf("L+int "); return 50; }
bool operator==(const L&, const L&) { std::printf("L==L "); return true; }
struct B { int v; B(int x) : v(x) {} operator bool() const { std::printf("B%d::bool ", v); return v != 0; } };
struct I { int v; I(int x) : v(x) {} operator int() const { std::printf("I%d::int ", v); return v; } };
struct X { double d; X(double x) : d(x) {} operator double() const { return d; } };
struct F { operator float() const { return 2.5f; } };
struct Lo { operator long() const { return 7; } };
struct Pt { int* p; Pt(int* q) : p(q) {} operator int*() const { return p; } };
struct Cp { const int* p; Cp(const int* q) : p(q) {} operator const int*() const { return p; } };
struct Vp { int v; Vp(int x) : v(x) {} operator const void*() const { std::printf("Vp%d::ptr ", v); return v ? this : 0; } };
struct M { int v; M(int x) : v(x) {} bool operator&&(bool b) const { std::printf("M&&bool "); return v && b; } };
B mk(int v) { std::printf("mk%d ", v); return B(v); }
enum E { E0, E1, E2 };
template <class T> bool operator!=(const T&, const T&) { std::printf("tmpl!= "); return false; }
E operator|(E a, E b) { std::printf("E|E "); return E(int(a) | int(b)); }
int main()
{
    B t(1), f(0); I i(3), i0(0); bool bb = false; int r;
    r = bb || t; std::printf("a1 %d\n", r);
    r = 1 + i; std::printf("a2 %d\n", r);
    r = i + 1; std::printf("a3 %d\n", r);
    r = 3 == i; std::printf("a4 %d\n", r);
    L l(1);
    r = l + i; std::printf("a5 %d\n", r);
    r = l || i; std::printf("a6 %d\n", r);
    r = f && t; std::printf("b1 %d\n", r);
    r = t || f; std::printf("b2 %d\n", r);
    r = mk(0) && mk(1); std::printf("b3 %d\n", r);
    r = mk(1) || mk(0); std::printf("b4 %d\n", r);
    r = i0 || t; std::printf("b5 %d\n", r);
    Vp p1(1), p0(0);
    r = p0 && i; std::printf("b6 %d\n", r);
    r = !t; std::printf("b7 %d\n", r);
    r = !p0 && !i0; std::printf("b8 %d\n", r);
    M m(1);
    r = m && t; std::printf("b9 %d\n", r);
    X x(2.5); F fl; Lo lo;
    std::printf("c1 %.2f %.2f %.2f %d\n", x + 1, x * x, 1 / x, x < 3);
    std::printf("c2 %.2f %.2f\n", fl * 2, fl + x);
    std::printf("c3 %ld %ld %ld %d\n", lo % 4, lo << 2, lo - 10, lo > 6L);
    std::printf("c4 %d %d\n", i % 2, i0 | 4);
    int arr[4] = { 10, 20, 30, 40 };
    Pt pt(arr); Cp cp(arr + 2);
    std::printf("d1 %d %d %d\n", *(pt + 1), *(2 + pt), (int)(cp - pt));
    std::printf("d2 %d %d %d %d\n", pt == arr, pt < cp, cp != pt, pt == 0);
    E e1 = E1, e2 = E2;
    std::printf("e1 %d %d %d\n", e1 != e2, e1 < e2, (int)(e1 | e2));
    std::printf("e2 %d %d\n", e1 + 1, e2 * 2);
    return 0;
}
