// k_io.cpp (review A): formatted output and input through the library's streams (cppparse: its own iostream,
// libcpp\iostream.cpp linked in; cl: Microsoft's), with sprintf and sscanf as the C library's scale
#include "bench.h"
#include <sstream>
#include <string>
#include <iomanip>
static int A[1024]; static std::string Line;

int k_oss_int(int n) { std::ostringstream o; for (int i = 0; i < n; ++i) o << A[i] << ' '; return (int)o.str().size(); }
int k_oss_double(int n) { std::ostringstream o; for (int i = 0; i < n; ++i) o << A[i] * 0.125 << ' '; return (int)o.str().size(); }
int k_oss_mixed(int n) { std::ostringstream o; for (int i = 0; i < n; ++i) o << "item " << std::setw(6) << A[i] << ": " << std::hex << A[i] << std::dec << '\n'; return (int)o.str().size(); }
int k_iss_int(int n) { std::istringstream in(Line); int s = 0, v; for (int i = 0; i < n && (in >> v); ++i) s += v; return s; }
int k_getline(int) { std::istringstream in(Line); std::string w; int c = 0; while (std::getline(in, w, ' ')) c += (int)w.size(); return c; }
int k_sprintf(int n) { char buf[64]; int s = 0; for (int i = 0; i < n; ++i) s += std::sprintf(buf, "%d %x", A[i], A[i]); return s; }

static void setup()
{
    unsigned x = 11; std::ostringstream o;
    for (int i = 0; i < 1024; ++i) { x = x * 1103515245u + 12345u; A[i] = (int)((x >> 8) & 0xfffff); o << A[i] << ' '; }
    Line = o.str();
}
static const Kernel table[] = {
    { "io.oss_int", k_oss_int, 1024 }, { "io.oss_double", k_oss_double, 1024 }, { "io.oss_mixed", k_oss_mixed, 256 },
    { "io.iss_int", k_iss_int, 1024 }, { "io.getline", k_getline, 0 }, { "io.sprintf", k_sprintf, 1024 },
};
BENCH_MAIN(table)
