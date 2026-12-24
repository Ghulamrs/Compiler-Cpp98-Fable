# rndi.py SEED N: N random functions over plain ints, references and pointers to them, a small array (phis, breaks,
# constant conditions). Lane wrong-code-12, for scripts\random.ps1: the generator that met row G295. Every sum that
# is stored is masked to 20 bits, so that nothing overflows.
import random, sys
seed, N = int(sys.argv[1]), int(sys.argv[2]); R = random.Random(seed)
def fn(k):
    n = R.randint(2,5); v = ['x%d'%i for i in range(n)]; tn=[0]
    def e():
        x,y=R.choice(v),R.choice(v); return R.choice(['a','b','i','%d'%R.randint(0,9),x,'(%s + %s)'%(x,y),'(%s ^ %s)'%(x,y),'(%s & %d)'%(x,R.randint(1,15)),'(%s < %s ? %s : %s)'%(x,y,x,y)])
    def c():
        x,y=R.choice(v),R.choice(v); return R.choice(['%s < %s'%(x,y),'%s & %d'%(x,R.choice([1,2,4,8])),'%s < %s'%(x,x),'%s == %s'%(x,x),'%s == %d'%(x,R.randint(0,3)),'0','1','%s != %s'%(x,y)])
    def st(d, ind):
        s='    '*ind; x,y=R.choice(v),R.choice(v); q=R.randint(0,19)
        if q<=2: return s+'%s = %s;\n'%(x,y)
        if q<=5: return s+'%s = (%s + %s) & 0xFFFFF;\n'%(x,e(),e())
        if q==6: return s+'mix(%s);\n'%e()
        if q==7: return s+'{ int t = %s; %s = %s; %s = t; }\n'%(x,x,y,y)
        if q==14: return s+'{ int& r = %s; %s = r; %s = (%s + %s) & 0xFFFFF; %s = (r + %s) & 0xFFFFF; }\n'%(x,y,x,x,e(),y,e())
        if q==15: return s+'{ int* p = (%s) ? &%s : &%s; *p = %s & 0xFFFF; mix(%s); %s = *p; }\n'%(c(),x,y,e(),x,R.choice(v))
        if q==16: return s+'g = %s; { int* p = &g; %s = *p; g = %s & 0xFFF; mix(*p + %s); }\n'%(x,y,e(),y)
        if q==17: return s+'{ int t[3]; t[0] = %s; t[1] = %s; t[2] = t[%s & 1]; int* p = t + (%s & 1); *p = 3; %s = (t[0] + t[2]) & 0xFFFFF; }\n'%(x,y,x,y,R.choice(v))
        if d<=0: return s+'mix(%s);\n'%x
        body=lambda m:''.join(st(d-1,ind+1) for _ in range(R.randint(1,m)))
        if q in(8,9): return s+'if (%s) {\n%s%s}%s\n'%(c(),body(3),s,' else {\n%s%s}'%(body(2),s) if R.random()<.6 else '')
        if q in(10,11,12,18):
            tn[0]+=1; w='w%d'%tn[0]; return s+'for (int %s = 0; %s < %d; ++%s) {\n%s%s%s%s}\n'%(w,w,R.randint(1,4),w,body(3),('    '*(ind+1)+'if (%s) %s;\n'%(c(),R.choice(['break','continue']))) if R.random()<.6 else '',body(2),s)
        return s+'while (i > 0) {\n%s    --i;\n%s%s}\n'%(s,body(3),s)
    return 'int f%d(int a, int b)\n{\n    int i = 5;\n    '%k+' '.join('int %s = %s;'%(q,R.choice(['a','b','3','0','a + b'])) for q in v)+'\n'+''.join(st(3,1) for _ in range(R.randint(4,9)))+'    '+' '.join('mix(%s);'%q for q in v)+'\n    return (int)h;\n}\n'
print('#include <cstdio>\nint g = 0; unsigned h = 0; void mix(int x) { h = h * 31 + (unsigned)x; }\n'+''.join(fn(k) for k in range(N))+'int main()\n{\n'+''.join('    h = 0; f%d(1, 2); f%d(-7, 12); f%d(30, 3); printf("%d %%u\\n", h);\n'%(k,k,k,k) for k in range(N))+'}')
