// partial-values.cpp - a partial specialisation's pattern that computes a value from its parameters, or names one by an
// expression, is checked with the parameters bound (row G32's stage 2; 14.5.4.1): the pattern's expressions kept their
// first analysis, where the parameters were dependent, so such an argument was not compared ("Ar<T[N + 1], N>"
// matched Ar<int[3], 3>), or was evaluated with the matcher's deduction rules ("W2<T, sizeof(h(ci, 1))>" took
// h(...) and was 4).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a nested values computed from parameters; b sizeof in a pattern; c an array bound computed from a
// parameter; d constants and overloads in value positions; e a polymorphic class chosen by a computed value.
// Strict C++98.
#include <cstdio>
template <class T, int N> struct Arr { };
const int ci = 0;
template <class A> char h(A, A);
long h(...);
enum { E = sizeof(h(ci, 1)) };
// a
template <class X> struct Of { static const int v = 0; };
template <class T, int N> struct Of<Arr<Arr<T, N>, N + 1> > { static const int v = 1; };
template <class T> struct Of<Arr<T, sizeof(T)> > { static const int v = 2; };
template <class X> struct Tw { static const int v = 0; };
template <class T, int N> struct Tw<Arr<Arr<T, N>, N * 2> > { static const int v = 1; };
// b
template <class X> struct Sz { static const int v = 0; };
template <class T> struct Sz<Arr<T*, sizeof(T) + 1> > { static const int v = 1; };
// c
template <class T, int N> struct Ar { static const int v = 0; };
template <class T, int N> struct Ar<T[N], N> { static const int v = 1; };
template <class T, int N> struct Ar<T[N + 1], N> { static const int v = 2; };
// d
template <class T, int N> struct W2 { static const int v = 0; };
template <class T> struct W2<T, sizeof(h(ci, 1))> { static const int v = 1; };
template <class T, int N> struct W3 { static const int v = 0; };
template <class T> struct W3<T, E> { static const int v = 1; };
template <class T, int N> struct W4 { static const int v = 0; };
template <class T> struct W4<T*, sizeof(h(ci, 1))> { static const int v = 1; };
// e
struct Base { virtual ~Base() {} virtual int f() const { return 0; } };
template <class X> struct Poly : Base { int f() const { return 1; } };
template <class T, int N> struct Poly<Arr<T, N * 2> > : Base { int f() const { return 2; } };
template <class T> struct Poly<Arr<T, sizeof(T) * 2> > : Base { int f() const { return 3; } };
int main() {
    std::printf("a1 %d %d %d %d\n", Of<Arr<Arr<int, 2>, 3> >::v, Of<Arr<Arr<int, 2>, 4> >::v, Of<Arr<double, 8> >::v, Of<Arr<double, 4> >::v);
    std::printf("a2 %d %d\n", Tw<Arr<Arr<char, 3>, 6> >::v, Tw<Arr<Arr<char, 3>, 7> >::v);
    std::printf("b1 %d %d %d\n", Sz<Arr<int*, 5> >::v, Sz<Arr<int*, 4> >::v, Sz<Arr<char*, 2> >::v);
    std::printf("c1 %d %d %d\n", Ar<int[3], 3>::v, Ar<int[4], 3>::v, Ar<int[5], 3>::v);
    std::printf("d1 %d %d / %d %d / %d %d\n", W2<char, 1>::v, W2<char, 4>::v, W3<char, 1>::v, W3<char, 4>::v, W4<char*, 1>::v, W4<char*, 4>::v);
    Poly<int> p1; Poly<Arr<long, 8> > p2; Poly<Arr<short, 4> > p3; const Base* bs[3] = { &p1, &p2, &p3 };
    std::printf("e1 %d %d %d\n", bs[0]->f(), bs[1]->f(), bs[2]->f());
    return 0;
}
