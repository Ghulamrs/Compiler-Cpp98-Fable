// operator-ambiguous-refused.cpp - operators whose member and non-member candidates are one set (13.3.1.2/3, row
// G166); test 17 expects the errors on the lines from 23 on, as cl refuses them (C2593, C2666, C2248). The member is
// better in one operand and the non-member in the other, or the object binds the member better than the non-member's
// reference while the right operand goes the other way; a private member chosen over a public non-member. These
// called the member, viable or not better, before the non-members were looked at.
struct P { int operator+(int) { return 1; } };
int operator+(P&, int) { return 2; }
struct Q { int operator*(int) const { return 1; } };
int operator*(Q&, long) { return 2; }
struct B { int operator%(int) { return 1; } };
struct D : B { };
int operator%(B&, int) { return 2; }
struct R { int operator<<(long) { return 1; } };
int operator<<(const R&, int) { return 2; }
class H { int operator-(int) { return 1; } public: H() {} };
int operator-(const H&, long) { return 2; }
namespace ns { struct T { }; int operator&(T&, int) { return 2; } }
struct U : ns::T { int operator&(long) { return 1; } };
P p; Q q; D d; R r; H h; U u;
int f()
{
    int s = 0;
    s += p + 1;
    s += q * 1;
    s += d % 1;
    s += r << 1;
    s += h - 1;
    s += u & 1;
    return s;
}
