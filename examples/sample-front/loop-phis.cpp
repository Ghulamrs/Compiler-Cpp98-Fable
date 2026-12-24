// Row G295 (from -O1): the value a loop starts with, or the one a variable keeps through a branch that changes nothing,
// stays when the optimiser simplifies one of the values that meet at a block: loops with continue and break, nested ones,
// a while over an outer variable, branches that assign a variable to itself or whose condition is known. Reduced from
// random programs.
#include <cstdio>
unsigned h = 0;
void mix(int x) { h = h * 31 + (unsigned)x; }
void keep(int a) { int x0 = 3; int x1 = a; for (int i = 0; i < 3; ++i) { x0 = x1; if (x0 != x0) continue; { int t = x1; x1 = x1; x1 = t; } } mix(x0); }
void next(int a, int b) { int x0 = 0; int x1 = 3; int x2 = a + b; for (int i = 0; i < 2; ++i) { if (1) { x0 = ((x0 & 13) + a) & 0xFFFFF; } else { } if (x0 < x2) continue; x1 = x1; } mix(x0); mix(x1); mix(x2); }
void arm(int a, int b) { int x0 = 0; int x1 = a; int x2 = b; for (int i = 0; i < 2; ++i) { if (x2 & 2) { x1 = x1; x0 = x2; } else { } if (x2 < x2) { } else { mix(x0); } } }
void once(int a, int b) { int n = 5; int x0 = a + b; int x1 = 3; if (x0 < x0) { } else { for (int i = 0; i < 3; ++i) { x0 = x1; if (x1 & 8) continue; while (n > 0) { --n; mix(x1); } x0 = x1; } } mix(x0); mix(x1); }
void drain(int a, int b) { int n = 5; int x0 = 0; int x1 = 3; int x2 = a + b; int x3 = a + b; if (x1 != x0) { x1 = x0; } else { x2 = ((x0 + x3) + n) & 0xFFFFF; } while (n > 0) { --n; } if (x0 < x2) { x2 = x0; x3 = x3; } mix(x0); mix(x1); mix(x2); mix(x3); }
void swapped(int a, int b) { int n = 5; int x0 = b; int x1 = 3; int x2 = a; int x3 = 0; for (int i = 0; i < 1; ++i) { x1 = (b + b) & 0xFFFFF; if (x1 != x2) continue; { int t = x3; x3 = x3; x3 = t; } } while (n > 0) { --n; mix(x0); mix(x1); x0 = x3; } }
void always(int a, int b) { int x0 = a + b; int x1 = 0; int x2 = 3; int x3 = a + b; { int t = x3; x3 = x2; x2 = t; } for (int i = 0; i < 4; ++i) { x0 = x3; if (x1 == x1) continue; x3 = x3; x1 = x3; } mix(x0); mix(x1); mix(x2); mix(x3); }
void nested(int a, int b)
{
    int x0 = 3, x1 = a, x2 = a, x3 = a;
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 4; ++j) {
            for (int k = 0; k < 3; ++k) { x3 = x2; mix(x0); ++x3; }
            if (x1 < x1) x3 = x1; else { int t = x0; x0 += 3; x0 = t; }
            mix(x1);
            if (x1 & 8) break;
        }
        mix(x2 + b);
    }
    mix(x0); mix(x1); mix(x2); mix(x3);
}
// a value stored through a pointer and read back, kept for the next round while its variable goes on (G299)
struct S { int x, y; double d; };
struct Guard { int k; Guard(int n) : k(n) {} ~Guard() { mix(k); } };
#define Y if (p->y) mix(1);
int lag(S* p, int a, int n) { Guard g(1); int c = 0, w = 7, v = a; for (int i = 0; i < n; ++i) { mix(w); p->x = v; if (c) p->y = 1; int t = p->x; v = v * 3 + 1; w = t; } mix(v); return w; }
double lagd(S* p, double a, int n) { Guard g(6); int c = 0; double w = 7, v = a; for (int i = 0; i < n; ++i) { mix((int)w); p->d = v; if (c) p->y = 1; double t = p->d; v = v * 3 + 1; w = t; } mix((int)v); return w; }
int laga(int a, int n) { Guard g(3); int c = 0, m[4], w = 7, v = a; for (int i = 0; i < n; ++i) { mix(w); m[1] = v; if (c) m[2] = 1; int t = m[1]; v = v * 3 + 1; w = t; } mix(v); return w; }
int lag3(S* p, int a, int n) { int w = 7, v = a; for (int i = 0; i < n; ++i) { mix(w); p->y = 0; p->x = v; Y Y Y int t = p->x; v = v * 3 + 1; w = t; } mix(v); return w; }
int lag4(S* p, int a, int n) { int w = 7, v = a; for (int i = 0; i < n; ++i) { mix(w); p->y = 0; p->x = v; Y Y Y Y int t = p->x; v = v * 3 + 1; w = t; } mix(v); return w; }
int lag5(S* p, int a, int n) { int w = 7, v = a; for (int i = 0; i < n; ++i) { mix(w); p->y = 0; p->x = v; Y Y Y Y Y int t = p->x; v = v * 3 + 1; w = t; } mix(v); return w; }
void show(const char* what) { std::printf("%s %u\n", what, h); h = 0; }
int main()
{
    const int A[3] = { 1, -7, 30 }, B[3] = { 2, 12, 3 };
    for (int i = 0; i < 3; ++i) {
        const int a = A[i], b = B[i];
        keep(a); show("keep"); next(a, b); show("next"); arm(a, b); show("arm"); once(a, b); show("once");
        drain(a, b); show("drain"); swapped(a, b); show("swapped"); always(a, b); show("always"); nested(a, b); show("nested");
    }
    S s = { 1, 2, 1.0 };
    for (int n = 1; n < 4; ++n) {
        mix(lag(&s, 3, n)); show("lag"); mix((int)lagd(&s, 3, n)); show("lagd"); mix(laga(3, n)); show("laga");
        mix(lag3(&s, 3, n)); show("lag3"); mix(lag4(&s, 3, n)); show("lag4"); mix(lag5(&s, 3, n)); show("lag5");
    }
    return 0;
}
