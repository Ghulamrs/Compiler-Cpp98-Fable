# gen.py - random C++98 functions for the random differential run (scripts\random.ps1): cppparse at -O0 to -O3
# against cl /Od. From the review of release 6.1.58 (part B).   python gen.py <seed> <functions> <out.cpp> [only-function-index [const]]
# A function works on integers of every width, pointers and references, a struct, a union, bit-fields, a class
# iterator, loops with break and continue, switch, and try with throw and a destructor; it hashes all its variables,
# and main prints the hash for seven pairs of arguments. The programs keep to what C++98 defines, but for these
# forms, used on purpose, for which cl gives one result at every level and cppparse promises the same: a union's
# member read after another was written (u.w, u.by, u.h), an object's bytes read and written through unsigned char,
# a conversion to a signed type that cannot hold the value, a right shift of a negative value.
import random, sys

PRE = r'''#include <stdio.h>
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef signed char s8; typedef short s16; typedef int s32; typedef long long s64;
struct S { u32 a; u8 b; u16 c; u64 d; s32 e; };
union U { u32 w; u8 by[4]; u16 h[2]; };
struct B { u32 x : 5; s32 y : 7; u32 z : 20; };
struct It { u32* q; It(u32* p) : q(p) {} It& operator++() { ++q; return *this; } u32& operator*() const { return *q; } bool operator!=(const It& o) const { return q != o.q; } };
static u32 g0 = 7, g1 = 11; static u32 ga[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
struct Ex { u32 v; };
struct D { u32* p; D(u32* q) : p(q) {} ~D() { *p += 3; } };
static u32 mix(u32 h, u32 v) { return (h ^ v) * 16777619u + (h >> 13); }
static u32 thrower(u32 x) { if ((x & 7) == 3) { Ex e; e.v = x; throw e; } return x * 3u + 1u; }
static void bump(u32* p, u32 v) { *p = *p * 5u + v; }
static u32 rd(const u32& r) { return r + 1u; }
static u32 sget(const S& s) { return s.a + s.b + s.c + (u32)s.d + (u32)s.e; }
static void sset(S* s, u32 v) { s->a = v; s->b = (u8)v; s->c = (u16)(v >> 3); s->d = (u64)v * 77u; s->e = (s32)(v ^ 0x55u); }
static u32 sumIt(It f, It l) { u32 t = 0; for (; f != l; ++f) t = t * 3u + *f; return t; }
static u32 pick(u32 c, u32 x, u32 y) { return c ? x : y; }
'''

SCALARS = ['u8', 'u16', 'u32', 'u64', 's8', 's16', 's32', 's64', 'bool']
CONSTS = ['0u', '1u', '2u', '3u', '7u', '8u', '31u', '32u', '255u', '256u', '65535u', '65536u', '0x7fffffffu', '0x80000000u', '0xffffffffu', '0xfffffffeu', '100u', '12345u', '0x55aa55aau']

class Gen:
    def __init__(self, rnd):
        self.r = rnd
        self.vars = []      # (name, type) assignable scalars at function scope
        self.u32s = []      # names of u32 locals (pointer / reference targets)
        self.loopvars = []  # read-only counters in scope
        self.n = 0
        self.in_try = 0
        self.in_loop = 0
        self.budget = 0

    def fresh(self, p):
        self.n += 1
        return '%s%d' % (p, self.n)

    # ---- expressions: every one has type u32 and no side effect ----
    def leaf(self):
        r = self.r
        k = r.randrange(16)
        if k < 3: return r.choice(CONSTS)
        if k < 4: return str(r.randrange(1, 60)) + 'u'
        if k < 8:
            n, t = r.choice(self.vars)
            return '(u32)%s' % n
        if k < 9: return r.choice(['a', 'b'])
        if k < 10 and self.loopvars: return r.choice(self.loopvars)
        if k < 11: return r.choice(['*p', 'r', 'g0', 'g1'])
        if k < 12: return 'arr[%s & 7u]' % self.leaf0()
        if k < 13: return r.choice(['s.a', '(u32)s.b', '(u32)s.c', '(u32)s.d', '(u32)s.e', '(u32)(s.d >> 32)'])
        if k < 14: return r.choice(['u.w', '(u32)u.by[%d]' % r.randrange(4), '(u32)u.h[%d]' % r.randrange(2), '(u32)bf.x', '(u32)bf.y', '(u32)bf.z'])
        if k < 15: return 'ga[%s & 7u]' % self.leaf0()
        return '(u32)((u8*)&%s)[%d]' % (r.choice(self.u32s), r.randrange(4))

    def leaf0(self):
        r = self.r
        if r.randrange(3) == 0 and self.loopvars: return r.choice(self.loopvars)
        if r.randrange(2): return r.choice(['a', 'b'])
        n, t = r.choice(self.vars)
        return '(u32)%s' % n

    def expr(self, d=0):
        r = self.r
        if d >= 3 or r.randrange(5) == 0: return self.leaf()
        k = r.randrange(30)
        x = self.expr(d + 1)
        if k < 9:
            return '(%s %s %s)' % (x, r.choice(['+', '-', '*', '&', '|', '^']), self.expr(d + 1))
        if k < 11: return '(%s %s (%s & 31u))' % (x, r.choice(['<<', '>>']), self.expr(d + 1))
        if k < 12: return '(%s %s (%s | 1u))' % (x, r.choice(['/', '%']), self.expr(d + 1))
        if k < 14: return '(u32)(%s %s %s)' % (x, r.choice(['>', '>=', '==', '!=']), self.expr(d + 1))
        if k < 16: return '(u32)((s32)%s %s (s32)%s)' % (x, r.choice(['>', '>=']), self.expr(d + 1))
        if k < 17: return '(u32)((s32)%s >> (%s & 31u))' % (x, self.expr(d + 1))
        if k < 18: return '(u32)((s32)%s %s (s32)((%s & 0xffffu) | 1u))' % (x, r.choice(['/', '%']), self.expr(d + 1))
        if k < 19: return '(u32)(((u64)%s * %s) >> %d)' % (x, self.expr(d + 1), r.choice([0, 7, 31, 32, 33]))
        if k < 20: return '(u32)(((s64)(s32)%s * (s32)%s) >> %d)' % (x, self.expr(d + 1), r.choice([0, 5, 32, 40]))
        if k < 21: return '(u32)(((u64)%s << (%s & 63u)) >> %d)' % (x, self.expr(d + 1), r.choice([0, 3, 32]))
        if k < 23: return '(u32)(%s)%s' % (r.choice(['u8', 's8', 'u16', 's16', 'bool', 's64', 'u64']), x)
        if k < 24: return '(%s ? %s : %s)' % (x, self.expr(d + 1), self.expr(d + 1))
        if k < 25: return '(u32)(%s %s %s)' % (x, r.choice(['&&', '||']), self.expr(d + 1))
        if k < 26: return r.choice(['(~%s)', '(0u - %s)', '(u32)!%s']) % x
        if k < 27: return '(u32)(s32)((float)(s32)(%s & 0xffffu) * %s)' % (x, r.choice(['0.5f', '0.25f', '3.0f']))
        if k < 28: return '(u32)((double)(%s & 0xfffffu) / %s)' % (x, r.choice(['3.0', '7.0', '0.125']))
        if k < 29: return r.choice(['rd(%s)' % r.choice(self.u32s), 'sget(s)', 'pick(%s, %s, %s)' % (x, self.leaf(), self.leaf())])
        return '(u32)(%s / (u64)(%s | 1u))' % ('((u64)%s << 32 | %s)' % (x, self.leaf()), self.expr(d + 1))

    # ---- statements ----
    def assign(self):
        r = self.r
        n, t = r.choice(self.vars)
        k = r.randrange(10)
        e = self.expr()
        if k < 5: return '%s = (%s)%s;' % (n, t, e)
        if t in ('u8', 'u16', 'u32', 'u64'):
            if k < 8:
                op = r.choice(['+=', '-=', '*=', '^=', '|=', '&='])
                # u16 * u16 is an int product, which 65535 * 65535 overflows: multiplied as u32
                if t == 'u16' and op == '*=': return '%s = (u16)((u32)%s * (u32)(u16)%s);' % (n, n, e)
                return '%s %s (%s)%s;' % (n, op, t, e)
            return r.choice(['++%s;', '%s++;', '--%s;', '%s--;']) % n
        if t in ('s8', 's16'):
            if k < 8: return '%s %s (%s)%s;' % (n, r.choice(['+=', '-=', '^=', '|=', '&=']), t, e)
            return r.choice(['++%s;', '%s--;']) % n
        if t == 's32': return '%s = (s32)((u32)%s %s %s);' % (n, n, r.choice(['+', '-', '*', '^']), e)
        if t == 's64': return '%s = (s64)((u64)%s %s (u64)%s);' % (n, n, r.choice(['+', '-', '*', '^']), e)
        return '%s = (%s)%s;' % (n, t, e)

    def memstmt(self):
        r = self.r
        k = r.randrange(22)
        e = self.expr()
        if k < 2: return '*p = %s;' % e
        if k < 3: return '*p %s %s;' % (r.choice(['+=', '^=', '*=']), e)
        if k < 5: return 'r = %s;' % e
        if k < 7: return 'arr[%s & 7u] = %s;' % (self.leaf0(), e)
        if k < 8: return 'arr[%s & 7u] += %s;' % (self.leaf0(), e)
        if k < 10: return r.choice(['s.a = %s;', 's.b = (u8)%s;', 's.c = (u16)%s;', 's.d = (u64)%s * 0x100000001ull;', 's.e = (s32)%s;']) % e
        if k < 11: return r.choice(['g0 = %s;', 'g1 += %s;', 'ga[%s & 7u] = %%s;' % self.leaf0()]) % e
        if k < 12: return r.choice(['u.w = %s;', 'u.by[%d] = (u8)%%s;' % r.randrange(4), 'u.h[%d] = (u16)%%s;' % r.randrange(2)]) % e
        if k < 13: return r.choice(['bf.x = %s;', 'bf.y = (s32)%s;', 'bf.z = %s;', 'bf.x += %s;', 'bf.z ^= %s;']) % e
        if k < 15: return 'p = &%s;' % r.choice(self.u32s + ['arr[%s & 7u]' % self.leaf0(), 's.a', 'g0', 'u.w', 'ga[%s & 7u]' % self.leaf0()])
        if k < 16: return r.choice(['bump(p, %s);', 'bump(&%s, %%s);' % r.choice(self.u32s), 'bump(&arr[%s & 7u], %%s);' % self.leaf0()]) % e
        if k < 17: return 'sset(&s, %s);' % e
        if k < 18: return '((u8*)&%s)[%d] = (u8)%s;' % (r.choice(self.u32s), r.randrange(4), e)
        if k < 19:   # two bytes of a u32 changed through unsigned char (not through u16: 3.10/15)
            n, i = r.choice(self.u32s), r.randrange(2)
            return '{ u32 e16 = %s; ((u8*)&%s)[%d] ^= (u8)e16; ((u8*)&%s)[%d] ^= (u8)(e16 >> 8); }' % (e, n, 2 * i, n, 2 * i + 1)
        if k < 20: return 'ps = %s; ps->a += %s; ps->e = (s32)ps->b;' % (r.choice(['&s', '&s2']), e)
        if k < 21: return 's2 = s; s2.c = (u16)%s;' % e
        return 'h = mix(h, sumIt(It(arr + %d), It(arr + %d)));' % (r.randrange(0, 3), r.randrange(3, 9))

    def block(self, d, n):
        out = []
        for i in range(n):
            out.extend(self.stmt(d))
        return out

    def ind(self, lines): return ['    ' + l for l in lines]

    def stmt(self, d):
        r = self.r
        self.budget -= 1
        if self.budget < 0 or d >= 3: k = r.randrange(12)
        else: k = r.randrange(30)
        if k < 6: return [self.assign()]
        if k < 11: return [self.memstmt()]
        if k < 12: return ['h = mix(h, %s);' % self.expr()]
        if k < 15:
            out = ['if (%s) {' % self.expr()] + self.ind(self.block(d + 1, r.randrange(1, 4)))
            if r.randrange(2): out += ['} else {'] + self.ind(self.block(d + 1, r.randrange(1, 3)))
            return out + ['}']
        if k < 20:
            i = self.fresh('i')
            form = r.randrange(6)
            trip = str(r.randrange(0, 9)) + 'u' if r.randrange(2) else '(%s & %du)' % (self.leaf0(), r.choice([3, 7, 15]))
            self.loopvars.append(i); self.in_loop += 1
            body = self.block(d + 1, r.randrange(1, 5))
            if r.randrange(3) == 0:
                spots = [k for k in range(len(body)) if not body[k].startswith((' ', '}', 'case', 'default'))] + [len(body)]
                body.insert(r.choice(spots), 'if (%s) %s;' % (self.expr(), r.choice(['break', 'continue'])))
            self.in_loop -= 1; self.loopvars.pop()
            if form == 0: return ['for (u32 %s = 0; %s > %s; ++%s) {' % (i, trip, i, i)] + self.ind(body) + ['}']
            if form == 1: return ['for (s32 %s = 0; (s32)%s > %s; %s += 1) {' % (i, trip, i, i)] + self.ind([b.replace(i, '(u32)' + i) for b in body]) + ['}']
            if form == 2: return ['for (u32 %s = %s; %s != 0u; --%s) {' % (i, trip, i, i)] + self.ind(body) + ['}']
            if form == 3:
                body2 = [b for b in body if 'continue;' not in b]
                return ['{ u32 %s = 0; while (%s > %s) {' % (i, trip, i)] + self.ind(body2) + ['    ++%s;' % i, '} }']
            if form == 4:
                body2 = [b for b in body if 'continue;' not in b]
                return ['{ u32 %s = 0; do {' % i] + self.ind(body2) + ['    ++%s;' % i, '} while (%s > %s); }' % (trip, i)]
            return ['for (u32 %s = 0; %s != %d; %s += 2) {' % (i, i, 2 * r.randrange(0, 5), i)] + self.ind(body) + ['}']
        if k < 22:
            out = ['switch (%s & 3u) {' % self.expr()]
            for c in range(r.randrange(2, 5)):
                out += ['case %d:' % c] + self.ind(self.block(d + 1, r.randrange(1, 3)))
                if r.randrange(4): out += ['    break;']
            if r.randrange(2): out += ['default:'] + self.ind(self.block(d + 1, 1)) + ['    break;']
            return out + ['}']
        if k < 25:
            self.in_try += 1
            n, t = r.choice([v for v in self.vars if v[1] == 'u32'])
            body = self.block(d + 1, r.randrange(0, 3)) + ['%s = thrower(%s);' % (n, self.expr())] + self.block(d + 1, r.randrange(0, 3))
            self.in_try -= 1
            saved = self.in_try; self.in_try = 0
            hand = ['%s ^= ex.v;' % n] + self.block(d + 1, r.randrange(0, 3))
            self.in_try = saved
            return ['try {'] + self.ind(body) + ['} catch (Ex& ex) {'] + self.ind(hand) + ['}']
        if k < 27:
            dn = self.fresh('d')
            body = self.block(d + 1, r.randrange(1, 4))
            if self.in_try and r.randrange(2): body.append('%s = thrower(%s);' % (r.choice(self.u32s), self.expr()))
            return ['{ D %s(&%s);' % (dn, r.choice(self.u32s))] + self.ind(body) + ['}']
        if k < 28:
            t = r.choice(['u8', 's16', 'u32', 's32', 'u64'])
            n = self.fresh('t')
            self.vars.append((n, t))
            body = self.block(d + 1, r.randrange(1, 4))
            self.vars.pop()
            return ['{ %s %s = (%s)%s;' % (t, n, t, self.expr())] + self.ind(body) + ['    h = mix(h, (u32)%s);' % n, '}']
        return ['h = mix(h, %s);' % self.expr()]

    def function(self, name):
        r = self.r
        self.vars = []; self.u32s = []
        decl = []
        for i in range(r.randrange(3, 7)):
            t = r.choice(SCALARS) if i else 'u32'
            n = 'x%d' % i
            self.vars.append((n, t))
            if t == 'u32': self.u32s.append(n)
            decl.append('%s %s = (%s)%s;' % (t, n, t, r.choice(['a', 'b', '(a ^ b)', '(a + 3u)', r.choice(CONSTS)])))
        decl += ['u32 arr[8]; for (u32 k = 0; k < 8; ++k) arr[k] = a * (k + 1u) + b;',
                 'S s; sset(&s, b); S s2; sset(&s2, a); S* ps = &s;', 'U u; u.w = a ^ 0x01020304u;', 'B bf; bf.x = a; bf.y = (s32)b; bf.z = a + b;',
                 'u32* p = &%s;' % r.choice(self.u32s), 'u32& r = %s;' % r.choice(self.u32s), 'u32 h = 2166136261u;']
        self.budget = r.randrange(8, 22)
        body = self.block(0, r.randrange(5, 12))
        tail = ['h = mix(h, (u32)%s);' % n for n, t in self.vars] + \
               ['for (u32 k = 0; k < 8; ++k) h = mix(h, arr[k]);', 'h = mix(h, sget(s)); h = mix(h, sget(s2)); h = mix(h, u.w); h = mix(h, (u32)bf.x + (u32)bf.y + (u32)bf.z); h = mix(h, *p); h = mix(h, r); h = mix(h, ps->a);', 'return h;']
        if self.const:
            ks = [r.choice(CONSTS + ['0x12345678u', '0xdeadbeefu', '0x00010000u', '0x7fffu', '0x8000u', '0xffu', '0x80u']) for _ in range(2)]
            return ['static u32 %s(u32, u32)' % name, '{'] + self.ind(['u32 a = %s; u32 b = %s;' % (ks[0], ks[1])] + decl + body + tail) + ['}']
        return ['static u32 %s(u32 a, u32 b)' % name, '{'] + self.ind(decl + body + tail) + ['}']

def main():
    seed = int(sys.argv[1]); count = int(sys.argv[2]); out = sys.argv[3]
    only = int(sys.argv[4]) if len(sys.argv) > 4 else -1
    text = [PRE]
    names = []
    for k in range(count):
        if only >= 0 and k != only: continue
        g = Gen(random.Random(seed * 1000 + k)); g.const = len(sys.argv) > 5 and sys.argv[5] == 'const'
        name = 'f%d' % k
        text.append('\n'.join(g.function(name)))
        names.append(name)
    m = ['int main()', '{', '    static const u32 args[][2] = { { 0u, 0u }, { 1u, 2u }, { 3u, 11u }, { 0x80000000u, 0x7fffffffu }, { 0xffffffffu, 5u }, { 123456789u, 987654321u }, { 19u, 0xfffffff3u } };']
    for n in names:
        m.append('    for (u32 k = 0; k < 7; ++k) { u32 g = g0 + g1; for (u32 j = 0; j < 8; ++j) g = g * 31u + ga[j]; printf("%s %%u: %%u %%u\\n", k, %s(args[k][0], args[k][1]), g); }' % (n, n))
    m += ['    return 0;', '}']
    text.append('\n'.join(m))
    open(out, 'w').write('\n\n'.join(text) + '\n')

main()
