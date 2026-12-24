# rnd.py SEED N: N random functions over classes of one word, their addresses, references, copies, calls, loops, phis and handlers
# (lane wrong-code-12; for scripts\random.ps1). Signed members are changed through unsigned, so that nothing overflows.
# On purpose, with cl's result promised: a union's int read after its unsigned was written (W), objects copied with
# memcpy, a right shift of a negative value (W::post, L::get), a long long narrowed to int (L::get).
import random, sys
seed, N = int(sys.argv[1]), int(sys.argv[2]); R = random.Random(seed)
head = '''#include <cstdio>
#include <cstring>
int arr[64]; int live = 0;
struct I { int v; I(int x = 0) : v(x) {} I& inc() { v = (int)((unsigned)v + 1u); return *this; } I post() { I t(*this); v = (int)((unsigned)v + 3u); return t; } int get() const { return v; } I operator+(const I& o) const { return I((int)(((unsigned)v + (unsigned)o.v) & 0xFFFFFu)); } bool operator<(const I& o) const { return v < o.v; } };
struct U { unsigned v; U(unsigned x = 0) : v(x) {} U& inc() { v += 0x70000001u; return *this; } U post() { U t = *this; v ^= 0x80000000u; return t; } int get() const { return (int)(v >> 20) + (v > 0x7fffffffu); } U operator+(const U& o) const { return U(v + o.v); } bool operator<(const U& o) const { return v < o.v; } };
struct L { long long v; L(long long x = 0) : v(x) {} L& inc() { v = (long long)((unsigned long long)v + 0x100000007ULL); return *this; } L post() { L t(*this); v = (long long)(0ULL - (unsigned long long)v); return t; } int get() const { return (int)(v >> 29) ^ (int)v; } L operator+(const L& o) const { return L((long long)((unsigned long long)(v ^ o.v) + 5ULL)); } bool operator<(const L& o) const { return v < o.v; } };
struct P { int* p; P(int x = 0) : p(arr + (x & 31)) {} P& inc() { p = arr + ((p - arr + 1) & 63); return *this; } P post() { P t(*this); inc(); return t; } int get() const { return *p + (int)(p - arr); } P operator+(const P& o) const { return P((int)(p - arr + (o.p - arr))); } bool operator<(const P& o) const { return p < o.p; } };
struct N { L i; N(int x = 0) : i(x) {} N& inc() { i.inc(); return *this; } N post() { N t(*this); i.post(); return t; } int get() const { return (int)((unsigned)i.get() - 1u); } N operator+(const N& o) const { N r; r.i = i + o.i; return r; } bool operator<(const N& o) const { return i < o.i; } };
struct B0 {}; struct D : B0 { unsigned long long v; D(int x = 0) : v(x) {} D& inc() { v += 11; return *this; } D post() { D t(*this); *this = D(7); return t; } int get() const { return (int)(v % 1000003); } D operator+(const D& o) const { return D((int)((v + o.v) & 0xFFFF)); } bool operator<(const D& o) const { return v < o.v; } };
struct C { int v; C(int x = 0) : v(x) { ++live; } C(const C& o) : v(o.v) { ++live; } ~C() { --live; } C& inc() { v = (int)((unsigned)v + (unsigned)live); return *this; } C post() { C t(*this); v = (int)((unsigned)v - 2u); return t; } int get() const { return v; } C operator+(const C& o) const { return C((int)(((unsigned)v + (unsigned)o.v) & 0xFFFFFu)); } bool operator<(const C& o) const { return v < o.v; } };
union W { int s; unsigned u; W(int x = 0) : s(x) {} W& inc() { u += 0x10000000u; return *this; } W post() { W t(*this); s >>= 1; return t; } int get() const { return (int)(u >> 3); } W operator+(const W& o) const { return W(s ^ o.s); } bool operator<(const W& o) const { return s < o.s; } };
template <class T> void bump(T& t) { t.inc(); } template <class T> T twice(T t) { t.inc(); return t + t; } template <class T> int look(const T* t) { return t->get(); } template <class T> void swp(T& a, T& b) { T t(a); a = b; b = t; }
template <class T> const T& mx(const T& a, const T& b) { return a < b ? b : a; } template <class T> int thr(T t, int k) { if (k == 3) throw t; return t.get(); } template <class T> int esc(T* t, int k) { static T* s = 0; if (k & 1) s = t; else s = 0; if (s) s->inc(); return s != 0; }
unsigned h = 0; void mix(int x) { h = h * 31 + (unsigned)x; }
'''
T = ['I','U','L','P','N','D','C','W']
def fn(k):
    t = R.choice(T); n = R.randint(2,4); v = ['x%d'%i for i in range(n)]; tn = [0]
    def e(): return R.choice(['a','b','(a ^ %d)'%R.randint(1,9),'i','%d'%R.randint(0,30),'%s.get()'%R.choice(v)])
    def st(d, ind):
        s = '    '*ind; x, y, z = R.choice(v), R.choice(v), R.choice(v); c = R.randint(0, 21)
        if c == 0: return s+'%s = %s;\n'%(x,y)
        if c == 1: return s+'%s.inc();\n'%x
        if c == 2: return s+'%s = %s.post();\n'%(x,y)
        if c == 3: return s+'%s = %s + %s;\n'%(x,y,z)
        if c == 4: return s+'%s = %s(%s & 0xFFFF);\n'%(x,t,e())
        if c == 5: return s+'bump(%s);\n'%x
        if c == 6: return s+'%s = twice(%s);\n'%(x,y)
        if c == 7: return s+'swp(%s, %s);\n'%(x,y)
        if c == 8: return s+'mix(look(&%s));\n'%x
        if c == 9: return s+'%s = mx(%s, %s);\n'%(x,y,z)
        if c == 10: return s+'{ %s& r = %s ? %s : %s; r.inc(); }\n'%(t,e(),x,y)
        if c == 11: return s+'{ %s* p = &%s; if (%s & 1) p = &%s; *p = %s; mix(p->get()); }\n'%(t,x,e(),y,z)
        if c == 12: tn[0] += 1; return s+'{ %s c%d(%s); c%d.inc(); %s = c%d; }\n'%(t,tn[0],y,tn[0],x,tn[0])
        if c == 13: return s+'mix(%s < %s);\n'%(x,y)
        if c == 14: return s+('{ %s q; std::memcpy(&q, &%s, sizeof q); q.inc(); std::memcpy(&%s, &q, sizeof q); }\n'%(t,x,y))
        if c == 15: return s+'try { mix(thr(%s, %s & 3)); %s.inc(); } catch (%s& q) { mix(q.get()); %s = q; }\n'%(x,e(),y,t,z) if R.random()<.5 else s+'mix(%s.get());\n'%x
        if c == 16: return s+'mix(esc(&%s, %d)); mix(%s.get());\n'%(x,R.randint(0,1),x) if R.random()<.4 else s+'mix(%s.get());\n'%x
        if d <= 0: return s+'mix(%s.get());\n'%x
        body = lambda m: ''.join(st(d-1, ind+1) for _ in range(R.randint(1,m)))
        if c in (17,18): return s+'if (%s < %s) {\n%s%s} else {\n%s%s}\n'%(x,y,body(3),s,body(2),s)
        if c in (19,20): tn[0]+=1; w='w%d'%tn[0]; return s+'for (int %s = 0; %s < %d; ++%s) {\n%s%s%s}\n'%(w,w,R.randint(1,4),w,body(4),('    '*(ind+1)+'if (%s.get() & 8) %s;\n'%(x,R.choice(['break','continue']))) if R.random()<.4 else '',s)
        return s+'while (i > 0) {\n%s%s    --i;\n%s}\n'%(body(4),s,s)
    r = 'int f%d(int a, int b)\n{\n    int i = 5;\n    '%k + ' '.join('%s %s(%s);'%(t,q,R.choice(['a','b','3','a + b'])) for q in v) + '\n'
    r += ''.join(st(3,1) for _ in range(R.randint(5,12)))
    return r + '    ' + ' '.join('mix(%s.get());'%q for q in v) + '\n    return (int)h;\n}\n'
print(head + ''.join(fn(k) for k in range(N)) + 'int main()\n{\n    for (int i = 0; i < 64; ++i) arr[i] = i * i % 97;\n' + ''.join('    h = 0; f%d(1, 2); f%d(-7, 12); f%d(30, 3); printf("%d %%u %%d\\n", h, live);\n'%(k,k,k,k) for k in range(N)) + '}')
