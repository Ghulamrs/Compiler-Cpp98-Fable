// Row G304 (from -O3): the loops the optimiser may write out round by round. The step not in every round or in an inner
// loop, a condition with an effect, a loop left or repeated from several places, unsigned counters that start or end
// above the signed range; and the plain counted loops, with continue, break, return and goto, nested, that it does.
#include <cstdio>
int ar[16] = { 1, 0, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1 };
int u1(int a) { int i = 0, s = 0, k = 0; while (i < 3) { s += a; if (ar[k++ & 15]) i = i + 1; } return s * 100 + i * 10 + k; }     // the step not in every round
int u2(int a) { int i = 0, s = 0; while (i++ < 3) s += a; return s * 100 + i; }                    // a step in the condition
int u3(int a) { int i = 0, s = 0, k = 0; for (i = 0; k += 2, i < 3; ++i) s += a; return s * 100 + k; }   // the condition has an effect
int u4(int a) { int i = 0, s = 0; do { s += a; } while (i++ < 3); return s * 100 + i; }
int u6(int a) { int i = 0, s = 0; do { if (!(i < 5)) break; s += a; i = i + 1; } while (s < 7); return s * 100 + i; }   // the latch has a condition
int u7(int a) { int i = 0, s = 0; for (;;) { if (i < 4) { s += a; i = i + 1; if (s > 5) break; } else break; } return s * 100 + i; }
int u8(int a) { int s = 0; for (int i = 0; i < 4; ++i) { if (i == 2) continue; s = s * 3 + a + i; } return s; }
int u9(int a) { int s = 0; for (int i = 0; i < 5; ++i) { if (ar[i] == a) break; s = s * 3 + i; } return s; }
int u10(int a) { int s = 0; for (int i = 0; i < 6; i += 2) { for (int j = 0; j < 2; ++j) s = s * 2 + j + a + i; } return s; }
int u11(int a) { int s = 0; for (unsigned i = 0; i < 4; ++i) { s += (int)i * a; if (s > 9) return s; } return -s; }
int u12(int a) { int s = 0, i; for (i = 0; i != 4; i += 2) s = s * 5 + a; return s * 10 + i; }
int u13(int a) { int s = 0, i = 0; while (i <= 3) { int t = s; s = a + i; if (t & 1) { ++i; } else { i = i + 1; s += 7; } } return s * 10 + i; }
int u15(int a) { int s = 0; signed char i; for (i = 0; i < 5; ++i) s += a * i; return s + i; }
int u17(int a) { int i = 0, s = 0, x = 0; for (i = 0; i < 3; ++i) { x = s; s = a + x; } return s * 10 + x; }
int u18(int a) { int s = 0; for (int i = 0; i < 0; ++i) s += a; for (int j = 3; j < 3; ++j) s += a; return s + 1; }
int u19(int a) { int s = 0; for (int i = 0; i < 8; ++i) { if (a & (1 << i)) { s |= 1 << (7 - i); if (i == 3) break; } } return s; }
int u20(int a) { int s = 0, j = 0; for (int i = 0; i < 3 && j < a; ++i, j += 2) s += i + j; return s * 10 + j; }
int u5(int a) { int i = 0, s = 0; while (i < 4) { i = i + 1; if (ar[i] == 0) continue; s += a + i; } return s * 100 + i; }                    // two blocks jump back
int u14(int a) { int i = 0, s = 0; while (i < 3) { if (a > 2) { a = a - 1; continue; } i = i + 1; s += i; } return s * 100 + a; }           // the same, never ended
int u16(int a) { int i = 0, s = 0; while (i < 3) { do { i = i + 1; s += a; } while (s & 3); s += 100; } return s * 10 + i; }               // the step in an inner loop
int u21(int a) { int s = 0; for (int i = 0; i < 4; ++i) { int t = i * a; if (t & 1) continue; if (t > 7) goto out; s += t; } s += 1000; out: return s; }
int u22(int a) { int s = 0; for (int i = 6; i > 3; --i) s = s * 3 + i * a; for (int i = 0; 3 > i; ++i) s += i; return s; }
int u23(int a) { volatile int lim = 3; int s = 0; for (int i = 0; i < 3 && lim > i; ++i) { s += a; lim = lim + 0; } return s; }
int u24(int a) { int s = 0; for (int i = 0; i < 3; ++i) for (int j = 0; j < 4; ++j) { if (j == a) break; s = s * 2 + i + j; } return s; }
int v1(int a) { int s = 0; for (unsigned i = 0; i < 4294967295u; ++i) { s += a; if (s > 20) break; } return s; }
int v2(int a) { int s = 0; for (unsigned i = 0xFFFFFFFEu; i < 3; ++i) { s += a; } return s; }
int v3(int a) { int s = 0; for (unsigned i = 0; i <= 0x90000000u; ++i) { s += a; if (s > 20) return s; } return -1; }
int v4(int a) { int s = 0; for (int i = 2147483645; i < 2147483647; ++i) s += a; return s; }
int v5(int a) { int s = 0; for (int i = -2; i < 2; ++i) s = s * 3 + i + a; return s; }
int v6(int a) { int s = 0; for (long long i = 0; i < 4; ++i) s = s * 3 + (int)i + a; return s; }
int v7(int a) { int s = 0; for (unsigned long long i = 0; i < 0xFFFFFFFFFFFFFFFFull; ++i) { s += a; if (s > 20) break; } return s; }
int v8(int a) { int s = 0; for (int i = 0; i != 5; i += 2) { s += a; if (s > 20) break; } return s; }
int main()
{
#define P(n) std::printf(#n " %d %d %d\n", n(1), n(2), n(5));
    P(u1) P(u2) P(u3) P(u4) P(u6) P(u7) P(u8) P(u9) P(u10) P(u11)
    P(u12) P(u13) P(u15) P(u17) P(u18) P(u19) P(u20) P(u5) P(u14) P(u16)
    P(u21) P(u22) P(u23) P(u24) P(v1) P(v2) P(v3) P(v4) P(v5) P(v6)
    P(v7) P(v8)
    return 0;
}
