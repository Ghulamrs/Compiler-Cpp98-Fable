// op-convert.cpp - an overloaded operator's operand converted through a conversion function (row G145; 13.3.1.2/6,
// 13.3.3.1.2): the operator function chosen for an expression is called as a function is, so an operand of class
// type whose parameter is another type is converted by the conversion function overload resolution chose.
// "o << n" with "O& operator<<(int)" and "N::operator int() const" passed n's bytes as the int (so did
// "std::cout << n"), "s = t" through "T::operator S&()" passed t for the S, and a free "operator==(const S&,
// const S&)" compared the T object itself: the operand's wrapped node never reached the expression.
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and every
// vftable of the -O0 listing with cl's.
// The groups: a member operators (<<, +, [], (), +=, =, the comma, ->*, &&, chains); b operands converted to a
// class (a reference result, a result by value; free operators, either operand, both, a unary one); c a virtual
// conversion function; d a conversion function template; e free operators with a class left operand; f function
// and class templates; g a conversion to a derived class's reference bound to a base.
// Strict C++98.
#include <cstdio>
struct N { int v; N(int v) : v(v) {} operator int() const { std::printf("N::int "); return v; } };
struct NM { int v; NM(int v) : v(v) {} operator int() { std::printf("NM::int "); return v; } };
struct ND { double d; ND(double d) : d(d) {} operator double() const { std::printf("ND::double "); return d; } };
struct O {
    int s;
    O() : s(0) {}
    O& operator<<(int i) { std::printf("O<<int %d ", i); s += i; return *this; }
    O& operator<<(double d) { std::printf("O<<double %g ", d); return *this; }
    int operator+(int i) const { std::printf("O+int %d ", i); return s + i; }
    int operator[](int i) const { std::printf("O[int] %d ", i); return i * 2; }
    int operator()(int i) const { std::printf("O(int) %d ", i); return i * 3; }
    O& operator+=(int i) { std::printf("O+=int %d ", i); s += i; return *this; }
    O& operator=(int i) { std::printf("O=int %d ", i); s = i; return *this; }
    int operator,(int i) { std::printf("O,int %d ", i); return i; }
    int operator->*(int i) { std::printf("O->*int %d ", i); return i; }
    bool operator&&(int i) { std::printf("O&&int %d ", i); return i != 0; }
};
struct S { int v; S() : v(1) {} S& operator=(const S& o) { v = o.v + 10; std::printf("S::= "); return *this; } };
S gs;
struct T { operator S&() { std::printf("T::S& "); gs.v = 40; return gs; } };
struct U { operator S() { std::printf("U::S "); S s; s.v = 20; return s; } };
bool operator==(const S& a, const S& b) { std::printf("==(S,S) "); return &a == &b; }
bool operator<(const S& a, const S& b) { std::printf("<(S,S) "); return a.v < b.v; }
int operator-(const S& a) { std::printf("-(S) "); return -a.v; }
int operator+(const S& a, const S& b) { std::printf("+(S,S) "); return a.v + b.v; }
struct P { int operator-(const S& s) { std::printf("P-S "); return s.v; } };
struct VB { virtual ~VB() {} virtual operator int() const { std::printf("VB::int "); return 1; } };
struct VD : VB { operator int() const { std::printf("VD::int "); return 2; } };
struct G { template <class X> operator X() const { std::printf("G->X %d ", (int)sizeof(X)); return X(9); } };
struct F2 { };
F2& operator<<(F2& f, int i) { std::printf("F2<<int %d ", i); return f; }
F2& operator<<(F2& f, const char* s) { std::printf("F2<<str %s ", s); return f; }
struct Str { operator const char*() const { std::printf("Str::cstr "); return "str"; } };
template <class A> int apply(A a, const N& n) { O o; o << n << a; return o + n; }
template <class X> struct Vec { X e[3]; X operator[](int i) const { return e[i]; } Vec& operator<<(X x) { e[0] = x; return *this; } };
struct Idx { operator int() const { std::printf("Idx::int "); return 2; } };
struct B1 { int b; B1() : b(3) {} };
struct DB : B1 { };
struct ToDB { operator DB&() { static DB d; std::printf("ToDB::DB& "); return d; } };
int operator%(const B1& a, const B1& b) { std::printf("%%(B1,B1) "); return a.b + b.b; }
int main() {
    // a
    N n(7); NM m(8); ND nd(2.5); O o; const N& rn = n;
    o << n; std::printf("a1\n");
    o << m; std::printf("a2\n");
    o << nd; std::printf("a3\n");
    o << rn << n << 1; std::printf("a4\n");
    std::printf("a5 %d\n", o + n);
    std::printf("a6 %d\n", o[n]);
    std::printf("a7 %d\n", o(n));
    o += n; std::printf("a8 %d\n", o.s);
    o = n; std::printf("a9 %d\n", o.s);
    std::printf("a10 %d\n", (o, n));
    std::printf("a11 %d\n", o->*n);
    std::printf("a12 %d\n", (int)(o && n));
    std::printf("a13 %d\n", o.operator<<(n).s);
    // b
    T t; U u; S s;
    s = t; std::printf("b1 %d\n", s.v);
    std::printf("b2 %d\n", (int)(t == gs));
    std::printf("b3 %d\n", (int)(gs == t));
    s = u; std::printf("b4 %d\n", s.v);
    std::printf("b5 %d\n", (int)(u < gs));
    std::printf("b6 %d\n", (int)(t < u));
    std::printf("b7 %d\n", -t);
    std::printf("b8 %d\n", t + u);
    P p;
    std::printf("b9 %d\n", p - t);
    std::printf("b10 %d\n", p - u);
    // c
    VD vd; VB& vb = vd;
    o << vb; std::printf("c1\n");
    std::printf("c2 %d\n", o + vb);
    // d
    G g;
    o + g; std::printf("d1\n");
    std::printf("d2 %d\n", o[g]);
    // e
    F2 f2; Str str;
    f2 << n << str << m; std::printf("e1\n");
    // f
    std::printf("f1 %d\n", apply(3, n));
    std::printf("f2 %d\n", apply(n, n));
    Vec<int> vi; vi.e[0] = 4; vi.e[1] = 5; vi.e[2] = 6; Idx ix;
    std::printf("f3 %d\n", vi[ix]);
    vi << n; std::printf("f4 %d\n", vi[0]);
    Vec<double> vdbl; vdbl << nd << n; std::printf("f5 %g\n", vdbl.e[0]);
    // g
    ToDB tdb; B1 b1;
    std::printf("g1 %d\n", b1 % tdb);
    std::printf("g2 %d\n", tdb % b1);
    return 0;
}
