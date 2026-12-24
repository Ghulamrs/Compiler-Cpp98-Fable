// k_virt.cpp (review A): virtual calls, multiple inheritance, dynamic_cast, pointers to members
#include "bench.h"
struct Shape { int w, h; Shape(int a, int b) : w(a), h(b) {} virtual ~Shape() {} virtual int area() const = 0; virtual int perim() const { return 2 * (w + h); } };
struct Rect : Shape { Rect(int a, int b) : Shape(a, b) {} virtual int area() const { return w * h; } };
struct Tri : Shape { Tri(int a, int b) : Shape(a, b) {} virtual int area() const { return w * h / 2; } virtual int perim() const { return w + h + (w + h) / 2; } };
struct Sq : Rect { Sq(int a) : Rect(a, a) {} virtual int area() const { return w * w; } };
static Shape* Mixed[512]; static Shape* Mono[512];
struct Named { virtual ~Named() {} virtual int id() const = 0; };
struct Sized { int n; Sized() : n(3) {} virtual ~Sized() {} virtual int size() const { return n; } };
struct Both : Named, Sized { int k; Both(int v) : k(v) {} virtual int id() const { return k; } virtual int size() const { return n + k; } };
static Sized* SecondBase[256];

int k_virt_mixed(int n) { int s = 0; for (int i = 0; i < n; ++i) s += Mixed[i]->area() + Mixed[i]->perim(); return s; }
int k_virt_mono(int n) { int s = 0; for (int i = 0; i < n; ++i) s += Mono[i]->area(); return s; }
static int useShape(const Shape& sh, int k) { return sh.area() + k; }
int k_virt_local(int n) { int s = 0; for (int i = 0; i < n; ++i) { Rect r(i, 3); s += useShape(r, i); } return s; }
int k_virt_mi(int n) { int s = 0; for (int i = 0; i < n; ++i) s += SecondBase[i & 255]->size(); return s; }
int k_dyncast(int n) { int c = 0; for (int i = 0; i < n; ++i) { if (dynamic_cast<Rect*>(Mixed[i])) ++c; if (dynamic_cast<Sq*>(Mixed[i])) c += 2; } return c; }
typedef int (Shape::*ShapeFn)() const;
static ShapeFn Fns[2] = { &Shape::area, &Shape::perim };
int k_memfnptr(int n) { int s = 0; for (int i = 0; i < n; ++i) s += (Mixed[i]->*Fns[i & 1])(); return s; }
int k_virt_newdel(int n) { int s = 0; for (int i = 0; i < n; ++i) { Shape* p = (i & 1) ? (Shape*)new Rect(i, 2) : (Shape*)new Tri(i, 4); s += p->area(); delete p; } return s; }

static void setup()
{
    unsigned x = 7;
    for (int i = 0; i < 512; ++i) {
        x = x * 1103515245u + 12345u; int w = (int)((x >> 8) & 31) + 1, h = (int)((x >> 16) & 31) + 1;
        switch ((x >> 24) % 3) { case 0: Mixed[i] = new Rect(w, h); break; case 1: Mixed[i] = new Tri(w, h); break; default: Mixed[i] = new Sq(w); }
        Mono[i] = new Rect(w, h);
    }
    for (int i = 0; i < 256; ++i) SecondBase[i] = new Both(i);
}
static const Kernel table[] = {
    { "virt.mixed", k_virt_mixed, 512 }, { "virt.mono", k_virt_mono, 512 }, { "virt.local", k_virt_local, 2048 },
    { "virt.mi", k_virt_mi, 2048 }, { "virt.dyncast", k_dyncast, 512 }, { "virt.memfnptr", k_memfnptr, 512 },
    { "virt.newdel", k_virt_newdel, 256 },
};
BENCH_MAIN(table)
