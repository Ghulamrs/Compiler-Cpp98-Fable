// k_mem.cpp (review A): memory allocation: new and delete of small objects and arrays, trees and lists of nodes,
// containers and strings created and destroyed
#include "bench.h"
#include <vector>
#include <string>
struct Obj { int a; double b; Obj(int x) : a(x), b(x * 0.5) {} ~Obj() { a = 0; } };
struct TNode { int key; TNode* l; TNode* r; TNode(int k) : key(k), l(0), r(0) {} };
struct LNode { int v; LNode* next; };
static int Keys[2048];

int k_new_int(int n) { int s = 0; for (int i = 0; i < n; ++i) { int* p = new int(i); s += *p; delete p; } return s; }
int k_new_array(int n) { int s = 0; for (int i = 0; i < n; ++i) { char* p = new char[64 + (i & 63)]; p[0] = (char)i; p[63] = 1; s += p[0] + p[63]; delete[] p; } return s; }
int k_new_obj(int n) { int s = 0; for (int i = 0; i < n; ++i) { Obj* p = new Obj(i); s += p->a + (int)p->b; delete p; } return s; }
static void insertNode(TNode*& root, int k) { TNode** pp = &root; while (*pp) pp = k < (*pp)->key ? &(*pp)->l : &(*pp)->r; *pp = new TNode(k); }
static int sumTree(const TNode* t) { return t ? t->key + sumTree(t->l) + sumTree(t->r) : 0; }
static void freeTree(TNode* t) { if (t) { freeTree(t->l); freeTree(t->r); delete t; } }
int k_tree(int n) { TNode* root = 0; for (int i = 0; i < n; ++i) insertNode(root, Keys[i]); int s = sumTree(root); freeTree(root); return s; }
int k_list_nodes(int n) { LNode* head = 0; for (int i = 0; i < n; ++i) { LNode* p = new LNode; p->v = i; p->next = head; head = p; } int s = 0; while (head) { LNode* p = head; head = p->next; s += p->v; delete p; } return s; }
int k_vec_alloc(int n) { int s = 0; for (int i = 0; i < n; ++i) { std::vector<int> v(100, i); s += v[50]; } return s; }
int k_string_alloc(int n) { int s = 0; for (int i = 0; i < n; ++i) { std::string x("a string that is longer than any small buffer would hold"); s += (int)x.size() + x[i % 20]; } return s; }

static void setup() { unsigned x = 77; for (int i = 0; i < 2048; ++i) { x = x * 1103515245u + 12345u; Keys[i] = (int)((x >> 8) & 0xfffff); } }
static const Kernel table[] = {
    { "mem.new_int", k_new_int, 1000 }, { "mem.new_array", k_new_array, 1000 }, { "mem.new_obj", k_new_obj, 1000 },
    { "mem.tree", k_tree, 2048 }, { "mem.list_nodes", k_list_nodes, 2000 }, { "mem.vec_alloc", k_vec_alloc, 1000 },
    { "mem.string_alloc", k_string_alloc, 1000 },
};
BENCH_MAIN(table)
