// Row G219: a reference member of an aggregate initialised in a brace list is bound to its initialiser (8.5.1/2, 8.5.3).
// The initialiser's value was stored, or its object copied, where the reference's address belongs; reading the member
// was an access violation. A temporary it is bound to lives as long as the aggregate (12.2/5).
#include <cstdio>

static int throwAt = 0;
struct T {
    int id;
    T(int i) : id(i) { if (throwAt && --throwAt == 0) { std::printf("throw%d ", i); throw i; } std::printf("T%d ", id); }
    T(const T& o) : id(o.id + 100) { std::printf("cT%d ", id); }
    ~T() { std::printf("~T%d ", id); }
};
struct Derived : T { int extra; Derived(int i) : T(i), extra(i * 2) {} };
struct Two { int pad; T part; Two(int i) : pad(i), part(i + 1) {} };
struct Convert { int v; operator T() const { return T(v + 50); } operator int&() const { static int k = 77; return k; } };
enum Color { red, green };
struct Bits { int a : 4; int b : 9; };
struct Pod { int x, y; };
struct PodD : Pod { int z; };

struct Const { const int& i; };
struct Plain { int n; int& r; };
struct Nested { int n; Plain p; Const c; int last; };
struct Wide { const double& d; const long long& l; const unsigned& u; const Color& e; };
struct Obj { const T& t; int n; };
struct Mixed { T own; const T& t; T after; };
struct Base { T& b; const Pod& p; };
struct Shapes { int (&array)[3]; int (&fn)(int); const char (&text)[4]; int*& pointer; };
struct Word { const char* s; int n; Word(const char* p) : s(p), n(0) { while (p[n]) ++n; } ~Word() { n = -1; } };
struct Text { const Word& s; Word own; };
struct Deep { Obj o[2]; const T& t; };
struct ArrayRef { int (&a)[3]; int n; };
struct PodRef { const Pod& p; int n; };
struct Calls { double (&d)(double); int& (&r)(int&); float (&f)(int, float); };
template <class U> struct Gen { const U& u; U& v; };

int twice(int x) { return x * 2; }
double half(double x) { return x / 2; }
int& same(int& x) { return x; }
float scaled(int n, float f) { return n * f; }
int make(int v) { std::printf("make%d ", v); return v; }
T prvalue(int i) { return T(i); }

// namespace scope: what is named by a constant is static data, as with cl, so an earlier initialiser sees it bound
int early();
int seen = early();
int g = 1; const int cg = 4; int garr[3] = { 1, 2, 3 }; int* gptr = &g; T gt(1);
Plain gPlain = { 2, g };
Const gTemp = { 5 };
Const gConst = { cg };
Nested gNested = { 1, { 2, g }, { garr[1] }, 3 };
Shapes gShapes = { garr, twice, "abc", gptr };
Obj gObj = { T(2), 3 };
Obj gNamed = { gt, 4 };
Plain gList[3] = { { 1, g }, { 2, garr[0] }, { 3, garr[2] } };
const Plain gReadOnly = { 7, g };
Obj gPart = { Two(10).part, 5 };          // (the whole temporary lives as long as gPart, row G180)
Const gField = { Two(12).pad };
struct Statics { static Plain s; static Const t; };
Plain Statics::s = { 8, garr[1] };
Const Statics::t = { 2.75 };
namespace { Plain unnamed = { 9, g }; }
int early() { std::printf("early %d %d %d %d\n", &gPlain.r == &g, &gConst.i == &cg, &gNamed.t == &gt, gReadOnly.n); return 5; }

void locals()
{
    int i = 1, j = 2; double d = 1.5; short s = 3; Color e = green; int a[3] = { 4, 5, 6 }; int* p = &i; Bits b = { 3, 100 }; PodD pd; pd.x = 10; pd.y = 11; pd.z = 12;
    { Const c = { i }; i = 7; std::printf("%d ", c.i); Plain q = { 2, j }; q.r = 8; std::printf("%d %d ", q.n, j); }
    { Nested n = { 1, { 2, i }, { j }, 3 }, m = { 1, 2, i, j, 3 }; i = 9; n.p.r += 1; std::printf("%d %d %d %d %d ", i, m.p.r, n.c.i, m.last, &m.c.i == &j); }
    { Wide w = { i, s, i, e }; i = 20; s = 21; e = red; std::printf("%g %d %u %d ", w.d, (int)w.l, w.u, w.e); }
    { Const c = { b.b }, k = { i + 1 }, t = { i ? i : j }; b.b = 5; i = 30; std::printf("%d %d %d\n", c.i, k.i, t.i); }
    { Shapes h = { a, twice, "xyz", p }; h.array[1] = 50; h.pointer = &j; std::printf("%d %d %s %d %d ", a[1], h.fn(4), h.text, *p, (int)sizeof(h)); }
    { Derived x(3); Base h = { x, pd }; h.b.id = 33; pd.y = 44; std::printf("%d %d ", x.id, h.p.y); Pod one = { 1, 2 }; Base k = { x, one }; one.x = 6; std::printf("%d ", k.p.x); }
    { Plain l[] = { 1, i, 2, j, 3, a[0] }; l[2].r = 60; std::printf("%d %d %d ", (int)(sizeof(l) / sizeof(l[0])), a[0], l[1].r); Const k[2][2] = { { { i }, { j } }, { { 3 }, { a[2] } } }; i = 70; std::printf("%d %d %d ", k[0][0].i, k[1][0].i, k[1][1].i); }
    { Gen<int> x = { i, j }; x.v = 71; std::printf("%d %d ", j, x.u); const Plain c = { 4, i }; c.r = 72; std::printf("%d ", i); Plain copy = c; copy.r = 73; std::printf("%d ", i); }
    { Word name("name"); Text t = { name, "own" }, u = { "temporary", name }; name.s = "other"; std::printf("%s %s%d %s%d %s\n", t.s.s, t.own.s, t.own.n, u.s.s, u.s.n, u.own.s); }
    { Pod one = { 1, 2 }, two = { 3, 4 }; ArrayRef l[] = { a, 1, garr, 2 }; PodRef m[] = { one, 1, two, 2, one, 3 }; two.y = 5; std::printf("%d %d %d %d ", (int)(sizeof(l) / sizeof(l[0])), l[0].a[2], (int)(sizeof(m) / sizeof(m[0])), m[1].p.y); }
    { Calls c = { half, same, scaled }; c.r(i) = 79; std::printf("%g %d %g ", c.d(7.0), i, c.f(3, 1.5f) + 1); }
    { Convert c = { 1 }; Plain q = { 1, c }; q.r = 78; std::printf("%d ", static_cast<int&>(c)); }
}

// temporaries: alive as long as the aggregate, destroyed after it
void temporaries()
{
    { Obj o = { T(5), 1 }; std::printf("in%d ", o.t.id); } std::printf("| ");
    { Obj o = { 6, 1 }; std::printf("in%d ", o.t.id); } std::printf("| ");
    { Obj o = { prvalue(7), make(1) }; std::printf("in%d ", o.t.id); } std::printf("| ");
    { Obj o = { Derived(8), 1 }; std::printf("in%d ", o.t.id); } std::printf("| ");
    { Obj o = { Two(8).part, 1 }; std::printf("in%d ", o.t.id); } std::printf("| ");
    { Convert c = { 1 }; Obj o = { c, 1 }; std::printf("in%d ", o.t.id); } std::printf("\n");
    { Mixed m = { T(11), T(12), T(13) }; std::printf("in%d%d ", m.t.id, m.after.id); } std::printf("| ");
    { Obj l[2] = { { T(14), 1 }, { T(15), 2 } }; std::printf("in%d%d ", l[0].t.id, l[1].t.id); } std::printf("| ");
    { Deep d = { { { T(16), 1 }, { gt, 2 } }, T(17) }; std::printf("in%d%d%d ", d.o[0].t.id, d.o[1].t.id, d.t.id); } std::printf("| ");
    for (int k = 0; k < 2; ++k) { Obj o = { T(20 + k), k }; if (k == 0) continue; std::printf("in%d ", o.t.id); }
    std::printf("\n");
}

// a constructor that throws later in the list: what is built, the temporaries too, is destroyed
void throwing(int at)
{
    throwAt = at;
    try { Mixed m = { 31, T(32), 33 }; Obj l[2] = { { 34, 1 }, { 35, 2 } }; std::printf("in%d%d ", m.t.id, l[1].t.id); }
    catch (int v) { std::printf("caught%d ", v); }
    throwAt = at;
    try { Mixed z[2] = { { T(51), T(52), T(53) }, { T(54), T(55), T(56) } }; std::printf("in%d ", z[1].t.id); }
    catch (int v) { std::printf("caught%d ", v); }
    throwAt = 0;
    std::printf("| ");
}

void statics(int x)
{
    static Plain p = { x, garr[0] };
    static Obj o = { T(x), 1 };
    static Const c = { x + 1 };
    static Obj l[2] = { { gt, 1 }, { x + 1, 2 } };
    p.r += 1;
    std::printf("%d %d %d %d %d %d | ", p.n, p.r, o.t.id, c.i, l[0].t.id, l[1].t.id);
}

Plain returned(int& r) { Plain p = { 3, r }; return p; }
int sum(const Nested& n) { return n.n + n.p.r + n.c.i + n.last; }

int main()
{
    std::setvbuf(stdout, 0, _IONBF, 0);
    std::printf("\n%d %d %d %d %d %d %d | ", seen, gPlain.r, gTemp.i, gConst.i, gNested.p.r, gNested.c.i, gNested.last);
    gPlain.r = 9; gList[1].r = 10; gShapes.array[2] = 11; *gShapes.pointer += 1;
    std::printf("%d %d %d %d %s %d %d %d %d %d | ", g, garr[0], garr[2], gShapes.fn(5), gShapes.text, gObj.t.id, gNamed.t.id, gList[2].r, gReadOnly.r, gPart.t.id + gField.i);
    std::printf("%d %d %d %d\n", Statics::s.r, Statics::t.i, unnamed.r, unnamed.n);
    locals(); std::printf("\n");
    temporaries();
    for (int at = 1; at < 7; ++at) throwing(at);
    std::printf("\n");
    statics(40); statics(41); std::printf("\n");
    int v = 5; Plain r = returned(v); r.r = 6; Nested n = { 1, { 2, v }, { 3 }, 4 }; std::printf("%d %d\n", v, sum(n));
    return 0;
}
