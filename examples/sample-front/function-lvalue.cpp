// function-lvalue.cpp - the value of an lvalue of function type is the function's address (row G86; 4.3, 5.2.2/1).
// A call of a function returning a reference to a function, used as a value or called, was read from the function's
// code (an access violation), and a cast to a function reference and a comma expression called a function by the
// unresolved name "?" (it did not link); row G72 had done this for the conditional expression.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a a call's reference result, called at once, through *, as a pointer, an argument, compared;
// b casts to a function reference (C-style, static_cast), a comma expression; c *fp as a value, a reference member,
// a reference held in a static member; d a member function and a virtual one returning a reference to a function,
// a template.
// Strict C++98.
#include <cstdio>
typedef int FN(int);
int other(int x) { std::printf("other %d\n", x); return -x; }
int twice(int x) { return 2 * x; }
FN& getRef(int c) { std::printf("getRef %d\n", c); if (c) return other; return twice; }
int callPtr(FN* p, int v) { return p(v); }
int callRef(FN& r, int v) { return r(v); }
struct Holder { FN& f; FN* p; Holder(FN& g) : f(g), p(&g) {} };
struct Table { static FN& pick; };
FN& Table::pick = twice;
struct Base {
    virtual FN& op(int c) { std::printf("Base::op\n"); return c ? other : twice; }
    FN& plain() { return twice; }
    virtual ~Base() {}
};
struct Derived : Base { FN& op(int) { std::printf("Derived::op\n"); return other; } };
template <class F> F& pass(F& f) { return f; }
int main() {
    // a
    std::printf("a1 %d\n", getRef(1)(3));
    std::printf("a2 %d\n", getRef(0)(3));
    std::printf("a3 %d\n", (*getRef(0))(4));
    FN* p = getRef(1);
    std::printf("a4 %d\n", p(5));
    std::printf("a5 %d %d\n", callPtr(getRef(0), 6), callRef(getRef(1), 7));
    std::printf("a6 %d %d\n", getRef(1) == other ? 1 : 0, &getRef(0) == &twice ? 1 : 0);
    FN& r = getRef(0);
    std::printf("a7 %d\n", r(8));
    // b
    int c = 1;
    std::printf("b1 %d\n", ((FN&)twice)(4));
    std::printf("b2 %d\n", static_cast<FN&>(other)(5));
    std::printf("b3 %d\n", (c, other)(6));
    std::printf("b4 %d\n", (c++, twice)(7));
    FN* q = (c, twice);
    std::printf("b5 %d %d\n", q(8), c);
    // c
    FN* fp = &other;
    FN* q2 = *fp;
    std::printf("c1 %d\n", q2(9));
    Holder h(twice);
    std::printf("c2 %d %d\n", h.f(10), (*h.p)(11));
    FN* q3 = h.f;
    std::printf("c3 %d %d\n", q3(12), Table::pick(13));
    FN* q4 = Table::pick;
    std::printf("c4 %d\n", q4 == twice ? 1 : 0);
    // d
    Base b; Derived dd; Base& rb = dd;
    std::printf("d1 %d\n", b.op(1)(14));
    std::printf("d2 %d\n", rb.op(0)(15));
    FN* q5 = rb.op(0);
    std::printf("d3 %d %d\n", q5(16), b.plain()(17));
    std::printf("d4 %d\n", pass<FN>(other)(18));
    FN* q6 = pass(twice);
    std::printf("d5 %d\n", q6(19));
    return 0;
}
