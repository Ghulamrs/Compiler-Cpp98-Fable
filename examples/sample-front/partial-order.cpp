// partial-order.cpp - of the partial specialisations of a class template that match an argument list, the most
// specialised is taken (row G32, 14.5.4.2: ordered as function templates are, 14.5.5.2, with each parameter of one
// replaced by a unique class or value); the first one declared was. Function templates are ordered with unique
// values as well (row G158: f(Arr<T, N>) beside f(Arr<T, 1>) was ambiguous).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: 1 to 13 the shapes of the design review (po1.cpp: either declaration order, repeated and distinct
// values, a literal against a parameter, distinct types, references and arrays, function and member pointers,
// nesting, defaults, a member template, cv, type against value, three candidates); 14 bool values; 15 a member
// template's partial specialisations of a class template; 16 the probe of row G32 (general first); 17 function
// templates ordered with values; 18 a polymorphic partial specialisation.
// Strict C++98.
#include <cstdio>
template <class T, int N> struct Arr { };
template <int A, int B> struct Pair { };
template <class A, class B> struct Two { };
template <class T> struct Box { };

// 1 the probe's shapes in the other declaration order (most specialised first): first-match is right here
template <class T> struct OfR { static const int v = 0; };
template <class T> struct OfR<Arr<T, 7> > { static const int v = 2; };
template <class T, int N> struct OfR<Arr<T, N> > { static const int v = 1; };
template <class T> struct PR { static const int v = 0; };
template <class T> struct PR<const T*> { static const int v = 2; };
template <class T> struct PR<T*> { static const int v = 1; };

// 2 repeated value parameter: V<N, N> against V<A, B> (the pattern must bind N once, consistently)
template <int A, int B> struct V { static const int v = 0; };
template <int N> struct V<N, N> { static const int v = 1; };
template <int N> struct V<N, 0> { static const int v = 2; };

// 3 distinct synthesized values per parameter: S<Pair<N, N> > is more specialised than S<Pair<N, M> >
template <class X> struct S { static const int v = 0; };
template <int N, int M> struct S<Pair<N, M> > { static const int v = 1; };
template <int N> struct S<Pair<N, N> > { static const int v = 2; };

// 4 a synthesized value must not equal a literal: Of1<Arr<T, N> > declared first, Of1<Arr<T, 1> > more specialised
template <class X> struct Of1 { static const int v = 0; };
template <class T, int N> struct Of1<Arr<T, N> > { static const int v = 1; };
template <class T> struct Of1<Arr<T, 1> > { static const int v = 2; };

// 5 distinct synthesized types per parameter
template <class X> struct U2 { static const int v = 0; };
template <class T, class U> struct U2<Two<T, U> > { static const int v = 1; };
template <class T> struct U2<Two<T, T> > { static const int v = 2; };
template <class T> struct U2<Two<T, int> > { static const int v = 3; };

// 6 references and arrays
template <class T> struct R { static const int v = 0; };
template <class T> struct R<T&> { static const int v = 1; };
template <class T> struct R<const T&> { static const int v = 2; };
template <class T> struct A { static const int v = 0; };
template <class T, int N> struct A<T[N]> { static const int v = 1; };
template <class T> struct A<T[3]> { static const int v = 2; };
template <class T, int N> struct A<const T[N]> { static const int v = 3; };

// 7 function pointers and member pointers
template <class T> struct F { static const int v = 0; };
template <class R1, class A1> struct F<R1 (*)(A1)> { static const int v = 1; };
template <class R1> struct F<R1 (*)(int)> { static const int v = 2; };
struct C { int m; };
template <class T> struct M { static const int v = 0; };
template <class T, class K> struct M<T K::*> { static const int v = 1; };
template <class K> struct M<int K::*> { static const int v = 2; };

// 8 nested
template <class X> struct N2 { static const int v = 0; };
template <class T, int K> struct N2<Arr<T, K> > { static const int v = 1; };
template <class T> struct N2<Arr<Arr<T, 7>, 7> > { static const int v = 2; };
template <class T, int K> struct N2<Arr<Arr<T, K>, 7> > { static const int v = 3; };

// 9 a partial specialisation that leaves the primary's default argument to it
template <class T, class D = int> struct Df { static const int v = 0; };
template <class T, class D> struct Df<T*, D> { static const int v = 1; };
template <class T> struct Df<T*> { static const int v = 2; };

// 10 a member template's partial specialisations
struct Outer {
    template <class T> struct In { static const int v = 0; };
    template <class T> struct In<T*> { static const int v = 1; };
    template <class T> struct In<const T*> { static const int v = 2; };
};

// 11 cv
template <class T> struct Is { static const int v = 0; };
template <class T> struct Is<const T> { static const int v = 1; };
template <class T> struct Is<const volatile T> { static const int v = 3; };
template <class T> struct Is<volatile T> { static const int v = 2; };

// 12 a type and a value pattern
template <class T, int N> struct W { static const int v = 0; };
template <class T> struct W<T, 0> { static const int v = 1; };
template <int N> struct W<int, N> { static const int v = 2; };

// 13 two candidates of three: the pointer-to-pointer
template <class T> struct PP { static const int v = 0; };
template <class T> struct PP<T*> { static const int v = 1; };
template <class T> struct PP<T**> { static const int v = 2; };
template <class T> struct PP<const T*> { static const int v = 3; };

// 14
template <class T, bool B> struct Flag { };
template <class X> struct OfB { static const int v = 0; };
template <class C, bool I> struct OfB<Flag<C, I> > { static const int v = 1; };
template <class C> struct OfB<Flag<C, true> > { static const int v = 2; };
template <bool I> struct OfB<Flag<int, I> > { static const int v = 3; };
template <class X, bool B> struct GB { static const int v = 0; };
template <class X> struct GB<X*, true> { static const int v = 1; };
template <class X, bool B> struct GB<const X*, B> { static const int v = 2; };
template <class X> struct GB<const X*, false> { static const int v = 3; };
// 15
template <class X> struct Out2 {
    template <class T, class U> struct In { static const int v = 0; };
    template <class T> struct In<T, X> { static const int v = 1; };
    template <class T> struct In<T*, X> { static const int v = 2; };
};
// 16
template <class T> struct Of7 { static const int v = 0; };
template <class T, int N> struct Of7<Arr<T, N> > { static const int v = 1; };
template <class T> struct Of7<Arr<T, 7> > { static const int v = 2; };
template <class T> struct Is2 { static const int v = 0; };
template <class T> struct Is2<const T> { static const int v = 1; };
template <class T> struct Is2<volatile T> { static const int v = 2; };
template <class T> struct Is2<const volatile T> { static const int v = 3; };
template <class T> struct P2 { static const int v = 0; };
template <class T> struct P2<T*> { static const int v = 1; };
template <class T> struct P2<const T*> { static const int v = 2; };
// 17
template <class T, int N> int fa(Arr<T, N>) { return 1; }
template <class T> int fa(Arr<T, 1>) { return 2; }
template <int N, int K> int ga(Pair<N, K>) { return 1; }
template <int N> int ga(Pair<N, N>) { return 2; }
template <class T, bool B> int ha(Flag<T, B>) { return 1; }
template <class T> int ha(Flag<T, true>) { return 2; }
// 18
struct Base { virtual ~Base() {} virtual int f() const { return 0; } };
template <class T> struct Poly : Base { int f() const { return 1; } };
template <class T> struct Poly<T*> : Base { int f() const { return 2; } };
template <class T> struct Poly<const T*> : Base { int f() const { return 3; } };
int main()
{
    std::printf("1 %d %d %d / %d %d %d\n", OfR<Arr<int, 7> >::v, OfR<Arr<int, 3> >::v, OfR<int>::v, PR<int>::v, PR<int*>::v, PR<const int*>::v);
    std::printf("2 %d %d %d\n", V<3, 3>::v, V<3, 0>::v, V<3, 4>::v);
    std::printf("3 %d %d\n", S<Pair<3, 3> >::v, S<Pair<3, 4> >::v);
    std::printf("4 %d %d\n", Of1<Arr<int, 1> >::v, Of1<Arr<int, 2> >::v);
    std::printf("5 %d %d %d %d\n", U2<Two<char, long> >::v, U2<Two<char, char> >::v, U2<Two<char, int> >::v, U2<Two<long, long> >::v);
    std::printf("6 %d %d %d / %d %d %d %d\n", R<int&>::v, R<const int&>::v, R<int>::v, A<int[3]>::v, A<int[4]>::v, A<const int[4]>::v, A<int>::v);
    std::printf("7 %d %d %d / %d %d\n", F<int (*)(int)>::v, F<int (*)(long)>::v, F<int>::v, M<int C::*>::v, M<long C::*>::v);
    std::printf("8 %d %d %d\n", N2<Arr<Arr<int, 7>, 7> >::v, N2<Arr<Arr<int, 6>, 7> >::v, N2<Arr<int, 7> >::v);
    std::printf("9 %d %d %d\n", Df<int*>::v, Df<int*, long>::v, Df<int>::v);
    std::printf("10 %d %d %d\n", Outer::In<int>::v, Outer::In<int*>::v, Outer::In<const int*>::v);
    std::printf("11 %d %d %d %d\n", Is<int>::v, Is<const int>::v, Is<volatile int>::v, Is<const volatile int>::v);
    std::printf("12 %d %d %d\n", W<long, 0>::v, W<int, 5>::v, W<long, 5>::v);
    std::printf("13 %d %d %d\n", PP<int**>::v, PP<const int*>::v, PP<int*>::v);
    std::printf("14 %d %d %d %d / %d %d %d\n", OfB<Flag<char, true> >::v, OfB<Flag<char, false> >::v, OfB<Flag<int, false> >::v, OfB<int>::v,
                GB<const int*, false>::v, GB<int*, true>::v, GB<int*, false>::v);
    std::printf("15 %d %d %d\n", Out2<int>::In<long, int>::v, Out2<int>::In<long*, int>::v, Out2<int>::In<long*, long>::v);
    std::printf("16 %d %d %d / %d %d %d %d / %d %d %d\n", Of7<Arr<int, 7> >::v, Of7<Arr<int, 3> >::v, Of7<int>::v, Is2<int>::v, Is2<const int>::v,
                Is2<volatile int>::v, Is2<const volatile int>::v, P2<int>::v, P2<int*>::v, P2<const int*>::v);
    std::printf("17 %d %d %d %d %d\n", fa(Arr<int, 1>()), fa(Arr<int, 2>()), ga(Pair<3, 3>()), ga(Pair<3, 4>()), ha(Flag<char, true>()));
    Poly<char> pa; Poly<char*> pb; Poly<const char*> pc; const Base* bs[3] = { &pa, &pb, &pc };
    std::printf("18 %d %d %d\n", bs[0]->f(), bs[1]->f(), bs[2]->f());
    return 0;
}
