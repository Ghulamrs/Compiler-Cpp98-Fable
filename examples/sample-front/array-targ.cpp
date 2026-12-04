// array-targ.cpp - an array type as a template argument is decorated as cl decorates it (row G36): W<int[4]> is
// ?$W@$$BY03H@ ("$$B" and the array's code, as a type descriptor spells it), where it was QEAH, the const pointer a
// parameter of that type would be, so W<int[4]> and W<int* const> in one unit were one symbol ("duplicate
// symbol"). The shapes: arrays of one and two dimensions, of a class, of pointers, of const and volatile elements,
// a pointer to an array; the class's static data member and member functions, functions taking the classes,
// typeid names, a handler, dynamic_cast, function templates deduced with arrays (??$tf@$$BY02H@@).
// Test 17 compares the output with cl's build of this file, at -O0 and -O2 in the three exception models, and
// every vftable of the -O0 listing, slot for slot and by its decorated name, with the tables of cl's listing.
// Strict C++98.
#include <cstdio>
#include <typeinfo>
struct C { int c; };
template<class T> struct W {
    static int count;
    virtual int size() const { return (int)sizeof(T); }
    virtual ~W() {}
    int m(T*) { return 1; }
};
template<class T> int W<T>::count = 0;
int f1(W<int[4]>& w) { return w.size(); }
int f2(W<int* const>& w) { return w.size(); }
int f3(W<int[2][3]>& w) { return w.size(); }
int f4(W<C[5]>& w) { return w.size(); }
int f5(W<int*[6]>& w) { return w.size(); }
int f6(W<const int[7]>& w) { return w.size(); }
int f7(W<volatile char[8]>& w) { return w.size(); }
int f8(W<int (*)[9]>& w) { return w.size(); }
template<class T> int tf(T&) { return (int)sizeof(T); }
template<class T> struct Z { };
template<class T> int zt(Z<T>) { return (int)sizeof(T); }
int main()
{
    W<int[4]> a; W<int* const> b; W<int[2][3]> c; W<C[5]> d; W<int*[6]> e; W<const int[7]> f; W<volatile char[8]> g; W<int (*)[9]> h;
    std::printf("1 %d %d %d %d %d %d %d %d\n", f1(a), f2(b), f3(c), f4(d), f5(e), f6(f), f7(g), f8(h));
    ++W<int[4]>::count; W<int* const>::count += 2;
    std::printf("2 %d %d\n", W<int[4]>::count, W<int* const>::count);
    std::printf("3 %s\n", typeid(a).name());
    std::printf("4 %s\n", typeid(b).name());
    std::printf("5 %s\n", typeid(c).name());
    std::printf("6 %s\n", typeid(f).name());
    std::printf("7 %d\n", typeid(a) == typeid(b));
    int x[4]; const int y[2] = { 1, 2 };
    std::printf("8 %d %d %d\n", tf(x), tf(y), a.m(&x));
    Z<int[3]> z; Z<C[2][2]> z2;
    std::printf("9 %d %d\n", zt(z), zt(z2));
    try { throw a; } catch (W<int* const>&) { std::printf("10 wrong\n"); } catch (W<int[4]>& r) { std::printf("10 right %d\n", r.size()); }
    W<int[4]>* pa = &a; W<int[4]>* pb = dynamic_cast<W<int[4]>*>(pa);
    std::printf("11 %d\n", pb == pa);
    return 0;
}
