// k_mix.cpp (review A): larger mixed code: the repository's Matrix<T,R,C> and Vector<T,N> templates (Matrix.hpp,
// Vector.hpp), the matrix class over std::vector of lane 12's benchm.cpp (the known "matrix product" figure), and
// the sample-matrix library (examples\sample-matrix\matrix.cpp, linked in): product, power, determinant, inverse
#include "bench.h"
#include "Matrix.hpp"
#include "examples/sample-matrix/matrix.hpp"
#include <vector>
#include <cstddef>
typedef Matrix<double, 4, 4> M44;
typedef Vector<double, 4> V4;
typedef Vector<double, 3> V3;
static double Seed[64];

int k_m44_mul(int n) { M44 a = M44::fromArray(Seed), b = M44::fromArray(Seed + 16), acc = M44::identity(); for (int i = 0; i < n; ++i) { acc = acc * a; acc = acc * b; acc(0, 0) = 1.0; } return (int)(acc(1, 2) * 1e6) + (int)(acc(3, 3) * 1e6); }
int k_m44_inverse(int n) { M44 a = M44::fromArray(Seed); double s = 0; for (int i = 0; i < n; ++i) { a(0, 0) = 3.0 + (i & 7); M44 inv = a.inverse(); s += inv(1, 1) + inv(2, 3); } return (int)(s * 4096); }
int k_m44_det(int n) { M44 a = M44::fromArray(Seed); double s = 0; for (int i = 0; i < n; ++i) { a(1, 1) = 2.0 + (i & 7); s += a.determinant(); } return (int)(s * 4096); }
int k_m44_transpose_vec(int n) { M44 a = M44::fromArray(Seed); V4 v(1.0, 0.5, 0.25, 0.125); double s = 0; for (int i = 0; i < n; ++i) { M44 t = a.transpose(); V4 r = v * t; s += r[0] + r[3]; v[1] = r[2] * 0.01; } return (int)(s * 4096); }
int k_v3_ops(int n) { V3 acc; for (int i = 0; i + 5 < n; i += 3) { V3 a(Seed[i & 63], Seed[(i + 1) & 63], Seed[(i + 2) & 63]); V3 b(Seed[(i + 3) & 63], Seed[(i + 4) & 63], Seed[(i + 5) & 63]); acc += a.cross(b) * a.dot(b) - b / 4.0; } return (int)((acc[0] + acc[1] + acc[2]) * 4096); }
int k_v3_normalize(int n) { double s = 0; for (int i = 0; i < n; ++i) { V3 a(Seed[i & 63] + 1.0, Seed[(i + 7) & 63], Seed[(i + 13) & 63]); s += a.normalized().x(); } return (int)(s * 4096); }

// benchm.cpp's class
class DMatrix {
    int rows_, cols_; std::vector<double> data_;
public:
    DMatrix(int r, int c, double f) : rows_(r), cols_(c), data_((std::size_t)r * c, f) {}
    int rows() const { return rows_; } int cols() const { return cols_; }
    double& operator()(int r, int c) { return data_[index(r, c)]; } double operator()(int r, int c) const { return data_[index(r, c)]; }
    std::size_t index(int r, int c) const { return static_cast<std::size_t>(r) * cols_ + c; }
    std::size_t size() const { return data_.size(); }
    DMatrix& operator+=(const DMatrix& o) { for (std::size_t i = 0; i < data_.size(); ++i) data_[i] += o.data_[i]; return *this; }
};
static DMatrix* DA; static DMatrix* DB; static DMatrix* DP;
static void tMul(DMatrix& p, const DMatrix& a, const DMatrix& b) { for (int i = 0; i < a.rows(); ++i) for (int k = 0; k < a.cols(); ++k) { const double x = a(i, k); for (int j = 0; j < b.cols(); ++j) p(i, j) += x * b(k, j); } }
static void tFill(DMatrix& p, double v) { for (int i = 0; i < p.rows(); ++i) for (int j = 0; j < p.cols(); ++j) p(i, j) = v; }
static void tTrans(DMatrix& t, const DMatrix& a) { for (int r = 0; r < a.rows(); ++r) for (int c = 0; c < a.cols(); ++c) t(c, r) = a(r, c); }
int k_dm_fill(int) { tFill(*DP, 2.0); return (int)(*DP)(3, 4); }
int k_dm_mul(int) { tFill(*DP, 0.0); tMul(*DP, *DA, *DB); return (int)((*DP)(3, 4) * 16); }
int k_dm_trans(int) { tTrans(*DP, *DA); return (int)((*DP)(3, 4) * 16); }
int k_dm_add(int) { tFill(*DP, 1.0); *DP += *DA; return (int)((*DP)(3, 4) * 16); }

// the sample-matrix library
static mx::Matrix* XA;
int k_mx_product(int) { mx::Matrix p = *XA * *XA; return (int)(p(3, 4) * 1024); }
int k_mx_power(int n) { mx::Matrix p = mx::power(*XA, n); return (int)(p.sum() * 1e-3); }
int k_mx_det(int) { double d = mx::determinant(*XA); return (int)(d * 1e3) & 0xffff; }
int k_mx_inverse(int) { mx::Matrix inv = mx::inverse(*XA); return (int)(inv(2, 2) * 1e6); }
int k_mx_transpose_sum(int) { mx::Matrix t = XA->transpose(); t += *XA; t *= 0.5; return (int)(t.sum() * 16); }

static void setup()
{
    unsigned x = 2026;
    for (int i = 0; i < 64; ++i) { x = x * 1103515245u + 12345u; Seed[i] = (double)((x >> 8) & 0xffff) / 65536.0 + (i % 5 == 0 ? 2.0 : 0.0); }
    DA = new DMatrix(120, 120, 1.5); DB = new DMatrix(120, 120, 0.5); DP = new DMatrix(120, 120, 0);
    for (int i = 0; i < 120; ++i) for (int j = 0; j < 120; ++j) { x = x * 1103515245u + 12345u; (*DA)(i, j) = (double)((x >> 8) & 0xff) / 256.0; (*DB)(i, j) = (double)((x >> 16) & 0xff) / 256.0; }
    XA = new mx::Matrix(40, 40, 0.0);
    for (int i = 0; i < 40; ++i) for (int j = 0; j < 40; ++j) { x = x * 1103515245u + 12345u; (*XA)(i, j) = (double)((x >> 8) & 0xff) / 2560.0 + (i == j ? 1.0 : 0.0); }
}
static const Kernel table[] = {
    { "mix.m44_mul", k_m44_mul, 500 }, { "mix.m44_inverse", k_m44_inverse, 200 }, { "mix.m44_det", k_m44_det, 1000 },
    { "mix.m44_transp_vec", k_m44_transpose_vec, 500 }, { "mix.v3_ops", k_v3_ops, 3000 }, { "mix.v3_normalize", k_v3_normalize, 2000 },
    { "mix.dm_fill", k_dm_fill, 0 }, { "mix.dm_mul", k_dm_mul, 0 }, { "mix.dm_trans", k_dm_trans, 0 }, { "mix.dm_add", k_dm_add, 0 },
    { "mix.mx_product", k_mx_product, 0 }, { "mix.mx_power", k_mx_power, 5 }, { "mix.mx_det", k_mx_det, 0 },
    { "mix.mx_inverse", k_mx_inverse, 0 }, { "mix.mx_transp_sum", k_mx_transpose_sum, 0 },
};
BENCH_MAIN(table)
