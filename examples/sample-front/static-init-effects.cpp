// static-init-effects.cpp - a static initialiser whose constant is reached through an object that does more than
// read is a dynamic initialisation (row G70; 9.4/2 and 5.2.5/1: the object expression of a static member's or an
// enumerator's access is evaluated, 3.6.2: an initialiser that is not a constant expression runs at start-up).
// "int g1 = sideP()->kc;" with kc a static const member was static data, and sideP was never called (row G54 had made
// the same access evaluate everywhere else); so were an array element, a block-scope static and a static member.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a namespace-scope variables (a static const member, an enumerator, through a reference, in arithmetic,
// an array's elements, a cast); b block-scope statics; c a static data member's definition;
// d the shapes that stay constant (an object that only reads, the skipped operand of && and ?:, sizeof); e a
// polymorphic class's static member reached through a virtual call's result.
// Strict C++98.
#include <cstdio>
int cnt = 0;
struct S {
    static int si;
    static const int kc = 7;
    enum { E = 5 };
    int m;
};
int S::si = 10;
S gs;
S* sideP() { std::printf("sideP %d\n", ++cnt); return &gs; }
S& sideR() { std::printf("sideR %d\n", ++cnt); return gs; }
namespace a {   // namespace scope
int g1 = sideP()->kc;
int g2 = sideR().E * 2;
int g3 = sideP()->kc + sideR().E;
int arr[3] = { sideP()->kc, 1, sideR().E };
long l1 = (long)sideR().kc;
}
namespace c {   // a static data member's definition
struct T { static int t1; static const int t2; };
int T::t1 = sideP()->kc * 10;
const int T::t2 = sideR().E + 100;
}
namespace d {   // constant: the object only reads, the operand is skipped, sizeof
int k0 = 0;
int n1 = gs.kc;
int n2 = (&gs)->E;
int n3 = 0 && sideP()->kc;
int n4 = 1 ? 3 : sideR().E;
int n5 = sizeof(sideP()->kc);
}
namespace e {   // through a virtual call
struct P { static const int pk = 42; virtual P* self() { std::printf("self\n"); return this; } virtual ~P() {} };
struct Q : P { P* self() { std::printf("Q::self\n"); return this; } };
Q gq;
P& rp = gq;
int e1 = rp.self()->pk;
}
int blockStatics() {
    static int s1 = sideP()->E;
    static int s2 = sideR().kc + 1;
    static int s3[2] = { sideP()->kc, sideR().E };
    return s1 * 1000 + s2 * 100 + s3[0] * 10 + s3[1];
}
int main() {
    std::printf("a %d %d %d %d %d %d %ld\n", a::g1, a::g2, a::g3, a::arr[0], a::arr[1], a::arr[2], a::l1);
    std::printf("c %d %d\n", c::T::t1, c::T::t2);
    std::printf("d %d %d %d %d %d\n", d::n1, d::n2, d::n3, d::n4, d::n5);
    std::printf("e %d\n", e::e1);
    std::printf("cnt %d\n", cnt);
    std::printf("b %d\n", blockStatics());
    std::printf("b %d\n", blockStatics());
    std::printf("cnt %d\n", cnt);
    return 0;
}
