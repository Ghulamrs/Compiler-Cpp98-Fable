// init-order.cpp - the dynamic initialisers of a unit run in the order of the variables' definitions (row G96; 3.6.2/1),
// and the objects are destroyed in the reverse order (3.6.3/1). A variable declared earlier ("extern int g1;", a
// static data member's declaration in its class) ran at the place of that first declaration: before the
// initialisers between it and its definition, which then read the value it already had.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a an extern declaration before the definition, read in between; b static data members defined out of
// class among other initialisers; c class objects with constructors and destructors, one declared extern first; d a
// polymorphic class.
// Strict C++98.
#include <cstdio>
int trace(const char* what, int v) { std::printf("%s %d\n", what, v); return v; }
// a
extern int g1;
int readG1() { std::printf("readG1 %d\n", g1); return g1; }
int a0 = trace("a0", 1);
int early = readG1();
int g1 = trace("g1", 7);
int late = readG1();
// b
struct T { static int t1; static int t2; static const int k = 3; };
int b0 = trace("b0", 2);
int T::t2 = trace("t2", 20);
int b1 = trace("b1", T::t1);
int T::t1 = trace("t1", 10);
// c
struct Obj {
    const char* n;
    Obj(const char* name) : n(name) { std::printf("Obj %s\n", n); }
    ~Obj() { std::printf("~Obj %s\n", n); }
};
extern Obj o2;
Obj o1("o1");
int c0 = trace("c0", 3);
Obj o2("o2");
namespace { Obj o3("o3"); }
// d
struct P { virtual int f() const { return 1; } virtual ~P() { std::printf("~P %d\n", f()); } };
struct Q : P { int f() const { return 2; } ~Q() { std::printf("~Q\n"); } };
extern Q q;
int d0 = trace("d0", 4);
Q q;
int d1 = trace("d1", q.f());
int main() {
    std::printf("main %d %d %d %d %d %d %d %d\n", a0, early, g1, late, b0, b1, T::t1, T::t2);
    return 0;
}
