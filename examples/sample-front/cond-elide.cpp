// Row G272: a conditional whose operands are class rvalues, or a class rvalue and an lvalue of the class, is an
// rvalue, a temporary (5.16/3, 5.16/6); the copy of the chosen rvalue operand into it may be elided (12.8/15), and
// cppparse elides it: the reference is bound to the operand's own temporary. cl 19.44 copies it, cl 19.52 does not;
// both conform. Checked against cppparse's own expected output (sandbox\build-cppparse.ps1, test 17), not against
// cl's build; front.cpp's conditional takes two lvalues and is an lvalue, where no copy is made.
#include <cstdio>

struct L {
    int v;
    L(int x) : v(x) { std::printf("L%d ", v); }
    L(const L& o) : v(o.v + 100) { std::printf("Lc%d ", v); }
    ~L() { std::printf("~L%d ", v); }
};

int main()
{
    { L a(25); const L& r = true ? L(26) : a; std::printf("| ?: %d ", r.v); } std::printf("| scope\n");
    { L a(35); const L& r = false ? a : L(36); std::printf("| ?: %d ", r.v); } std::printf("| scope\n");
    { const L& r = true ? L(45) : L(46); std::printf("| ?: %d ", r.v); } std::printf("| scope\n");
    return 0;
}
