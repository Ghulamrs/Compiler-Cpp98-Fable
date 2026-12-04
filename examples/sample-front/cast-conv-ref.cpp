// cast-conv-ref.cpp - a cast to a reference through a conversion function calls it (row G73; 5.2.9/2, 5.4/5: the cast
// initialises a reference "S& t(a);", 8.5.3/5: bound to the lvalue the conversion function returns; and row G90:
// a const reference bound to an lvalue a conversion function returns). "struct X { operator S&() const; };
// S& r = static_cast<S&>(a);" gave a reference to a itself, and "const int& y = z;" with "operator int&()" bound
// to z's first member: the code generator took the operand's address for a cast that is an lvalue.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The lines: 1 to 5 the row's (static_cast and a C-style cast, a member, a static member and a static member function
// through the result); 6 to 8 a const reference, a derived class's reference through a base cast, a C-style cast to
// the derived class; 9 to 13 row G90's (a const int& bound, a const int& parameter, a return of const int&, a
// static_cast to const int&, a const double& from a const object); 14 an assignment through the result.
// Strict C++98.
#include <cstdio>
struct S { static int si; static int st(int x) { std::printf("st %d\n", x); return x; } int m; S() : m(7) {} virtual int f() const { return 1; } virtual ~S() {} };
struct T : S { int f() const { return 2; } };
int S::si = 10;
S gs;
T gt;
struct X { operator S&() const { std::printf("conv\n"); return gs; } };
struct Y { operator T&() { std::printf("convT\n"); return gt; } };
struct Z { int pad, a; Z() : pad(-1), a(5) {} operator int&() { std::printf("convi\n"); return a; } operator const double&() const { static double d = 2.5; std::printf("convd\n"); return d; } };
int byref(const int& r) { return r; }
const int& retref(Z& z) { return z; }
int main() {
    X a; Y y; Z z; const Z cz;
    S& r = static_cast<S&>(a); std::printf("1 %d\n", &r == &gs);
    int q = static_cast<S&>(a).m; std::printf("2 %d\n", q);
    q = static_cast<S&>(a).si; std::printf("3 %d\n", q);
    q = static_cast<S&>(a).st(1); std::printf("4 %d\n", q);
    q = ((S&)a).si; std::printf("5 %d\n", q);
    const S& cr = (const S&)a; std::printf("6 %d %d\n", &cr == &gs, cr.f());
    S& rs = static_cast<S&>(y); std::printf("7 %d %d\n", &rs == &gt, rs.f());
    T& rt = (T&)y; std::printf("8 %d\n", &rt == &gt);
    const int& ci = z; std::printf("9 %d\n", ci);
    std::printf("10 %d\n", byref(z));
    std::printf("11 %d\n", retref(z));
    const int& c2 = static_cast<const int&>(z); std::printf("12 %d\n", c2);
    const double& dr = cz; std::printf("13 %g\n", dr);
    static_cast<S&>(a).m = 9; std::printf("14 %d\n", gs.m);
    return 0;
}
