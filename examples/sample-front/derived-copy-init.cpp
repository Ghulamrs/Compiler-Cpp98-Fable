// Row G195: the copy-initialisation of a class from an object of a class derived from it is a call of the constructor
// overload resolution chooses among the converting constructors (8.5/14, 13.3.1.3): with B(const B&) beside
// B(const D&), `B b = d;`, an argument by value and `return d;` call B(const D&), the exact match (they copied the base
// part by B(const B&)). An explicit constructor is not one of them (12.3.1/2); without another constructor the base
// part is copied as before. Also through a private base and an ambiguous one, where no conversion to the base is made.
// (A handler `catch (B b)` for a thrown D copies by B(const B&), as cl's tables do; 15.3/16 would take B(const D&).)
#include <cstdio>
struct D4;
struct B4 { char how; B4() : how('0') {} B4(const B4&) : how('b') {} B4(const D4&) : how('d') {} };
struct D4 : B4 { D4() {} D4(const D4& o) : B4(o) { how = 'c'; } };
static char take4(B4 b) { return b.how; }
static char ref4(const B4& b) { return b.how; }
static B4 ret4(const D4& d) { return d; }
// an explicit one: not for copy-initialisation
struct D5;
struct B5 { char how; B5() : how('0') {} B5(const B5&) : how('b') {} explicit B5(const D5&) : how('x') {} };
struct D5 : B5 { };
static char take5(B5 b) { return b.how; }
// the default copy constructor only
struct B6 { char how; B6() : how('0') {} };
struct D6 : B6 { D6() { how = '6'; } };
static char take6(B6 b) { return b.how; }
// non-const reference beside the copy constructor
struct D7;
struct B7 { char how; B7() : how('0') {} B7(const B7&) : how('b') {} B7(D7&) : how('n') {} };
struct D7 : B7 { };
static char take7(B7 b) { return b.how; }
// a middle class
struct M8;
struct B8 { char how; B8() : how('0') {} B8(const B8&) : how('b') {} B8(const M8&) : how('m') {} };
struct M8 : B8 { };
struct D8 : M8 { };
static char take8(B8 b) { return b.how; }
// a default argument
struct D9;
struct B9 { char how; B9() : how('0') {} B9(const B9&) : how('b') {} B9(const D9&, int k = 2) : how(static_cast<char>('0' + k)) {} };
struct D9 : B9 { };
static B9 ret9(D9& d) { return d; }
// a template constructor: exact for any derived class
struct B10 { char how; B10() : how('0') {} B10(const B10&) : how('b') {} template <class U> B10(const U&) : how('t') {} };
struct D10 : B10 { };
static char take10(B10 b) { return b.how; }
struct DP;
struct BP { char how; BP() : how('0') {} BP(const BP&) : how('b') {} BP(const DP&) : how('p') {} };
struct DP : private BP { };
static char takeP(BP b) { return b.how; }
struct DA;
struct BA { char how; BA() : how('0') {} BA(const BA&) : how('b') {} BA(const DA&) : how('a') {} };
struct L : BA { };
struct R : BA { };
struct DA : L, R { };
static char takeA(BA b) { return b.how; }
int main()
{
    { D4 d; const D4 cd; B4 a = d; B4 b(d); const B4& r = d; B4 e; e = d; B4 c = cd;
      std::printf("%c%c%c%c%c%c%c%c D4\n", a.how, b.how, r.how, take4(d), ref4(d), ret4(d).how, e.how, c.how); }
    { D5 d; B5 a = d; B5 b(d); std::printf("%c%c%c D5\n", a.how, b.how, take5(d)); }
    { D6 d; B6 a = d; std::printf("%c%c D6\n", a.how, take6(d)); }
    { D7 d; const D7 cd = D7(); B7 a = d; B7 b = cd; std::printf("%c%c%c%c D7\n", a.how, b.how, take7(d), take7(cd)); }
    { D8 d; M8 m; B8 a = d; B8 b = m; std::printf("%c%c%c%c D8\n", a.how, b.how, take8(d), take8(m)); }
    { D9 d; B9 a = d; std::printf("%c%c D9\n", a.how, ret9(d).how); }
    { D10 d; B10 a = d; B10 b(d); std::printf("%c%c%c D10\n", a.how, b.how, take10(d)); }
    try { D4 d; throw d; } catch (D4 b) { std::printf("%c caught D4 by value\n", b.how); }
    try { throw B4(D4()); } catch (B4 b) { std::printf("%c thrown B4(D4())\n", b.how); }
    { DP d; BP a = d; std::printf("%c%c private base\n", a.how, takeP(d)); }
    { DA d; BA a = d; std::printf("%c%c ambiguous base\n", a.how, takeA(d)); }
    return 0;
}
