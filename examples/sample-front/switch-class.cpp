// switch-class.cpp - a switch's condition of class type is converted by its conversion function to an integral or
// enumeration type (row G87; 6.4.2/2, 13.3.1.5: a base's conversion function too). A condition that declares a class
// variable ("switch (D d = D(2))") took the first scalar conversion function of the class's own members (none for D:
// the switch went on 0; E::operator double beside B::operator int), and "switch (d)" was refused.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a a base's conversion function, beside a derived class's one to double; b results of char, an enum and
// int&; c const and non-const conversion functions, a const variable and a const reference; d switch (x) on an
// object, a temporary and a reference, the variable destroyed after the body; e a virtual conversion function through
// a reference, a template.
// Strict C++98.
#include <cstdio>
struct B { int n; B(int k) : n(k) {} operator int() const { std::printf("B::int "); return n; } };
struct D : B { D(int k) : B(k) {} };
struct E : B { E(int k) : B(k) {} operator double() const { std::printf("E::double "); return 9.0; } };
enum Colour { red, green, blue };
struct Ch { char c; Ch(char k) : c(k) {} operator char() const { std::printf("Ch::char "); return c; } };
struct En { Colour c; En(Colour k) : c(k) {} operator Colour() const { std::printf("En::Colour "); return c; } };
int store = 2;
struct Rf { operator int&() { std::printf("Rf::int& "); return store; } };
struct Cv {
    int v;
    Cv(int k) : v(k) {}
    operator int() { std::printf("Cv::int "); return v; }
    operator int() const { std::printf("Cv::int const "); return v + 1; }
};
struct Tr {
    int v;
    Tr(int k) : v(k) { std::printf("Tr(%d) ", k); }
    Tr(const Tr& o) : v(o.v) { std::printf("Tr copy "); }
    ~Tr() { std::printf("~Tr(%d) ", v); }
    operator long() const { std::printf("Tr::long "); return v; }
};
struct V {
    virtual operator int() const { std::printf("V::int "); return 1; }
    virtual ~V() {}
};
struct W : V { operator int() const { std::printf("W::int "); return 2; } };
template <class T> int pick(int k) {
    switch (T t = T(k)) { case 1: return 10; case 2: return 20; default: return 30; }
}
const char* word(int k) { return k == 1 ? "one" : k == 2 ? "two" : k == 9 ? "nine" : "other"; }
int main() {
    // a
    switch (D d = D(2)) { case 1: std::printf("one\n"); break; case 2: std::printf("two\n"); break; default: std::printf("other\n"); }
    switch (E e = E(1)) { case 1: std::printf("one\n"); break; case 9: std::printf("nine\n"); break; default: std::printf("other\n"); }
    switch (B b = B(9)) { case 9: std::printf("nine\n"); break; default: std::printf("other\n"); }
    // b
    switch (Ch c = Ch('x')) { case 'x': std::printf("x\n"); break; default: std::printf("other\n"); }
    switch (En en = En(blue)) { case red: std::printf("red\n"); break; case blue: std::printf("blue\n"); break; default: std::printf("other\n"); }
    switch (Rf r = Rf()) { case 2: std::printf("two\n"); break; default: std::printf("other\n"); }
    // c
    switch (Cv c1 = Cv(1)) { case 1: std::printf("one\n"); break; case 2: std::printf("two\n"); break; default: std::printf("other\n"); }
    switch (const Cv c2 = Cv(1)) { case 1: std::printf("one\n"); break; case 2: std::printf("two\n"); break; default: std::printf("other\n"); }
    Cv cv(1);
    switch (const Cv& c3 = cv) { case 1: std::printf("one\n"); break; case 2: std::printf("two\n"); break; default: std::printf("other\n"); }
    // d
    D dx(1);
    switch (dx) { case 1: std::printf("one\n"); break; default: std::printf("other\n"); }
    switch (E(2)) { case 2: std::printf("two\n"); break; default: std::printf("other\n"); }
    const Cv& rc = cv;
    switch (rc) { case 2: std::printf("two\n"); break; default: std::printf("other\n"); }
    switch (cv) { case 1: std::printf("one\n"); break; default: std::printf("other\n"); }
    for (int i = 1; i <= 3; ++i) {
        switch (Tr t = Tr(i)) { case 1: std::printf("one "); break; case 2: std::printf("two "); continue; default: std::printf("other "); }
        std::printf("end %d\n", i);
    }
    std::printf("\n");
    // e
    W w;
    switch (const V& rv = w) { case 1: std::printf("one\n"); break; case 2: std::printf("two\n"); break; default: std::printf("other\n"); }
    const V& rv2 = w;
    switch (rv2) { case 2: std::printf("two\n"); break; default: std::printf("other\n"); }
    std::printf("\n%d %d\n", pick<D>(1), pick<E>(2));
    std::printf("%s\n", word(pick<B>(3) / 10));
    return 0;
}
