// static-ref-member.cpp - a reference of namespace scope or a static local reference bound to a member of a class
// temporary (row G122; 12.2/5: the temporary to which the reference is bound, or the complete object of the
// subobject to which it is bound, persists for the lifetime of the reference). "const int& k = R(7).v;" and
// "const R& r = W(10).a;" destroyed the temporary at the end of the initialiser, so main read a dead object, and
// "static const R& s = W(k).b;" in a function destroyed it on leaving the function (its unit stopped with "try
// frame popped out of order" in the table model). The complete temporary is built in static storage now, as row
// G112 builds the prvalue a reference binds itself, and destroyed with the globals.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a namespace-scope references (a scalar member, a class member, a call's result, a member's member,
// an operator's result, parentheses); b static local references
// (a function called twice, a member function, a function template); c what is not bound to the temporary (a
// converted copy, a reference member, a static member, a member through ->) leaves it a temporary of the
// full-expression; d virtual classes.
// Strict C++98.
#include <cstdio>
struct R {
    int v;
    R(int x) : v(x) { std::printf("R%d ", v); }
    R(const R& o) : v(o.v + 100) { std::printf("Rc%d ", v); }
    ~R() { std::printf("~R%d ", v); }
};
struct W {
    R a; R b; int n; int arr[3];
    W(int x) : a(x), b(x + 1), n(x + 2) { arr[0] = x; arr[1] = x + 5; arr[2] = x + 6; std::printf("W%d ", x); }
    W(const W& o) : a(o.a), b(o.b), n(o.n) { std::printf("Wc "); }
    ~W() { std::printf("~W%d ", n - 2); }
};
struct V { W w; V(int x) : w(x) {} };
W mk(int x) { return W(x); }
W operator+(const W& x, const W& y) { return W(x.n + y.n); }
int gi = 77;
struct RM { int& ref; RM() : ref(gi) { std::printf("RM "); } ~RM() { std::printf("~RM "); } static int st; W* self() { return 0; } };
int RM::st = 5;
struct P { W* p; P(W* w) : p(w) { std::printf("P "); } ~P() { std::printf("~P "); } W* operator->() { return p; } };
struct VB { int vb; VB(int x) : vb(x) { std::printf("VB%d ", vb); } virtual ~VB() { std::printf("~VB%d ", vb); } virtual int get() const { return vb; } };
struct VD : VB { R r; VD(int x) : VB(x), r(x + 1) {} int get() const { return vb * 2; } };
struct Holder { VD d; R q; Holder(int x) : d(x), q(x + 2) {} };
W gw(900);
// a
const int& a1 = R(1).v;
const R& a2 = W(10).a;
const R& a3 = mk(20).b;
const R& a4 = V(30).w.b;
const int& a5 = (W(70) + W(1)).n;
const R& a6 = ((W(80)).a);
// c
const double& c1 = R(2).v;
const int& c2 = RM().ref;
const int& c3 = RM().st;
const R& c4 = P(&gw)->a;
// d
const VB& d1 = Holder(90).d;
const R& d2 = Holder(95).d.r;
// b
int f(int k) { static const R& s = W(k).b; return s.v; }
struct M { int g(int k) { static const int& s = W(k).n; return s; } };
template <class T> T h(T k) { static const T& s = W((int)k).n; return s + (T)sizeof(T); }
int main() {
    std::printf("\nmain a %d %d %d %d %d %d\n", a1, a2.v, a3.v, a4.v, a5, a6.v);
    std::printf("c %g %d %d %d\n", c1, c2, c3, c4.v);
    std::printf("d %d %d\n", d1.get(), d2.v);
    std::printf("f %d\n", f(200));
    std::printf("f %d\n", f(300));
    M m;
    std::printf("g %d\n", m.g(400));
    std::printf("g %d\n", m.g(500));
    std::printf("h %d\n", h(600));
    std::printf("h %d\n", h(700));
    std::printf("h %d\n", (int)h((short)800));
    std::printf("end\n");
    return 0;
}
