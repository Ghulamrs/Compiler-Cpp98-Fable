# rnda.py SEED N: moving pointers, overlapping members, constant addresses, address-taken loop variables, late-known flags, regions
# (lane wrong-code-12, for scripts\random.ps1: rows G296 to G300). Sums go through unsigned (W). On purpose, with cl's
# result promised: an int read and written through char, short and unsigned lvalues; a union's member read after
# another was written; a pointer moved from one member of a struct to the next (ip[1], ip - 1); a right shift of a
# negative value; bit-fields; and memory at a fixed address (VirtualAlloc at 0x20000000: where the system does not
# give it the program says "no memory" and ends with 1, which random.ps1 reports as a fault of the generator).
import random, sys
seed, N = int(sys.argv[1]), int(sys.argv[2]); R = random.Random(seed)
F = ['p->x','p->y','q->x','q->y','p->n->x','q->n->y','ip[0]','ip[1]','*ip','*jp','r','p->u.i','p->u.h.a','p->u.h.b','p->u.c[1]','p->u.c[2]','p->u.w.lo','p->u.w.hi','K->x','K->y','K->u.i','K->u.h.b','p->s1','p->s2','p->c1','ax','ay','p->bf1','p->bf2','q->u.i','p->ar[1]','p->ar[i & 1]']
RD = F + ['*(unsigned char*)ip','*(short*)ip','(int)*(unsigned short*)&p->x','*(signed char*)&p->y','(int)(p->u.ll >> 5)','*pax','(int)*(unsigned*)jp']
class G:
    def __init__(s,k): s.k=k; s.t=0; s.lab=0
    def var(s): return R.choice(s.v)
    def e(s,d=2):
        q=R.randint(0,11)
        if d<=0 or q<=3: return s.var()
        if q<=6: return R.choice(RD)
        if q==7: return str(R.randint(0,300))
        if q==8: return '(%s ? %s : %s)'%(s.c(),s.e(d-1),s.e(d-1))
        return 'W(%s %s %s)'%(s.e(d-1),R.choice(['+','-','^','&','|']),s.e(d-1))
    def c(s):
        q=R.randint(0,8)
        if q<=2: return R.choice(['z0','z1','z2','z3','!z0','z1 == z2'])
        if q==3: return '((%s) & %d)'%(s.e(0),R.choice([1,2,4]))
        if q==4: return '(%s == %s)'%(R.choice(RD),s.var())
        return '((%s) < (%s))'%(s.e(0),s.e(0))
    def lhs(s): return R.choice(F)
    def st(s,d,loop):
        q=R.randint(0,33)
        if q<=4: return '%s = %s;\n'%(s.var(),s.e())
        if q<=10: return '%s = %s;\n'%(s.lhs(),s.e(1))
        if q<=13: return '%s = %s;\n'%(s.var(),R.choice(RD))
        if q==14: return 'mix(%s);\n'%s.e(1)
        if q==15: return R.choice(['p = p->n;\n','q = p->n;\n','{ S* z = p; p = q; q = z; }\n','p = q->n; q = p;\n','ip = &p->x;\n','jp = ip; ip = &q->y;\n','jp = &ax;\n','jp = &K->x;\n','ip = &K->y; jp = ip - 1;\n','p = K;\n','jp = &p->u.w.hi;\n','jp = pax;\n','pax = pax == &ax ? &ay : &ax;\n'])
        if q==16: return 'ip = p->ar; %s = *ip; ++ip; %s = *ip; %s--ip; *ip = %s;\n'%(s.var(),R.choice(['*ip','ip[-1]']),R.choice(['','*ip = 3; ']),s.e(1))
        if q==17: s.t+=1; return '{ int t%d = %s; %s = %s; %s = t%d; }\n'%(s.t,s.var(),s.var(),R.choice(RD),s.var(),s.t)
        if q==18: return R.choice(['ax = %s;\n','ay = W(ay + (%s));\n','ax = W(ax + 1); mix(%s);\n','p->u.ll = (long long)((unsigned long long)(long long)(%s) << 20);\n','p->u.f = (float)((%s) & 1023); mix((int)p->u.f);\n','p->u.w.hi = %s;\n','*(int*)0x20000000 = %s;\n','*(short*)0x2000000A = (short)(%s);\n'])%s.e(1)
        if q==19: return 'z%d = %s;\n'%(R.randint(1,3),R.choice(['z0','z1','z2','false']))
        if q==20: a=s.lhs(); v=s.var(); return '%s = %s; if (%s) %s = %s; %s = %s; %s = %s;\n'%(a,v,s.c(),s.lhs(),s.e(0),s.var(),a,v,s.e(1))
        if d<=0: return 'if (%s) %s = %s;\n'%(s.c(),s.lhs(),s.e(1))
        B=lambda m,l=loop:''.join(s.st(d-1,l) for _ in range(R.randint(1,m)))
        if q in(21,22,23): return 'if (%s) {\n%s}%s\n'%(s.c(),B(3),' else {\n%s}'%B(2) if R.random()<.5 else '')
        if q in(24,25,26):
            s.t+=1; w='j%d'%s.t; n=R.choice(['1','2','3','5','9','(n & 7)','(a & 3)'])
            return 'for (int %s = 0; %s < %s; ++%s) {\n%s%s%s}\n'%(w,w,n,w,B(4,1),'if (%s) %s;\n'%(s.c(),R.choice(['break','continue'])) if R.random()<.4 else '',B(3,1))
        if q==27: return 'while (n > 0) {\n--n;\n%s}\n'%B(5,1)
        if q==28: return 'if (n > 0) do {\n--n;\n%s} while (n > 0 && !%s);\n'%(B(4,1),s.c())
        if q==29 and s.obj: return '{ D o(%s);\n%s}\n'%(R.choice(['ip','&p->x','&ax','jp']),B(3))
        if q in(30,31) and s.tr: s.t+=1; return 'try {\n%sif (%s) throw %s;\n%s} catch (int e%d) {\n%s = e%d;\n%s}\n'%(B(3),s.c(),s.var(),B(2),s.t,R.choice([s.lhs(),s.var()]),s.t,B(2))
        return 'switch (%s & 3) { case 0: %s case 1: %sbreak; case 3: %s }\n'%(s.var(),B(2),B(1),B(1))
    def gen(s):
        s.v=['x%d'%i for i in range(R.randint(2,5))]; s.obj=R.random()<.3; s.tr=R.random()<.3
        o='int f%d(S* p, S* q, int* ip, int a, int b, int n)\n{\n    const int i = a; int ax = a, ay = b; int* pax = &ax; int* jp = &ay; int& r = %s; bool z0 = false, z1 = z0, z2 = false, z3 = z2; (void)i;\n'%(s.k,R.choice(['ax','p->x','q->y','*ip','p->u.i']))
        o+='    '+' '.join('int %s = %s;'%(x,R.choice(['a','b','3','0','a + b','p->x'])) for x in s.v)+'\n'
        o+=''.join(s.st(3,0) for _ in range(R.randint(3,7)))
        o+=' '.join('mix(%s);'%x for x in s.v)+' mix(ax); mix(ay); mix(r); return (int)h;\n}\n'
        return o
print('''#include <cstdio>
#include <cstring>
#pragma warning(disable: 4102 4018 4101 4189 4060 4065 4244 4305 4309 4800 4804 4806 4312)
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, unsigned long long, unsigned long, unsigned long);
unsigned h = 0; int cnt = 0;
struct S { int x, y; union { int i; float f; long long ll; struct { short a, b; } h; unsigned char c[8]; struct { int lo, hi; } w; } u; short s1, s2; signed char c1; int bf1 : 7, bf2 : 9; int ar[2]; S* n; };
#define K ((S*)0x20000000)
#define W(e) (int)(0u + (unsigned)(e))
struct Stop { };
void mix(int x) { h = h * 31 + (unsigned)x; if (++cnt > 2000000) { std::printf("stop\\n"); std::fflush(0); throw Stop(); } }
struct D { int* k; D(int* a) : k(a) {} ~D() { mix(*k); *k = 5; } };''')
import re
t=''.join(G(k).gen() for k in range(N))
t=re.sub(r'\bW\((?!e\))',r'W(0u + ',t)
print(t)
print('static void run(int (*f)(S*, S*, int*, int, int, int), int a, int b)\n{\n    static S s[4]; std::memset(s, 0, sizeof s); std::memset(K, 0, sizeof(S)); for (int i = 0; i < 4; ++i) { s[i].x = i + a; s[i].y = b - i; s[i].n = &s[(i + 1) % 4]; s[i].u.i = i * 1000 + 70000; } K->n = &s[1];\n    cnt = 0; try { f(&s[0], &s[1], &s[0].x, a, b, 6); f(&s[2], &s[2], &s[2].u.w.lo, b, a, 3); f(K, &s[0], &K->x, a, a, 4); } catch (Stop&) { mix(1); }\n    for (int i = 0; i < 4; ++i) { mix(s[i].x); mix(s[i].y); mix(s[i].u.w.lo); mix(s[i].u.w.hi); mix(s[i].s1); mix(s[i].c1); mix(s[i].ar[0]); mix(s[i].bf1); } mix(K->x); mix(K->y); mix(K->u.w.lo);\n}')
print('int main()\n{\n    if (VirtualAlloc((void*)0x20000000, 4096, 0x3000, 4) != (void*)0x20000000) { std::printf("no memory\\n"); return 1; }\n'+''.join('    h = 0; run(f%d, 1, 2); run(f%d, -7, 12); run(f%d, 30, 3); std::printf("%d %%u\\n", h); std::fflush(0);\n'%(k,k,k,k) for k in range(N))+'}')
