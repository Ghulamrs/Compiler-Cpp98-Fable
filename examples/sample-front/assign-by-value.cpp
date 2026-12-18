// Rows G119 and G173: the implicit copy assignment operator of a class whose member's, base's or array element's own
// copy assignment operator takes its source by value (operator=(X) is a copy assignment operator, 12.8/9: it was never
// called, the bytes were copied) or returns a class by value (the result had no place: an access violation).
#include <cstdio>

static int live = 0, copies = 0, throwAt = 0, throwOperator = 0;
struct Err { int n; Err(int v) : n(v) {} };
void tick() { if (throwAt && --throwAt == 0) throw Err(copies); }

struct Val {                          // by value only
    int v; int pad[3];
    Val(int x = 0) : v(x) { ++live; }
    Val(const Val& o) : v(o.v) { tick(); ++live; ++copies; std::printf("cp%d ", v); }
    ~Val() { --live; std::printf("~%d ", v); }
    Val& operator=(Val o) { std::printf("=%d ", o.v); if (throwOperator && o.v == throwOperator) throw Err(-1); v = o.v + 100; return *this; }
};
struct Ret {                          // the result by value
    int v;
    Ret(int x = 0) : v(x) { ++live; }
    Ret(const Ret& o) : v(o.v) { tick(); ++live; ++copies; std::printf("rc%d ", v); }
    ~Ret() { --live; std::printf("~r%d ", v); }
    Ret operator=(const Ret& o) { std::printf("r=%d ", o.v); v = o.v + 10; return *this; }
};
struct Both {                         // both by value
    int v; double d;
    Both(int x = 0) : v(x), d(x) { ++live; }
    Both(const Both& o) : v(o.v), d(o.d) { tick(); ++live; ++copies; std::printf("bc%d ", v); }
    ~Both() { --live; std::printf("~b%d ", v); }
    Both operator=(Both o) { std::printf("b=%d ", o.v); v = o.v + 1000; return *this; }
};
struct Small { int v; Small& operator=(Small o) { v = o.v + 1; std::printf("s=%d ", o.v); return *this; } };        // in a register
struct Plain { int a, b, c; };
struct Other { int v; Plain operator=(const Other& o) { v = o.v + 2; Plain p = { 1, 2, 3 }; std::printf("o=%d ", o.v); return p; } };
struct Big { int v[9]; Big operator=(Big o) { v[0] = o.v[0] + 3; std::printf("B=%d ", o.v[8]); return o; } };
struct Number { int v; int operator=(Number o) { v = o.v + 4; std::printf("n=%d ", o.v); return v; } };
struct Pick {                         // a reference to a non-const object, and by value: the latter for a const source
    int v; Pick(int x = 0) : v(x) {} Pick(const Pick& o) : v(o.v) {}
    Pick& operator=(Pick& o) { v = o.v; std::printf("&%d ", v); return *this; }
    Pick& operator=(Pick o) { v = o.v; std::printf("v%d ", v); return *this; }
};
struct Const { int v; Const& operator=(const Const& o) { v = o.v; std::printf("c%d ", v); return *this; } Const& operator=(Const& o) { v = o.v; std::printf("m%d ", v); return *this; } };
struct Extra {                        // the copy constructor's default argument lives as long as the copy's call
    int v; Extra(int x = 0) : v(x) {} Extra(const Extra& o, const Ret& r = Ret(7)) : v(o.v + r.v) { std::printf("x%d ", v); }
    Extra& operator=(Extra o) { v = o.v; std::printf("x=%d ", v); return *this; }
};

struct Member { Val a; int x; Ret r; Both b; };
struct Bases : Val, Ret { int y; Both b; };
struct Arrays { Val a[2]; Ret r[2][2]; Both b[1]; };
struct Simple { Small s; Other o; Big g; Number n; Small t[2]; };
struct Choice { Pick p; Const c; };
struct ChoiceBase : Pick { Const c; };
struct Default { Extra e; Extra f[2]; };
struct VBase : virtual Val { int z; };
struct VBoth : virtual Both, VBase { Ret m; };
struct Poly { Val a; virtual ~Poly() {} virtual int id() { return 1; } };
struct PolyD : Poly { Ret r; int id() { return 2; } };
template <class T> struct Cell { T t; int n; };
struct Outer { Cell<Member> c; Cell<Val> v[2]; };

void a() { Member m, n; n.a.v = 1; n.x = 5; n.r.v = 2; n.b.v = 3; const Member& c = n; m = c; std::printf("| %d %d %d %d a1\n", m.a.v, m.x, m.r.v, m.b.v); (m = n).x = 9; std::printf("| %d %d a2\n", m.x, live); }
void b() { Bases m, n; static_cast<Val&>(n).v = 1; static_cast<Ret&>(n).v = 2; n.b.v = 3; n.y = 4; m = n; std::printf("| %d %d %d %d b\n", static_cast<Val&>(m).v, static_cast<Ret&>(m).v, m.b.v, m.y); }
void c() { Arrays m, n; n.a[1].v = 1; n.r[0][1].v = 2; n.r[1][0].v = 3; n.b[0].v = 4; m = n; std::printf("| %d %d %d %d c\n", m.a[1].v, m.r[0][1].v, m.r[1][0].v, m.b[0].v); }
void d() { Simple m, n = { { 1 }, { 2 }, { { 3, 0, 0, 0, 0, 0, 0, 0, 33 } }, { 4 }, { { 5 }, { 6 } } }; m = n; std::printf("| %d %d %d %d %d %d d\n", m.s.v, m.o.v, m.g.v[0], m.n.v, m.t[0].v, m.t[1].v); }
void e() { Choice m, n; n.p.v = 1; n.c.v = 2; const Choice k = n; m = n; m = k; ChoiceBase f, g; g.v = 3; g.c.v = 4; f = g; std::printf("| %d %d %d %d e\n", m.p.v, m.c.v, f.v, f.c.v); }
void f() { Default m, n; n.e.v = 1; n.f[1].v = 2; m = n; std::printf("| %d %d f\n", m.e.v, m.f[1].v); }
void g() { VBase m, n; n.v = 1; n.z = 2; m = n; std::printf("| %d %d g1\n", m.v, m.z); VBoth p, q; static_cast<Val&>(q).v = 3; static_cast<Both&>(q).v = 4; q.m.v = 5; p = q; std::printf("| %d %d g2\n", static_cast<Both&>(p).v, p.m.v); }
void h() { PolyD m, n; n.a.v = 1; n.r.v = 2; Poly& r = m; m = n; std::printf("| %d %d %d h1\n", m.a.v, m.r.v, r.id()); Poly s; s = n; std::printf("| %d %d h2\n", s.a.v, s.id()); }
void i() { Outer m, n; n.c.t.a.v = 1; n.v[1].t.v = 2; n.v[1].n = 3; m = n; std::printf("| %d %d %d i\n", m.c.t.a.v, m.v[1].t.v, m.v[1].n); }
// an exception leaves the members assigned so far as they are; nothing is leaked or destroyed twice
void j(int at, int op)
{
    Member m, n; n.a.v = 1; n.r.v = 2; n.b.v = 3;
    Arrays p, q; q.a[0].v = 4; q.a[1].v = 5; q.b[0].v = 6;
    const int before = live;
    throwAt = at; throwOperator = op;
    try { m = n; p = q; std::printf("none "); } catch (Err& x) { std::printf("caught%d ", x.n < 0 ? x.n : 0); }
    throwAt = throwOperator = 0;
    std::printf("| %d %d %d %d %d %d j%d%d\n", live - before, m.a.v, m.r.v, m.b.v, p.a[0].v, p.a[1].v, at, op);
}

int main()
{
    std::setvbuf(stdout, 0, _IONBF, 0);
    a(); b(); c(); d(); e(); f(); g(); h(); i();
    for (int at = 1; at < 13; ++at) j(at, 0);
    j(0, 1); j(0, 4); j(0, 5);
    std::printf("\n%d alive\n", live);
    return 0;
}
