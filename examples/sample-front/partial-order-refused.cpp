// partial-order-refused.cpp - instantiations that more than one partial specialisation matches, none more
// specialised (row G32; 14.5.4.1/1, cl C2752): reported where the class must be complete, not where it is named
// (X<int*, int*>* p, a typedef and a parameter are valid), each with a note for every candidate; test 17 expects S166
// on lines 22 to 27 and on no other (V<5, 5> on line 28 is V<N, N>).
template <class T, class U> struct X { static const int v = 0; };
template <class T, class U> struct X<T*, U> { static const int v = 1; };
template <class T, class U> struct X<T, U*> { static const int v = 2; };
template <int A, int B> struct V { static const int v = 0; };
template <int N> struct V<N, N> { static const int v = 1; };
template <int N> struct V<N, 0> { static const int v = 2; };
template <class T> struct Is { static const int v = 0; };
template <class T> struct Is<const T> { static const int v = 1; };
template <class T> struct Is<volatile T> { static const int v = 2; };
template <class T, int N> struct W { static const int v = 0; };
template <class T> struct W<T, 0> { static const int v = 1; };
template <int N> struct W<int, N> { static const int v = 2; };
template <class T> struct Id { typedef T type; };
template <class T, class U> struct K { static const int v = 0; };
template <class T> struct K<T, typename Id<T>::type> { static const int v = 2; };
template <class T> struct K<T, T> { static const int v = 1; };
X<int*, int*>* p = 0; typedef X<int*, int*> Named; int f(X<int*, int*>&);
int a1() { return X<int*, int*>::v; }
int a2() { return V<0, 0>::v; }
int a3() { return Is<const volatile int>::v; }
int a4() { return W<int, 0>::v; }
int a5() { return K<int, int>::v; }
int a6() { X<long*, long*> x; return 0; }
int a7() { return (int)sizeof(V<5, 5>); }
int main() { return 0; }
