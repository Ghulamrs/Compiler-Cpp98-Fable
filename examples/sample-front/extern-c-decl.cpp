// extern-c-decl.cpp - a variable declared by extern "C" without braces and without an initialiser is declared, not
// defined (row G110; 7.5/7: as if it said extern): "extern "C" int c1;" was emitted as a definition, so a later
// "extern "C" { int c1 = f(); }" ran its initialiser at the declaration's place, and two units declaring c1 defined
// it twice. extern "C" { int c3; } stays a definition.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a a declaration read before the definition's initialiser runs (zero, as cl's), the definition in
// braces later; b a braced definition without an initialiser, one with extern in braces, one with an initialiser
// without braces; c an array and a class object declared first and defined later; d a polymorphic class.
// Strict C++98.
#include <cstdio>
int f() { std::printf("f "); return 7; }
int g() { std::printf("g "); return 8; }
struct P { int a, b; P() : a(4), b(5) { std::printf("P "); } virtual int sum() const { return a + b; } virtual ~P() {} };
struct Q : P { int sum() const { return a * b; } };
extern "C" int c1;
extern "C" int arr[];
extern "C" Q qq;
int before = c1 + 1;
int sizeBefore = arr[1] + 10;
extern "C" { int c1 = f(); }
extern "C" { int c3; }
extern "C" int c4 = g();
extern "C" { extern int c5; int c6; }
int c5 = 5;
extern "C" { int arr[3] = { 1, 2, 3 }; }
extern "C" { Q qq; }
int main() {
    std::printf("\n");
    // a
    std::printf("a1 %d %d\n", before, c1);
    // b
    std::printf("b1 %d %d %d %d\n", c3, c4, c5, c6);
    // c
    std::printf("c1 %d %d\n", sizeBefore, arr[2]);
    // d
    const P& rp = qq; std::printf("d1 %d\n", rp.sum());
    return 0;
}
