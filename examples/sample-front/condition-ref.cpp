// condition-ref.cpp - a condition that declares a reference to a scalar tests the object it refers to (row G99; 6.4/2,
// 6.4/4): "int z = 0; if (int& y = z)" took the then branch and "switch (int& y = i)" never matched its case, as the
// address held by the reference was read as the value.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a if, while and for with an int&, a bool& and a pointer reference; b switch with an int&, a long long&
// (a value above 32 bits), an unsigned long long&, a char& and an enum reference; c a const reference to a
// converted temporary, a reference returned by a call and by a virtual call, an assignment through the reference.
// Strict C++98.
#include <cstdio>
enum E { E0, E1 = 5, E2 = 1000000 };
static int gi = 3;
int& pick(int k) { std::printf("pick%d ", k); return gi; }
struct P { int v; P() : v(0) {} virtual int& ref() { return v; } virtual ~P() {} };
struct PD : P { int w; PD() : w(7) {} int& ref() { return w; } };
int main() {
    // a
    int z = 0, one = 1;
    if (int& y = z) std::printf("a1 then %d\n", y); else std::printf("a1 else %d\n", y);
    if (int& y = one) std::printf("a2 then %d\n", y); else std::printf("a2 else %d\n", y);
    int n = 3, guard = 0;
    while (int& w = n) { std::printf("w%d ", w); --w; if (++guard > 5) break; }
    std::printf("a3 %d\n", n);
    bool f = false, t = true;
    if (bool& b = f) std::printf("a4 then\n"); else if (bool& b2 = t) std::printf("a4 else-then %d\n", b2 ? 1 : 0);
    int* nul = 0; int* p = &one;
    if (int*& q = nul) std::printf("a5 then\n"); else std::printf("a5 else\n");
    if (int*& q = p) std::printf("a6 then %d\n", *q);
    int k = 2;
    for (int c = 0; int& r = k; ++c) { std::printf("f%d ", c); r = 0; if (c > 5) break; }
    std::printf("a7 %d\n", k);
    // b
    int i = 5;
    switch (int& y = i) { case 5: std::printf("b1 five\n"); y = 6; break; default: std::printf("b1 other %d\n", y); }
    std::printf("b2 %d\n", i);
    long long ll = 0x500000001LL;
    switch (long long& y = ll) { case 1: std::printf("b3 low\n"); break; case 0x500000001LL: std::printf("b3 big\n"); break; default: std::printf("b3 other\n"); }
    unsigned long long ull = 0x8000000000000000ULL;
    switch (const unsigned long long& y = ull) { case 0: std::printf("b4 0\n"); break; case 0x8000000000000000ULL: std::printf("b4 high\n"); break; }
    char ch = (char)-2;
    switch (char& y = ch) { case -2: std::printf("b5 -2\n"); break; default: std::printf("b5 other %d\n", y); }
    E e = E2;
    switch (E& y = e) { case E0: std::printf("b6 E0\n"); break; case E2: std::printf("b6 E2\n"); break; default: std::printf("b6 other\n"); }
    // c
    double d = 0.0;
    if (const int& c = static_cast<int>(d + 2.5)) std::printf("c1 then %d\n", c); else std::printf("c1 else\n");
    if (const double& c = 0) std::printf("c2 then\n"); else std::printf("c2 else %.1f\n", c);
    switch (int& y = pick(1)) { case 3: std::printf("c3 three\n"); y = 4; break; default: std::printf("c3 other\n"); }
    if (int& y = pick(2)) std::printf("c4 %d\n", y);
    PD pd; P& rp = pd;
    switch (int& y = rp.ref()) { case 0: std::printf("c5 zero\n"); break; case 7: std::printf("c5 seven\n"); y = 8; break; }
    std::printf("c6 %d %d\n", pd.w, gi);
    return 0;
}
