// cast-conv-temp.cpp - a cast to a const reference through a conversion function whose result the cast cannot refer to
// is bound to a temporary of the result, converted to the cast's type (row G94; 5.2.9/2, 8.5.3/5), and a reference
// member's mem-initialiser through a conversion function returning a reference calls it (12.6.2). The casts took the
// operand's own address (a result by value) or read the function's int as a double (a reference to another type),
// and "Holder(R& r) : i(r)" bound the member to r itself.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a a reference to another scalar type (double, long long, bool, unsigned, an enum's to int); b a scalar
// by value; c a class by value, bound to a reference (the temporary lives as long as it), used in the full expression,
// a derived class's result for a base; d mem-initialisers of const reference members; e a virtual conversion function
// through a reference, a template.
// Strict C++98.
#include <cstdio>
enum Colour { red, green, blue };
struct Z {
    int pad, a;
    Z() : pad(-1), a(0x141) {}
    operator int&() { std::printf("Z->int& "); return a; }
};
struct ZE { Colour c; ZE() : c(blue) {} operator Colour&() { std::printf("ZE->Colour& "); return c; } };
struct ZC { int a; ZC() : a(2) {} operator const int&() const { std::printf("ZC->const int& "); return a; } };
struct S {
    int m;
    S(int v) : m(v) { std::printf("S(%d) ", v); }
    S(const S& o) : m(o.m) { std::printf("S copy "); }
    ~S() { std::printf("~S(%d) ", m); }
};
struct T : S { T(int v) : S(v) {} };
struct X {
    int pad, v;
    X() : pad(-1), v(20) {}
    operator S() const { std::printf("X->S "); return S(v); }
    operator int() const { std::printf("X->int "); return v + 1; }
};
struct Y { int pad; Y() : pad(-5) {} operator T() const { std::printf("Y->T "); return T(30); } };
struct R { int pad, a; R() : pad(-1), a(5) {} operator int&() { std::printf("R->int& "); return a; } };
struct Holder {
    const int& i;
    int w;
    Holder(R& r) : i(r), w(0) { std::printf("Holder %d ", i); }
};
struct V {
    virtual operator long() const { std::printf("V->long "); return 7; }
    virtual ~V() {}
};
struct W : V { operator long() const { std::printf("W->long "); return 8; } };
template <class T2> double asDouble(Z& z) { const T2& t = static_cast<const T2&>(z); return (double)t; }
int main() {
    Z z; ZE ze; ZC zc;
    // a
    const double& d1 = static_cast<const double&>(z); std::printf("a1 %g\n", d1);
    const long long& l2 = (const long long&)z; std::printf("a2 %lld\n", l2);
    const bool& b3 = static_cast<const bool&>(z); std::printf("a3 %d\n", (int)b3);
    const unsigned& u4 = static_cast<const unsigned&>(z); std::printf("a4 %u %d\n", u4, (const void*)&u4 == (const void*)&z.a);
    const int& i5 = static_cast<const int&>(ze); std::printf("a5 %d\n", i5);
    const double& d6 = (const double&)zc; std::printf("a6 %g\n", d6);
    std::printf("a7 %g\n", static_cast<const double&>(z) / 2);
    // b
    X x;
    const int& i7 = static_cast<const int&>(x); std::printf("b1 %d %d\n", i7, (const void*)&i7 == (const void*)&x);
    const int& i8 = (const int&)x; std::printf("b2 %d\n", i8);
    std::printf("b3 %d\n", static_cast<const int&>(x) + 1);
    // c
    {
        const S& r = static_cast<const S&>(x);
        std::printf("c1 %d %d\n", r.m, (const void*)&r == (const void*)&x);
    }
    std::printf("\n");
    {
        const S& r = (const S&)x;
        std::printf("c2 %d\n", r.m);
    }
    std::printf("\n");
    std::printf("c3 %d\n", static_cast<const S&>(x).m);
    std::printf("c4 %d\n", ((const S&)x).m);
    Y y;
    {
        const S& r = static_cast<const S&>(y);
        std::printf("c5 %d\n", r.m);
    }
    std::printf("\n");
    // d
    R rr;
    Holder h(rr);
    std::printf("d1 %d %d\n", h.i, &h.i == &rr.a);
    rr.a = 9;
    std::printf("d2 %d\n", h.i);
    // e
    W w; const V& rv = w;
    const long& l9 = static_cast<const long&>(rv); std::printf("e1 %ld\n", l9);
    std::printf("e2 %g %g\n", asDouble<double>(z), asDouble<short>(z));
    return 0;
}
