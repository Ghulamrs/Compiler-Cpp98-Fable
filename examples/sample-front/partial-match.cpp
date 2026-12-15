// partial-match.cpp - which partial specialisation of a class template matches an argument list (14.5.4.1; stage 0
// of row G32's design): a value parameter repeated in the pattern has one value (row G150: V<N, N> matched V<3, 4>),
// a name in a value position that is not a parameter of the partial specialisation is a value (row G151: with
// const int K = 5, W<T, K> matched W<long, 3>), a primary only declared still has its partial specialisations
// (row G152: S<int*>::v was an undeclared identifier), and arguments a pattern leaves out are the primary's
// defaults (row G135: D<T*> is D<T*, int>, and K<std::map<K1, V> > is a map with its comparator and allocator; the
// primary was taken).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a repeated values; b names in value positions; c a primary only declared; d defaults; e a virtual
// class chosen by its pattern.
// Strict C++98.
#include <cstdio>
#include <map>
template <int A, int B> struct Pair { };
// a
template <int A, int B> struct V { static const int v = 0; };
template <int N> struct V<N, N> { static const int v = 1; };
template <int N> struct V<N, 0> { static const int v = 2; };
template <class X> struct S1 { static const int v = 0; };
template <int N> struct S1<Pair<N, N> > { static const int v = 1; };
template <class T, int N, int M> struct T3 { static const int v = 0; };
template <class T, int N> struct T3<T*, N, N> { static const int v = 1; };
// b
const int K = 5;
enum { E = 2 };
template <class T, int N> struct W { static const int v = 0; };
template <class T> struct W<T, K> { static const int v = 1; };
template <class T, int N> struct W2 { static const int v = 0; };
template <class T> struct W2<T*, E> { static const int v = 1; };
template <class T> struct W2<T, E + 1> { static const int v = 2; };
// c
template <class T> struct Decl;
template <class T> struct Decl<T*> { static const int v = 1; int m() const { return 10 + (int)sizeof(T); } };
template <class T> struct Decl<T&> { static const int v = 2; };
// d
template <class T, class U = int> struct D { static const int v = 0; };
template <class T> struct D<T*> { static const int v = 1; };
template <class T, int N = 3> struct DN { static const int v = 0; };
template <class T> struct DN<T&> { static const int v = 1; };
template <class T> struct Km { int m() const { return 10; } };
template <class K1, class V1> struct Km<std::map<K1, V1> > { int m() const { return 30 + (int)sizeof(K1) * 10 + (int)sizeof(V1); } };
// e
struct Base { virtual ~Base() {} virtual int f() const { return 1; } };
template <class T, class U = T> struct P : Base { int f() const { return 2; } };
template <class T> struct P<T*> : Base { int f() const { return 3 + (int)sizeof(T); } };
int main() {
    std::printf("a1 %d %d %d %d\n", V<3, 3>::v, V<3, 4>::v, V<3, 0>::v, V<0, 4>::v);
    std::printf("a2 %d %d %d %d\n", S1<Pair<3, 3> >::v, S1<Pair<3, 4> >::v, T3<int*, 2, 2>::v, T3<int*, 2, 3>::v);
    std::printf("b1 %d %d %d\n", W<long, 3>::v, W<long, 5>::v, W<char, 2>::v);
    std::printf("b2 %d %d %d %d\n", W2<int*, 2>::v, W2<int*, 4>::v, W2<int, 3>::v, W2<int, 2>::v);
    Decl<short*> dp;
    std::printf("c1 %d %d %d\n", Decl<int*>::v, Decl<int&>::v, dp.m());
    std::printf("d1 %d %d %d %d\n", D<int*>::v, D<int*, long>::v, D<int*, int>::v, D<int>::v);
    std::printf("d2 %d %d %d\n", DN<int&>::v, DN<int&, 4>::v, DN<int&, 3>::v);
    Km<int> ka; Km<std::map<short, double> > kb;
    std::printf("d3 %d %d\n", ka.m(), kb.m());
    P<char> pc; P<char*> pp; P<char*, int> pq; const Base& b1 = pc; const Base& b2 = pp; const Base& b3 = pq;
    std::printf("e1 %d %d %d\n", b1.f(), b2.f(), b3.f());
    return 0;
}
