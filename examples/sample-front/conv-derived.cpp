// conv-derived.cpp - of a non-const object, a non-const conversion function to a class derived from the target class
// beats a const one of the same class to the target class itself (row G91; 13.3.3/1: the implied object argument's
// binding is compared before the result's conversion, 13.3.3.2/3). "struct PQ { operator Q(); operator U() const; };
// PQ pq; U u = pq;" with Q derived from U took operator U (the search ended with the functions to U itself).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot, with the tables of cl's listing.
// The groups: a a non-const and a const object, a reference to each, a by-value argument, a return; b the result
// decides when the binding does not (both const, both non-const, functions of a base and a derived class);
// c a class template; d polymorphic classes.
// Strict C++98.
#include <cstdio>
struct U { int v; U(int x) : v(x) {} };
struct Q : U { Q(int x) : U(x) {} };
struct PQ {
    operator Q() { std::printf("PQ->Q "); return Q(30); }
    operator U() const { std::printf("PQ->U "); return U(31); }
};
struct BothConst { operator Q() const { return Q(40); } operator U() const { return U(41); } };
struct BothPlain { operator Q() { return Q(50); } operator U() { return U(51); } };
struct BaseU { operator U() const { return U(60); } };
struct DerQ : BaseU { operator Q() { return Q(61); } };
template <class T> struct Box {
    T t;
    Box(int x) : t(x) {}
    operator Q() { return Q(t + 100); }
    operator U() const { return U(t + 200); }
};
struct PU { int v; PU(int x) : v(x) {} virtual int f() const { return v; } virtual ~PU() {} };
struct PD : PU { PD(int x) : PU(x) {} int f() const { return v + 1000; } };
struct PConv { operator PD() { return PD(70); } operator PU() const { return PU(71); } };
int takeU(U u) { return u.v; }
U giveU(PQ& p) { return p; }
U giveCU(const PQ& p) { return p; }
int main() {
    // a
    PQ pq; const PQ cpq = PQ();
    U u1 = pq; U u2 = cpq; std::printf("a1 %d %d\n", u1.v, u2.v);
    PQ& rp = pq; const PQ& crp = pq;
    U u3 = rp; U u4 = crp; std::printf("a2 %d %d\n", u3.v, u4.v);
    int t1 = takeU(pq); int t2 = takeU(cpq); std::printf("a3 %d %d\n", t1, t2);
    int t3 = giveU(pq).v; int t4 = giveCU(pq).v; std::printf("a4 %d %d\n", t3, t4);
    U u5(pq); std::printf("a5 %d\n", u5.v);
    // b
    BothConst bc; BothPlain bp; DerQ dq;
    U b1 = bc; U b2 = bp; U b3 = dq; std::printf("b1 %d %d %d\n", b1.v, b2.v, b3.v);
    // c
    Box<int> bx(1); const Box<int> cbx(2);
    U c1 = bx; U c2 = cbx; std::printf("c1 %d %d\n", c1.v, c2.v);
    // d
    PConv pc; const PConv cpc = PConv();
    PU d1 = pc; PU d2 = cpc; std::printf("d1 %d %d\n", d1.f(), d2.f());
    return 0;
}
