// static-object.cpp - the object expression of a static member's access is evaluated (row G54; 9.4/2, 5.2.5/1 and
// its footnote). "sideP()->si", "sideP()->st(2)" and "sideP()->sf(3)" with static members never called sideP: the
// static data member was taken by its name and the object dropped, and so was the object of a static member
// function's call. Now the object is evaluated and its value dropped, before the arguments of the call (cl's
// order), unless it only reads (a name, this, a member of those: no code, as before). The same for a static
// member or an enumerator folded as a constant ("sideP()->kc", "sideR().Red"), and a static member function
// named through an object is the function ("int (*f)(int) = gs.st;" was a null pointer).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: s1 static data members, functions and a static member of class type called with operator(),
// through a pointer, a reference and a class value; s2 constants and enumerators; s3 assignments, increments
// and addresses; s4 operator->, a template, sizeof (not evaluated), a qualified name, an overload set with a
// non-static member, a virtual base; s5 a static member function's address through an object.
// Strict C++98.
#include <cstdio>
namespace s1 {   // (1) static data members and functions through an object that a call gives
struct F { int k; F(int x) : k(x) {} int operator()(int a) const { return k + a; } };
struct S {
    static F sf;
    static int si;
    static int st(int a) { return a + 1; }
    int n;
    S() : n(1) {}
    ~S() { std::printf("s1 ~S\n"); }
};
F S::sf(30);
int S::si = 5;
S gs;
S* sideP() { std::printf("s1 side\n"); return &gs; }
S& sideR() { std::printf("s1 sideR\n"); return gs; }
S sideV() { std::printf("s1 sideV\n"); return S(); }
int n(int x) { std::printf("s1 n %d\n", x); return x; }
void run()
{
    std::printf("s1 %d\n", sideP()->si);
    std::printf("s1 %d\n", sideP()->st(2));
    std::printf("s1 %d\n", sideP()->sf(3));
    std::printf("s1 %d\n", sideR().sf(4));
    std::printf("s1 %d\n", sideP()->sf.k);
    std::printf("s1 %d\n", sideR().si);
    std::printf("s1 %d\n", sideR().st(7));
    std::printf("s1 %d\n", sideV().si);
    std::printf("s1 %d\n", sideV().st(9));
    std::printf("s1 %d\n", sideP()->st(n(10)));
    std::printf("s1 %d\n", gs.si + (&gs)->st(11) + gs.sf(1));
}
}

namespace s2 {   // (2) constants and enumerators
struct S {
    enum Col { Red = 3 };
    static const int kc = 4;
};
const int S::kc;
S gs;
S* sideP() { std::printf("s2 side\n"); return &gs; }
S& sideR() { std::printf("s2 sideR\n"); return gs; }
void run()
{
    std::printf("s2 %d\n", sideP()->kc);
    std::printf("s2 %d\n", sideP()->kc + 1);
    if (sideP()->kc) std::printf("s2 yes\n");
    std::printf("s2 %d\n", (int)sideR().Red);
    S::Col c = sideP()->Red;
    std::printf("s2 %d\n", (int)c);
    switch (sideP()->kc) { case 4: std::printf("s2 four\n"); break; default: std::printf("s2 other\n"); }
    int arr[3] = { 1, 2, 3 };
    std::printf("s2 %d\n", arr[sideP()->kc - 2]);
    std::printf("s2 %d\n", gs.kc + gs.Red);
}
}

namespace s3 {   // (3) assignments, increments and addresses
struct S { static int si; int n; };
int S::si = 5;
S gs[2];
int calls = 0;
S* sideP() { std::printf("s3 side\n"); ++calls; return &gs[0]; }
S& sideR() { std::printf("s3 sideR\n"); ++calls; return gs[0]; }
void run()
{
    sideP()->si = 6;
    std::printf("s3 %d\n", S::si);
    sideR().si += 2;
    std::printf("s3 %d\n", S::si);
    int* p = &sideP()->si;
    std::printf("s3 %d\n", *p);
    std::printf("s3 %d\n", sideP()->si++);
    std::printf("s3 %d\n", ++sideR().si);
    S* q = gs;
    std::printf("s3 %d\n", (q++)->si);
    std::printf("s3 %d\n", (int)(q - gs));
    int k = 0;
    std::printf("s3 %d\n", (k++, gs[0]).si + k);
    std::printf("s3 calls %d\n", calls);
}
}

namespace s4 {   // (4) operator->, a template, sizeof, a qualified name, overloads, a virtual base
struct V { static int vs; virtual ~V() {} };
int V::vs = 70;
struct S : virtual V {
    static int si;
    static int ov(int a) { return a + 100; }
    int ov(double) { return 7; }
    static int st(int a) { return a + 1; }
};
int S::si = 5;
S gs;
S* sideP() { std::printf("s4 side\n"); return &gs; }
struct SP { S* p; SP() : p(&gs) {} S* operator->() const { std::printf("s4 op->\n"); return p; } };
template<class T> int viaT(T* p) { return p->st(1) + p->si; }
void run()
{
    SP sp;
    std::printf("s4 %d\n", sp->si);
    std::printf("s4 %d\n", sp->st(6));
    std::printf("s4 %d\n", viaT(sideP()));
    std::printf("s4 %d\n", (int)sizeof(sideP()->si));
    std::printf("s4 %d\n", sideP()->S::si);
    std::printf("s4 %d\n", sideP()->ov(13));
    std::printf("s4 %d\n", sideP()->vs);
}
}

namespace s5 {   // (5) a static member function's address through an object
struct S { static int st(int a) { return a + 1; } static int su(int a) { return a + 2; } };
S gs;
void run()
{
    int (*f1)(int) = &gs.st;
    int (*f2)(int) = gs.su;
    S* p = &gs;
    int (*f3)(int) = p->st;
    std::printf("s5 %d %d %d\n", f1(1), f2(2), f3(3));
}
}

int main()
{
    s1::run();
    s2::run();
    s3::run();
    s4::run();
    s5::run();
    return 0;
}
