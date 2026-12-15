// convtmpl-refused.cpp - conversion function templates where cl refuses them (row G100); test 17 expects one error
// on each line from 10 on. A switch's condition and the operands of the built-in operators take no template (cl C2450,
// C2676, C2675, C2677); a specialisation whose result does not convert to the target, or a non-const template for a
// const object, is no candidate (C2440); a private template is not accessible (C2248); two functions each reached
// through a specialisation are ambiguous (C2668).
struct V { template <class U> operator U() const { return U(1); } };
struct P { template <class U> operator U*() const { return 0; } };
struct G { template <class U> operator U&() { static U u; return u; } };
class A { template <class U> operator U() const { return U(); } public: A() {} };
int t1(V v) { switch (v) { case 1: return 1; } return 0; }
int t2(V v) { return v + 1; }
int t3(V v) { return -v; }
int a[3]; int t4(V v) { return a[v]; }
int t5(V v) { int x = 0; x += v; return x; }
int t6(V v) { return v == 1; }
int t7(P p) { int i = p; return i; }
int t8(const G& g) { int i = g; return i; }
int t9(A a) { int i = a; return i; }
int f(int); int f(double); int t10(V v) { return f(v); }
int main() { return 0; }
