// ctor-convert.cpp - an implicit conversion to a class through a converting constructor takes the constructor
// overload resolution chooses (row G182; 8.5/14, 13.3.1.4: the candidates are the converting constructors of the
// class, 13.3.3: the best is the one whose parameter the operand converts to best). The IR generator chose a
// constructor itself where the object is built: one whose parameter is of the operand's type, else of a base class
// of it, else "arithmetic with arithmetic, pointer with pointer", the first declared. So "Str t = 0;" with
// "Str(const char*)", "Bl t = p;" with "Bl(bool)" and a pointer, and "Pm t = 0;" with a pointer to member matched
// none and left the object unbuilt, as an argument, a returned value and a const reference's temporary did; a float
// took "S(int)" before "S(double)", a const U "Two(U&)" before "Two(const U&)", a Dn* "PB(const void*)" before
// "PB(const Bs*)". The operand of an implicit copy assignment operator that needs a constructor had its value taken
// for an object's address ("s = 7;" stopped the program). The choice follows 13.3.3.2/4 where a pointer converts to
// bool and to a pointer (the pointer wins), takes a constructor template's specialisation that fits the operand
// better than an ordinary constructor, and is made for the arguments of calls through pointers to functions too.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a a null pointer constant and a pointer to bool; b the best of several constructors; c explicit
// constructors, reference parameters, pointers to a base; d aggregates, members, assignments, objects and references
// of namespace scope; e an operand of a conditional; f class templates and constructor templates; g constructions
// and destructions counted, virtual functions; h calls through pointers and references to functions and pointers
// to member functions.
// Strict C++98.
#include <cstdio>
struct Str { const char* p; int n; Str(const char* s) : p(s), n(0) { if (s) while (s[n]) ++n; else n = -1; } };
struct Bl { bool b; Bl(bool x) : b(x) {} };
struct Pm { int Str::* pm; Pm(int Str::* q) : pm(q) {} };
struct S {
    int m; char how;
    S(int v) : m(v), how('i') {}
    S(double v) : m(static_cast<int>(v * 10)), how('d') {}
};
struct L3 {
    char how;
    L3(long) : how('l') {}
    L3(const char*) : how('p') {}
    L3(double) : how('d') {}
};
enum E { e0, e7 = 7 };
struct U { int u; U() : u(4) {} };
struct Two { char how; Two(U&) : how('n') {} Two(const U&) : how('c') {} };
struct Bs { int b; Bs() : b(1) {} };
struct Dn : Bs { };
struct Dd : Dn { };
struct PB { char how; PB(const void*) : how('v') {} PB(const Bs*) : how('b') {} PB(const Dn*) : how('d') {} };
struct RB { char how; RB(const Bs&) : how('b') {} RB(const Dn&) : how('d') {} };
struct Ex { char how; explicit Ex(int) : how('i') {} Ex(double) : how('d') {} };
template <class T> struct Box { T v; char how; Box(T x) : v(x), how('t') {} Box(const char*) : v(), how('p') {} };
struct BV { char how; BV(bool) : how('b') {} BV(const void*) : how('v') {} };
struct Any { char how; Any(double) : how('d') {} template <class U> Any(const U&) : how('t') {} };
static int gi[4];
static int made = 0, gone = 0;
struct Cnt {
    int v; char how;
    Cnt(int x) : v(x), how('i') { ++made; }
    Cnt(double x) : v(static_cast<int>(x * 10)), how('d') { ++made; }
    Cnt(const Cnt& o) : v(o.v), how(o.how) { ++made; }
    ~Cnt() { ++gone; }
};
struct V {
    int v;
    V(int x) : v(x) {}
    V(double x) : v(static_cast<int>(x * 100)) {}
    virtual ~V() {}
    virtual int get() const { return v; }
};
struct W : V {
    W(long x) : V(static_cast<int>(x) + 1) {}
    W(const char* s) : V(s ? 2 : 3) {}
    virtual int get() const { return v * 2; }
};
static int useStr(const Str& s) { return s.n; }
static int valStr(Str s) { return s.n; }
static int useBl(const Bl& b) { return b.b; }
static int valBl(Bl b) { return b.b; }
static char useS(const S& s) { return s.how; }
static char valS(S s) { return s.how; }
static Str retStr() { return 0; }
static S retS(float f) { return f; }
static Bl retBl(int* p) { return p; }
static char useTwo(const Two& t) { return t.how; }
static char valTwo(Two t) { return t.how; }
static char useCnt(const Cnt& c) { return c.how; }
static char valCnt(Cnt c) { return c.how; }
static Cnt retCnt(float f) { return f; }
static char valBV(BV b) { return b.how; }
static char useAny(const Any& a) { return a.how; }
static int ptrStr(Str s) { return s.n; }
static char ptrS(S s) { return s.how; }
struct Mf { char m(S s) { return s.how; } int z(const Str& s) { return s.n; } };
static int useV(const V& v) { return v.get(); }
static int useW(const W& w) { return w.get(); }
struct Agg { Str s; S t; };
struct Hm { Str s; S t; Hm(float f) : s(0), t(f) {} };
struct Hr { const Str& a; const S& b; int k; Hr(float f) : a(0), b(f), k(1) { std::printf("%d %c ", a.n, b.how); } };
static Str gs = 0;
static const Str& gr = 0;
static S gf = 1.5f;
static const S& grf = 2.5f;
int main() {
    std::setvbuf(stdout, 0, _IONBF, 0);
    int* p = &gi[0]; int* z = 0; float f = 1.5f; short sh = 3; char ch = 'c'; bool bo = true; bool no = false;
    // a
    { Str t = 0; const Str& r = 0; Str d(0); std::printf("a %d %d %d %d %d %d str\n", t.n, r.n, d.n, useStr(0), valStr(0), retStr().n); }
    { Bl t = p; const Bl& r = p; Bl u = z; std::printf("a %d %d %d %d %d %d %d bool\n", t.b, r.b, u.b, useBl(p), valBl(p), valBl(z), retBl(p).b); }
    { Pm t = 0; const Pm& r = 0; std::printf("a %d %d pm\n", t.pm == 0, r.pm == 0); }
    // b
    { S s = f; const S& r = f; S t(f); std::printf("b %d%c %d%c %d%c %c %c %c%d float\n", s.m, s.how, r.m, r.how, t.m, t.how, useS(f), valS(f), retS(f).how, retS(f).m); }
    { S a = sh; S b = ch; S c = bo; S d = e7; S e = 2.5; S g = 7; std::printf("b %c %c %c %c %c %c promotions\n", a.how, b.how, c.how, d.how, e.how, g.how); }
    { L3 a = 0L; L3 b = "x"; L3 c = 1.5f; std::printf("b %c %c %c three\n", a.how, b.how, c.how); }
    // c
    { Ex a = 1; Ex b = 1.5; Ex c(1); std::printf("c %c %c %c explicit\n", a.how, b.how, c.how); }
    { U u; const U cu; Two a = u; Two b = cu; const Two& r = u; const Two& q = cu; std::printf("c %c %c %c %c %c %c %c references\n", a.how, b.how, r.how, q.how, useTwo(u), valTwo(u), valTwo(cu)); }
    { Dd dd; Dn dn; Bs bs; int i = 0; PB a = &dd; PB b = &dn; PB c = &bs; PB d = &i; RB e = dd; RB g = dn; RB h = bs; std::printf("c %c %c %c %c %c %c %c bases\n", a.how, b.how, c.how, d.how, e.how, g.how, h.how); }
    { int i = 0; const int* cp = &i; BV a = &i; BV b = cp; BV c = bo; const BV& r = &i; std::printf("c %c %c %c %c %c bool\n", a.how, b.how, c.how, r.how, valBV(&i)); }
    // d
    { Agg a = { 0, f }; Str arr[2] = { 0, "ab" }; S sa[3] = { f, 2, 2.5 }; std::printf("d %d %c %d %d %c%c%c aggregates\n", a.s.n, a.t.how, arr[0].n, arr[1].n, sa[0].how, sa[1].how, sa[2].how); }
    { Hm h(f); std::printf("d %d %c ", h.s.n, h.t.how); Hr r(f); std::printf("members\n"); }
    { Str t = "abc"; t = 0; S s = 1; s = f; std::printf("d %d %c assigned\n", t.n, s.how); }
    std::printf("d %d %d %c %c namespace scope\n", gs.n, gr.n, gf.how, grf.how);
    // e
    { Str s("abc"); const Str& a = bo ? s : 0; const Str& b = no ? s : 0; Str c = no ? 0 : s; S x(1); S d = no ? x : f; S e = bo ? f : x; std::printf("e %d %d %d %c %c conditional\n", a.n, b.n, c.n, d.how, e.how); }
    // f
    { Box<double> a = 1.5f; Box<double> b = "x"; Box<long> c = sh; const Box<long>& d = 4; std::printf("f %c %c %c %c%ld templates\n", a.how, b.how, c.how, d.how, d.v); }
    { Any a = 5; Any b = 2.5; Any c = f; std::printf("f %c %c %c %c %c constructor templates\n", a.how, b.how, c.how, useAny(sh), useAny(2.5)); }
    // g
    { Cnt a = f; const Cnt& r = f; Cnt b = sh; std::printf("g %c %c %c %c %c %c%d ", a.how, r.how, b.how, useCnt(f), valCnt(f), retCnt(f).how, retCnt(f).v); }
    std::printf("%d %d counted\n", made, gone);
    { V a = f; const V& r = 2.5f; W w = "w"; const W& q = 0L; std::printf("g %d %d %d %d %d %d %d virtual\n", a.get(), r.get(), w.get(), q.get(), useV(f), useV(3), useW(4L)); }
    // h
    {
        int (*fz)(Str) = ptrStr; char (*fs)(S) = ptrS; char (&rs)(S) = ptrS;
        char (Mf::*pm)(S) = &Mf::m; int (Mf::*pz)(const Str&) = &Mf::z; Mf mf;
        std::printf("h %d %c %c %c %c %d pointers to functions\n", fz(0), fs(f), (*fs)(f), rs(f), (mf.*pm)(f), (mf.*pz)(0));
    }
    return 0;
}
