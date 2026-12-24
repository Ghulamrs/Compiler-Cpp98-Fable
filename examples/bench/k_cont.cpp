// k_cont.cpp (review A): containers and algorithms of the library (the 19 tests of lane 12's bench2f.cpp in this
// harness, and fourteen more)
#include "bench.h"
#include <string>
#include <vector>
#include <list>
#include <map>
#include <set>
#include <deque>
#include <queue>
#include <stack>
#include <memory>
#include <functional>
#include <algorithm>
#include <numeric>
using namespace std;
struct Handle { int* p; explicit Handle(int* q) : p(q) {} int& operator*() const { return *p; } Handle& operator++() { ++p; return *this; } Handle operator++(int) { Handle t(*this); ++p; return t; } bool operator!=(const Handle& o) const { return p != o.p; } };
struct Money { int cents; Money(int c = 0) : cents(c) {} Money operator+(const Money& o) const { return Money(cents + o.cents); } Money& operator+=(const Money& o) { cents += o.cents; return *this; } bool operator<(const Money& o) const { return cents < o.cents; } };
static vector<int> v; static list<int> l; static const list<int>& cl = l; static map<int, int> m; static set<int> st; static vector<Money> mv;
static vector<double> vd; static vector<string> vs; static vector<int> sortedv;

int k_vec_loop(int) { int s = 0; for (vector<int>::iterator i = v.begin(); i != v.end(); ++i) s += *i; return s; }
int k_vec_accum(int) { return accumulate(v.begin(), v.end(), 0); }
int k_vec_rloop(int) { int s = 0; for (vector<int>::reverse_iterator i = v.rbegin(); i != v.rend(); ++i) s += *i; return s; }
int k_vec_raccum(int) { return accumulate(v.rbegin(), v.rend(), 0); }
int k_vec_sort(int) { vector<int> w(v); sort(w.begin(), w.end()); return w[99] + w[19999]; }
int k_list_loop(int) { int s = 0; for (list<int>::iterator i = l.begin(); i != l.end(); ++i) s += *i; return s; }
int k_list_accum(int) { return accumulate(l.begin(), l.end(), 0); }
int k_list_rloop(int) { int s = 0; for (list<int>::const_reverse_iterator i = cl.rbegin(); i != cl.rend(); ++i) s += *i; return s; }
int k_list_find(int) { return find(l.begin(), l.end(), -1) == l.end() ? 1 : 0; }
int k_list_copy(int) { list<int> c(l); return c.front() + (int)c.size(); }
int k_map_loop(int) { int s = 0; for (map<int, int>::iterator i = m.begin(); i != m.end(); ++i) s += i->second; return s; }
int k_map_find(int n) { int s = 0; for (int k = 0; k < n; ++k) s += m.find((k * 7) % 10007)->second; return s; }
int k_set_loop(int) { int s = 0; for (set<int>::const_iterator i = st.begin(); i != st.end(); ++i) s += *i; return s; }
int k_handle_loop(int) { int s = 0; Handle e(&v[0] + v.size()); for (Handle h(&v[0]); h != e; ++h) s += *h; return s; }
int k_handle_post(int) { int s = 0; Handle e(&v[0] + v.size()); for (Handle h(&v[0]); h != e; ) s += *h++; return s; }
int k_money_sum(int) { Money t; for (size_t i = 0; i < mv.size(); ++i) t = t + mv[i]; return t.cents; }
int k_money_accum(int) { return accumulate(mv.begin(), mv.end(), Money()).cents; }
int k_money_sort(int) { vector<Money> w(mv); sort(w.begin(), w.end()); return w[99].cents + w[19999].cents; }
int k_auto_ptr(int n) { int s = 0; for (int k = 0; k < n; ++k) { auto_ptr<int> a(new int(k)); auto_ptr<int> b(a); s += *b; } return s; }
// more
int k_vec_push(int n) { vector<int> w; for (int i = 0; i < n; ++i) w.push_back(i ^ 5); return w[n / 2] + (int)w.size(); }
int k_vec_index(int) { double s = 0; for (size_t i = 0; i < vd.size(); ++i) s += vd[i]; return (int)s; }
int k_vec_at_write(int n) { vector<int> w((size_t)n); for (int i = 0; i < n; ++i) w[i] = i * 3; int s = 0; for (int i = 0; i < n; ++i) s += w[i]; return s; }
int k_map_insert(int n) { map<int, int> mm; for (int i = 0; i < n; ++i) mm[(i * 7919) % 10007] += i; return (int)mm.size() + mm[7919]; }
int k_map_string(int n) { map<string, int> mm; for (int i = 0; i < n; ++i) ++mm[vs[i % 512]]; return (int)mm.size() + mm[vs[3]]; }
int k_set_insert(int n) { set<int> ss; for (int i = 0; i < n; ++i) ss.insert((i * 7919) % 4099); return (int)ss.size() + *ss.begin(); }
int k_list_push_erase(int n) { list<int> ll; for (int i = 0; i < n; ++i) ll.push_back(i); int s = 0; for (list<int>::iterator i = ll.begin(); i != ll.end(); ) { if (*i & 1) i = ll.erase(i); else { s += *i; ++i; } } return s + (int)ll.size(); }
int k_deque_fifo(int n) { deque<int> d; int s = 0; for (int i = 0; i < n; ++i) { d.push_back(i); if (d.size() > 64) { s += d.front(); d.pop_front(); } } return s + (int)d.size(); }
static bool descFn(int a, int b) { return a > b; }
int k_sort_fn(int) { vector<int> w(v); sort(w.begin(), w.end(), descFn); return w[99] + w[19999]; }
int k_sort_functor(int) { vector<int> w(v); sort(w.begin(), w.end(), greater<int>()); return w[99] + w[19999]; }
int k_lower_bound(int n) { int s = 0; for (int k = 0; k < n; ++k) s += (int)(lower_bound(sortedv.begin(), sortedv.end(), (k * 7919) % 10007) - sortedv.begin()); return s; }
int k_sort_strings(int) { vector<string> w(vs); sort(w.begin(), w.end()); return (int)w[0].size() + w[511][0]; }
int k_vec_of_vec(int n) { vector<vector<int> > g((size_t)n); for (int i = 0; i < n; ++i) for (int j = 0; j < 16; ++j) g[i].push_back(i + j); int s = 0; for (int i = 0; i < n; ++i) s += g[i][i & 15]; return s; }
int k_prio_queue(int n) { priority_queue<int> q; for (int i = 0; i < n; ++i) q.push(v[i]); int s = 0; while (!q.empty()) { s ^= q.top(); q.pop(); } return s; }
int k_stack_adapt(int n) { stack<int> q; int s = 0; for (int i = 0; i < n; ++i) { q.push(i); if ((i & 3) == 3) { s += q.top(); q.pop(); } } return s + (int)q.size(); }
int k_unique_copy(int) { vector<int> w(sortedv); w.erase(unique(w.begin(), w.end()), w.end()); return (int)w.size(); }

static void setup()
{
    for (int i = 0; i < 20000; ++i) { v.push_back((i * 7919) % 10007); m[v[i]] += i; st.insert(v[i]); mv.push_back(Money(v[i])); vd.push_back(v[i] * 0.5); }
    l.assign(v.begin(), v.end());
    sortedv = v; sort(sortedv.begin(), sortedv.end());
    for (int i = 0; i < 512; ++i) { string w; int len = 3 + i % 9; for (int j = 0; j < len; ++j) w += (char)('a' + (i * 31 + j * 7) % 26); vs.push_back(w); }
}
static const Kernel table[] = {
    { "cont.vec_loop", k_vec_loop, 0 }, { "cont.vec_accum", k_vec_accum, 0 }, { "cont.vec_rloop", k_vec_rloop, 0 },
    { "cont.vec_raccum", k_vec_raccum, 0 }, { "cont.vec_sort", k_vec_sort, 0 }, { "cont.list_loop", k_list_loop, 0 },
    { "cont.list_accum", k_list_accum, 0 }, { "cont.list_rloop", k_list_rloop, 0 }, { "cont.list_find", k_list_find, 0 },
    { "cont.list_copy", k_list_copy, 0 }, { "cont.map_loop", k_map_loop, 0 }, { "cont.map_find", k_map_find, 1000 },
    { "cont.set_loop", k_set_loop, 0 }, { "cont.handle_loop", k_handle_loop, 0 }, { "cont.handle_post", k_handle_post, 0 },
    { "cont.money_sum", k_money_sum, 0 }, { "cont.money_accum", k_money_accum, 0 }, { "cont.money_sort", k_money_sort, 0 },
    { "cont.auto_ptr", k_auto_ptr, 1000 }, { "cont.vec_push", k_vec_push, 10000 }, { "cont.vec_index", k_vec_index, 0 },
    { "cont.vec_write", k_vec_at_write, 10000 }, { "cont.map_insert", k_map_insert, 5000 }, { "cont.map_string", k_map_string, 5000 },
    { "cont.set_insert", k_set_insert, 5000 }, { "cont.list_push_erase", k_list_push_erase, 2000 }, { "cont.deque_fifo", k_deque_fifo, 10000 },
    { "cont.sort_fn", k_sort_fn, 0 }, { "cont.sort_functor", k_sort_functor, 0 }, { "cont.lower_bound", k_lower_bound, 1000 },
    { "cont.sort_strings", k_sort_strings, 0 }, { "cont.vec_of_vec", k_vec_of_vec, 500 }, { "cont.prio_queue", k_prio_queue, 5000 },
    { "cont.stack", k_stack_adapt, 10000 }, { "cont.unique", k_unique_copy, 0 },
};
BENCH_MAIN(table)
