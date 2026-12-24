// k_fp.cpp (review A): array and matrix loops with float and double
#include "bench.h"
#include <cmath>
static double X[2048], Y[2048], Z[2048]; static float FX[2048], FY[2048];
static double MA[48][48], MB[48][48], MC[48][48];
static double* RA[48]; static double* RB[48]; static double* RC[48];
static int IX[2048];

int k_dot(int n) { double s = 0; for (int i = 0; i < n; ++i) s += X[i] * Y[i]; return (int)(s * 16); }
int k_daxpy(int n) { double a = 1.25; for (int i = 0; i < n; ++i) Z[i] = a * X[i] + Y[i]; return (int)(Z[n / 2] * 1024); }
int k_matmul_ijk(int n) { for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) { double s = 0; for (int k = 0; k < n; ++k) s += MA[i][k] * MB[k][j]; MC[i][j] = s; } return (int)(MC[n / 2][n / 3] * 64); }
int k_matmul_ikj(int n) { for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) MC[i][j] = 0; for (int i = 0; i < n; ++i) for (int k = 0; k < n; ++k) { double a = MA[i][k]; for (int j = 0; j < n; ++j) MC[i][j] += a * MB[k][j]; } return (int)(MC[n / 2][n / 3] * 64); }
int k_matmul_pp(int n) { double** a = RA; double** b = RB; double** c = RC; for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) { double s = 0; for (int k = 0; k < n; ++k) s += a[i][k] * b[k][j]; c[i][j] = s; } return (int)(c[n / 2][n / 3] * 64); }
int k_horner(int n) { double s = 0; for (int i = 0; i < n; ++i) { double x = X[i]; s += ((((0.5 * x + 1.5) * x - 2.25) * x + 0.75) * x - 1.0) * x + 3.0; } return (int)(s * 16); }
int k_f2i(int n) { int s = 0; double d = 0; for (int i = 0; i < n; ++i) { s += (int)(X[i] * 3.7); d += IX[i]; } return s + (int)d; }
int k_stencil(int n) { for (int i = 1; i < n - 1; ++i) Z[i] = (X[i - 1] + X[i] + X[i + 1]) * (1.0 / 3.0); return (int)(Z[n / 2] * 4096); }
int k_nbody(int n) { double e = 0; for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j) { double dx = X[i] - X[j], dy = Y[i] - Y[j], dz = X[i + 64] - X[j + 64]; e += 1.0 / std::sqrt(dx * dx + dy * dy + dz * dz + 0.01); } return (int)(e * 16); }
int k_fsum(int n) { float s = 0; for (int i = 0; i < n; ++i) s += FX[i] * FY[i] + 0.5f; return (int)(s * 4); }
int k_mandel(int n) { int tot = 0; for (int py = 0; py < n; ++py) for (int px = 0; px < n; ++px) { double cr = -2.0 + 3.0 * px / n, ci = -1.0 + 2.0 * py / n, zr = 0, zi = 0; int it = 0; while (it < 64 && zr * zr + zi * zi < 4.0) { double t = zr * zr - zi * zi + cr; zi = 2 * zr * zi + ci; zr = t; ++it; } tot += it; } return tot; }
int k_fbranch(int n) { double s = 0; for (int i = 0; i < n; ++i) { double x = X[i]; if (x > 0.5) s += x; else s -= x * 0.5; } return (int)(s * 256); }
int k_fmixed(int n) { double s = 0; for (int i = 0; i < n; ++i) { float f = FX[i]; s += f * X[i] + (double)IX[i] * 0.001; } return (int)(s * 16); }
int k_fmaxabs(int n) { double m = 0; for (int i = 0; i < n; ++i) { double d = std::fabs(X[i] - Y[i]); if (d > m) m = d; } return (int)(m * 65536); }

static void setup()
{
    unsigned x = 4711;
    for (int i = 0; i < 2048; ++i) { x = x * 1103515245u + 12345u; X[i] = (double)((x >> 8) & 0xffff) / 65536.0; x = x * 1103515245u + 12345u; Y[i] = (double)((x >> 8) & 0xffff) / 65536.0; FX[i] = (float)X[i]; FY[i] = (float)Y[i]; IX[i] = (int)((x >> 12) & 1023); }
    for (int i = 0; i < 48; ++i) { RA[i] = MA[i]; RB[i] = MB[i]; RC[i] = MC[i]; for (int j = 0; j < 48; ++j) { MA[i][j] = X[i * 40 + j]; MB[i][j] = Y[i * 40 + j]; } }
}
static const Kernel table[] = {
    { "fp.dot", k_dot, 2048 }, { "fp.daxpy", k_daxpy, 2048 }, { "fp.matmul_ijk", k_matmul_ijk, 48 },
    { "fp.matmul_ikj", k_matmul_ikj, 48 }, { "fp.matmul_pp", k_matmul_pp, 48 }, { "fp.horner", k_horner, 2048 },
    { "fp.f2i", k_f2i, 2048 }, { "fp.stencil", k_stencil, 2048 }, { "fp.nbody", k_nbody, 64 },
    { "fp.fsum", k_fsum, 2048 }, { "fp.mandel", k_mandel, 24 }, { "fp.fbranch", k_fbranch, 2048 },
    { "fp.fmixed", k_fmixed, 2048 }, { "fp.fmaxabs", k_fmaxabs, 2048 },
};
BENCH_MAIN(table)
