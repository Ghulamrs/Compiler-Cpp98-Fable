// member-ref-temp.cpp - a const reference member to a scalar whose mem-initialiser needs a temporary is bound to one
// that lives until the constructor ends (row G101; 8.5.3/5, 12.2/5): "struct H { const double& d; const int& k;
// H(int& i) : d(i), k(7) {} };" bound the value itself as an address and stopped with an access violation, and
// "const int& i; H1(X& x) : i(x)" with X::operator int() bound x's bytes.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a an lvalue of another type, a literal, a function's result by value, an lvalue of the type and a
// function's reference result (bound directly: a later change shows through them, not through a temporary); b
// char, bool, float, long long and enum references from other types; c conversion functions by value and by
// reference to another type; d a class template, a base's constructor, a polymorphic class.
// Strict C++98.
#include <cstdio>
enum E { E0, E1 = 5 };
int seven() { return 7; }
int gi = 40;
int& refg() { return gi; }
struct X { int v; X() : v(20) {} operator int() const { std::printf("X->int "); return v + 1; } };
struct R { int a; R() : a(5) {} operator int&() { std::printf("R->int& "); return a; } };
struct H {
    const double& d; const int& k; const int& c; int& g; const long& l; const int& f;
    H(int& i) : d(i), k(7), c(seven()), g(refg()), l(i), f(i) {
        std::printf("a1 %g %d %d %d %ld %d\n", d, k, c, g, l, f);
        i = 9; gi = 41;
        std::printf("a2 %g %d %ld %d\n", d, f, l, g);
    }
};
struct B {
    const char& ch; const bool& bo; const float& fl; const long long& ll; const int& en;
    B(int n) : ch('q'), bo(n), fl(n), ll(n * 1000000), en(E1) {
        std::printf("b1 %c %d %g %lld %d\n", ch, bo ? 1 : 0, fl, ll, en);
    }
};
struct C {
    const int& i; const double& d; const long& l;
    C(X& x, R& r) : i(x), d(r), l(r) { std::printf("\nc1 %d %g %ld\n", i, d, l); r.a = 6; std::printf("c2 %g %ld %d\n", d, l, static_cast<int&>(r)); }
};
template<class T> struct TH { const T& t; const double& d; TH(int v) : t(v), d(t) { std::printf("d1 %g %g\n", static_cast<double>(t), d); } };
struct Base { const short& s; Base(int v) : s(v) { std::printf("d2 %d ", s); } };   // (s is read in its constructor only)
struct Der : Base { const int& k; Der(int v) : Base(v + 1), k(v) { std::printf("%d\n", k); } };
struct P { const int& k; int kv; P() : k(seven()), kv(k) {} virtual int get() const { return kv; } virtual ~P() {} };   // (k is read in the constructor only)
struct Q : P { int get() const { return kv + 1000; } };
int main() {
    // a
    int i = 3; H h(i);
    // b
    B b(2);
    // c
    X x; R r; C c(x, r);
    // d
    TH<long> th(12);
    Der dr(30);
    Q q; const P& rp = q; std::printf("d3 %d\n", rp.get());
    return 0;
}
