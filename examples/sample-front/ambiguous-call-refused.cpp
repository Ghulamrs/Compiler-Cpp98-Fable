// ambiguous-call-refused.cpp - calls with no best viable function (13.3.3/2, row G188); test 17 expects one error S106
// on each line from 26 on, as cl refuses them (C2666, C2668). Each pair of candidates is better in one argument and
// worse in another, or a third candidate decides nothing: an operator of enumerations, ordinary functions, a
// constructor in a declaration and in a new-expression, a member function, a function call operator, pointers to
// bases, function templates whose specialisations the partial ordering does not order. These were accepted and
// called the first candidate declared.
enum E { None = 0, A = 1, B = 2 };
int operator/(E a, int b) { return 1; }
int operator/(int a, E b) { return 2; }
int g2(E a, int b) { return 1; }
int g2(int a, E b) { return 2; }
int h(int a, long b) { return 1; }
int h(long a, int b) { return 2; }
int h(long a, long b) { return 3; }
struct S { S(int, long) {} S(long, int) {} int m(int, double) { return 1; } int m(double, int) { return 2; } };
struct D1 {}; struct D2 : D1 {}; struct D3 : D2 {};
int k(D1*, D3*) { return 1; }
int k(D2*, D2*) { return 2; }
template <class T> int t(T, int) { return 1; }
template <class T> int t(int, T) { return 2; }
int u(char, int) { return 1; }
int u(int, char) { return 2; }
int u(int, int, int = 0) { return 3; }
struct V { int operator()(int, long) { return 1; } int operator()(long, int) { return 2; } };
E e; S s0(1, 2L); D3 d; V v;
int r1 = e / e;
int r2 = g2(e, e);
int r3 = h(1, 1);
S s1(1, 1);
int r5 = s0.m(1, 1);
int r6 = k(&d, &d);
int r7 = t(1, 1);
int r8 = u('a', 'b');
int r9 = v(1, 1);
S* p10 = new S(1, 1);
