// Row G83 (its built-in operator part; stage 3 of the design of rows G166 and G167): a class operand converted by a
// conversion function takes part in the built-in unary + - ~ *, in prefix and postfix ++ and -- through a conversion
// function that returns a reference, in compound assignments to a non-class left operand, in [] through a conversion
// to a pointer or a class index, and in ->* through a conversion to a pointer to a class (13.6/3-13, /18-22, 13.3.1.2);
// these were refused (S109 "no operator", "cannot index"). A user-declared operator that binds better still wins.
// Unary + takes a pointer (5.3.1/6), and a volatile reference result keeps its volatile (13.6/3).
#include <cstdio>
struct D { int v; D(int x) : v(x) {} operator int&() { std::printf("D::int& "); return v; } };
struct C { int v; C(int x) : v(x) {} operator int() const { std::printf("C::int "); return v; } };
struct F { float f; F(float x) : f(x) {} operator float&() { return f; } };
struct U { int v; U(int x) : v(x) {} operator int() const { return v; } };
int operator-(const U& u) { std::printf("-(const U&) "); return 100 - u.v; }
struct A { int a[4]; A() { for (int i = 0; i < 4; ++i) a[i] = 10 * (i + 1); } operator int*() { return a; } };
struct Idx { int i; Idx(int x) : i(x) {} operator int() const { std::printf("Idx "); return i; } };
struct S { int m; int n; int get() const { return m + n; } };
struct SP { S* p; SP(S* q) : p(q) {} operator S*() const { std::printf("SP::S* "); return p; } };
typedef int S::* IntMember;
struct PM { IntMember pm; PM(IntMember q) : pm(q) {} operator IntMember() const { return pm; } };
struct PP { int* p; PP(int* q) : p(q) {} operator int*&() { return p; } };
struct VolR { volatile int v; VolR(int x) : v(x) {} operator volatile int&() { return v; } };
// a pair of conversion functions, the non-const one better for the object, and what follows it an exact match before an
// added const (13.3.3.2/3), the nearer base before the farther one (13.3.3.2/4)
struct CP { int a[3]; operator int*() { return a; } operator const int*() const { return a; } };
struct Far { int f; }; struct Near : Far { int n; }; struct Leaf : Near { int l; };
struct PL { Leaf* p; operator Leaf*() const { return p; } };
static int which(int*) { return 1; }
static int which(const int*) { return 2; }
static int base(const Far*) { return 1; }
static int base(const Near*) { return 2; }
static int cvv(const void*) { return 1; }
static int cvv(const volatile void*) { return 2; }

int main()
{
    D d(5); C c(7); F fl(1.5f); U u(3);
    int r = ++d; std::printf("a1 %d %d\n", r, d.v);
    r = d++; std::printf("a2 %d %d\n", r, d.v);
    r = --d; std::printf("a3 %d %d\n", r, d.v);
    r = d--; std::printf("a4 %d %d\n", r, d.v);
    std::printf("a5 %d %d %d\n", -c, +c, ~c);
    std::printf("a6 %d\n", -u);
    std::printf("a7 %.1f %.1f\n", fl.f, -fl);
    int x = 10;
    x += c; std::printf("b1 %d\n", x);
    x -= d; std::printf("b2 %d\n", x);
    x *= c; std::printf("b3 %d\n", x);
    x %= c; std::printf("b4 %d\n", x);
    x <<= c; std::printf("b5 %d\n", x);
    double g = 1.0; g /= c; std::printf("b6 %.3f\n", g);
    A a;
    a[2] = 5; std::printf("c1 %d %d %d %d\n", a[1], 2[a], *a, *(a + 3));
    int arr[4] = { 1, 2, 3, 4 }; Idx i(2);
    std::printf("c2 %d %d\n", arr[i], i[arr]);
    int* p = arr; p += i; std::printf("c3 %d\n", *p);
    S s; s.m = 1; s.n = 2; SP sp(&s); int S::* pm = &S::n; PM pmc(&S::m);
    sp->*pm = 20; std::printf("d1 %d\n", s.n);
    std::printf("d2 %d\n", sp->*pmc);
    int (S::*pf)() const = &S::get;
    std::printf("d3 %d\n", (sp->*pf)());
    PP pp(arr); ++pp; std::printf("e1 %d\n", *pp.p);
    pp++; std::printf("e2 %d %d\n", *pp, pp[-2]);
    VolR vr(3); ++vr; vr++; std::printf("e3 %d\n", static_cast<int>(vr.v));
    int* q = +pp; int* q2 = +arr; std::printf("e4 %d %d\n", *q, *q2);
    CP cp; cp.a[0] = 5; cp.a[1] = 6; cp.a[2] = 7; const CP ccp = cp;
    cp[1] += 10; ++cp[0]; std::printf("f1 %d %d %d %d %d\n", cp[1], *cp, *(cp + 2), 2[cp], ccp[1]);
    std::printf("f2 %d %d %d %d\n", which(cp), which(ccp), cp == cp.a, static_cast<int>(cp + 2 - cp));
    Leaf leaf; PL pl; pl.p = &leaf; std::printf("f3 %d %d\n", base(pl), cvv(pl));
    return 0;
}
