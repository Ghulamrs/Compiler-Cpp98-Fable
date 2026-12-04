// conv-bases.cpp - the conversion functions of a class's bases are candidates beside its own (row G58; 13.3.1.5,
// 12.3.2/5: a conversion function hides only a base's to the same type). "struct B { operator double() const; };
// struct D : B { operator int() const; }; double x = D();" called D::operator int: a base's conversion functions
// were looked at only when the class's own could not convert at all. And "using B::operator int;" was S101 (the
// name was looked up as "operator"); now it names B's conversion function to int, however the type is written, and
// the class's own conversion function to the same type hides it, declared before or after it (7.3.3/12).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a the row's; b hiding by the same type, through a typedef; c virtual conversion functions; d two
// levels; e using-declarations of conversion functions (before and after the own one, through typedefs of the base
// and of the type); f class and pointer targets; g a class target from a base beside a derived class's one to a
// derived class; h bool and pointer conversions in conditions.
// Strict C++98.
#include <cstdio>
namespace a {   // the row's
struct B { operator double() const { return 15.5; } };
struct D : B { operator int() const { return 24; } };
}
namespace b {   // hidden: the same type in the derived class
struct B { operator int() const { return 1; } operator long() const { return 2; } };
struct D : B { operator int() const { return 3; } };
typedef int I1;
struct E : B { operator I1() const { return 4; } };
}
namespace c {   // virtual conversion functions
struct B { virtual operator int() const { return 10; } virtual operator double() const { return 10.5; } virtual ~B() {} };
struct D : B { operator int() const { return 20; } };
}
namespace d {   // two levels, two bases
struct A { operator char() const { return 'a'; } };
struct B : A { operator long() const { return 5; } };
struct C { operator float() const { return 2.5f; } };
struct D : B { operator short() const { return 7; } };
}
namespace e {   // using-declaration of a base's conversion function
struct B { operator int() const { return 31; } };
struct D : B { using B::operator int; operator double() const { return 32.5; } };
}
namespace f {   // a class target and a pointer target
struct T { int t; T(int x) : t(x) {} };
struct B { operator T() const { return T(41); } operator const char*() const { return "base"; } };
struct D : B { operator int*() const { return 0; } };
}
namespace u {   // more using-declarations
struct B { operator int() const { return 1; } operator double() const { return 0.5; } };
struct D : B { using B::operator int; operator int() const { return 2; } };
struct E : B { operator int() const { return 3; } using B::operator int; };
typedef B Base;
struct F : Base { using Base::operator double; operator int() const { return 4; } };
typedef char* P;
struct G { operator char*() const { static char s[] = "g"; return s; } };
struct H : G { using G::operator P; operator int() const { return 6; } };
}
namespace g {   // a class target
struct T { int v; T(int x) : v(x) {} };
struct U : T { U(int x) : T(x) {} };
struct B { operator T() const { return T(1); } };
struct D : B { operator U() const { return U(2); } };
struct E : B { };
void f(T t) { std::printf("g f %d\n", t.v); }
T gg() { return E(); }
T hh() { return D(); }
}
namespace h {   // bool and a pointer
struct B { operator bool() const { std::printf("B::bool "); return false; } };
struct D : B { operator int*() const { std::printf("D::int* "); static int k; return &k; } };
}
void takeD(double v) { std::printf("takeD %g\n", v); }
void takeL(long v) { std::printf("takeL %ld\n", v); }
int main()
{    a::D ad;
    double x = ad;
    std::printf("1 %g\n", x);
    takeD(ad);
    b::D bd; b::E be;
    int i1 = bd; long l1 = bd; int i2 = be;
    std::printf("2 %d %ld %d\n", i1, l1, i2);
    c::D cd; const c::B& cb = cd;
    int i3 = cb; double x3 = cb; double x4 = cd;
    std::printf("3 %d %g %g\n", i3, x3, x4);
    d::D dd;
    long l4 = dd; short s4 = dd; char c4 = dd;
    std::printf("4 %ld %d %c\n", l4, (int)s4, c4);
    takeL(dd);
    e::D ed;
    int i5 = ed; double x5 = ed;
    std::printf("5 %d %g\n", i5, x5);
    f::D fd;
    f::T t = fd; const char* s = fd;
    std::printf("6 %d %s\n", t.t, s);
        u::D ud; u::E ue; u::F uf; u::H uh;
    int ua = ud; int ub = ue; double uc = uf; int ug = uf; char* us = uh; int uk = uh;
    std::printf("7 %d %d %g %d %s %d\n", ua, ub, uc, ug, us, uk);
    g::T ga = g::D(); g::T gb = g::E();
    std::printf("8 %d %d\n", ga.v, gb.v);
    g::f(g::D()); g::f(g::E());
    std::printf("9 %d %d\n", g::gg().v, g::hh().v);
    h::D hd; int hx = 1;
    if (hd) std::printf("t\n"); else std::printf("f\n");
    std::printf("%d\n", (int)!hd);
    std::printf("%d\n", (int)(hd && hx));
    std::printf("%d\n", hd ? 1 : 2);
    bool hb = hd; std::printf("%d\n", (int)hb);
    return 0;
}