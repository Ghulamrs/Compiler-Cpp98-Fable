// covariant-again.cpp - a covariant override whose result moves, overridden again in a class derived further (row
// G46). B : A { Y* g(); } over A::g returning X*, with X at 4 in Y, has two slots in the table at 0, as cl's: A's
// with the return thunk and one of its own that returns Y*. A class that overrides g again takes both: C : B { Y*
// g(); } holds the return thunk to C::g in A's slot and C::g in B's (with Z* g(), Y at 4 in Z, a second return
// thunk there and C::g in a slot of its own). Before the row the class took the first slot only and left B::g in
// B's slot, with C::g in a third slot of its own: a call through B* reached B::g.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: c1 the row's shape; c2 C returns Z* (a second return thunk), D overrides again; c3 new virtual
// functions around the slots; c4 references; c5 a virtual base beside, overridden with Z* and with Y*; c6 an
// override in place, then one that moves, then again; c7 a class between that does not override; d1 the table of
// a second base; d2 three levels, then Z*; d3 two bases with a moved override each; d4 a result that reaches its
// base through a virtual base; d5 a pure virtual function between, pointers to members, a call while the object
// is built; d6 two such functions and new virtual functions declared around them; e1 a class whose first table
// with the function is a second base's, in both orders; e2 the table at 0 needs the return thunk.
// Strict C++98.
#include <cstdio>

struct X0 { int x0; X0() : x0(100) {} };
struct X { int x; X() : x(1) {} };
struct Y : X0, X { int y; Y() : y(2) {} };
struct Z0 { int z0; Z0() : z0(300) {} };
struct Z : Z0, Y { int z; Z() : z(3) {} };
struct W : virtual X { int w; W() : w(4) {} };
Y gy; Z gz; W gw;
namespace c1 {   // the row's shape: C overrides again with the same type
struct A { virtual X* g() { return 0; } virtual int k() { return 9; } };
struct B : A { Y* g() { return &gy; } };
struct C : B { Y* g() { gy.y = 22; return &gy; } };
void run()
{
    C c; A* a = &c; B* b = &c;
    gy.y = 2;
    std::printf("c1 %d %d %d %d\n", a->g()->x, b->g()->y, c.g()->y, a->k());
}
}

namespace c2 {   // C returns Z*: a second return thunk in B's slot
struct A { virtual X* g() { return 0; } };
struct B : A { Y* g() { return &gy; } };
struct C : B { Z* g() { return &gz; } };
struct D : C { Z* g() { gz.z = 33; return &gz; } };
void run()
{
    C c; A* a = &c; B* b = &c;
    std::printf("c2 %d %d %d %d\n", a->g()->x, b->g()->y, b->g()->x0, c.g()->z);
    D d; a = &d; b = &d; C* pc = &d;
    std::printf("c2 D %d %d %d\n", a->g()->x, b->g()->y, pc->g()->z);
}
}

namespace c3 {   // a further class with new virtual functions and an own slot after them
struct A { virtual X* g() { return 0; } virtual int n() { return 1; } };
struct B : A { virtual int m() { return 2; } Y* g() { return &gy; } virtual int o() { return 3; } };
struct C : B { int m() { return 4; } Y* g() { gy.y = 44; return &gy; } virtual int p() { return 5; } };
void run()
{
    C c; A* a = &c; B* b = &c;
    gy.y = 2;
    std::printf("c3 %d %d %d %d %d %d\n", a->g()->x, b->g()->y, b->m(), b->o(), c.p(), a->n());
}
}

namespace c4 {   // references
struct A { virtual X& g() { return gy; } };
struct B : A { Y& g() { return gy; } };
struct C : B { Y& g() { gy.y = 55; return gy; } };
void run()
{
    C c; A& a = c; B& b = c;
    gy.y = 2;
    std::printf("c4 %d %d\n", a.g().x, b.g().y);
}
}

namespace c5 {   // with a virtual base (the row's other form)
struct VR { virtual int r() { return 7; } int vr; };
struct A { virtual X* g() { return 0; } int a; };
struct J : virtual VR, A { Y* g() { return &gy; } };
struct K : J { Z* g() { return &gz; } };
struct L : J { Y* g() { gy.y = 66; return &gy; } };
void run()
{
    K k; A* a = &k; J* j = &k;
    std::printf("c5 %d %d %d\n", a->g()->x, j->g()->y, k.g()->z);
    L l; a = &l; j = &l;
    gy.y = 2;
    std::printf("c5 L %d %d\n", a->g()->x, j->g()->y);
}
}

namespace c6 {   // two levels that move, then one that does not
struct A { virtual X* g() { return 0; } };
struct B : A { X* g() { return &gy; } };   // the same type: in place
struct C : B { Y* g() { return &gy; } };   // moves (X at 4 in Y)
struct D : C { Y* g() { gy.y = 77; return &gy; } };
void run()
{
    D d; A* a = &d; B* b = &d; C* c = &d;
    gy.y = 2;
    std::printf("c6 %d %d %d\n", a->g()->x, b->g()->x, c->g()->y);
}
}

namespace c7 {   // the further class does not override: the tables stay B's
struct A { virtual X* g() { return 0; } };
struct B : A { Y* g() { return &gy; } };
struct C : B { int c; };
struct D : C { Y* g() { gy.y = 88; return &gy; } };
void run()
{
    D d; A* a = &d; B* b = &d;
    gy.y = 2;
    std::printf("c7 %d %d\n", a->g()->x, b->g()->y);
}
}

namespace d1 {   // the table is a secondary one (A is the second base)
struct P { virtual int p() { return 1; } int pp; };
struct A { virtual X* g() { return 0; } int aa; };
struct B : P, A { Y* g() { return &gy; } };
struct C : B { Y* g() { gy.y = 11; return &gy; } };
struct D : C { Z* g() { gz.z = 12; return &gz; } };
void run()
{
    C c; A* a = &c; B* b = &c;
    gy.y = 2;
    std::printf("d1 %d %d %d\n", a->g()->x, b->g()->y, c.p());
    D d; a = &d; b = &d; C* pc = &d;
    std::printf("d1 D %d %d %d %d\n", a->g()->x, b->g()->y, pc->g()->y, d.g()->z);
}
}

namespace d2 {   // three levels with the same type, then one more
struct A { virtual X* g() { return 0; } };
struct B : A { Y* g() { return &gy; } };
struct C : B { Y* g() { gy.y = 21; return &gy; } };
struct D : C { Y* g() { gy.y = 22; return &gy; } };
struct E : D { Z* g() { gz.z = 23; return &gz; } };
void run()
{
    D d; A* a = &d; B* b = &d; C* c = &d;
    gy.y = 2;
    std::printf("d2 %d %d %d\n", a->g()->x, b->g()->y, c->g()->y);
    E e; a = &e; b = &e; c = &e; D* pd = &e;
    std::printf("d2 E %d %d %d %d %d\n", a->g()->x, b->g()->y, c->g()->y, pd->g()->x0, e.g()->z);
}
}

namespace d3 {   // two bases, each with a moved covariant override
struct A1 { virtual X* g() { return 0; } int a1; };
struct A2 { virtual X* g() { return 0; } int a2; };
struct B1 : A1 { Y* g() { return &gy; } };
struct B2 : A2 { Y* g() { return &gy; } };
struct C : B1, B2 { Y* g() { gy.y = 31; return &gy; } };
void run()
{
    C c; A1* a1 = &c; A2* a2 = &c; B1* b1 = &c; B2* b2 = &c;
    gy.y = 2;
    std::printf("d3 %d %d %d %d\n", a1->g()->x, a2->g()->x, b1->g()->y, b2->g()->y);
}
}

namespace d4 {   // the result reaches its base through a virtual base
struct A { virtual X* g() { return 0; } };
struct B : A { W* g() { return &gw; } };
struct C : B { W* g() { gw.w = 41; return &gw; } };
void run()
{
    C c; A* a = &c; B* b = &c;
    gw.w = 4;
    std::printf("d4 %d %d\n", a->g()->x, b->g()->w);
}
}

namespace d5 {   // pure virtual in the middle; a pointer to member; calls while the object is built
int seen = 0;
struct A { virtual X* g() { return 0; } };
struct B : A { virtual Y* g() = 0; B() { } int call() { return g()->y; } };
struct C : B { Y* g() { gy.y = 51; return &gy; } C() { seen = g()->y; } };
void run()
{
    C c; A* a = &c; B* b = &c;
    gy.y = 2;
    Y* (B::*pm)() = &B::g;
    X* (A::*pa)() = &A::g;
    std::printf("d5 %d %d %d %d %d %d\n", seen, a->g()->x, b->call(), (b->*pm)()->y, (a->*pa)()->x, (c.*pm)()->y);
}
}

namespace d6 {   // the further class overrides with the base's own type and adds new virtual functions before it
struct A { virtual X* g() { return 0; } virtual X* h() { return 0; } };
struct B : A { Y* g() { return &gy; } Y* h() { return &gy; } };
struct C : B { virtual int n() { return 61; } Y* h() { gy.y = 62; return &gy; } Y* g() { gy.y = 63; return &gy; } virtual int o() { return 64; } };
void run()
{
    C c; A* a = &c; B* b = &c;
    gy.y = 2;
    int r1 = a->g()->x; int r2 = b->g()->y; int r3 = b->h()->y; int r4 = a->h()->x;
    std::printf("d6 %d %d %d %d %d %d\n", r1, r2, r3, r4, c.n(), c.o());
}
}

namespace e1 {   // the first table m overrides in is not the one at 0: m goes into a slot there that returns its type
struct P { virtual int p() { return 1; } int pp; };
struct A1 { virtual X* g() { return 0; } int a1; };
struct A2 { virtual Y* g() { return 0; } int a2; };
struct D : P, A1, A2 { Y* g() { gy.y = 11; return &gy; } };
struct E : P, A2, A1 { Y* g() { gy.y = 12; return &gy; } };
void run() { D d; A1* a = &d; A2* b = &d; gy.y = 2; int r1 = a->g()->x; int r2 = b->g()->y; E e; a = &e; b = &e; int r3 = a->g()->x; int r4 = b->g()->y; std::printf("e1 %d %d %d %d\n", r1, r2, r3, r4); }
}
namespace e2 {   // the table at 0 needs the return thunk: m's own slot is there, not in the second base's
struct A1 { virtual X* g() { return 0; } int a1; };
struct A2 { virtual Y* g() { return 0; } int a2; };
struct D : A1, A2 { Y* g() { gy.y = 21; return &gy; } };
void run() { D d; A1* a = &d; A2* b = &d; gy.y = 2; int r1 = a->g()->x; int r2 = b->g()->y; std::printf("e2 %d %d\n", r1, r2); }
}
int main()
{
    c1::run(); c2::run(); c3::run(); c4::run(); c5::run(); c6::run(); c7::run();
    d1::run(); d2::run(); d3::run(); d4::run(); d5::run(); d6::run(); e1::run(); e2::run();
    return 0;
}
