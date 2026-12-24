// k_int.cpp (review A): integer and pointer loops
#include "bench.h"
static int A[4096]; static unsigned char B[4096]; static char S[4097];
static unsigned crcTab[256]; static int Sorted[4096];
struct Node { int v; Node* next; };
static Node Nodes[4096]; static Node* Head;
static int G2[64][64];

int k_sum_index(int n) { int s = 0; for (int i = 0; i < n; ++i) s += A[i]; return s; }
int k_sum_ptr(int n) { int s = 0; const int* p = A; const int* e = A + n; while (p != e) s += *p++; return s; }
int k_strlen(int) { const char* p = S; while (*p) ++p; return (int)(p - S); }
int k_gcd(int n) { int s = 0; for (int i = 1; i < n; ++i) { int a = A[i] + 1, b = A[i - 1] + 1; while (b) { int t = a % b; a = b; b = t; } s += a; } return s; }
int k_collatz(int n) { int s = 0; for (int i = 1; i < n; ++i) { unsigned x = (unsigned)i; while (x != 1) { if (x & 1) x = 3 * x + 1; else x >>= 1; ++s; } } return s; }
int k_sieve(int n) { static char f[8192]; int c = 0; for (int i = 0; i < n; ++i) f[i] = 1; for (int i = 2; i < n; ++i) if (f[i]) { ++c; for (int j = i + i; j < n; j += i) f[j] = 0; } return c; }
int k_crc32(int n) { unsigned c = ~0u; for (int i = 0; i < n; ++i) c = crcTab[(c ^ B[i]) & 255] ^ (c >> 8); return (int)~c; }
int k_isort(int n) { int t[256]; for (int i = 0; i < n; ++i) t[i] = A[i]; for (int i = 1; i < n; ++i) { int v = t[i]; int j = i - 1; while (j >= 0 && t[j] > v) { t[j + 1] = t[j]; --j; } t[j + 1] = v; } return t[n / 2]; }
int k_bsearch(int n) { int found = 0; for (int i = 0; i < n; ++i) { int key = A[i]; int lo = 0, hi = 4095; while (lo <= hi) { int mid = (lo + hi) >> 1; if (Sorted[mid] < key) lo = mid + 1; else if (Sorted[mid] > key) hi = mid - 1; else { ++found; break; } } } return found; }
int k_fnv(int n) { unsigned h = 2166136261u; for (int i = 0; i < n; ++i) { h ^= (unsigned char)S[i]; h *= 16777619u; } return (int)h; }
int k_popcnt(int n) { int c = 0; for (int i = 0; i < n; ++i) { unsigned x = (unsigned)A[i]; while (x) { x &= x - 1; ++c; } } return c; }
int k_lcg64(int n) { unsigned long long x = 1; for (int i = 0; i < n; ++i) x = x * 6364136223846793005ULL + 1442695040888963407ULL; return (int)(x >> 33); }
int k_itoa(int n) { char buf[16]; int s = 0; for (int i = 0; i < n; ++i) { unsigned x = (unsigned)A[i]; int k = 0; do { buf[k++] = (char)('0' + x % 10); x /= 10; } while (x); s += buf[0] + k; } return s; }
int k_index2d(int n) { int s = 0; for (int i = 0; i < 64; ++i) for (int j = 0; j < 64; ++j) G2[i][j] = i * j + n; for (int j = 0; j < 64; ++j) for (int i = 0; i < 64; ++i) s += G2[i][j]; return s; }
int k_bytecopy(int n) { static char d[4097]; const char* s = S; char* p = d; for (int i = 0; i < n; ++i) p[i] = s[i]; return d[n / 2] + d[n - 1]; }
int k_listwalk(int) { int s = 0; for (const Node* p = Head; p; p = p->next) s += p->v; return s; }
int k_divmod(int n) { int s = 0; for (int i = 0; i < n; ++i) { int x = A[i]; s += x / 7 + x % 13 + x / 16 + (x & 1023) % 3; } return s; }
int k_shiftmix(int n) { unsigned h = 0; for (int i = 0; i < n; ++i) { unsigned x = (unsigned)A[i]; x ^= x >> 16; x *= 0x85ebca6bu; x ^= x >> 13; x *= 0xc2b2ae35u; x ^= x >> 16; h += x; } return (int)h; }
int k_short_char(int n) { static short sh[4096]; int s = 0; for (int i = 0; i < n; ++i) sh[i] = (short)(A[i] * 3); for (int i = 0; i < n; ++i) s += sh[i] + (signed char)B[i]; return s; }

static void setup()
{
    unsigned x = 12345;
    for (int i = 0; i < 4096; ++i) { x = x * 1103515245u + 12345u; A[i] = (int)((x >> 8) & 0xfffff); B[i] = (unsigned char)(x >> 16); S[i] = (char)('a' + (x >> 20) % 26); Sorted[i] = i * 300; }
    S[4096] = 0;
    for (unsigned i = 0; i < 256; ++i) { unsigned c = i; for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xedb88320u ^ (c >> 1) : c >> 1; crcTab[i] = c; }
    // a list threaded through the array in a scattered order
    Head = 0; int idx = 0;
    for (int i = 0; i < 4096; ++i) { idx = (idx + 1237) & 4095; Nodes[idx].v = i; Nodes[idx].next = Head; Head = &Nodes[idx]; }
}
static const Kernel table[] = {
    { "int.sum_index", k_sum_index, 4096 }, { "int.sum_ptr", k_sum_ptr, 4096 }, { "int.strlen", k_strlen, 0 },
    { "int.gcd", k_gcd, 512 }, { "int.collatz", k_collatz, 300 }, { "int.sieve", k_sieve, 8192 },
    { "int.crc32", k_crc32, 4096 }, { "int.isort", k_isort, 256 }, { "int.bsearch", k_bsearch, 1024 },
    { "int.fnv", k_fnv, 4096 }, { "int.popcnt", k_popcnt, 1024 }, { "int.lcg64", k_lcg64, 4096 },
    { "int.itoa", k_itoa, 1024 }, { "int.index2d", k_index2d, 7 }, { "int.bytecopy", k_bytecopy, 4096 },
    { "int.listwalk", k_listwalk, 0 }, { "int.divmod", k_divmod, 4096 }, { "int.shiftmix", k_shiftmix, 4096 },
    { "int.short_char", k_short_char, 4096 },
};
BENCH_MAIN(table)
