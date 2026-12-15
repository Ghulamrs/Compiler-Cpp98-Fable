// init-names.cpp - the dynamic initialisers of static data members whose classes' names differ in punctuation only
// (row G138). "K<char&>::s" and "K<char*>::s", each with an initialiser that needs code, stopped the compilation
// with an internal error (duplicate symbol ??__E?s@?$K@PEAD@@2HA@@YAXXZ): the function that initialises a COMDAT
// variable was named after the variable with every byte that is no letter or digit an underscore, so the two
// functions had one name and both were decorated as the first variable's initialiser.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a a pointer and a reference argument; b pointers and references to them, a const one; c partial
// specialisations with initialisers of their own; d a class template with virtual functions and a static member
// of class type.
// Strict C++98.
#include <cstdio>
int f(int k) { return k * 3 + 1; }
// a, b
template <class T> struct K { static int s; };
template <class T> int K<T>::s = f((int)sizeof(T));
// c
template <class T> struct P { static int s; };
template <class T> struct P<T*> { static int s; };
template <class T> struct P<T&> { static int s; };
template <class T> int P<T>::s = f(100);
template <class T> int P<T*>::s = f(200 + (int)sizeof(T));
template <class T> int P<T&>::s = f(300 + (int)sizeof(T));
// d
struct Log { int v; Log(int x) : v(f(x)) {} };
template <class T> struct V { virtual ~V() {} virtual int id() const { return made.v + (int)sizeof(T); } static Log made; };
template <class T> Log V<T>::made((int)sizeof(T) + 40);
int main() {
    std::printf("%d %d a1\n", K<char*>::s, K<char&>::s);
    std::printf("%d %d %d %d b1\n", K<int**>::s, K<int*&>::s, K<short*>::s, K<short&>::s);
    std::printf("%d %d b2\n", K<const char*>::s, K<const char&>::s);
    std::printf("%d %d %d c1\n", P<char>::s, P<char*>::s, P<char&>::s);
    std::printf("%d %d c2\n", P<double*>::s, P<double&>::s);
    V<char*> vp; V<char&> vr;
    std::printf("%d %d %d %d d1\n", vp.id(), vr.id(), V<char*>::made.v, V<char&>::made.v);
    return 0;
}
