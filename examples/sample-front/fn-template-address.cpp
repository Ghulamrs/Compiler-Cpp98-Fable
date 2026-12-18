// Row G224: the address of a function template's specialisation that its explicit template arguments name (14.8.1):
// "tfn<char>" and "&tfn<int>" passed, assigned, returned, cast, called through the address, given to a parameter that is
// deduced. Where the arguments leave a parameter open or fit several templates, the target's type chooses (13.4).
// Before, such a call was accepted without a diagnostic and did not link.
#include <cstdio>
#include <typeinfo>

typedef void (*Fp)();
typedef int (*Ip)(int);
void example(void (*fcn)(void)) { fcn(); }
int take(int (*f)(int)) { return f(4); }
int takeRef(int (&f)(int)) { return f(5); }
int twice(const int& k, int (*f)(const int&)) { return f(k) + f(k); }

template <class T> void tfn(void) { std::printf("tfn%d ", (int)sizeof(T)); }
template <class T> T tval(T x) { return x + 1; }
template <class T> void mixed(int n) { std::printf("mixed%d%d ", n, (int)sizeof(T)); }
template <int N> void num(void) { std::printf("num%d ", N); }
template <class T, int N> int sum(int x) { return x + N + (int)sizeof(T); }
template <class R, class T> R conv(T t) { return (R)t * 2; }
template <class T, class U> U last(T t) { return (U)(t + 3); }
template <class T> int byRef(const T& t) { return (int)sizeof(t) + t; }
template <class T> inline T* pointer(T* p) { return p + 1; }
namespace ns {
    template <class T> void in(void) { std::printf("in%d ", (int)sizeof(T)); }
    namespace deep { template <class T> int at(int x) { return x * (int)sizeof(T); } }
}

// a result type that a partial specialisation with a parameter of the same name gives
template <class T> struct Kind { typedef char type; };
template <class T> struct Kind<T*> { typedef int type; };
template <class T> typename Kind<T*>::type viaKind(T t) { return t + 40; }
template <class T, class U> typename Kind<T*>::type viaKind2(T t, U u) { return t * 10 + u; }
// the most specialised of two templates, with the arguments written and one left open
template <class T, class U> int order(T, U) { return 1; }
template <class T> int order(T, T) { return 2; }

// overloaded templates: the target's type chooses among the specialisations
template <class T> int which(T) { return 1; }
template <class T> int which(T*) { return 2; }
template <class T> int which(T, T) { return 3; }
int which(int) { return 4; }
template <> int which<short>(short) { return 5; }

struct S {
    Fp fp;
    S(Fp f) : fp(f) { f(); }
    template <class T> static void st(void) { std::printf("st%d ", (int)sizeof(T)); }
    template <class T> static int add(int x) { return x + (int)sizeof(T); }
    template <class T> int member(int x) const { return x * 100 + (int)sizeof(T) + base; }
    int base;
};
template <class T> struct Box {
    template <class U> static int size(int x) { return x + (int)(sizeof(T) * 10 + sizeof(U)); }
    static int own(int x) { return take(size<char>) + take(&size<T>) + x; }
    static int other(int x) { return take(tval<int>) + take(&Box<char>::size<T>) + x; }
};
template <class F> void generic(F f) { f(); }
template <class F> int genericRef(F& f) { return f(6); }
template <class A, class R> int deduced(R (*f)(A)) { return (int)sizeof(A) * 10 + (int)sizeof(R); }

Fp table[] = { tfn<char>, &tfn<int>, num<7>, &ns::in<short>, S::st<double> };
Ip fromNamespace = &ns::deep::at<int>;
struct Entry { const char* name; Ip f; };
const Entry entries[] = { { "a", tval<int> }, { "b", &sum<char, 5> }, { "c", S::add<int> } };
Fp give(int n) { if (n == 0) return &tfn<short>; return n == 1 ? tfn<char> : num<2>; }
void withDefault(Fp f = &tfn<long long>) { f(); }
int throughStatic() { static Ip f = &conv<int, int>; return f(8); }
template <class T> void throughTemplate() { example(tfn<T>); const int size = sizeof(T); Fp f = &num<size>; f(); generic(&tfn<T*>); }
template <class T> int recurse(int n);
template <class T> int recurse(int n) { int (*f)(int) = &recurse<T>; return n == 0 ? (int)sizeof(T) : f(n - 1); }

int main()
{
    std::setvbuf(stdout, 0, _IONBF, 0);
    example(tfn<char>); example(&tfn<int>); example((tfn<short>)); example(&(tfn<double>)); std::printf("1\n");
    Fp p = tfn<char>; p(); Fp q = &tfn<int>; q(); p = &tfn<double>; p(); p = tfn<short>; p(); Fp r(num<3>); r(); std::printf("2\n");
    std::printf("%d %d %d %d 3\n", take(tval<int>), take(&tval<int>), takeRef(tval<int>), twice(3, byRef<int>));
    { void (*m)(int) = mixed<char>; m(1); m = &mixed<int>; m(2); example(num<3>); example(&num<4>); std::printf("%d %d 4\n", take(sum<char, 10>), take(&sum<int, 20>)); }
    std::printf("%d %d %d ", take(conv<int, int>), take(conv<int>), take(&last<int, int>)); { int (*a)(int) = last<int>; double (*b)(char) = &last; std::printf("%d %g 5\n", a(1), b(2)); }
    example(ns::in<char>); example(&ns::in<int>); example(::ns::in<double>); std::printf("%d %d 6\n", fromNamespace(5), take(ns::deep::at<short>));
    { S a(tfn<char>); S b(&S::st<int>); Fp c = (Fp)tfn<short>; c(); static_cast<Fp>(&tfn<double>)(); reinterpret_cast<Ip>(tval<int>)(1); Fp d = S::st<short>; d(); std::printf("7\n"); }
    tfn<char>(); (&tfn<int>)(); (tfn<short>)(); (&num<9>)(); std::printf("%d 8\n", (&tval<int>)(1));
    for (int i = 0; i < 5; ++i) table[i](); give(0)(); give(1)(); give(2)(); example(table[0] ? tfn<char> : table[1]); example(p ? &tfn<int> : &tfn<char>); std::printf("9\n");
    for (int i = 0; i < 3; ++i) std::printf("%s%d ", entries[i].name, entries[i].f(10)); withDefault(); withDefault(tfn<char>); std::printf("%d 10\n", throughStatic());
    generic(tfn<char>); generic(&tfn<int>); generic<Fp>(num<5>); std::printf("%d %d %d 11\n", genericRef(tval<int>), deduced(&tval<short>), deduced(conv<double, char>));
    { int (*a)(int) = which<int>; int (*b)(int*) = &which<int>; int (*c)(int, int) = which; int (*d)(int) = which; int (*e)(short) = which<short>; int (*f)(long*) = which; int x = 0; long y = 0;
      std::printf("%d %d %d %d %d %d 12\n", a(1), b(&x), c(1, 2), d(1), e(1), f(&y)); }
    { int (S::*m)(int) const = &S::member<char>; S s(tfn<char>); s.base = 7; std::printf("%d %d 13\n", (s.*m)(2), s.member<int>(3)); }
    std::printf("%d %d 14\n", Box<short>::own(1), Box<int>::other(2));
    throughTemplate<char>(); throughTemplate<long long>(); std::printf("%d 15\n", recurse<short>(3));
    std::printf("%d %d %d 16\n", typeid(&tfn<int>) == typeid(Fp), typeid(tval<int>) == typeid(int(int)), tfn<char> == table[0] && &tfn<char> != table[1]);
    { int (*a)(char) = &viaKind<char>; int (*b)(char, int) = viaKind2<char>; int (*c)(int, int) = order<int>; int (*d)(int, int) = order; std::printf("%d %d %d %d ", a(2), b(1, 5), c(1, 2), d(1, 2)); }
    { int v[3] = { 1, 2, 3 }; int* (*f)(int*) = &pointer<int>; std::printf("%d 17\n", *f(v)); }
    return 0;
}
