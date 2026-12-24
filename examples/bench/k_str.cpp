// k_str.cpp (review A): string operations and algorithms over strings of the library (the 24 tests of
// lane 12's bench1.cpp in this harness, and seven more of everyday string use)
#include "bench.h"
#include <string>
#include <vector>
#include <deque>
#include <algorithm>
#include <numeric>
using namespace std;
static string s, t, tcb, tf, trv, trt, tap; static const string& c = s; static char buf[100001]; static vector<char> v;
static string Words[64];

int k_vec_range(int) { vector<char> w(s.begin(), s.end()); return w[77] + (int)w.size(); }
int k_vec_assign(int) { v.assign(s.begin(), s.end()); return v[77]; }
int k_vec_insert(int) { v.insert(v.begin() + 5, c.begin(), c.begin() + 50000); v.resize(100000); return v[77] + (int)v.size(); }
int k_str_from_vec(int) { string x(v.begin(), v.end()); return x[5] + (int)x.size(); }
int k_copy_buf(int) { copy(s.begin(), s.end(), buf); return buf[99]; }
int k_copy_str(int) { copy(s.begin(), s.end(), t.begin()); return t[99]; }
int k_copy_backward(int) { copy_backward(tcb.begin(), tcb.end() - 1, tcb.end()); return (int)tcb.size(); }
int k_fill(int) { fill(tf.begin(), tf.end(), 'x'); return tf[99]; }
int k_iter_sum(int) { int sum = 0; for (string::const_iterator i = c.begin(); i != c.end(); ++i) sum += *i; return sum; }
int k_index_sum(int) { int sum = 0; for (size_t i = 0; i < s.size(); ++i) sum += s[i]; return sum; }
int k_accumulate(int) { return accumulate(c.begin(), c.end(), 0); }
int k_find(int) { return (int)(find(c.begin(), c.end(), '!') - c.begin()); }
int k_count(int) { return (int)count(c.begin(), c.end(), 'q'); }
int k_sort(int n) { string x(s, 0, (size_t)n); sort(x.begin(), x.end()); return x[n / 2] + x[n - 1]; }
int k_stable_sort(int n) { string x(s, 0, (size_t)n); stable_sort(x.begin(), x.end()); return x[n / 2] + x[n - 1]; }
int k_reverse(int) { reverse(trv.begin(), trv.end()); reverse(trv.begin(), trv.end()); return trv[99]; }
int k_rotate(int) { rotate(trt.begin(), trt.begin() + 333, trt.end()); return (int)trt.size(); }
int k_equal(int) { return equal(s.begin(), s.end(), c.begin()) ? 1 : 0; }
int k_substr_iters(int n) { int sum = 0; for (int k = 0; k < n; ++k) { string x(s.begin() + k, s.begin() + k + 9); sum += x[2]; } return sum; }
int k_append_range(int) { tap.clear(); tap.append(s.begin(), s.end()); return tap[99] + (int)tap.size(); }
int k_insert_front(int n) { string u; for (int k = 0; k < n; ++k) u.insert(u.begin(), (char)('a' + k % 26)); return u[0] + (int)u.size(); }
int k_erase_front(int n) { string u(s, 0, (size_t)n); while (u.size() > 1) u.erase(u.begin()); return u[0]; }
int k_deque_range(int) { deque<char> d(s.begin(), s.begin() + 20000); return d[77] + (int)d.size(); }
int k_rloop(int) { int sum = 0; for (string::const_reverse_iterator i = c.rbegin(); i != c.rend(); ++i) sum += *i; return sum; }
// everyday use
int k_concat(int n) { string r; for (int i = 0; i < n; ++i) { r += Words[i & 63]; r += ' '; } return (int)r.size() + r[10]; }
int k_compare(int n) { int cnt = 0; for (int i = 0; i < n; ++i) { const string& a = Words[i & 63]; const string& b = Words[(i * 7 + 3) & 63]; if (a < b) ++cnt; if (a == b) cnt += 2; } return cnt; }
int k_find_str(int n) { int cnt = 0; string::size_type pos = 0; for (int i = 0; i < n; ++i) { pos = s.find("qz", pos); if (pos == string::npos) pos = 0; else { ++cnt; ++pos; } } return cnt + (int)pos; }
int k_substr(int n) { int sum = 0; for (int i = 0; i < n; ++i) { string x = s.substr((size_t)i * 3, 12); sum += x[5] + (int)x.size(); } return sum; }
int k_short_ctor(int n) { int sum = 0; for (int i = 0; i < n; ++i) { string x("hello, world"); x[0] = (char)('a' + i % 26); sum += x[0] + (int)x.size(); } return sum; }
int k_long_copy(int n) { int sum = 0; string big(s, 0, 200); for (int i = 0; i < n; ++i) { string y(big); y[1] = 'x'; sum += y[1] + y[199]; } return sum; }
int k_plus(int n) { int sum = 0; for (int i = 0; i < n; ++i) { string x = Words[i & 63] + "-" + Words[(i + 1) & 63] + ".txt"; sum += (int)x.size() + x[1]; } return sum; }

static void setup()
{
    for (int i = 0; i < 100000; ++i) s += (char)(97 + (i * 7919) % 26);
    t = s; tcb = s; tf = s; trv = s; trt = s; v.assign(s.begin(), s.end());
    for (int i = 0; i < 64; ++i) { Words[i] = s.substr((size_t)i * 37, (size_t)(3 + i % 11)); }
}
static const Kernel table[] = {
    { "str.vec_range", k_vec_range, 0 }, { "str.vec_assign", k_vec_assign, 0 }, { "str.vec_insert", k_vec_insert, 0 },
    { "str.from_vec", k_str_from_vec, 0 }, { "str.copy_buf", k_copy_buf, 0 }, { "str.copy_str", k_copy_str, 0 },
    { "str.copy_backward", k_copy_backward, 0 }, { "str.fill", k_fill, 0 }, { "str.iter_sum", k_iter_sum, 0 },
    { "str.index_sum", k_index_sum, 0 }, { "str.accumulate", k_accumulate, 0 }, { "str.find", k_find, 0 },
    { "str.count", k_count, 0 }, { "str.sort", k_sort, 20000 }, { "str.stable_sort", k_stable_sort, 20000 },
    { "str.reverse", k_reverse, 0 }, { "str.rotate", k_rotate, 0 }, { "str.equal", k_equal, 0 },
    { "str.substr_iters", k_substr_iters, 1000 }, { "str.append_range", k_append_range, 0 }, { "str.insert_front", k_insert_front, 2000 },
    { "str.erase_front", k_erase_front, 2000 }, { "str.deque_range", k_deque_range, 0 }, { "str.rloop", k_rloop, 0 },
    { "str.concat", k_concat, 1000 }, { "str.compare", k_compare, 4096 }, { "str.find_str", k_find_str, 200 },
    { "str.substr", k_substr, 1000 }, { "str.short_ctor", k_short_ctor, 1000 }, { "str.long_copy", k_long_copy, 1000 },
    { "str.plus", k_plus, 1000 },
};
BENCH_MAIN(table)
