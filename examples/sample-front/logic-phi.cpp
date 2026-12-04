// logic-phi.cpp - a logical operator whose right operand the optimiser finds unreachable (row G85). At -O2, after
// one logical operator on a class object converted to bool, "hx || hd" with hx known to be 1 gave 0: the branch to
// the right operand was folded away in SSA form, and when the unreachable block was removed the value its edge gave
// the join's phi (0) was taken for the entry block's, so the phi had two values from one predecessor and the later
// copy won. Found with a base's operator bool; a class's own does the same (group b).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a the row's (|| after &&, a base's operator bool); b a class's own operator bool; c the result used by
// !, ?:, a bool variable, an if; d three operands, nested in ?:; e the shapes that were right (&& with 0 known, the
// other order); f a virtual operator bool; g loops whose continue or back edge is folded away in SSA form (the
// review's: a phi value from a block that no longer branches to the loop's header was copied before its branch).
// Strict C++98.
#include <cstdio>
struct B { operator bool() const { std::printf("B::bool "); return false; } };
struct D : B { };
struct T { operator bool() const { std::printf("T::bool "); return true; } };
struct U : T { };
struct E { operator bool() const { std::printf("E::bool "); return false; } };
namespace a {   // the row's
int f1() { D hd; int hx = 1; std::printf("%d ", (int)(hd && hx)); return (int)(hx || hd); }
int f2() { D hd; int hx = 1; return (int)(hx || hd); }
}
namespace b {   // a class's own operator bool
int f1() { E he; int hx = 1; std::printf("%d ", (int)(he && hx)); return (int)(hx || he); }
}
namespace c {   // the result used
int f1() { D hd; int hx = 1; std::printf("%d ", (int)(hd && hx)); return (int)!(hx || hd); }
int f2() { D hd; int hx = 1; std::printf("%d ", (int)(hd && hx)); return hx || hd ? 5 : 6; }
int f3() { D hd; int hx = 1; std::printf("%d ", (int)(hd && hx)); bool v = hx || hd; return v; }
int f4() { D hd; int hx = 1; std::printf("%d ", (int)(hd && hx)); int r = 0; if (hx || hd) r = 3; return r; }
}
namespace d {   // three operands, nested
int f1() { D hd; U hu; int hx = 1; std::printf("%d ", (int)(hd && hx)); return (int)(hx || hd || hu); }
int f2() { D hd; int hx = 1; std::printf("%d ", (int)(hd && hx)); return hx ? (int)(hx || hd) : 9; }
}
namespace e {   // right before
int f1() { D hd; int h0 = 0; std::printf("%d ", (int)(hd || h0)); return (int)(h0 && hd); }
int f2() { U hu; int h0 = 0; std::printf("%d ", (int)(hu && h0)); return (int)(h0 || hu); }
int f3() { U hu; int hx = 1; std::printf("%d ", (int)(hu || hx)); return (int)(hx && hu); }
}
namespace f {   // a virtual operator bool
struct V { virtual operator bool() const { std::printf("V::bool "); return false; } virtual ~V() {} };
struct W : V { operator bool() const { std::printf("W::bool "); return true; } };
int f1() { W w; const V& v = w; int hx = 1; std::printf("%d ", (int)(v && hx)); return (int)(hx || v); }
int f2() { V v; int hx = 1; std::printf("%d ", (int)(v && hx)); return (int)(hx || v); }
}
namespace g {   // loops whose continue or back edge is folded away
int f1(int argc) {
    int flag = 1; if (argc > 5) flag = 1;
    int x = 0, n = 0;
    while (n < 4) { int old = x; x = x + 3; if (!flag) continue; if (n == 2) std::printf("two %d %d ", old, x); n++; }
    return x * 10 + n;
}
bool enabled(int m) { return m > 0 || m < -10; }
int step(int v) { return v < 5 ? v + 2 : v + 1; }
int f2(int argc) {
    int m = 4; if (argc > 5) m = 4;
    int x = 0, n = 0, keep = 0;
    while (n < 5) { int old = x; x = step(x); if (!enabled(m)) continue; if (n == 3) keep = old; n++; }
    return x * 100 + n * 10 + keep;
}
int f3(int argc) {
    int stop = 1; if (argc > 5) stop = 1;
    int i = argc, prev = -1;
    do { prev = i; i = i * 2 + 1; if (argc > 7) std::printf("x "); } while (!stop);
    return prev * 10 + i;
}
}
int main(int argc, char**) {
    std::printf("a1 %d\n", a::f1());
    std::printf("a2 %d\n", a::f2());
    std::printf("b1 %d\n", b::f1());
    std::printf("c1 %d\n", c::f1());
    std::printf("c2 %d\n", c::f2());
    std::printf("c3 %d\n", c::f3());
    std::printf("c4 %d\n", c::f4());
    std::printf("d1 %d\n", d::f1());
    std::printf("d2 %d\n", d::f2());
    std::printf("e1 %d\n", e::f1());
    std::printf("e2 %d\n", e::f2());
    std::printf("e3 %d\n", e::f3());
    std::printf("f1 %d\n", f::f1());
    std::printf("f2 %d\n", f::f2());
    std::printf("g1 %d\n", g::f1(argc));
    std::printf("g2 %d\n", g::f2(argc));
    std::printf("g3 %d\n", g::f3(argc));
    return 0;
}
