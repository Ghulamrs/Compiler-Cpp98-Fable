// handler-result.cpp - a class result built in a handler from the handler's by-value parameter (row G210). cl
// 19.52.37029 and 19.53.36930 read the parameter as 0 at /O1 and /O2 when the handler returns a class: "catch (int
// v) { p.a = v + 5; p.b = v + 7; return p; }" gives "5 7" for a thrown 1 (cl 19.44.35230 and cl 19.52.36725, and
// every cl at /Od, give "6 8"). examples/sample-ehx, whose reference is cl's optimised build, catches by reference
// since then; the by-value forms are here, where test 17 compares with cl's /Od build of this file, at -O0 and -O2
// in the three exception models.
// The lines: the object named outside the handler; one built in the handler; the parameter copied first.
// Strict C++98.
#include <cstdio>
struct Plain { int a, b; };
static void throwInt(int v) { throw v + 1; }
static void noThrow(int) {}
static Plain named(void (*f)(int))
{
    Plain p;
    p.a = 1; p.b = 2;
    try { f(0); }
    catch (int v) { p.a = v + 5; p.b = v + 7; return p; }
    return p;
}
static Plain local(void (*f)(int))
{
    Plain p;
    p.a = 1; p.b = 2;
    try { f(0); }
    catch (int v) { Plain q; q.a = v + 5; q.b = v + 7; return q; }
    return p;
}
static Plain copied(void (*f)(int))
{
    Plain p;
    p.a = 1; p.b = 2;
    try { f(0); }
    catch (int v) { int w = v; p.a = w + 5; p.b = w + 7; return p; }
    return p;
}
int main()
{
    std::setvbuf(stdout, 0, _IONBF, 0);
    { Plain p = named(throwInt); Plain q = named(noThrow); std::printf("named: %d %d | %d %d\n", p.a, p.b, q.a, q.b); }
    { Plain p = local(throwInt); Plain q = local(noThrow); std::printf("local: %d %d | %d %d\n", p.a, p.b, q.a, q.b); }
    { Plain p = copied(throwInt); Plain q = copied(noThrow); std::printf("copied: %d %d | %d %d\n", p.a, p.b, q.a, q.b); }
    return 0;
}