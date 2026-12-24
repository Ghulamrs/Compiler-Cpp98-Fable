# rndm.py SEED N: N random functions of loops with guarded divisions, unions, volatile objects and many loop shapes
# (lane wrong-code-12, for scripts\random.ps1: rows G301 to G305). Divisors are tested, sums are masked to 20
# bits, and what is divided is such a sum or one of main's arguments (1, -7, 30; 2, 0, 3; 0, 3, -2): no sum overflows
# and INT_MIN is never divided.
# On purpose, with cl's result promised: a union's int read after its float was written, its halves after its double
# or its long long, and a right shift of that int when it is negative.
import random, sys
seed, N = int(sys.argv[1]), int(sys.argv[2]); R = random.Random(seed)
def fn(k):
    n = R.randint(2,4); v = ['x%d'%i for i in range(n)]; tn=[0]
    def e():
        x,y=R.choice(v),R.choice(v); return R.choice(['a','b','%d'%R.randint(0,9),x,x,'((%s + %s) & 0xFFFFF)'%(x,y),'(%s ^ %s)'%(x,y),'(%s & %d)'%(x,R.randint(1,15)),'(%s < %s ? %s : %s)'%(x,y,x,y),'(u.i & 0xFFFFF)','(d ? %s / d : %s)'%(x,y),'m.k','(int)vo','(b ? %s %% b : a)'%x])
    def c():
        x,y=R.choice(v),R.choice(v); return R.choice(['%s < %s'%(x,y),'%s & %d'%(x,R.choice([1,2,4,8])),'%s == %d'%(x,R.randint(0,3)),'d','b','d != 0 && a / d > 1','0','1','%s != %s'%(x,y),'u.i & 0x800000','vo & 1'])
    def st(d, ind):
        s='    '*ind; x,y=R.choice(v),R.choice(v); q=R.randint(0,23)
        if q<=2: return s+'%s = (%s + %s) & 0xFFFFF;\n'%(x,e(),e())
        if q==3: return s+'mix(%s);\n'%e()
        if q==4: return s+'if (d) %s = (%s + %s / d) & 0xFFFFF;\n'%(x,x,R.choice(['a','b',y,'100']))
        if q==5: return s+'if (b != 0) { %s = (%s + (int)((unsigned)a %% (unsigned)b)) & 0xFFFFF; }\n'%(x,x)
        if q==6: return s+'u.f = %s; %s = (u.i >> %d) & 0xFFFF;\n'%(R.choice(['(float)%s'%y,'(float)(%s & 255) * 0.5f'%y,'(float)i + 1.0f']),x,R.randint(8,22))
        if q==7: return s+'w.d = (double)(%s & 1023) + 0.25; %s = (w.p.hi >> %d) & 0xFFFF;\n'%(y,x,R.randint(0,18))
        if q==8: return s+'%s = bits((float)(%s & 4095)) >> 16;\n'%(x,y)
        if q==9: return s+'vo = vo + %d; %s = (%s + vo) & 0xFFFFF;\n'%(R.randint(1,5),x,x)
        if q==10: return s+'{ volatile int& r = vg; r = %s & 0xFFF; %s = (r + r) & 0xFFFFF; }\n'%(y,x)
        if q==11: return s+'m.t = m.t * 0.5 + 1; %s = (%s + m.k + (int)m.t) & 0xFFFFF;\n'%(x,x)
        if q==12: return s+'{ int t = %s; %s = %s; %s = t; }\n'%(x,x,y,y)
        if d<=0: return s+'mix(%s);\n'%x
        body=lambda m:''.join(st(d-1,ind+1) for _ in range(R.randint(1,m)))
        if q in(13,14): return s+'if (%s) {\n%s%s}%s\n'%(c(),body(3),s,' else {\n%s%s}'%(body(2),s) if R.random()<.6 else '')
        tn[0]+=1; w='w%d'%tn[0]; t='    '*(ind+1); lim=R.randint(0,7); stp=R.randint(1,3)
        ex=(t+'if (%s) %s;\n'%(c(),R.choice(['break','continue']))) if R.random()<.5 else ''
        z=R.randint(0,11)
        if z<=2: return s+'for (int %s = %d; %s %s %d; %s) {\n%s%s%s%s}\n'%(w,R.randint(-3,3),w,R.choice(['<','<=']),lim,R.choice(['++%s'%w,'%s += %d'%(w,stp),'%s = %s + %d'%(w,w,stp)]),body(3),ex,body(2),s)
        if z==3: return s+'for (unsigned %s = %s; %s < %s; ++%s) {\n%s%s    if (++n > 60) break;\n%s}\n'%(w,R.choice(['0','1','0xFFFFFFFEu']),w,R.choice(['3','6u','4000000000u']),w,body(3),s,s)
        if z==4: return s+'{ int %s = 0; while (%s++ < %d) {\n%s%s%s} mix(%s); }\n'%(w,w,lim,body(3),ex,s,w)
        if z==5: return s+'{ int %s = 0; do {\n%s%s} while (%s < %d); mix(%s); }\n'%(w,body(3),s,R.choice(['++%s'%w,'%s++'%w]),lim,w)
        if z==6: return s+'{ int %s = 0; while (%s < %d) {\n%sif (++n > 60) break;\n%s%sif (%s) { %s = %s + 1; }\n%s} mix(%s); }\n'%(w,w,lim,t,body(2),t,c(),w,w,s,w)
        if z==7: return s+'{ int %s = 0; while (%s < %d) {\n%s%s = %s + 1;\n%sif (%s) continue;\n%s%s} mix(%s); }\n'%(w,w,lim,t,w,w,t,c(),body(3),s,w)
        if z==8: return s+'{ int %s = 0, q = 0; for (; q += 2, %s < %d; ++%s) {\n%s%s} mix(q); }\n'%(w,w,lim,w,body(3),s)
        if z==9: return s+'{ int %s = 0; for (;;) { if (%s < %d) {\n%s%s%s = %s + 1; if (%s) break; } else break; } mix(%s); }\n'%(w,w,lim,body(2),t,w,w,c(),w)
        if z==10: return s+'{ int %s = 0; while (%s < %d) { int g = 0; do { %s = %s + 1;\n%s%s} while (++g < %d); } mix(%s); }\n'%(w,w,lim,w,w,body(2),s,R.randint(1,3),w)
        return s+'for (int %s = 0; %s != %d; %s += %d) {\n%s%sif (++n > 60) break;\n%s}\n'%(w,w,lim*stp,w,stp,body(3),t,s)
    return 'int f%d(int a, int b, int d, M& m)\n{\n    int i = 5, n = 0; U u; u.i = a; W w; w.l = b; volatile int vo = a & 7;\n    '%k+' '.join('int %s = %s;'%(q,R.choice(['a','b & 0xFFFF','3','0'])) for q in v)+'\n'+''.join(st(3,1) for _ in range(R.randint(3,7)))+'    '+' '.join('mix(%s);'%q for q in v)+' mix(u.i); mix(w.p.lo); mix(vo); mix(n + i); mix((int)m.t);\n    return (int)h;\n}\n'
print('''#include <cstdio>
unsigned h = 0; int cnt = 0; volatile int vg = 0;
void mix(int x) { h = h * 31 + (unsigned)x; }
union U { float f; int i; }; union W { double d; long long l; struct { int lo, hi; } p; };
struct M { double t; int k; };
int bits(float f) { U u; u.f = f; return u.i; }
'''+''.join(fn(k) for k in range(N))+'int main()\n{\n    M m;\n'+''.join('    h = 0; m.t = 1; m.k = 3; f%d(1, 2, 0, m); f%d(-7, 0, 3, m); f%d(30, 3, -2, m); printf("%d %%u\\n", h);\n'%(k,k,k,k) for k in range(N))+'}')
