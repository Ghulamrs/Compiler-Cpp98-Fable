// cond-function.cpp - a conditional expression whose arms are functions (row G72; 5.16/4: two lvalues of one
// function type give an lvalue of that type, whose value converted to a pointer is the chosen function's address,
// 4.3). "int (*f)(int) = c ? S::st : other;", "c ? gs.st : other" stopped with an access violation: the result was
// read from the chosen function's code as if it were an object, and "(c ? f : g)(x)" called an unresolved symbol.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a the row's (a static member function by its qualified name, through an object and a pointer, a free
// function, in either arm); b the result called at once, passed for a pointer and for a reference parameter, bound
// to a reference, compared; c in a member function (a member object's static function, through this); d at namespace
// scope (dynamic initialisation); e a virtual function returning the choice; f one arm a pointer, a cast or 0.
// Strict C++98.
#include <cstdio>
struct S { static int st(int x) { std::printf("st %d\n", x); return x; } };
S gs;
int other(int x) { std::printf("other %d\n", x); return -x; }
int apply(int (*f)(int), int v) { return f(v); }
int applyRef(int (&f)(int), int v) { return f(v); }
namespace c {   // in a member function
struct H {
    S s;
    int run(int c) { int (*f)(int) = c ? s.st : other; int a = f(7); return a + apply(c ? this->s.st : other, 8); }
};
}
namespace d {   // at namespace scope: dynamic initialisation
int flag = 1;
int (*gf)(int) = flag ? other : S::st;
int (*gg)(int) = !flag ? other : gs.st;
}
namespace e {   // a virtual function returning the choice
struct B { virtual int (*pick(int c))(int) { return c ? S::st : other; } virtual ~B() {} };
struct D : B { int (*pick(int c))(int) { return c ? other : gs.st; } };
}
int main() {
    for (int c = 0; c < 2; ++c) {
        std::printf("-- c %d\n", c);
        // a: the row's
        int (*f)(int) = 0;
        f = c ? S::st : other; std::printf("a1 %d\n", f(1));
        f = c ? gs.st : other; std::printf("a2 %d\n", f(2));
        f = c ? other : gs.st; std::printf("a3 %d\n", f(3));
        f = c ? gs.st : gs.st; std::printf("a4 %d\n", f(4));
        S* ps = &gs;
        int (*p)(int) = (c ? other : ps->st); std::printf("a5 %d\n", p(5));
        // b: the result called, passed, bound, compared
        std::printf("b1 %d\n", (c ? S::st : other)(9));
        std::printf("b2 %d\n", apply(c ? gs.st : other, 10));
        std::printf("b3 %d\n", applyRef(c ? other : S::st, 11));
        int (&r)(int) = c ? S::st : other; std::printf("b4 %d\n", r(12));
        std::printf("b5 %d\n", (c ? other : S::st) == other);
        std::printf("b6 %d\n", (c ? other : S::st) == &S::st);
        // c: in a member function
        c::H h; std::printf("c1 %d\n", h.run(c));
        // e: a virtual function returning the choice
        e::D dd; e::B bb; e::B& rb = dd;
        std::printf("e1 %d\n", bb.pick(c)(13));
        std::printf("e2 %d\n", rb.pick(c)(14));
        // f: one arm a pointer, a cast or 0
        f = c ? &S::st : other; std::printf("f1 %d\n", f(15));
        f = c ? other : 0; std::printf("f2 %d\n", f ? f(16) : 99);
        std::printf("f3 %d\n", (c ? (int (*)(int))S::st : other) == &S::st);
    }
    // d: at namespace scope
    std::printf("d1 %d\n", d::gf(20));
    std::printf("d2 %d\n", d::gg(21));
    return 0;
}
