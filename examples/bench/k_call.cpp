// k_call.cpp (review A): function calls and inlining: accessors, operators of small classes, templates,
// recursion, calls through pointers, structs by value
#include "bench.h"
static int A[4096]; static double X[1024];

class Point {
    int x_, y_;
public:
    Point(int x, int y) : x_(x), y_(y) {}
    int x() const { return x_; }
    int y() const { return y_; }
    void move(int dx, int dy) { x_ += dx; y_ += dy; }
};
int k_accessor(int n) { Point p(0, 0); int s = 0; for (int i = 0; i < n; ++i) { p.move(i, 1); s += p.x() ^ p.y(); } return s; }

struct Cpx {
    double re, im;
    Cpx(double r, double i) : re(r), im(i) {}
    Cpx operator+(const Cpx& o) const { return Cpx(re + o.re, im + o.im); }
    Cpx operator*(const Cpx& o) const { return Cpx(re * o.re - im * o.im, re * o.im + im * o.re); }
    double norm() const { return re * re + im * im; }
};
int k_complex(int n) { Cpx z(0, 0); Cpx c(0.3, 0.02); double s = 0; for (int i = 0; i < n; ++i) { z = z * z + c; if (z.norm() > 4.0) z = Cpx(0.1, 0.1); s += z.re; } return (int)(s * 1024); }

struct Vec3 {
    double x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(double a, double b, double c) : x(a), y(b), z(c) {}
    Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator*(double s) const { return Vec3(x * s, y * s, z * s); }
    double dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    Vec3 cross(const Vec3& o) const { return Vec3(y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x); }
};
int k_vec3(int n) { Vec3 acc; for (int i = 0; i + 5 < n; i += 3) { Vec3 a(X[i], X[i + 1], X[i + 2]); Vec3 b(X[i + 3], X[i + 4], X[i + 5]); acc = acc + a.cross(b) * a.dot(b) - b * 0.25; } return (int)((acc.x + acc.y + acc.z) * 1024); }

template <class T> inline const T& tmin(const T& a, const T& b) { return b < a ? b : a; }
template <class T> inline const T& tmax(const T& a, const T& b) { return a < b ? b : a; }
int k_tminmax(int n) { int s = 0; for (int i = 0; i + 1 < n; ++i) s += tmax(A[i], A[i + 1]) - tmin(A[i], A[i + 1]); return s; }

template <class T, int N> class FixedStack {
    T d_[N]; int n_;
public:
    FixedStack() : n_(0) {}
    void push(const T& v) { d_[n_++] = v; }
    T pop() { return d_[--n_]; }
    const T& top() const { return d_[n_ - 1]; }
    bool empty() const { return n_ == 0; }
    int size() const { return n_; }
};
int k_tstack(int n) { FixedStack<int, 64> st; int s = 0; for (int i = 0; i < n; ++i) { int v = A[i]; if ((v & 3) != 0 && st.size() < 64) st.push(v); else if (!st.empty()) s += st.pop(); } while (!st.empty()) s += st.pop(); return s; }

static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
int k_fib(int n) { return fib(n); }
static int tak(int x, int y, int z) { return y < x ? tak(tak(x - 1, y, z), tak(y - 1, z, x), tak(z - 1, x, y)) : z; }
int k_tak(int n) { return tak(n, 8, 0); }

static int op_add(int a, int b) { return a + b; }
static int op_sub(int a, int b) { return a - b; }
static int op_xor(int a, int b) { return a ^ b; }
static int op_and(int a, int b) { return a & b; }
typedef int (*BinOp)(int, int);
static BinOp Ops[4] = { op_add, op_sub, op_xor, op_and };
int k_fnptr(int n) { int s = 1; for (int i = 0; i < n; ++i) s = Ops[A[i] & 3](s, A[i]); return s; }

struct S24 { int a, b, c, d, e, f; };
static int sumS24(S24 s) { return s.a + s.b * 2 + s.c * 3 + s.d + s.e + s.f; }
static int (*volatile pSumS24)(S24) = sumS24;
int k_struct_byval(int n) { S24 v; v.a = 1; v.b = 2; v.c = 3; v.d = 4; v.e = 5; v.f = 6; int s = 0; for (int i = 0; i < n; ++i) { v.a = i; s += pSumS24(v); } return s; }
static S24 makeS24(int i) { S24 v; v.a = i; v.b = i + 1; v.c = i + 2; v.d = i + 3; v.e = i + 4; v.f = i + 5; return v; }
static S24 (*volatile pMakeS24)(int) = makeS24;
int k_struct_ret(int n) { int s = 0; for (int i = 0; i < n; ++i) { S24 v = pMakeS24(i); s += v.c + v.f; } return s; }

static int leaf3(int a, int b, int c) { return a * b + c; }
static int (*volatile pLeaf3)(int, int, int) = leaf3;
int k_call_leaf(int n) { int s = 0; for (int i = 0; i < n; ++i) s += pLeaf3(i, 3, s); return s; }

static int sumTail(const int* p, int n, int acc) { return n == 0 ? acc : sumTail(p + 1, n - 1, acc + *p); }
int k_tailrec(int n) { return sumTail(A, n, 0); }

struct AddTo { int* s; AddTo(int* p) : s(p) {} void operator()(int v) const { *s += v; } };
template <class It, class F> F each(It b, It e, F f) { for (; b != e; ++b) f(*b); return f; }
int k_functor(int n) { int s = 0; each(A, A + n, AddTo(&s)); return s; }

static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline int sq(int v) { return v * v; }
static int dist2(int ax, int ay, int bx, int by) { return sq(ax - bx) + sq(ay - by); }
int k_inline_chain(int n) { int s = 0; for (int i = 0; i + 3 < n; ++i) s += clampi(dist2(A[i] & 255, A[i + 1] & 255, A[i + 2] & 255, A[i + 3] & 255), 10, 50000); return s; }

class Counter { int n_; public: Counter() : n_(0) {} Counter& operator++() { ++n_; return *this; } Counter operator++(int) { Counter t(*this); ++n_; return t; } int get() const { return n_; } bool operator<(const Counter& o) const { return n_ < o.n_; } };
int k_small_class(int n) { Counter lim; for (int i = 0; i < n; ++i) ++lim; int s = 0; for (Counter c; c < lim; c++) s += A[c.get()]; return s; }

static void setup()
{
    unsigned x = 99;
    for (int i = 0; i < 4096; ++i) { x = x * 1103515245u + 12345u; A[i] = (int)((x >> 8) & 0xffff); }
    for (int i = 0; i < 1024; ++i) { x = x * 1103515245u + 12345u; X[i] = (double)((x >> 8) & 0xffff) / 65536.0; }
}
static const Kernel table[] = {
    { "call.accessor", k_accessor, 4096 }, { "call.complex", k_complex, 2048 }, { "call.vec3", k_vec3, 1024 },
    { "call.tminmax", k_tminmax, 4096 }, { "call.tstack", k_tstack, 4096 }, { "call.fib", k_fib, 18 },
    { "call.tak", k_tak, 14 }, { "call.fnptr", k_fnptr, 4096 }, { "call.struct_byval", k_struct_byval, 2048 },
    { "call.struct_ret", k_struct_ret, 2048 }, { "call.leaf", k_call_leaf, 4096 }, { "call.tailrec", k_tailrec, 2048 },
    { "call.functor", k_functor, 4096 }, { "call.inline_chain", k_inline_chain, 4096 }, { "call.small_class", k_small_class, 4096 },
};
BENCH_MAIN(table)
