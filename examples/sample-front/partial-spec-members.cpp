// partial-spec-members.cpp - the out-of-class definitions of the members of a class template and of its partial
// specialisations each belong to their own template (row G113; 14.5.4.3): with "template <class T> int K<T*>::s =
// g();" beside "template <class T> int K<T>::s = f();", K<int>::s and K<char>::s ran the K<T*> initialiser, and a
// member function defined for both was refused as a redefinition. The parameters of a partial specialisation's
// member are what its pattern deduced: T is double in K<double*>::s.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a static data members of the primary, a pointer partial specialisation and an explicit
// specialisation; b member functions of each, a virtual one; c a partial
// specialisation of two parameters, one instantiated before its members are defined; d a const partial
// specialisation and a nested class's member.
// Strict C++98.
#include <cstdio>
int f(int k) { std::printf("f%d ", k); return k; }
int g(int k) { std::printf("g%d ", k); return 100 + k; }
template<class T> struct K { static int s; int m() const; virtual int v() const; virtual ~K() {} };
template<class T> struct K<T*> { static int s; int m() const; virtual int v() const; virtual ~K() {} };
template<class T> int K<T>::s = f(sizeof(T));
template<class T> int K<T*>::s = g(sizeof(T));
template<> int K<char>::s = f(77);
template<class T> int K<T>::m() const { return 1000 + (int)sizeof(T); }
template<class T> int K<T*>::m() const { return 2000 + (int)sizeof(T); }
template<class T> int K<T>::v() const { return 3000 + (int)sizeof(T); }
template<class T> int K<T*>::v() const { return 4000 + (int)sizeof(T); }
template<class A, class B> struct P2 { static int t; int m() const; };
template<class A> struct P2<A, int> { static int t; int m() const; };
P2<long, int> early;   // (instantiated before the static member's definition; a member function so defined is row G134)
template<class A, class B> int P2<A, B>::t = f(10 + (int)sizeof(A) + (int)sizeof(B));
template<class A> int P2<A, int>::t = g(20 + (int)sizeof(A));
template<class A, class B> int P2<A, B>::m() const { return 5000 + (int)sizeof(A) * 10 + (int)sizeof(B); }
template<class A> int P2<A, int>::m() const { return 6000 + (int)sizeof(A); }
template<class T> struct C { struct In { static int n; }; static int s; };
template<class T> struct C<const T> { struct In { static int n; }; static int s; };
template<class T> int C<T>::s = f(30 + (int)sizeof(T));
template<class T> int C<const T>::s = g(40 + (int)sizeof(T));
template<class T> int C<T>::In::n = 50;
template<class T> int C<const T>::In::n = 60;
int main() {
    std::printf("\n");
    // a
    std::printf("a1 %d %d %d %d\n", K<int>::s, K<char>::s, K<double*>::s, K<short>::s);
    // b
    K<int> ki; K<char*> kc; const K<char*>& rk = kc;
    std::printf("b1 %d %d %d %d\n", ki.m(), kc.m(), ki.v(), rk.v());
    // c
    P2<char, int> p; P2<short, char> q;
    std::printf("c1 %d %d %d %d\n", P2<char, int>::t, P2<short, char>::t, p.m(), q.m());
    std::printf("c2 %d\n", P2<long, int>::t);
    // d
    std::printf("d1 %d %d %d %d\n", C<int>::s, C<const int>::s, C<int>::In::n, C<const char>::In::n);
    return 0;
}
