// enum-operators.cpp - user-declared operators whose operands are enumerations (row G170; 13.3.1.2/1: an operand of
// class or enumeration type makes the operator a candidate for the user's operator functions, /3: without a class
// operand those non-member functions that have a parameter of the enumeration type, or a reference to it, in the
// operand's place). "e | B" beside "E operator|(E, E)", "~e", "A < B", "e + 1", "e |= C", "++e" and "e++" applied
// the built-in operator without a diagnostic: the user's functions were looked for only when an operand was a
// class; a compound assignment with a class right operand ("i += x" with "int operator+=(int&, const X&)") was
// refused. Without a viable function the built-in operator stays: "A | 2" (nothing converts to an enumeration),
// an operator declared for another enumeration, and an operator function declared after the expression.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a binary and unary operators; b compound assignments, ++ and --; c the built-in operator stays;
// d an enumeration in a namespace and in a class (argument-dependent lookup), a template; e results bound to
// references and used in overload resolution; f a class right operand; g virtual functions called with results.
// Strict C++98.
#include <cstdio>
enum E { None = 0, A = 1, B = 2, C = 4 };
enum F { F1 = 1, F2 = 2 };
// declared before operator|: its body's | is the built-in one
E& operator|=(E& a, E b) { std::printf("op|= "); a = (E)(a | b); return a; }
E operator|(E a, E b) { std::printf("op| "); return (E)((int)a | (int)b); }
E operator&(E a, E b) { std::printf("op& "); return (E)((int)a & (int)b); }
E operator~(E a) { std::printf("op~ "); return (E)(~(int)a & 7); }
bool operator<(E a, E b) { std::printf("op< "); return (int)a > (int)b; }
bool operator==(E a, E b) { std::printf("op== "); return (int)a == (int)b; }
bool operator!(E a) { std::printf("op! "); return a == None; }
int operator+(E a, int b) { std::printf("op+ "); return (int)a + b + 100; }
int operator-(int a, E b) { std::printf("op- "); return a - (int)b - 100; }
int operator*(const E& a, const E& b) { std::printf("op* "); return (int)a * (int)b; }
E& operator++(E& a) { std::printf("op++ "); a = (E)((int)a * 2); return a; }
E operator++(E& a, int) { std::printf("op++(int) "); E old = a; a = (E)((int)a * 2); return old; }
E& operator--(E& a) { std::printf("op-- "); a = (E)((int)a / 2); return a; }
int operator+=(E& a, int n) { std::printf("op+= "); return (int)a + n + 1000; }
bool operator<<=(E& a, int n) { std::printf("op<<= "); a = (E)((int)a << n); return a != None; }
bool operator&&(E a, E b) { std::printf("op&& "); return a != None && b != None; }
int operator,(E a, E b) { return (int)a * 10 + (int)b; }
namespace N {
    enum Col { Red = 1, Green = 2 };
    Col operator+(Col a, Col b) { std::printf("N::op+ "); return (Col)((int)a + (int)b + 10); }
    int operator-(Col a) { std::printf("N::op- "); return -(int)a - 10; }
}
struct K { enum Mode { M1 = 1, M2 = 2 }; };
K::Mode operator|(K::Mode a, K::Mode b) { std::printf("K::op| "); return (K::Mode)((int)a | (int)b | 8); }
template <class T> T twice(T a) { return a | a; }
template <class T> bool less(T a, T b) { return a < b; }
int kind(int) { return 1; }
int kind(E) { return 2; }
int kind(N::Col) { return 3; }
struct X { int v; X(int v) : v(v) {} };
int operator+=(int& i, const X& x) { std::printf("op+=(int&,X) "); i += x.v * 2; return i; }
E& operator^=(E& a, const X& x) { std::printf("op^=(E&,X) "); a = (E)((int)a ^ x.v); return a; }
struct VB { virtual ~VB() {} virtual int f(E) const { return 1; } virtual int f(int) const { return 2; } };
struct VD : VB { int f(E) const { return 3; } int f(int) const { return 4; } };
// operator^ is declared after xorEarly: the built-in ^ there
int xorEarly(E a, E b) { return a ^ b; }
E operator^(E a, E b) { std::printf("op^ "); return (E)(((int)a ^ (int)b) | 16); }
int xorLate(E a, E b) { return (int)(a ^ b); }
int main() {
    E e = A;
    // a
    std::printf("%d a1\n", (int)(e | B));
    std::printf("%d a2\n", (int)(e & A));
    std::printf("%d a3\n", (int)(~e));
    std::printf("%d %d a4\n", (int)(A < B), (int)(e == A));
    std::printf("%d %d a5\n", e + 1, 10 - e);
    std::printf("%d %d a6\n", e * C, (int)!e);
    std::printf("%d %d a7\n", (int)(e && B), (int)(e | B | C));
    std::printf("%d a8\n", (A, B));
    // b
    e |= C; std::printf("%d b1\n", (int)e);
    ++e; std::printf("%d b2\n", (int)e);
    std::printf("%d ", (int)e++); std::printf("%d b3\n", (int)e);
    --e; std::printf("%d b4\n", (int)e);
    std::printf("%d ", e += 1); std::printf("%d b5\n", (int)e);
    e = A; std::printf("%d ", (int)(e <<= 2)); std::printf("%d b6\n", (int)e);
    (e |= B) = C; std::printf("%d b7\n", (int)e);
    // c
    F f = F1;
    std::printf("%d %d %d c1\n", A | 2, f | F2, (int)sizeof(f | F2));
    std::printf("%d %d c2\n", xorEarly(e, B), xorLate(e, B));
    std::printf("%d %d c3\n", e - A, e << 1);
    int n = 5; n |= A; n += B; std::printf("%d c4\n", n);
    // d
    N::Col c = N::Red;
    std::printf("%d %d d1\n", (int)(c + N::Green), -c);
    K::Mode m = K::M1;
    std::printf("%d d2\n", (int)(m | K::M2));
    std::printf("%d %d %d d3\n", (int)twice(B), (int)twice(K::M2), twice(3));
    std::printf("%d %d d4\n", (int)less(A, B), (int)less(1, 2));
    // e
    { const E& r = e | A; const int& q = e + 2; std::printf("%d %d e1\n", (int)r, q); }
    std::printf("%d %d %d %d e2\n", kind(e | A), kind(e + 1), kind(c + c), kind(f | F2));
    // f
    X x(3);
    n += x; std::printf("%d f1\n", n);
    e = C; e ^= x; std::printf("%d f2\n", (int)e);
    // g
    VD vd; VB& vb = vd;
    std::printf("%d %d g1\n", vb.f(A | B), vb.f(A + 1));
    return 0;
}
