// Row G194: the converting constructors of the target class and the conversion functions of the operand's class are
// candidates of one overload resolution (13.3.1.4, 13.3.1.5, 13.3.1.6): the operand is compared against the
// constructor's first parameter and against the function's implied object parameter. A non-const conversion function
// binds a non-const object better than A(const X&) (it was the constructor whenever one converted); a const one
// binds no better, a derived-to-base conversion of the operand is worse, A(X&) beats a const function for a non-const
// X, and of two equally good a non-template beats a conversion function template's specialisation. Two that are
// equally good otherwise are ambiguous (refused, as cl's C2664 and C2440). cl differs from the standard where a
// copy-initialisation `A a = x;` or `return x;` meets both: it takes the constructor; those are not here.
#include <cstdio>
struct X1;
struct A1 { char how; A1(char h) : how(h) {} A1(const X1&) : how('c') {} };
struct X1 { operator A1() { return A1('f'); } };
struct Bs { int b; Bs() : b(1) {} };
struct A2 { char how; explicit A2(char h, int) : how(h) {} A2(const Bs&) : how('c') {} };
struct X2 : Bs { operator A2() const { return A2('f', 0); } };
struct A3;
struct X3 { operator A3() const; };
struct A3 { char how; explicit A3(char h, int) : how(h) {} A3(X3&) : how('n') {} };
X3::operator A3() const { return A3('f', 0); }
struct X5;
struct A5 { char how; A5() : how('0') {} A5(char h) : how(h) {} A5(const X5&) : how('c') {} };
struct DA5 : A5 { DA5() { how = 'g'; } };
struct X5 { operator DA5() { return DA5(); } };
struct X6;
struct A6 { char how; A6(char h) : how(h) {} A6(const X6&) : how('c') {} };
struct X6 { template <class T> operator T() const { return T('t'); } };
static char take1(A1 a) { return a.how; }
static char ref1(const A1& a) { return a.how; }
static char take2(A2 a) { return a.how; }
static char take3(const A3& a) { return a.how; }
static char take5(A5 a) { return a.how; }
static char take6(A6 a) { return a.how; }
static char ref5(const A5& a) { return a.how; }
int main()
{
    { X1 x; const X1 cx = X1(); A1 b = cx; const A1& r = x; A1 e('e'); e = x; std::printf("%c%c%c%c%c X1\n", b.how, r.how, take1(x), ref1(cx), e.how); }
    { X2 x; const A2& r = x; A2 e('e', 0); e = x; std::printf("%c%c%c X2\n", r.how, take2(x), e.how); }
    { X3 x; const X3 cx = X3(); A3 a = x; A3 b = cx; std::printf("%c%c%c%c X3\n", a.how, b.how, take3(x), take3(cx)); }
    { X5 x; const X5 cx = X5(); std::printf("%c%c%c X5\n", take5(x), take5(cx), ref5(cx)); }
    { X6 x; A6 a = x; std::printf("%c%c X6\n", a.how, take6(x)); }
    return 0;
}
