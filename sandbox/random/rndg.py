# rndg.py SEED N: N random functions of ints with goto (forward and back, bounded), switch (fall through, default, break
# in a loop), guarded signed and unsigned divisions, unsigned counters that wrap, do-while and a call that may throw
# with a handler that throws again (lane wrong-code-12, for scripts\random.ps1). On purpose, with cl's result
# promised: a right shift of a negative int, an unsigned value above INT_MAX converted to int.
import random, sys
seed, N = int(sys.argv[1]), int(sys.argv[2]); R = random.Random(seed)
def fn(k):
    n = R.randint(2,5); v = ['x%d'%i for i in range(n)]; tn=[0]; lab=[0]
    def e():
        x,y=R.choice(v),R.choice(v); return R.choice(['a','b','i','%d'%R.randint(0,9),x,x,'(%s + %s)'%(x,y),'(%s ^ %s)'%(x,y),'(%s & %d)'%(x,R.randint(1,15)),'(%s < %s ? %s : %s)'%(x,y,x,y),'(%s != 0 ? %s / %s : %s)'%(y,x,y,x),'(%s ? %s %% %s : 7)'%(y,x,y),'(int)((unsigned)%s >> %d)'%(x,R.randint(1,9)),'(int)((unsigned)%s / ((unsigned)%s | 1u))'%(x,y),'(%s >> %d)'%(x,R.randint(1,5))])
    def c():
        x,y=R.choice(v),R.choice(v); return R.choice(['%s < %s'%(x,y),'%s & %d'%(x,R.choice([1,2,4,8])),'%s == %d'%(x,R.randint(0,3)),'(unsigned)%s < (unsigned)%s'%(x,y),'%s != %s'%(x,y),'%s > 0'%x,'b','a & 1'])
    def st(d, ind):
        s='    '*ind; x,y=R.choice(v),R.choice(v); q=R.randint(0,25)
        if q<=1: return s+'%s = %s;\n'%(x,y)
        if q<=4: return s+'%s = (int)(((unsigned)%s + (unsigned)%s) & 0xFFFFFu);\n'%(x,e(),e())   # the sum as unsigned: an operand may be 0x7fffffff
        if q==5: return s+'mix(%s);\n'%e()
        if q==6: return s+'{ int t = %s; %s = %s; %s = t; }\n'%(x,x,y,y)
        if q==7: return s+'if (%s != 0 && %s != -1) %s = (%s / %s + %s %% %s) & 0xFFFFF;\n'%(y,y,x,e(),y,x,y)
        if q==8: return s+'%s = (%s - %s * 3) | 0;\n'%(x,x,y) if False else s+'%s = (%s - (%s & 0xFFF) * 3) & 0xFFFFF;\n'%(x,x,y)
        if q==9: return s+'chk(%s & 0xFF);\n'%x
        if q==10: return s+'%s = (int)((unsigned)%s * 2654435761u >> 12);\n'%(x,y)
        if d<=0: return s+'mix(%s);\n'%x
        body=lambda m:''.join(st(d-1,ind+1) for _ in range(R.randint(1,m)))
        t='    '*(ind+1)
        if q in(11,12): return s+'if (%s) {\n%s%s}%s\n'%(c(),body(3),s,' else {\n%s%s}'%(body(2),s) if R.random()<.6 else '')
        if q in(13,14):
            tn[0]+=1; w='w%d'%tn[0]; return s+'for (int %s = 0; %s < %d; ++%s) {\n%s%s%s%s}\n'%(w,w,R.randint(1,5),w,body(3),(t+'if (%s) %s;\n'%(c(),R.choice(['break','continue']))) if R.random()<.6 else '',body(2),s)
        if q==15:
            tn[0]+=1; w='w%d'%tn[0]; return s+'for (unsigned %s = %s; %s < %s; ++%s) {\n%s%sif (++n > 40) break;\n%s}\n'%(w,R.choice(['0','1','0xFFFFFFFDu']),w,R.choice(['3','5u','4000000000u']),w,body(3),t,s)
        if q==16:
            tn[0]+=1; w='w%d'%tn[0]; return s+'{ int %s = %d; do {\n%s%s} while (--%s > 0); mix(%s); }\n'%(w,R.randint(0,4),body(3),s,w,w)
        if q in(17,18):
            # a jump back, bounded by n
            lab[0]+=1; L='L%d_%d'%(k,lab[0]); return s+'%s:\n%s%sif (++n < %d && (%s)) goto %s;\n'%(L,body(3),s,R.randint(2,6),c(),L)
        if q in(19,20):
            # a jump forward over statements
            lab[0]+=1; L='L%d_%d'%(k,lab[0]); return s+'if (%s) goto %s;\n%s%s%s: ;\n'%(c(),L,body(3),s,L)
        if q in(21,22,23):
            return s+'switch (%s & 3) {\n%scase 0:\n%s%scase 1:\n%s%sbreak;\n%scase 3:\n%s%s%s%s}\n'%(R.choice(v+['a','n']),s,body(2),s,body(2),t,s,body(2),(t+'break;\n') if R.random()<.5 else '',(s+'default:\n'+body(1)) if R.random()<.6 else '',s)
        if q==24:
            tn[0]+=1; w='w%d'%tn[0]; return s+'for (int %s = 0; %s < %d; ++%s) {\n%sswitch (%s & 1) { case 0: %s = (%s + 1) & 0xFFFFF; break; case 1: if (%s) continue; }\n%s%s}\n'%(w,w,R.randint(2,4),w,t,w,x,x,c(),body(2),s)
        return s+'while (i > 0) {\n%s    --i;\n%s%s}\n'%(s,body(3),s)
    r='int f%d(int a, int b)\n{\n    int i = 5, n = 0;\n    '%k+' '.join('int %s = %s;'%(q,R.choice(['a','b','3','0','a + b'])) for q in v)+'\n'
    inner=''.join(st(3,2) for _ in range(R.randint(4,9)))
    z=R.randint(0,5)
    if z<=1: r+='    try {\n'+inner+'    } catch (int e) {\n        mix(e); '+' '.join('mix(%s);'%q for q in v[:R.randint(0,n)])+' throw;\n    }\n'
    elif z==2: r+='    try {\n'+inner+'    } catch (int e) {\n        throw e + '+R.choice(v)+';\n    }\n'
    else: r+=inner
    return r+'    '+' '.join('mix(%s);'%q for q in v)+' mix(n);\n    return (int)h;\n}\n'
print('#include <cstdio>\nint g = 0; unsigned h = 0; int tick = 0, lim = 0; void mix(int x) { h = h * 31 + (unsigned)x; }\nvoid chk(int x) { mix(x); if (++tick == lim) throw x + 1; }\n'+''.join(fn(k) for k in range(N))+'static void run(int (*f)(int, int), int a, int b, int l)\n{\n    tick = 0; lim = l; try { f(a, b); } catch (int e) { mix(e); mix(77); }\n}\nint main()\n{\n'+''.join('    h = 0; run(f%d, 1, 2, 0); run(f%d, -7, 12, 1); run(f%d, 30, 3, 2); run(f%d, 5, 0, 4); run(f%d, -1, -1, 9); printf("%d %%u\\n", h);\n'%(k,k,k,k,k,k) for k in range(N))+'}')
