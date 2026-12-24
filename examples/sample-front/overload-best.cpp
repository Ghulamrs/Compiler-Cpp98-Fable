// Row G188: overload resolution with candidates that are each better in some argument: where one candidate is better
// than every other in no argument worse (13.3.3/1, /2), it is called; the calls where none is are refused
// (ambiguous-call-refused.cpp). Operators of enumerations, ordinary functions, constructors, member functions, a
// function call operator, pointers to bases, function templates ordered by their conversions.
#include <cstdio>
enum E { None = 0, A = 1, B = 2 };
int operator/(E a, int b) { return 1; }
int operator/(int a, E b) { return 2; }
int g2(E a, int b) { return 1; }
int g2(int a, E b) { return 2; }
int h(int a, long b) { return 1; }
int h(long a, int b) { return 2; }
int h(long a, long b) { return 3; }
struct S { int w; S(int, long) : w(1) {} S(long, int) : w(2) {} int m(int, double) { return 1; } int m(double, int) { return 2; } int m(double, double) { return 3; } };
struct D1 {}; struct D2 : D1 {}; struct D3 : D2 {};
int k(D1*, D3*) { return 1; }
int k(D2*, D2*) { return 2; }
int k(D3*, D2*) { return 3; }
template <class T> int t(T, int) { return 1; }
template <class T> int t(int, T) { return 2; }
int u(char, int) { return 1; }
int u(int, char) { return 2; }
int u(int, int, int = 0) { return 3; }
struct V { int operator()(int, long) { return 1; } int operator()(long, int) { return 2; } int operator()(long, long) { return 3; } };
int main()
{
    E e = A;
    std::printf("op %d %d\n", e / 2, 2 / e);
    std::printf("g2 %d %d\n", g2(e, 1), g2(1, e));
    std::printf("h %d %d %d\n", h(1, 1L), h(1L, 1), h(1L, 1L));
    S s1(1, 2L), s2(2L, 1);
    S* p = new S(1L, 2);
    std::printf("S %d %d %d\n", s1.w, s2.w, p->w);
    delete p;
    std::printf("m %d %d %d\n", s1.m(1, 1.0), s1.m(1.0, 1), s1.m(1.0, 1.0));
    D2 d2; D3 d3;
    std::printf("k %d %d\n", k(&d2, &d2), k(&d3, &d2));
    std::printf("t %d %d\n", t(1, 1L), t(1L, 1));
    std::printf("u %d %d %d\n", u('a', 1), u(1, 'a'), u(1, 1));
    V v;
    std::printf("v %d %d %d\n", v(1, 1L), v(1L, 1), v(1L, 1L));
    return 0;
}
