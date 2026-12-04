// extern-const-def.cpp - a declaration with extern and an initialiser is a definition (row G97; 3.1/2, 7.1.1/6:
// extern gives a const object external linkage). "extern const int k = 3;" was never emitted: &k did not link (an
// unresolved ?k@@3HB), and "extern const int c5 = sideR().kc;" never called sideR.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a extern const scalars, their addresses, a reference and a pointer to one, an array bound; b an
// array and a class object; c initialisers through an object that does more than read; d a polymorphic class's
// object; e a non-const extern definition.
// Strict C++98.
#include <cstdio>
int cnt = 0;
struct S { static const int kc = 7; enum { E = 5 }; int m; };
S gs;
S* sideP() { std::printf("sideP %d\n", ++cnt); return &gs; }
S& sideR() { std::printf("sideR %d\n", ++cnt); return gs; }
// a
extern const int k = 3;
extern const double kd = 2.5;
extern const char kc2 = 'x';
const int* const pk = &k;
const int& rk = k;
int arr[k];
// b
extern const int tab[3] = { 1, 2, 3 };
struct Pt { int x, y; Pt(int a, int b) : x(a), y(b) { std::printf("Pt %d %d\n", a, b); } };
extern const Pt origin(4, 5);
// c
extern const int c5 = sideR().kc;
extern const int c6 = sideP()->E * 2;
// d
struct Shape { virtual int area() const { return 0; } virtual ~Shape() {} };
struct Sq : Shape { int s; Sq(int x) : s(x) {} int area() const { return s * s; } };
extern const Sq unit(3);
// e
extern int counter = 40;
int main() {
    std::printf("a %d %g %c %d %d %d %d\n", k, kd, kc2, *pk, rk, (int)(sizeof(arr) / sizeof(arr[0])), pk == &k);
    std::printf("b %d %d %d %d %d\n", tab[0], tab[2], origin.x, origin.y, &tab[1] - &tab[0]);
    std::printf("c %d %d\n", c5, c6);
    const Shape& sh = unit;
    std::printf("d %d\n", sh.area());
    ++counter;
    std::printf("e %d\n", counter);
    std::printf("cnt %d\n", cnt);
    return 0;
}
