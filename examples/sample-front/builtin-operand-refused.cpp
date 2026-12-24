// builtin-operand-refused.cpp - unary, increment, compound assignment and subscript operators whose class operand
// reaches no built-in candidate or more than one equally good (13.6, 13.3.3/2; row G83's built-in operator part);
// test 17 expects an error on each line from 18 on, as cl refuses them. Two conversion functions to int and double, a
// conversion to a const reference (no modifiable lvalue for ++), a conversion to double for ~ and %=, a conversion to
// void* for *, two conversions to pointers for [].
struct Y { operator int() const { return 2; } operator double() const { return 2.5; } };
struct CR { int v; operator const int&() const { return v; } };
struct X { operator double() const { return 1.5; } };
struct VP { operator void*() const { return 0; } };
struct V2 { int a[2]; char b[2]; operator int*() { return a; } operator char*() { return b; } };
Y y; CR cr; X xd; VP vp; V2 v2;
int f()
{
    int r = 0;
    int x = 1;
    double g = 1.0;
    (void)g;
    r += -y;
    r += ++cr;
    r += ~xd;
    (void)*vp;
    x += y;
    x %= xd;
    r += v2[1];
    return r + x;
}
