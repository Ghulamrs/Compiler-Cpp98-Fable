// Row G166: the member candidates of an overloaded operator, those of the first operand's class and its bases, and
// the non-member candidates of ordinary and argument-dependent lookup are one set, resolved in one overload resolution
// with the first operand as the members' implied object argument (13.3.1.2/3, 13.3.1/4, /5); the members were resolved
// first and a viable one taken. Every overloadable binary operator, unary and postfix operators, compound assignment,
// the object's cv against a non-member's reference, an rvalue object, a member of a base against a non-member taking
// the derived class, templates on both sides, the namespace's operators seen from a member function of a class with
// an operator of its own, a class with a conversion function beside its own inserter into a stream class, and the
// members a using-declaration brings into a derived class, whose implied object parameter is the derived class's.
#include <cstdio>
struct P {
    int v;
    P() : v(0) {}
    const char* operator<<(long) { return "P::<<(long)"; }
    const char* operator+(double) const { return "P::+(double)"; }
    const char* operator-(int) const { return "P::-(int) const"; }
    const char* operator*(int) { return "P::*(int)"; }
    const char* operator/(char) { return "P::/(char)"; }
    const char* operator%(int) { return "P::%(int)"; }
    const char* operator&(long) { return "P::&(long)"; }
    const char* operator|(long) { return "P::|(long)"; }
    const char* operator^(long) { return "P::^(long)"; }
    const char* operator>>(long) { return "P::>>(long)"; }
    const char* operator<(long) { return "P::<(long)"; }
    const char* operator==(long) { return "P::==(long)"; }
    const char* operator&&(long) { return "P::&&(long)"; }
    const char* operator,(long) { return "P::,(long)"; }
    const char* operator+=(long) { return "P::+=(long)"; }
    const char* operator-() const { return "P::-() const"; }
    const char* operator++(int) const { return "P::++(int) const"; }
    const char* operator!() const { return "P::!() const"; }
};
const char* operator<<(P&, int) { return "<<(P&, int)"; }
const char* operator+(const P&, int) { return "+(const P&, int)"; }
const char* operator-(P&, int) { return "-(P&, int)"; }
const char* operator*(const P&, int) { return "*(const P&, int)"; }
const char* operator/(P&, int) { return "/(P&, int)"; }
const char* operator%(P&, long) { return "%(P&, long)"; }
const char* operator&(P&, int) { return "&(P&, int)"; }
const char* operator|(P&, int) { return "|(P&, int)"; }
const char* operator^(P&, int) { return "^(P&, int)"; }
const char* operator>>(P&, int) { return ">>(P&, int)"; }
const char* operator<(P&, int) { return "<(P&, int)"; }
const char* operator==(P&, int) { return "==(P&, int)"; }
const char* operator&&(P&, int) { return "&&(P&, int)"; }
const char* operator,(P&, int) { return ",(P&, int)"; }
const char* operator+=(P&, int) { return "+=(P&, int)"; }
const char* operator-(P&) { return "-(P&)"; }
const char* operator++(P&, int) { return "++(P&, int)"; }
const char* operator!(P&) { return "!(P&)"; }
struct B { const char* operator+(int) { return "B::+(int)"; } const char* operator*(long) { return "B::*(long)"; } };
struct D : B { };
const char* operator+(D&, int) { return "+(D&, int)"; }
const char* operator*(B&, int) { return "*(B&, int)"; }
struct T {
    template <class U> const char* operator+(U) { return "T::+<U>(U)"; }
    const char* operator-(long) { return "T::-(long)"; }
};
template <class U> const char* operator-(T&, U) { return "-<U>(T&, U)"; }
const char* operator+(T&, long) { return "+(T&, long)"; }
namespace ns {
    struct Q { int q; };
    const char* operator+(const Q&, int) { return "ns::+(const Q&, int)"; }
}
const char* operator+(const ns::Q&, long) { return "::+(const ns::Q&, long)"; }
struct W {
    const char* operator+(const W&) const { return "W::+(const W&)"; }
    const char* use(ns::Q& q) { return q + 1; }
    const char* use2(P& p) { return p + 1; }
};
struct Own {
    int n;
    explicit Own(int k) : n(k) {}
    operator int() const { return n; }
};
struct Out {
    Out& operator<<(int k) { std::printf("%d", k); return *this; }
    Out& operator<<(const char* s) { std::printf("%s", s); return *this; }
    Out& operator<<(char c) { std::printf("%c", c); return *this; }
    Out& operator<<(double d) { std::printf("%.1f", d); return *this; }
};
Out& operator<<(Out& o, const Own& x) { return o << "Own(" << x.n << ")"; }
struct R { const char* operator<<(int) { return "R::<<(int)"; } };
const char* operator<<(const R&, int) { return "<<(const R&, int)"; }
struct UB {
    const char* operator+(int) { return "UB::+(int)"; }
    UB& operator=(int) { std::printf("UB::=(int)\n"); return *this; }
    template <class T> const char* operator*(T*) { return "UB::*<T>(T*)"; }
};
struct UD : UB {
    UD() {}
    UD(int) { std::printf("UD(int)\n"); }
    using UB::operator+;
    using UB::operator=;
    using UB::operator*;
    const char* operator+(double) { return "UD::+(double)"; }
    template <class T> const char* operator*(T) { return "UD::*<T>(T)"; }
};
const char* operator+(UB&, int) { return "+(UB&, int)"; }
int main()
{
    P p; const P cp;
    std::printf("%s\n%s\n%s\n", p << 1, p + 1, p - 1);
    std::printf("%s\n%s\n%s\n", p * 1, p / 1, p % 1);
    std::printf("%s\n%s\n%s\n", p & 1, p | 1, p ^ 1);
    std::printf("%s\n%s\n%s\n", p >> 1, p < 1, p == 1);
    std::printf("%s\n%s\n%s\n", p && 1, (p, 1), p += 1);
    std::printf("%s\n%s\n%s\n", -p, p++, !p);
    std::printf("%s\n%s\n%s\n", p << 1L, p + 1.5, cp + 1);
    std::printf("%s\n%s\n", cp - 1, !cp);
    std::printf("%s\n", P() + 1);
    D d; B b;
    std::printf("%s\n%s\n%s\n", d + 1, d * 1, b + 1);
    T t;
    std::printf("%s\n%s\n%s\n", t + 1, t + 1L, t - 1);
    std::printf("%s\n", t - 1L);
    ns::Q q; q.q = 0; W w;
    std::printf("%s\n%s\n%s\n", q + 1, q + 1L, w.use(q));
    std::printf("%s\n", w.use2(p));
    R r; const R cr = R();
    std::printf("%s\n%s\n", r << 1, cr << 1);
    Out out; Own own(7);
    out << own << " " << Own(8) + 1 << ' ' << 1.5 << '\n';
    UD ud; int i = 0;
    std::printf("%s\n", ud * &i);
    ud = 5;
    std::printf("%s %s %s\n", ud * 1, ud + 2.0, ud + 1);
    return 0;
}
