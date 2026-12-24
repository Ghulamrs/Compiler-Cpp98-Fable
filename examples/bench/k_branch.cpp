// k_branch.cpp (review A): branches and switches
#include "bench.h"
static int A[4096]; static unsigned char B[4096]; static char Text[4097];

int k_switch_dense(int n) { int s = 0; for (int i = 0; i < n; ++i) { switch (B[i] & 15) { case 0: s += 1; break; case 1: s ^= 3; break; case 2: s += i; break; case 3: s -= 7; break; case 4: s += s >> 3; break; case 5: s ^= i; break; case 6: s += 11; break; case 7: s -= i; break; case 8: s += 2; break; case 9: s ^= 0x55; break; case 10: s += 13; break; case 11: s -= 1; break; case 12: s += B[i]; break; case 13: s ^= 9; break; case 14: s += 5; break; default: s -= 3; } } return s; }
int k_switch_sparse(int n) { int s = 0; for (int i = 0; i < n; ++i) { switch (A[i] & 0x3ff) { case 1: s += 1; break; case 10: s += 2; break; case 100: s += 3; break; case 200: s += 4; break; case 333: s += 5; break; case 512: s += 6; break; case 700: s += 7; break; case 1000: s += 8; break; default: s ^= 1; } } return s; }
int k_ifchain(int n) { int s = 0; for (int i = 0; i < n; ++i) { int v = A[i] & 0xffff; if (v < 1000) s += 1; else if (v < 5000) s += 2; else if (v < 20000) s += 3; else if (v < 40000) s += 4; else s += 5; } return s; }
int k_tokenizer(int n) { int words = 0, nums = 0, state = 0; for (int i = 0; i < n; ++i) { char c = Text[i]; int isA = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; int isD = c >= '0' && c <= '9'; switch (state) { case 0: if (isA) { state = 1; ++words; } else if (isD) { state = 2; ++nums; } break; case 1: if (!isA && !isD) state = 0; break; default: if (!isD) state = isA ? 1 : 0; } } return words * 1000 + nums; }
int k_minmax(int n) { int mn = A[0], mx = A[0]; for (int i = 1; i < n; ++i) { int v = A[i]; mn = v < mn ? v : mn; mx = v > mx ? v : mx; } return mx - mn; }
int k_logic(int n) { int c = 0; for (int i = 0; i + 2 < n; ++i) { int a = A[i] & 15, b = A[i + 1] & 15, d = A[i + 2] & 3; if ((a > 3 && b < 7) || d == 2) ++c; if (!(a == b) && (d != 0 || a < b)) c += 2; } return c; }
int k_clamp(int n) { int s = 0; for (int i = 0; i < n; ++i) { int v = (A[i] & 0xffff) - 30000; if (v < -10000) v = -10000; if (v > 10000) v = 10000; s += v < 0 ? -v : v; } return s; }
static bool isVowel(char c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u'; }
int k_boolfn(int n) { int c = 0; for (int i = 0; i < n; ++i) if (isVowel(Text[i])) ++c; return c; }
int k_predictable(int n) { int s = 0; for (int i = 0; i < n; ++i) { if (i & 1) s += A[i]; else s -= A[i] >> 1; if (i == n - 1) s ^= 1; } return s; }

static void setup()
{
    unsigned x = 31;
    for (int i = 0; i < 4096; ++i) { x = x * 1103515245u + 12345u; A[i] = (int)(x >> 8); B[i] = (unsigned char)(x >> 16); unsigned r = (x >> 20) % 40; Text[i] = r < 26 ? (char)('a' + r) : (r < 32 ? (char)('0' + r - 26) : ' '); }
    Text[4096] = 0;
}
static const Kernel table[] = {
    { "br.switch_dense", k_switch_dense, 4096 }, { "br.switch_sparse", k_switch_sparse, 4096 }, { "br.ifchain", k_ifchain, 4096 },
    { "br.tokenizer", k_tokenizer, 4096 }, { "br.minmax", k_minmax, 4096 }, { "br.logic", k_logic, 4096 },
    { "br.clamp", k_clamp, 4096 }, { "br.boolfn", k_boolfn, 4096 }, { "br.predictable", k_predictable, 4096 },
};
BENCH_MAIN(table)
