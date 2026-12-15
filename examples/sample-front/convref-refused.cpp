// convref-refused.cpp - references bound through conversion functions where cl refuses them (row G83's reference
// part); test 17 expects one error on each line from 13 on. A static_cast to a reference through a conversion
// function by value has no lvalue to bind (cl C2440), template or not; a non-const reference binds only an lvalue of
// its own type (or of a derived class) with no more cv-qualifiers, and only through a function its object may call
// (C2440).
struct X { operator int() const { return 1; } };
struct V { template <class U> operator U() const { return U(1); } };
struct C { template <class U> operator const U&() const { static U u; return u; } };
struct D { operator int&() { static int i; return i; } };
struct IR { operator int&() const { static int i; return i; } };
struct K { operator const int&() const { static int i; return i; } };
struct VK { operator int&() { static int i; return i; } };
int t1(X x) { int& r = static_cast<int&>(x); return r; }
int t2(V v) { int& r = static_cast<int&>(v); return r; }
int t3(C c) { int& r = c; return r; }
int t4(const D& d) { int& r = d; return r; }
int t5(X x) { int& r = x; return r; }
int t6(IR ir) { long& r = ir; return (int)r; }
int t7(K k) { int& r = k; return r; }
int t8(IR ir) { long& r = static_cast<long&>(ir); return (int)r; }
int t9(volatile VK& v) { int& r = v; return r; }
int main() { return 0; }
