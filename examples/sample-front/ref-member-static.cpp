// Row G273: aggregates of namespace scope whose reference members are bound to objects of static storage, and whose
// other members are constants, are initialised statically by cppparse: an initialiser earlier in the unit that reads
// them sees them bound. A class with a reference member is no POD, so C++98 does not require that (3.6.2/1), and
// allows it (3.6.2/2): cl 19.44 initialises them dynamically and the earlier initialiser sees them zero, cl 19.52
// statically. Checked against cppparse's own expected output (sandbox\build-cppparse.ps1, test 17), not against cl's
// build; ref-member-aggregate.cpp checks the rest of these aggregates against cl.
#include <cstdio>

struct T { int id; T(int i) : id(i) {} };
struct Const { const int& i; };
struct Plain { int n; int& r; };
struct Obj { const T& t; int n; };

int early();
int seen = early();
int g = 1; const int cg = 4; T gt(1);
Plain gPlain = { 2, g };
Const gConst = { cg };
Obj gNamed = { gt, 4 };
const Plain gReadOnly = { 7, g };
int early() { std::printf("early %d %d %d %d\n", &gPlain.r == &g, &gConst.i == &cg, &gNamed.t == &gt, gReadOnly.n); return 5; }

int main()
{
    std::printf("%d %d %d %d %d\n", seen, gPlain.r, gConst.i, gNamed.t.id, gReadOnly.r);
    return 0;
}
