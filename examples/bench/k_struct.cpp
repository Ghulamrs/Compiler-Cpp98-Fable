// k_struct.cpp (review A): struct and class copies, fields, bit-fields, memcpy and memset
#include "bench.h"
struct S16 { int a, b, c, d; };
struct S64 { int v[16]; };
struct S256 { char c[256]; };
struct Part { double x, y, z; int id; };
struct Rec { int key; short tag; char flag; double val; Rec() : key(0), tag(0), flag(0), val(0) {} Rec(const Rec& o) : key(o.key), tag(o.tag), flag(o.flag), val(o.val) {} Rec& operator=(const Rec& o) { key = o.key; tag = o.tag; flag = o.flag; val = o.val; return *this; } };
struct Bits { unsigned a : 3; unsigned b : 7; unsigned c : 12; unsigned d : 10; };
static S16 A16[1024], B16[1024]; static S64 A64[256], B64[256]; static S256 A256[64], B256[64];
static Part Parts[1024]; static Rec RA[1024], RB[1024]; static Bits Bf[1024]; static char Buf1[4096], Buf2[4096];

int k_copy16(int n) { for (int i = 0; i < n; ++i) B16[i] = A16[i]; return B16[n / 2].c + B16[n - 1].d; }
int k_copy64(int n) { for (int i = 0; i < n; ++i) B64[i] = A64[i]; return B64[n / 2].v[7] + B64[n - 1].v[15]; }
int k_copy256(int n) { for (int i = 0; i < n; ++i) B256[i] = A256[i]; return B256[n / 2].c[100] + B256[n - 1].c[255]; }
int k_aos(int n) { double s = 0; int ids = 0; for (int i = 0; i < n; ++i) { s += Parts[i].x * Parts[i].y + Parts[i].z; ids += Parts[i].id; } return (int)(s * 64) + ids; }
int k_swap(int n) { for (int i = 0, j = n - 1; i < j; ++i, --j) { S16 t = A16[i]; A16[i] = A16[j]; A16[j] = t; } for (int i = 0, j = n - 1; i < j; ++i, --j) { S16 t = A16[i]; A16[i] = A16[j]; A16[j] = t; } return A16[3].a + A16[n - 2].b; }
int k_ctor_copy(int n) { for (int i = 0; i < n; ++i) { Rec t(RA[i]); t.key += 1; RB[i] = t; } return RB[n / 2].key + (int)RB[n - 1].val; }
int k_bitfield(int n) { int s = 0; for (int i = 0; i < n; ++i) { Bits b = Bf[i]; b.c = b.c + b.a; b.b ^= b.d & 127; s += b.a + b.b + b.c + b.d; } return s; }
int k_memcpy(int n) { int s = 0; for (int i = 0; i < 16; ++i) { std::memcpy(Buf2, Buf1, (std::size_t)n); s += Buf2[i * 7]; } return s; }
int k_memset_small(int n) { int s = 0; for (int i = 0; i < n; ++i) { char t[24]; std::memset(t, i, sizeof t); s += t[i % 24]; } return s; }
static S16 mk16(int i) { S16 r; r.a = i; r.b = i * 2; r.c = i ^ 5; r.d = -i; return r; }
int k_local_struct(int n) { int s = 0; for (int i = 0; i < n; ++i) { S16 t = mk16(i); S16 u = t; u.b += t.c; s += u.a + u.b + u.d; } return s; }
int k_field_update(int n) { for (int i = 0; i < n; ++i) { Parts[i].x += 0.5; Parts[i].id ^= 1; } for (int i = 0; i < n; ++i) { Parts[i].x -= 0.5; Parts[i].id ^= 1; } return Parts[n / 2].id + (int)(Parts[n - 1].x * 16); }
int k_struct_array_init(int n) { int s = 0; for (int i = 0; i < n; ++i) { int t[8] = { i, 1, 2, 3, 4, 5, 6, 7 }; S16 q = { i, i, 2, 3 }; s += t[i & 7] + q.b; } return s; }

static void setup()
{
    unsigned x = 5;
    for (int i = 0; i < 1024; ++i) {
        x = x * 1103515245u + 12345u;
        A16[i].a = (int)(x >> 8); A16[i].b = i; A16[i].c = (int)(x >> 20); A16[i].d = -i;
        Parts[i].x = (double)((x >> 8) & 255) / 16; Parts[i].y = (double)((x >> 16) & 255) / 32; Parts[i].z = i; Parts[i].id = (int)(x >> 28);
        RA[i].key = (int)(x >> 12); RA[i].tag = (short)i; RA[i].flag = (char)(x >> 30); RA[i].val = i * 0.5;
        Bf[i].a = x >> 4; Bf[i].b = x >> 9; Bf[i].c = x >> 14; Bf[i].d = x >> 22;
    }
    for (int i = 0; i < 256; ++i) for (int j = 0; j < 16; ++j) A64[i].v[j] = i * 16 + j;
    for (int i = 0; i < 64; ++i) for (int j = 0; j < 256; ++j) A256[i].c[j] = (char)(i + j);
    for (int i = 0; i < 4096; ++i) Buf1[i] = (char)(i * 7);
}
static const Kernel table[] = {
    { "struct.copy16", k_copy16, 1024 }, { "struct.copy64", k_copy64, 256 }, { "struct.copy256", k_copy256, 64 },
    { "struct.aos", k_aos, 1024 }, { "struct.swap", k_swap, 1024 }, { "struct.ctor_copy", k_ctor_copy, 1024 },
    { "struct.bitfield", k_bitfield, 1024 }, { "struct.memcpy", k_memcpy, 4096 }, { "struct.memset_small", k_memset_small, 1024 },
    { "struct.local", k_local_struct, 2048 }, { "struct.field_update", k_field_update, 1024 }, { "struct.array_init", k_struct_array_init, 2048 },
};
BENCH_MAIN(table)
