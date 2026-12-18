// Rows G125 and G130: what a reference to const is bound to. A bit-field is no object of its own: the reference is
// bound to a temporary of its value (8.5.3/5; it was bound to the storage unit the field lies in). A conditional of an
// int and a const int lvalue is an lvalue of type const int (5.16/3, /4): the reference is bound to the operand chosen
// (it was bound to a copy). A const variable with a constant initialiser is its value there, as with cl: a copy is bound.
#include <cstdio>

enum Color { red, green, blue };
struct B {
    int a : 3; int b : 14; unsigned u : 5; bool f : 1; Color c : 3; long long w : 40; int full;
    B() : a(3), b(1000), u(17), f(true), c(blue), w(0x1234567890LL), full(77) {}
    const int& self() { const int& k = b; b = 12; return *(new int(k)); }
};
struct K { static const int npos = -1; static const int with = 5; };
const int K::with;

template <class T> const T& larger(const T& x, const T& y) { return x < y ? y : x; }
void take(const int& k, int& i) { i = 50; std::printf("%d ", k); }
void takeField(const int& k, B& b) { b.b = 7; std::printf("%d ", k); }
int overload(int&) { return 1; }
int overload(const int&) { return 2; }
struct Holder {
    const int& r; const int& s;
    Holder(B& b, int& i, const int& ci, bool t) : r(b.b), s(t ? i : ci) { b.b = 9; i = 60; std::printf("%d %d ", r, s); }
};
struct Num { int v; Num(const int& x) : v(x) {} };
int operator+(const Num& n, const int& k) { return n.v * 10 + k; }

int g = 3;
const int cg = 4;
int four() { return 4; }
const int cn = four();
const int& gr = g ? g : cn;             // bound to g
const int& gc = g ? g : cg;             // a copy
B gb;
const int& gbr = gb.b;                  // a temporary of static storage

void bitFields(B& b, bool t, bool f, int i)
{
    { const int& k = b.b; b.b = 1; std::printf("%d ", k); b.b = 1000; }
    { const int& k = b.a; std::printf("%d ", k); }
    { const unsigned& k = b.u; b.u = 1; const bool& q = b.f; b.f = false; const Color& c = b.c; b.c = red; std::printf("%u %d %d ", k, q, c); b.c = blue; }
    { const long long& k = b.w; b.w = 1; std::printf("%d %d ", (int)(k >> 32), (int)(k & 0xFFFF)); }
    { B* p = &b; const int& k = p->b; const int& m = (*p).b; p->b = 5; std::printf("%d %d ", k, m); b.b = 1000; }
    { const int& k = (b.b); const int& m = (std::printf("once "), b.b); b.b = 6; std::printf("%d %d ", k, m); b.b = 1000; }
    { const int& k = (b.b = 33); const int& m = ++b.b; b.b = 2; std::printf("%d %d ", k, m); b.b = 1000; }
    std::printf("f1\n");
    { const int& k = static_cast<const int&>(b.b); const int& m = (const int&)b.b; b.b = 8; std::printf("%d %d ", k, m); b.b = 1000; }
    takeField(b.b, b); b.b = 1000;
    std::printf("%d %d %d ", larger<int>(b.a, b.b), larger(b.a, b.b), Num(b.b) + b.a);
    std::printf("%d %d ", overload(b.full), b.self()); b.b = 1000;
    std::printf("f2\n");
    { const int& k = t ? b.b : b.a; b.b = 2; const int& m = f ? b.b : b.a; std::printf("%d %d ", k, m); b.b = 1000; }
    { const int& k = t ? b.b : i; b.b = 2; std::printf("%d ", k); b.b = 1000; }
    { int v = t ? b.b : i, w = f ? b.b : i, x = t ? b.a : b.b; std::printf("%d %d %d ", v, w, x); }
    { const int& k = f ? b.b : t ? b.a : i; std::printf("%d ", k); take(t ? b.b : i, i); }
    { int& r = t ? i : b.full; r = 4; std::printf("%d %d ", i, b.full); }
    std::printf("f3\n");
    for (int n = 0; n < 2; ++n) { static const int& k = b.b; b.b = 100 + n; std::printf("%d ", k); }
    b.b = 1000;
    std::printf("f4\n");
}

void conditionals(int& i, const int& ci, bool t, bool f)
{
    { const int& k = t ? i : ci; i = 5; std::printf("%d ", k); i = 1; }
    { const int& k = f ? ci : i; i = 6; std::printf("%d ", k); i = 1; }
    { const int& k = f ? i : ci; std::printf("%d %d ", k, &k == &ci); }
    take(t ? i : ci, i); i = 1;
    { const int& k = t ? (f ? ci : i) : ci; i = 7; std::printf("%d ", k); i = 1; }
    { const int& k = (std::printf("once "), t ? i : ci); i = 8; std::printf("%d ", k); i = 1; }
    { const int& k = t ? i : K::with; const int& m = f ? i : K::with; i = 9; std::printf("%d %d ", k, &m == &K::with); i = 1; }
    { const int& k = t ? i : K::npos; std::printf("%d %d ", k, (f ? i : K::npos)); }
    std::printf("c1\n");
    { static const int& k = t ? i : ci; i = 10; std::printf("%d ", k); i = 1; }
    { const double cd = 1.5, cn = four(); double d = 2.5; const double& k = t ? d : cd; const double& m = t ? d : cn; d = 3.5; std::printf("%g %g ", k, m); }
    { int x = 1, y = 2; int* p = &x; int* const q = &y; int* const& r = t ? p : q; p = &y; std::printf("%d ", *r); }
    { const Color cc = red; Color c = green; const Color& k = t ? c : cc; c = blue; std::printf("%d ", k); }
    { const long cl = 3; int v = 4; const int& k = t ? v : (int)cl; v = 5; std::printf("%d ", k); }   // a prvalue operand: a copy
    { const int& k = static_cast<const int&>(t ? i : ci); i = 11; std::printf("%d ", k); i = 1; }
    std::printf("%d %d %d ", (t ? i : ci) + 1, (int)sizeof(t ? i : ci), overload(t ? i + 0 : ci));
    std::printf("c2\n");
    { B b; Holder h(b, i, ci, t); std::printf("%d %d ", h.r, h.s); i = 1; }
    { const int lc = 2; int li = 3; const int& k = t ? li : lc; li = 12; std::printf("%d ", k); }
    { int n = 0; while ((n < 3 ? n : ci) < 2) ++n; std::printf("%d ", n); }
    std::printf("c3\n");
}

// the value of a cast to a reference is read through it, and one to a const reference of another arithmetic type
// refers to a temporary of the converted value (the first printed an address, its low half)
struct Left { int v; };
struct Right : Left { int w; };
int increment(int x) { return x + 1; }
void casts()
{
    int i = 5; const int ci = i + 2; bool t = i == 5; short sh = 3; unsigned u = 4; double d = 2.5; long l = 9; Color e = blue;
    B b; b.b = 100; Right o; o.v = 1; o.w = 2; int* p = &i; int arr[3] = { 1, 2, 3 }; char c = 'a';
    int a1 = static_cast<const int&>(i); long a2 = static_cast<const long&>(i); double a3 = static_cast<const double&>(i); int a4 = (const int&)i + 1; int a5 = (int&)ci;
    std::printf("%d %d %g %d %d ", a1, (int)a2, a3, a4, a5);
    { const long& r = static_cast<const long&>(i); const unsigned& s = (const unsigned&)i; const double& q = (const double&)i; i = 6; std::printf("%d %u %g ", (int)r, s, q); i = 5; }
    { const int& r = static_cast<const int&>(sh); const int& s = static_cast<const int&>(e); const int& q = static_cast<const int&>(d); const long long& z = static_cast<const long long&>(l); std::printf("%d %d %d %d ", r, s, q, (int)z); }
    { unsigned& r = (unsigned&)i; r = 8; int& s = reinterpret_cast<int&>(u); s = 7; std::printf("%d %u %u %d ", i, u, reinterpret_cast<unsigned&>(i) + 1u, (int&)u); i = 5; }
    std::printf("v1\n%d %d %d %d ", static_cast<const int&>(b.a) + 0, (const int&)b.b * 2, (int)static_cast<const unsigned&>(b.a), static_cast<const int&>(t ? b.a : i) + 0);
    std::printf("%d %g %d ", static_cast<const int&>(t ? i : ci) + 0, static_cast<const double&>(t ? i : ci) / 2, (int)static_cast<const long&>(t ? ci : i));
    std::printf("%d %d %d %d ", static_cast<Left&>(o).v, static_cast<Right&>(static_cast<Left&>(o)).w, static_cast<int (&)(int)>(increment)(3), static_cast<int (&)[3]>(arr)[1]);
    { int*& r = static_cast<int*&>(p); int v = *static_cast<int* const&>(p); void* w = static_cast<void* const&>(p); std::printf("%d %d %d ", *r, v, w == p); }
    { static_cast<int&>(i) = 11; static_cast<int&>(i) += 2; ++static_cast<int&>(i); (int&)i -= 1; std::printf("%d ", i); i = 5; }
    if (static_cast<const bool&>(t)) std::printf("%c %d v2\n", static_cast<const char&>(c), -static_cast<const int&>(i));
}

int main()
{
    std::setvbuf(stdout, 0, _IONBF, 0);
    casts();
    B b; int i = 1; const int ci = 2;
    bitFields(b, true, false, 1);
    conditionals(i, ci, true, false);
    g = 33; gb.b = 1;
    std::printf("%d %d %d\n", gr, gc, gbr);
    return 0;
}
