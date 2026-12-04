// float-const-effects.cpp - a floating constant reached through an object evaluates the object (row G95; 9.4/2,
// 5.2.5/1, as row G54 does for integer constants and row G70 for static initialisers). "double x = sideP()->kc / 2.0;"
// was folded to 3.5 and sideP was never called; "int y = sideP()->kc;" called it.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a in a function body (double, float, long double, a cast, a comparison, an argument); b namespace-scope
// variables and a block-scope static; c the shapes that stay constant (an object that only reads, the skipped operand
// of && and ?:, sizeof); d a static member reached through a virtual call's result.
// Strict C++98.
#include <cstdio>
int cnt = 0;
struct S {
    static const int kc = 7;
    enum { E = 5 };
};
S gs;
S* sideP() { std::printf("sideP %d\n", ++cnt); return &gs; }
S& sideR() { std::printf("sideR %d\n", ++cnt); return gs; }
double half(double x) { return x / 2; }
namespace b {
double g1 = sideP()->kc / 2.0;
float g2 = sideR().E * 0.5f;
double g3 = (double)sideP()->kc + 0.25;
}
double blockStatic() { static double s1 = sideR().kc * 1.5; return s1; }
struct P { static const int pk = 3; virtual P* self() { std::printf("self\n"); return this; } virtual ~P() {} };
struct Q : P { P* self() { std::printf("Q::self\n"); return this; } };
int main() {
    std::printf("b %g %g %g\n", b::g1, (double)b::g2, b::g3);
    // a
    double x1 = sideP()->kc / 2.0;
    float x2 = sideR().E * 0.5f;
    long double x3 = sideP()->kc * 1.5L;
    double x4 = (double)sideR().kc / 4;
    std::printf("a1 %g %g %g %g\n", x1, (double)x2, (double)x3, x4);
    if (sideP()->kc / 2.0 > 3.0) std::printf("a2 big\n");
    std::printf("a3 %g\n", half(sideR().E * 1.0));
    // b
    std::printf("b2 %g\n", blockStatic());
    std::printf("b3 %g\n", blockStatic());
    // c
    double c1 = gs.kc / 2.0;
    double c2 = 0 && sideP()->kc ? 1.0 : 2.0;
    double c3 = 1 ? 2.5 : sideP()->kc * 1.0;
    double c4 = sizeof(sideP()->kc * 1.0);
    std::printf("c %g %g %g %g\n", c1, c2, c3, c4);
    // d
    Q q; P& rp = q;
    double d1 = rp.self()->pk * 0.5;
    std::printf("d %g\n", d1);
    std::printf("cnt %d\n", cnt);
    return 0;
}
