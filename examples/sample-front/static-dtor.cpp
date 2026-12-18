// Row G212: an object of static storage whose class has a destructor and no constructor is destroyed after main, in the
// reverse order of the objects' construction (3.6.3/1). An object's place in that order is its definition's, whether a
// constructor, an initialiser or nothing builds it. Before, an object that nothing builds was never destroyed.
#include <cstdio>

static int destroyed = 0;
struct N { int k; ~N() { ++destroyed; std::printf("~N%d ", k); } };                          // an aggregate with a destructor
struct C { int k; C(int v) : k(v) { std::printf("C%d ", k); } ~C() { std::printf("~C%d\n", k); } };
int number(int v) { std::printf("n%d ", v); return v; }

// (the first object defined is destroyed last: it prints how many of the others were)
struct Count { ~Count() { std::printf("%d destroyed\n", destroyed); } };
Count countOfAll;

C first(1);
N plain;
N constant = { 2 };
N computed = { number(3) };
const N constObject = { 4 };
C second(2);

N array[3];
N sized[] = { { 5 }, { 6 } };
N fewer[4] = { { 7 }, { number(8) } };
typedef N Pair[2];
Pair pairs[2];
C third(3);

struct HasMember { N n; int j; };
struct HasBase : N { int j; };
struct HasArray { int j; N n[2]; };
HasMember member;
HasMember memberGiven = { { 9 }, 1 };
HasBase base;
HasArray arrayMember;
C fourth(4);

struct Holder { static N s; static N t; static const N u; static HasMember v[2]; struct In { static N w; }; };
N Holder::s;
N Holder::t = { 10 };
const N Holder::u = { 11 };
HasMember Holder::v[2];
N Holder::In::w;
C fifth(5);

namespace { N unnamed; N unnamedGiven = { 12 }; }
namespace named { N inside; static HasMember internal; }
extern N declared;
N declared;
extern "C" { N linkage; }
C sixth(6);

template <class T> struct Wrap { T v; ~Wrap() { std::printf("~Wrap%d ", (int)sizeof(T)); } };
template <class T> struct Derived : Wrap<T> { Wrap<char> c; };
Wrap<int> wrapped;
Derived<short> derived[2];
struct Virtual { virtual ~Virtual() { std::printf("~Virtual "); } };
struct Over : Virtual { ~Over() { std::printf("~Over "); } };
Over over;
C seventh(7);

// the static data members of an instantiation: those the program uses (14.7.1/1), each destroyed once. Their order is
// unspecified: the program uses one that has a destructor
template <class T> struct Stat { static N used; static N unused; static int number; };
template <class T> N Stat<T>::used;
template <class T> N Stat<T>::unused;
template <class T> int Stat<T>::number = 3;
template <class T> struct Nest { struct In { static int count; static N quiet; }; };
template <class T> int Nest<T>::In::count = 4;
template <class T> N Nest<T>::In::quiet;

// a member class specialised for one instantiation is an ordinary class: its member keeps its place among the unit's
template <> struct Nest<long>::In { static int count; static N quiet; };
int Nest<long>::In::count = 14;
C eighth(8);
N Nest<long>::In::quiet = { 13 };
C ninth(9);

inline N& local() { static N n; return n; }

int main()
{
    std::setvbuf(stdout, 0, _IONBF, 0);
    plain.k = 20; array[0].k = 21; array[2].k = 23; pairs[1][0].k = 24;
    member.n.k = 25; base.k = 26; arrayMember.n[1].k = 27;
    Holder::s.k = 28; Holder::v[1].n.k = 29; Holder::In::w.k = 30;
    unnamed.k = 31; named::inside.k = 32; named::internal.n.k = 33; declared.k = 35; linkage.k = 36;
    Stat<int>::used.k = 40 + Stat<char>::number + Nest<int>::In::count;
    std::printf("\nmain %d\n", destroyed);
    Nest<long>::In::quiet.k = Nest<long>::In::count;
    local().k = 37;
    static N given = { 38 };
    static N elements[2];
    elements[1].k = given.k + 1;
    { N automatic = { 39 }; }
    std::printf("end\n");
    return 0;
}
