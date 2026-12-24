// builtin-ambiguous-refused.cpp - operators whose built-in candidates (13.6) compete with each other or with a
// user-declared operator and leave no best one (13.3.1.2/3, 13.3.3/2, row G167); test 17 expects an error on each
// line from 18 on, as cl refuses them (C2593, C2666, C2679). A class with two conversion functions to arithmetic types,
// one to unsigned and one to long, an operand that converts to bool through either of two functions, an enumeration
// beside an operator that takes it with an int, and a converting constructor beside the enumeration's promotion.
// These called the class's conversion to long, or the user's operator; the last was refused as now.
struct Y { operator int() const { return 2; } operator double() const { return 2.5; } };
struct UL { operator unsigned() const { return 2; } operator long() const { return 2; } };
struct X { operator double() const { return 1.5; } };
enum E { E0, E1 };
int operator+(E, int) { return 1; }
struct S { int v; S(int x) : v(x) {} };
int operator-(E, const S&) { return 2; }
Y y; UL ul; X x; E e = E1; S s(3);
int f()
{
    int r = 0;
    r += y + 1;
    r += y < 1.0;
    r += ul + 1;
    r += x || y;
    r += e + 1L;
    r += e - s.v;
    r += x % 2;
    return r;
}
