// float-shown.cpp - an int member written as a float or double in a loop that reads it, where the program shows it: a cast
// in the function straight to a float or double pointer or reference, a plain struct, a class some union holds. C++ gives
// no such program a meaning (3.10/15) and cl compiles it as it is written. -O3 reads a member once before a loop that only
// stores floats and doubles, but not in these cases (row G302), and test 17 checks them at -O3 too. Other ways to such a
// pointer are float-pun.cpp (row G313)
#include <cstdio>
struct Own { int k; int i; long long l; Own(int a) : k(a), i(a), l(a) {} ~Own() {} };
struct Plain { int k; int i; long long l; };
struct Held { int k; int i; Held() : k(3), i(3) {} }; union Holds { Held h; float f[2]; Holds() {} };
#define L(st, rd) int s = 0; for (int j = 0; j < n; ++j) { st; s = s * 3 + (rd); } return s;
int c1(Own& o, int n) { float* p = (float*)&o.i; L(*p = (float)(j + 1), (o.i >> 20) + o.k) }
int c2(Own& o, int n) { float* p = reinterpret_cast<float*>(&o.i); L(*p = (float)(j + 1), o.i >> 20) }
int c3(Own& o, int n) { float& r = reinterpret_cast<float&>(o.i); L(r = (float)(j + 1), o.i >> 20) }
int c4(Own& o, int n) { L((float&)o.i = (float)(j + 1), o.i >> 20) }
int c5(Own& o, int n) { double* p = (double*)&o.l; L(*p = j + 1, (int)(o.l >> 50)) }
int c6(Own& o, int n) { double* p = (double*)&o; L(*p = j + 1, (o.i >> 18) + o.k) }
int c7(Own& o, int n) { float* p = (float*)((char*)&o + 4); L(*p = (float)(j + 1), o.i >> 20) }
int c8(Own& o, int n) { volatile float* p = (volatile float*)&o.i; L(*p = (float)(j + 1), o.i >> 20) }
int s1(Plain& o, int n) { void* v = &o.i; float* p = (float*)v; L(*p = (float)(j + 1), (o.i >> 20) + o.k) }
int s2(Plain& o, int n) { union { int* i; float* f; } u; u.i = &o.i; L(*u.f = (float)(j + 1), o.i >> 20) }
int s3(Plain& o, float* p, int n) { L(*p = (float)(j + 1), o.i >> 20) }
int u1(Held& h, float* p, int n) { L(*p = (float)(j + 1), (h.i >> 20) + h.k) }
int main()
{
#define C(f) { Own o(3); std::printf(#f " %d\n", f(o, 3)); }
    C(c1) C(c2) C(c3) C(c4) C(c5) C(c6) C(c7) C(c8)
#define S(f) { Plain o = { 3, 3, 3 }; std::printf(#f " %d\n", f(o, 3)); }
    S(s1) S(s2) { Plain o = { 3, 3, 3 }; void* v = &o.i; std::printf("s3 %d\n", s3(o, (float*)v, 3)); }
    Holds a; a.h = Held(); std::printf("u1 %d\n", u1(a.h, &a.f[1], 3));
    return 0;
}
