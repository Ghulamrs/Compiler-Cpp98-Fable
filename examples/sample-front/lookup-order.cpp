// lookup-order.cpp - a name used in a function body is looked up where it is used (3.4.1/1, /4; row G187): a
// function, operator or namespace member declared after the body takes no part in the body's overload resolution.
// "int f(long); int early() { return f(1); } int f(int);" called f(int) from early: function bodies are analysed
// after the unit's declarations, and every declaration of the unit was seen.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a functions (an overload declared after the body, a function declared before and defined after, a
// block-scope declaration, a function template declared later); b operators with class operands, argument-dependent
// lookup, friends (declared in a class and defined after the body, defined by a class template's instantiation made
// after the body); c a namespace member hidden by a later declaration, member functions defined out of class and in
// their class (which see the namespace up to the class's end), a virtual member; d default arguments and initialisers
// of namespace scope (their names are bound where they are written), a call with a dependent argument in a function
// template (looked up where the template is instantiated); e a using-directive and a using-declaration after the
// body, a friend defined in its class and declared by the namespace after the body (hidden from ordinary lookup up to
// there, 7.3.1.2/3) and one only declared in its class (cl finds it from the class on), a local class's member.
// Strict C++98.
#include <cstdio>
// a
int f(long) { return 1; }
int early() { return f(1); }
int f(int) { return 2; }
int late() { return f(1); }
int d(int);
int useD() { return d(1); }
int d(long) { return 1; }
int d(int) { return 2; }
int h(long) { return 1; }
int useH() { int h(int); return h(1); }
int h(int) { return 2; }
int ft(long) { return 1; }
int useFt() { return ft(1); }
template <class T> int ft(T) { return 2; }
int useFt2() { return ft(1); }
// b
struct V { int v; };
int operator+(V, long) { return 1; }
V& operator+=(V& a, long) { a.v += 10; return a; }
int useOp() { V a; a.v = 0; a += 1; return (a + 1) * 100 + a.v; }
int operator+(V, int) { return 2; }
V& operator+=(V& a, int) { a.v += 20; return a; }
int useOp2() { V a; a.v = 0; a += 1; return (a + 1) * 100 + a.v; }
namespace A { struct T { int k; }; int adl(T, long) { return 1; } }
int useAdl() { A::T t; t.k = 0; return adl(t, 1); }
namespace A { int adl(T, int) { return 2; } }
struct Fd { int z; friend int fd(Fd, long); };
int useFd() { Fd a; a.z = 0; return fd(a, 1); }
int fd(Fd, long) { return 1; }
int fd(Fd, int) { return 2; }
template <class T> struct W { T v; friend int wf(const W&) { return 3; } };
int useW() { W<int> w; w.v = 0; return wf(w); }
W<int> laterW;
// c
int x = 1;
namespace N { int fx() { return x; } int x = 5; int fy() { return x; } }
struct M { int f(); };
int g8(long) { return 1; }
int M::f() { return g8(1); }
int g8(int) { return 2; }
struct F { int m() { return fr(*this, 1); } friend int fr(F&, long) { return 1; } };
int fr(F&, int) { return 2; }
int kk(long) { return 1; }
struct K { int m() { return kk(1); } virtual int vm() { return kk(1) + 10; } virtual ~K() {} };
int kk(int) { return 2; }
struct K2 : K { int vm() { return kk(1) + 20; } };
// d
int da(long) { return 1; }
int useDa(int k = da(1)) { return k; }
int ni = da(1);
int da(int) { return 2; }
int nj = da(1);
int t9(long) { return 1; }
template <class T> int td(T v) { return t9(v); }
int t9(int) { return 2; }
// e
namespace X { int ug(int) { return 2; } }
int ug(long) { return 1; }
int useUg() { return ug(1); }
using namespace X;
int useUg2() { return ug(1); }
namespace Y { int uh(int) { return 2; } }
int uh(long) { return 1; }
int useUh() { return uh(1); }
using Y::uh;
int useUh2() { return uh(1); }
struct Fz { int z; friend int fz(int) { return 2; } };
int fz(long) { return 1; }
int useFz() { return fz(1); }
int fz(int);
int useFz2() { return fz(1); }
struct Fb { int z; friend int fb(int); };
int fb(long) { return 1; }
int useFb() { return fb(1); }
int fb(int) { return 2; }
int lc(long) { return 1; }
int useLc() { struct L { int m() { return lc(1); } }; L l; return l.m(); }
int lc(int) { return 2; }
int main() {
    std::printf("%d %d %d %d %d %d a\n", early(), late(), useD(), useH(), useFt(), useFt2());
    std::printf("%d %d %d %d %d b\n", useOp(), useOp2(), useAdl(), useFd(), useW());
    F fo; M mo; K ko; K2 k2; K& kr = k2;
    std::printf("%d %d %d %d %d %d %d c\n", N::fx(), N::fy(), mo.f(), fo.m(), ko.m(), ko.vm(), kr.vm());
    std::printf("%d %d %d %d d\n", useDa(), ni, nj, td(0));
    std::printf("%d %d %d %d %d %d %d %d e\n", useUg(), useUg2(), useUh(), useUh2(), useFz(), useFz2(), useFb(), useLc());
    return 0;
}