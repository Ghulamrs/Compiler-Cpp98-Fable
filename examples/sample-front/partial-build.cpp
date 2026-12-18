// Rows G116 and G198: when a constructor throws while an implicit copy constructor copies the bases and members, or
// while a brace initialiser builds an aggregate's members or an array's elements, the subobjects already built are
// destroyed, newest first (15.2/2). Before, they stayed alive.
#include <cstdio>
#include <typeinfo>

static int live = 0, throwAt = 0;
struct Err { int code; Err(int c) : code(c) {} };
void tick(int c) { if (throwAt && --throwAt == 0) { std::printf("throw%d ", c); throw Err(c); } }

struct A {
    int v;
    A() : v(1) { tick(0); ++live; std::printf("d%d ", v); }
    A(int x) : v(x) { tick(x); ++live; std::printf("i%d ", v); }
    A(const A& o) : v(o.v + 100) { tick(o.v); ++live; std::printf("c%d ", v); }
    ~A() { --live; std::printf("~%d ", v); }
};
struct Quiet { int q; Quiet(int x = 0) : q(x) {} Quiet(const Quiet& o) : q(o.q) { tick(q); } };       // no destructor
struct Only { int k; ~Only() { std::printf("~o%d ", k); } };                                          // no constructor

// the implicit copy constructor
struct Members { A a; int n; A b; Quiet q; Only o; A c; Members() : a(2), n(3), b(4), o(), c(5) { o.k = 6; } };
struct Base1 : A { Base1() : A(7) {} };
struct Base2 { A m; Base2() : m(8) {} };
struct Bases : Base1, Base2 { A own; Bases() : own(9) {} };
// (the array is the last member: cl's build does not destroy an array member when a later member's copy throws)
struct Arrays { A first; Only o; A a[3]; Arrays() { o.k = 1; } };
struct Grid { int n; A b; A g[2][2]; };
struct Virt1 : virtual A { A m; Virt1() : m(10) {} };
struct Virt2 : virtual A, virtual Base2 { A m; Virt2() : m(11) {} };
struct Diamond : Virt1, Virt2 { A d; Diamond() : A(12), d(13) {} };
struct Dynamic { virtual ~Dynamic() { std::printf("~dyn "); } };
struct Poly : Dynamic { A a; A b; };
template <class T> struct Box { T t; A after; };

// brace initialisers
struct Three { A a; A b; A c; };
struct Inner { int n; A a; A b; };
struct Outer { A first; Inner in; A arr[3]; const char* text; Only o; A last; };
struct Mixed { const A* r; A a; int* p; A b; };
int value(int v) { tick(v); return v; }

// a scalar member whose initialiser throws without a call the source writes
struct Base { virtual ~Base() {} };
struct Derived : Base { int n; };
void badCast(Base& b) { Three t = { 1, 2, 3 }; Inner i = { dynamic_cast<Derived&>(b).n, 4, 5 }; std::printf("in%d%d ", t.a.v, i.n); }
struct Cast { A a; int n; };
void badCast2(Base& b) { Cast c = { 6, dynamic_cast<Derived&>(b).n }; std::printf("in%d ", c.n); }

template <class T> void copyOf(const char* what)
{
    for (int at = 1; at < 12; ++at) {
        throwAt = 0;
        std::printf("%s%d: ", what, at);
        {
            T source;
            const int before = live;
            std::printf("| ");
            throwAt = at;
            try { T copy(source); std::printf("built "); if (throwAt) at = 99; throwAt = 0; }
            catch (const Err& e) { std::printf("caught%d ", e.code); }
            std::printf("%d | ", live - before);
        }
        std::printf("%d\n", live);
    }
}

void three(int x) { Three t = { x, A(x + 1), 23 }; std::printf("in%d ", t.c.v); }
void outer(int x) { Outer o = { x, { value(31), 32, 33 }, { 34, 35 }, "t", { 36 }, 37 }; std::printf("in%d ", o.last.v); }
void short_(int x) { Outer o = { x, { 1 } }; std::printf("in%d ", o.last.v); }
void array(int x) { A a[4] = { x, A(41), 42 }; std::printf("in%d ", a[3].v); }
void grid(int x) { A g[3][2] = { { x, 51 }, { 52 } }; std::printf("in%d ", g[2][1].v); }
void structs(int x) { Inner s[] = { { 1, x, 61 }, { 2, 62, 63 }, { value(3), 64, 65 } }; std::printf("in%d ", s[2].b.v); }
void only(int x) { Only o[3] = { { x }, { value(71) }, { value(72) } }; std::printf("in%d ", o[2].k); }
void mixed(int x) { A a(x); int n = 0; Mixed r = { &a, 81, (value(0), &n), 82 }; std::printf("in%d ", r.b.v); }
// (a static object for each call: cl's program never returns from a second call after an exception in the first)
template <int N> struct Fixed { static void f(int x) { static Three s = { x, 91, 92 }; static A t[3] = { x + 2, 93 }; std::printf("in%d%d ", s.c.v, t[2].v); } };
void loop(int x) { for (int i = 0; i < 2; ++i) { A a[2] = { x + i, 5 }; if (i) break; Three t = { 6, 7, a[0] }; } }
A chosen(int x) { try { Three t = { x, 8, 9 }; return t.b; } catch (const Err&) { A k[2] = { 1, 2 }; return k[1]; } }
void twice(int x) { Three t = { x, 8, 9 }; try { Three u = { t.a, t.b, t.c }; std::printf("u%d ", u.a.v); } catch (const Err&) { std::printf("c "); throw; } }
void use(int x) { chosen(x); }

void braces(const char* what, void (*f)(int))
{
    for (int at = 1; at < 16; ++at) {
        std::printf("%s%d: ", what, at);
        throwAt = at;
        bool thrown = false;
        try { A guard(0); f(21); std::printf("end "); } catch (const Err& e) { std::printf("caught%d ", e.code); thrown = true; }
        std::printf("%d\n", live);
        throwAt = 0;
        if (!thrown) break;
    }
}

int main()
{
    std::setvbuf(stdout, 0, _IONBF, 0);
    copyOf<Members>("members"); copyOf<Bases>("bases"); copyOf<Arrays>("arrays"); copyOf<Grid>("grid"); copyOf<Virt2>("virtual");
    copyOf<Diamond>("diamond"); copyOf<Poly>("poly"); copyOf<Box<Members> >("box"); copyOf<Box<Virt1> >("boxv");
    braces("three", three); braces("outer", outer); braces("short", short_); braces("array", array); braces("grid", grid);
    braces("structs", structs); braces("only", only); braces("mixed", mixed); braces("loop", loop); braces("chosen", use); braces("twice", twice);
    void (*statics[])(int) = { &Fixed<1>::f, &Fixed<2>::f, &Fixed<3>::f, &Fixed<4>::f, &Fixed<5>::f, &Fixed<6>::f, &Fixed<7>::f };
    for (int at = 1; at < 8; ++at) {
        const int before = live;
        throwAt = at;
        std::printf("static%d: ", at);
        try { statics[at - 1](21); std::printf("end "); } catch (const Err& e) { std::printf("caught%d ", e.code); }
        std::printf("%d\n", live - before);
        throwAt = 0;
    }
    Base b; Derived d; d.n = 9;
    badCast(d); badCast2(d);
    try { badCast(b); } catch (std::bad_cast&) { std::printf("bad_cast %d\n", live); }
    try { badCast2(b); } catch (std::bad_cast&) { std::printf("bad_cast %d\n", live); }
    std::printf("exit\n");
    return 0;
}
