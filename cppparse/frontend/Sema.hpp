// Sema.hpp - version 6 stage 3: semantic analysis of the cxx:: syntax tree.
//
// Types are interned canonical objects; symbols are the named entities;
// scopes hold the symbols of a declarative region. Sema walks a translation
// unit, declares everything, resolves names, computes the type of every
// expression with the C++98 implicit conversion rules, chooses overloads,
// evaluates constant expressions, lays classes out, instantiates templates
// on the syntax tree, and reports S-coded diagnostics. The tree is
// annotated in place (Expr::semaType/semaSym, Declarator::semaSym,
// Decl::semaSym) for the IR generator.
//
// Strict C++98.
#ifndef CPPPARSE_SEMA_HPP
#define CPPPARSE_SEMA_HPP

#include "CxxAst.hpp"
#include "Target.hpp"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace cppparse {
namespace sema {

struct Symbol;
struct Scope;


struct Type {
    enum Kind {
        Void, Bool, Char, SChar, UChar, WChar, Short, UShort, Int, UInt, Long, ULong, LongLong, ULongLong,
        Float, Double, LongDouble, NullPtr /* the constant 0 as a pointer */,
        Pointer, Reference, Array, Function, Class, Enum, MemberPointer, Dependent, Error
    };
    Kind                     kind;
    bool                     isConst, isVolatile;
    const Type*              inner;        // pointee / referent / element / return type / member pointer target
    long                     arraySize;    // Array: -1 when unknown
    std::vector<const Type*> params;       // Function
    bool                     variadic;     // Function
    bool                     constMethod;  // Function: member function with const this
    Symbol*                  decl;         // Class / Enum: the symbol; Dependent: the template parameter
    const Type*              memberClass;  // MemberPointer

    Type() : kind(Error), isConst(false), isVolatile(false), inner(0), arraySize(-1), variadic(false), constMethod(false), decl(0), memberClass(0) {}

    bool isIntegral()   const { return (kind >= Bool && kind <= ULongLong) || kind == Enum; }
    bool isFloating()   const { return kind == Float || kind == Double || kind == LongDouble; }
    bool isArithmetic() const { return isIntegral() || isFloating(); }
    bool isPointer()    const { return kind == Pointer || kind == NullPtr; }
    bool isScalar()     const { return isArithmetic() || isPointer() || kind == MemberPointer || kind == Dependent; }
    bool isClass()      const { return kind == Class; }
    bool isReference()  const { return kind == Reference; }
    bool isVoid()       const { return kind == Void; }
    bool isUnsigned()   const { return kind == Bool || kind == UChar || kind == UShort || kind == UInt || kind == ULong || kind == ULongLong; }   // char is signed, as with cl
    bool isDependent()  const;
    std::string key()  const;   // interning key
    std::string text() const;   // "const int*"
};

class TypeTable {
public:
    TypeTable();
    ~TypeTable();
    const Type* basic(Type::Kind k) const { return m_basic[k]; }
    const Type* qualified(const Type* t, bool isConst, bool isVolatile);   // adds qualifiers (never removes)
    const Type* unqualified(const Type* t);
    const Type* pointer(const Type* to);
    const Type* plainFunction(const Type* f);   // a function type without its parameters' top-level cv (row G60)
    const Type* reference(const Type* to);
    const Type* array(const Type* of, long size);
    const Type* function(const Type* ret, const std::vector<const Type*>& params, bool variadic, bool constMethod);
    const Type* memberPointer(const Type* cls, const Type* target);
    const Type* classType(Symbol* cls);
    const Type* enumType(Symbol* en);
    const Type* dependent(Symbol* param);
    const Type* nullPtr() const { return m_basic[Type::NullPtr]; }
    const Type* error() const { return m_basic[Type::Error]; }
    // decay: array -> pointer, function -> pointer, reference -> referent
    const Type* decay(const Type* t);
    const Type* unref(const Type* t) const { return t && t->kind == Type::Reference ? t->inner : t; }
    int  sizeOf(const Type* t) const;
    int  alignOf(const Type* t) const;
    static void memberPointerModel(const Symbol* cls, bool& multiple, bool& virt, int depth);
    // cl's value of &C::m, m a non-static member of C, as a pointer to member of C (measured on cl's objects): a data
    // member's offset (in the virtual model counted from the subobject that holds C's vbptr, where its vbtable's
    // entry 0 leads); a function's this adjustment (from that subobject too in the virtual model: X : A0, B1 with
    // B1's vbptr shared gives -16); for a virtual function whose slot is in a vftable of a virtual base, the byte offset
    // of that base's entry in C's vbtable (vbindex, else 0), the adjustment then counting from the base, and in the
    // unspecified model the vbptr's offset with it (vbptr, else 0)
    static void memberPointerValue(const Symbol* m, int& offset, int& adjust, int& vbptr, int& vbindex);
    static int  vbptrOrigin(const Symbol* cls);   // where C's vbptr's subobject starts (0 without virtual bases)
    // t is, or holds in an element, base or member (not through a reference), a pointer to member
    static bool holdsMemberPointer(const Type* t, int depth = 0);
    int  rank(const Type* t) const;        // integer conversion rank
    const Type* promoted(const Type* t);   // integral / floating promotion
    const Type* arithmeticResult(const Type* a, const Type* b);   // usual arithmetic conversions
    void setTarget(const Target& target);  // the sizes of long, wchar_t, long double and pointers
    const Type* sizeType() const { return m_basic[m_sizeIsLong ? Type::ULong : Type::ULongLong]; }     // size_t
    const Type* ptrdiffType() const { return m_basic[m_sizeIsLong ? Type::Long : Type::LongLong]; }    // ptrdiff_t
private:
    const Type* intern(const Type& t);
    const Type*                    m_basic[Type::Error + 1];
    std::map<std::string, Type*>   m_types;
    int                            m_pointerSize, m_longSize, m_wcharSize, m_longDoubleSize, m_maxAlign;
    bool                           m_sizeIsLong;
};


struct BaseClass {
    Symbol*     cls;
    cxx::Access access;
    bool        isVirtual;
    int         offset;
    BaseClass() : cls(0), access(cxx::AccessPublic), isVirtual(false), offset(0) {}
};

// one vfptr of a polymorphic class and the table it points to (MSVC: one vftable per polymorphic base subobject
// that does not share the vfptr at offset 0). fns[s] is the final overrider in slot s; thunks[s] is how far the
// entry moves this down (from the vfptr's subobject to where the overrider expects it): non-zero means the slot
// holds an adjustor thunk ("sub rcx, n; jmp f")
struct VfTable {
    int                  offset;          // of the vfptr in the class
    Symbol*              introducedBy;    // the class whose own vfptr this is (names the table: ??_7D@@6BPB@@@)
    std::vector<Symbol*> fns;
    std::vector<int>     thunks;
    // cl's covariant returns: an overrider whose return class holds the overridden function's return class at a
    // non-zero offset gets a slot of its own, and every slot it overrides holds a return-adjusting thunk that calls
    // fns[s] and moves the result by returnAdjust[s] (-1: through a virtual base, not generated); returnOf[s] is the
    // slot's original function, whose return type the thunk returns (0: a plain slot)
    std::vector<Symbol*> returnOf;
    std::vector<int>     returnAdjust;
    // a vfptr inside a virtual base of the class (vbase; offset is where that base lies in a complete object of the
    // class, its vfptr is found through the vbtable): overriders from outside the base are reached through thunks
    // that move this by thunks[s], first subtracting the vtordisp field before the base when the class has one
    // (vtordisp: cl's $4 thunks; the field holds how far the base moved from where this class's layout has it)
    Symbol*              vbase;
    bool                 vtordisp;
    // per slot of such a table with a vtordisp: the virtual base of the class that is the overrider's own class, when
    // that is not the table's base (its distance from the base varies: cl's vtordispex thunk reads its vbtable entry,
    // $R4); 0 for the other slots (an overrider in a non-virtual base of another virtual base gets the $4 thunk of
    // the static layout, as cl gives it)
    std::vector<Symbol*> vtordispexVbase;
    Symbol*              vtordispex;      // such an overrider whose thunk --compile6 cannot build (no vbtable entry for
                                          // its base); 0 when the table has none
    // per slot of a table inside a virtual base: the class that appended the slot (cl puts a covariant override's slot
    // of its own at the end of the virtual base's table that holds the overridden function: CV : virtual VB { Y* get(); }
    // over VB::get returning X*), 0 for the base's own slots. The appending class's function in it is reached without
    // the vtordisp (cl: ?get@CV@@UEAAPEAUY@@XZ itself, or a plain adjustor in a bigger class), any other through it
    std::vector<Symbol*> slotClass;
    VfTable() : offset(0), introducedBy(0), vbase(0), vtordisp(false), vtordispex(0) {}
};

// one vbptr of a class with virtual bases and its vbtable (MSVC: ??_8D@@7B@): entries[0] is the offset of the
// vbptr from the start of the subobject that owns it (negated), entries[k] the offset of the virtual base
// order[k - 1] from the vbptr, in a complete object of the class
struct VbTable {
    int                  offset;          // of the vbptr in the class
    Symbol*              introducedBy;    // the class whose own vbptr this is
    std::vector<Symbol*> order;           // the virtual bases indexed by the table (index k + 1)
    std::vector<int>     entries;
    std::vector<Symbol*> path;            // the bases that name the table apart (cl's ??_8VX@@7BVL@@@)
    Symbol*              nextToMangle;    // the base appended to path when two tables would share a name
    VbTable() : offset(0), introducedBy(0), nextToMangle(0) {}
};

struct Symbol {
    enum Kind { Namespace, Class, Enum, Typedef, Variable, Function, Enumerator, TemplateParam, ClassTemplate, FunctionTemplate, Label };
    Kind          kind;
    std::string   name;            // "Circle", "operator+", "~Shape", "Circle<int>" for instantiations
    Scope*        scope;           // the scope the symbol is declared in
    const Type*   type;            // Typedef: the aliased type; Variable: its type; Function: the function type; Class/Enum: the class/enum type
    cxx::Loc      loc;
    cxx::Access   access;
    // namespaces, classes: the member scope
    Scope*        members;
    // classes
    std::vector<BaseClass>   bases;
    bool          isDefinition, isStruct, isUnion, isPolymorphic, isAbstract, layoutDone;
    int           size, align;
    // MSVC's empty-base rules: the size without the byte an empty class is given (0 for an empty class), and
    // whether the class starts / ends with a zero-sized subobject (see Sema::layoutClass)
    int           nvSize;
    bool          leadsWithZeroSized, endsWithZeroSized;
    std::vector<Symbol*>     fields;      // non-static data members in order (offset in Symbol::offset)
    std::vector<Symbol*>     unnamedBitFields;   // ": n" members, not named and not initialised: laid out before fields[index]
    std::vector<Symbol*>     vtable;      // virtual functions in slot order (including inherited)
    std::vector<VfTable>     vftables;    // every vfptr of the class: [0] the one at offset 0 (fns == vtable), then the secondary ones
    int           vptrOffset;             // -1 when no vptr
    // MSVC's virtual bases (Sema::layoutClass): every virtual base, direct or inherited, in cl's order (depth
    // first, a base's own virtual bases before it), each placed once after the non-virtual part (nvSize) at
    // vbaseOffsets[i] of a complete object; vbptrOffset is the vbptr whose table indexes them all (own or shared
    // with the first non-virtual base that has one), -1 without virtual bases; vbtables: every vbptr
    std::vector<Symbol*>     vbases;
    std::vector<int>         vbaseOffsets;
    std::vector<VbTable>     vbtables;
    int           vbptrOffset;
    // per vbases[i]: cl's vtordisp, an int just before the base (at vbaseOffsets[i] - 4) that a class with a
    // user-declared constructor or destructor and an override of one of the base's virtual functions gets (and
    // every class derived from one that has it)
    std::vector<bool>        vtordisp;
    cxx::ClassDecl* classAst;
    // functions
    std::vector<Symbol*>     params;
    bool          isVirtual, isPureVirtual, isStatic, isExtern, isInline, isExplicit, isConstructor, isDestructor, isConversion, isOperator, isFriendDecl, hasBody, isExternC;
    cxx::Decl*    definition;             // the function definition (or 0)
    cxx::Decl*    declAst;                // the declaration this symbol came from
    Scope*        body;                   // function scope (parameters) when defined
    int           vtableSlot;             // in the vftable at thisAdjust
    int           thisAdjust;             // virtual function: MSVC's this adjustor, the offset in its class of the vfptr
                                          // whose table first holds it; callers pass this + thisAdjust (0 for destructors)
    int           vfptrOffset;            // virtual function: the vfptr (in its class) whose table holds it at vtableSlot;
                                          // equal to thisAdjust except for a destructor reached through a secondary table
    Symbol*       vfptrVbase;             // virtual function: the virtual base of its class whose vftable first holds it (its
                                          // vfptr is found through the vbtable; vfptrOffset is the base's place in the class's
                                          // layout, which this takes on entry); 0 when the vfptr is at a fixed offset
    Symbol*       overrides;
    Symbol*       ownerClass;             // member functions / static members / fields
    // variables, enumerators, fields
    int           offset;                 // field offset within the class
    int           index;                  // parameter index / enumerator order
    bool          isMember, isParam, isLocal, isMutable;
    bool          declaredArray;        // a parameter declared as an array ("int a[3]"): a pointer, which cl decorates as a const one (Q)
    // a parameter: for the function types inside its type ("int (*cb)(int[3])"), whether each of their parameters was
    // declared as an array, in the order the mangler meets them (a function type's result first, then each parameter and
    // what is inside it): cl decorates those as const pointers too (P6AHQEAH@Z)
    std::vector<char> nestedArrays;
    cxx::Expr*    init;
    Symbol*       initCtor;               // variable of class type: the constructor chosen for its initialisation
    bool          hasConstValue;
    int64         constValue;             // the value in its type: the low 32 bits sign-extended for a type of 4 bytes or less, all 64 bits of a 64-bit type
    int           declAlign;              // __declspec(align(N)) on a variable or field (0: none)
    bool          isThread;               // __declspec(thread): a thread-local variable of namespace scope (docs/design-selfhost.md 4.1)
    int           bitWidth, bitOffset;   // bit-field: its width (-1: not a bit-field) and first bit in the unit at offset
    // the order of declaration in the unit: the symbol's number in creation order, and for a function defined in the
    // source (no instantiation) the number of symbols there were when its definition was declared: what a name in
    // its body may see of the namespace-scope declarations (3.4.1; row G170), -1 otherwise; for a class defined in the
    // source the number of symbols where its definition ends (endSeq: a member function defined in the class sees
    // what the namespace declares up to there, 3.3.6/1, 3.4.1/8, /9; row G187), -1 otherwise. fromInstantiation: made
    // by an instantiation (a friend a class template's instantiation declares), seen wherever the unit names it.
    // visibleSeq: for a function first declared as a friend in a class, the number of symbols where the namespace
    // declares it (7.3.1.2/3: from there ordinary lookup finds it), -1 otherwise; outerLimit: for a local class, the
    // limit of the body it is declared in (Sema::m_lookupLimit), which its members' bodies keep, -1 otherwise
    int           declSeq, defSeq, endSeq, visibleSeq, outerLimit;
    bool          fromInstantiation;
    // a member of an anonymous union or struct, seen as a member of the enclosing class: the unnamed member
    // holding the anonymous object and the member of it this symbol names (offset = anonHost's + anonOf's)
    Symbol*       anonHost;
    Symbol*       anonOf;
    // templates
    cxx::Decl*    templateAst;            // the template declaration (Decl::Template)
    std::vector<Symbol*>     templateParams;
    std::map<std::string, Symbol*> instantiations;   // argument text -> instantiated class / function
    Symbol*       instantiatedFrom;
    std::vector<const Type*> templateArgs;           // for an instantiation: the type arguments (0 for non-type)
    std::vector<int64>       templateIntArgs;
    std::vector<Symbol*>     templateSymArgs;        // for an instantiation: the member a pointer-to-member argument names (0 for the others; templateIntArgs holds a data member's offset)
    Symbol*       memberArg;              // a non-type template parameter bound in an instantiation to the pointer to member &C::m: m
    bool          isDependentContext;     // declared inside a template: not analysed until instantiated
    bool          isImplicitInstantiation; // class: made from a template by instantiateClassTemplate (not an explicit specialisation)
    bool          isLazyInstantiation;    // function analysed tentatively (Sema::isLazyMember): generated only when used
    bool          instantiationFailed;    // such a function whose body has errors: its diagnostics are held back and
                                          // it is never generated; a use of it is an error (14.7.1)
    bool          isExplicitInstantiation; // function named by an explicit instantiation definition (14.7.2): analysed and
                                          // generated as any function, so that the unit emits its COMDAT for the others;
                                          // a static data member such a definition names, alone or with its class
    // 14.7.1/1, /9 (row G134): an ordinary member function of an instantiation is analysed once something uses it
    // (Sema::noteUse sets bodyNeeded); until then its queued body is parked (bodyParked): never analysed for a class
    // nobody calls it for (a body naming L2<L2<A> > instantiated without end when every member was analysed)
    bool          bodyNeeded, bodyParked;
    // 14.7.3/6: an explicit specialisation must be declared before the first use that would instantiate it (cl C2908)
    bool          instantiationUsed;      // an implicit instantiation (class, function, member of a class template's
                                          // instantiation) whose definition the declarations so far needed
    int           specOrder;              // an explicit specialisation: its place among the unit's (1, 2...; 0: none)
    cxx::Loc      specLoc;                // where it was declared first
    std::vector<Symbol*>     needsOnUse;  // class instantiated when only named: what its members need once it is used
    std::vector<Symbol*>     partialSpecs;        // class template: its partial specialisations (ClassTemplate symbols)
    std::vector<cxx::TemplateArg> patternArgs;    // partial specialisation: the argument pattern
    // partial ordering (14.5.4.2, 14.5.5.2; row G32): a class or a value made up for a template parameter, and every
    // instantiation over one, is synthetic: never emitted (IrGen, CodeView); an instantiation that more than one partial
    // specialisation matches with none more specialised is incomplete, its candidates kept for the error where it is
    // needed complete (S166, cl C2752)
    bool          isSynthetic;
    std::vector<Symbol*>     ambiguousSpecs;
    bool          isBuiltin;              // a built-in operator candidate of 13.6 (Sema::builtinOperator): in no scope, never called or generated
    bool          isImplicit;             // compiler-generated constructor / destructor / assignment
    int           requiredParams;         // function: parameters without default arguments
    bool          hasUserCtor, hasCopyCtor, hasDtor, hasCopyAssign, hasDefaultCtor;   // class: user-declared special members
    bool          inUnion;                // class: an object of it is (a part of) a member of some union of the unit
    // class: the size of a pointer to member of it was needed while it was incomplete (TypeTable::sizeOf); cl
    // decides the inheritance model there and keeps the unspecified one (data 12, functions 24) once it is defined
    bool          memberPointerUnspecified;
    int           defOrder;               // class: the order its definition began in (0: inside a function body); a variable
                                          // of static storage: the order of its definition among the unit's (row G96)
    // access control (clause 11): the friends of a class (functions and classes; the friend declarations of a
    // template's definition are repeated in each instantiation); friendsUnknown when a friend declaration could
    // not be resolved (a template, a function of another scope): then nothing of the class is checked
    std::vector<Symbol*>     friends;
    std::vector<std::string> friendNames;   // "friend class List;" before List is declared: matched by name
    // "template <class U> friend R f(U);", "friend R f<>(T);": the function templates of that name in that namespace
    // (declared before or after the class; overloads of the name are not told apart), every specialisation a friend
    std::vector<std::string> friendFunctionTemplates;
    std::vector<Scope*>      friendFunctionScopes;
    // class: the members of base classes a using-declaration names here, with the access of that declaration, which
    // is their access as members of this class (7.3.3, 11.3)
    std::vector<Symbol*>     usingMembers;
    std::vector<cxx::Access> usingAccess;
    bool          friendsUnknown;
    bool          nonPublicBases;         // class: a base class of it, direct or not, is protected or private (11.2)
    bool          ownDefinition;          // static data member: defined by a declaration of the unit, not by a template's
    bool          isUsed;                 // variable, parameter: referred to by an expression (C4100, C4101, C4189)
    bool          isNoreturn;             // function: __declspec(noreturn)
    bool          isReplaceable;          // function: __declspec(replaceable), its definition is a default another object's replaces
    std::string   deletedWhy;             // implicit copy assignment that cannot be generated (12.8/12): why
    std::string   mangled;                // filled by code generation

    Symbol();
    std::string qualifiedName() const;   // "geom::Circle::area"
    // constructors of "Buffer<int, 4>" are named "Buffer", like those of the template
    std::string ctorName() const { return instantiatedFrom ? instantiatedFrom->name : name; }
    bool isType() const { return kind == Class || kind == Enum || kind == Typedef || kind == TemplateParam; }
};

struct Scope {
    enum Kind { Global, Namespace, Class, Function, Block, TemplateParams, Instantiation };
    Kind                                       kind;
    Scope*                                     parent;
    Symbol*                                    owner;       // namespace / class / function symbol
    std::map<std::string, std::vector<Symbol*> > names;     // overload sets
    std::vector<Symbol*>                       order;       // declaration order
    std::vector<Scope*>                        usingDirectives;
    // (row G187) where each using-directive of a namespace scope and each using-declaration of one stands in the unit
    // (the number of symbols there): a function body before it does not see through it
    std::vector<int>                           usingDirectiveSeq;
    std::map<const Symbol*, int>               usingDeclSeq;
    int                                        blockIndex;  // Block: the n-th block scope of its function (0: the body), for the names of local classes
    Scope() : kind(Block), parent(0), owner(0), blockIndex(0) {}
    void add(Symbol* s) { names[s->name].push_back(s); order.push_back(s); }
    const std::vector<Symbol*>* find(const std::string& name) const { std::map<std::string, std::vector<Symbol*> >::const_iterator it = names.find(name); return it == names.end() ? 0 : &it->second; }
    bool isNamespaceLike() const { return kind == Global || kind == Namespace; }
};

// the value of an integer literal's digits modulo 2^64 (SemaExpr.cpp); *overflow when it needs more bits
uint64 integerLiteralValue(const std::string& text, bool* overflow);

// folded integer constants (Expr::semaValue, Symbol::constValue, Symbol::templateIntArgs) hold their value in their
// type, modulo 2^N: all 64 bits of a type of 8 bytes, the low 32 bits sign-extended for one of 4 bytes or less (an
// unsigned int 0xFFFFFFFF is -1, as when semaValue was a 32-bit long), the value of a char or short.
// foldedConstant: v as a value of type t; convertedConstant: a value of type from converted to type to (4.7)
// the values partial ordering makes up for value parameters (14.5.5.2/3: unique; row G32): no literal of a value
// parameter's type equals one, and foldedConstant and convertedConstant keep them as they are
inline int64 syntheticValueBase() { return -(static_cast<int64>(0x5A5A) << 48); }
inline bool isSyntheticValue(int64 v) { return v >= syntheticValueBase() && v < syntheticValueBase() + (static_cast<int64>(1) << 24); }
// s, its class or a class around it is synthetic (Symbol::isSynthetic)
inline bool inSyntheticClass(const Symbol* s)
{
    for (int depth = 0; s && depth < 64; ++depth) {
        if (s->isSynthetic) return true;
        s = s->ownerClass ? s->ownerClass : (s->scope && s->scope->kind == Scope::Class ? s->scope->owner : 0);
    }
    return false;
}
int64 foldedConstant(const TypeTable& types, int64 v, const Type* t);
int64 convertedConstant(const TypeTable& types, int64 v, const Type* from, const Type* to);

struct Diag {
    enum Severity { Error, Warning, Note };
    Severity    severity;
    std::string code;        // "S100"
    cxx::Loc    loc;
    std::string message;
    Diag() : severity(Error) {}
};

struct SemaStats {
    int symbols, classes, functionsDefined, variables, expressionsTyped, namesResolved, namesUnresolved, callsResolved, callsAmbiguous, classInstantiations, functionInstantiations;
    SemaStats() : symbols(0), classes(0), functionsDefined(0), variables(0), expressionsTyped(0), namesResolved(0), namesUnresolved(0), callsResolved(0), callsAmbiguous(0), classInstantiations(0), functionInstantiations(0) {}
};

// the result of analysing one translation unit
struct Program {
    Scope*               global;
    std::vector<Symbol*> symbols;        // every symbol, in creation order (owned)
    std::vector<Scope*>  scopes;         // every scope (owned)
    std::map<Symbol*, int> blockCounts;  // function -> its block scopes so far (Scope::blockIndex)
    Program();
    ~Program();
    Symbol* newSymbol(Symbol::Kind k, const std::string& name, Scope* in);
    Scope*  newScope(Scope::Kind k, Scope* parent, Symbol* owner);
};

// an implicit conversion sequence, ranked as in C++98 13.3.3.1
struct Conversion {
    enum Rank { Exact = 0, Promotion = 1, Standard = 2, UserDefined = 3, Ellipsis = 4, None = 5 };
    Rank        rank;
    Symbol*     userFunction;    // converting constructor or conversion operator
    const Type* target;
    bool        derivedToBase;   // a pointer/reference conversion to a base class (better than the other standard conversions, 13.3.3.2/4)
    bool        qualification;   // only cv-qualification added
    bool        pointerToVoid;   // an object pointer converted to a (cv) void* (4.10/2), not a null pointer constant
    bool        pointerToBool;   // a pointer or a pointer to member converted to bool (worse than a conversion that is none, 13.3.3.2/4)
    Rank        second;          // UserDefined: the rank of the standard conversion after the user conversion (13.3.3.2/3)
    bool        secondToBase;    // UserDefined: that standard conversion is to a base (13.3.3.2/4; row G200)
    bool        secondQualification, secondToVoid;   // and it adds cv-qualifiers only, or is to (cv) void* (row G269)
    Symbol*     function;        // the name of an overloaded function or a function template: the one of the target's type (13.4)
    bool        tied;            // UserDefined to a non-class: another conversion function converts as well (13.3.3/2: ambiguous; row G88 does not diagnose it)
    Conversion() : rank(None), userFunction(0), target(0), derivedToBase(false), qualification(false), pointerToVoid(false), pointerToBool(false), second(Exact), secondToBase(false), secondQualification(false), secondToVoid(false), function(0), tied(false) {}
};

class Sema {
public:
    Sema(TypeTable& types, Program& program);
    void useArena(cxx::CxxArena& arena) { m_externalArena = &arena; }   // where nodes added to the tree are allocated
    ~Sema();
    void analyze(cxx::TranslationUnit& tu, const std::vector<std::string>& files);
    const std::vector<Diag>& diagnostics() const { return m_diags; }
    const SemaStats& stats() const { return m_stats; }
    int errorCount() const;
    std::string dumpSymbols() const;     // text dump of the global scope for tests
    // the diagnostics held back for a member with instantiationFailed (0 when there are none)
    const std::vector<Diag>* heldDiagnostics(Symbol* fn) const;

    // used by later stages
    Symbol* lookupQualified(const cxx::QualifiedName& n, Scope* from, bool typesOnly);
    const Type* typeOf(const cxx::DeclSpec& spec, Scope* in);
    const Type* applyDeclarator(const Type* base, const cxx::Declarator& d, Scope* in, std::vector<Symbol*>* params, std::vector<char>* nestedArrays = 0);
    // the array list (Symbol::nestedArrays) of the typedef that spec names, appended to out: a declaration made with
    // the typedef spells the function types inside it as the typedef's declaration did
    void        specArrays(const cxx::DeclSpec& spec, Scope* in, std::vector<char>& out);

private:
    // declarations
    void   declareAll(const std::vector<cxx::Decl*>& decls, Scope* in, cxx::Access access);
    void   declare(cxx::Decl* d, Scope* in, cxx::Access access);
    void   declareSimple(cxx::Decl* d, Scope* in, cxx::Access access);
    Symbol* declareFunction(cxx::Decl* d, cxx::Declarator* dcl, const cxx::DeclSpec& spec, Scope* in, cxx::Access access, const Type* ft, const std::vector<Symbol*>& params);
    Symbol* declareClass(cxx::ClassDecl* c, Scope* in, cxx::Access access, Symbol* existing);
    void   declareAnonymousMember(Symbol* anon, Scope* in, cxx::Access access);
    Symbol* declareEnum(cxx::EnumDecl* e, Scope* in, cxx::Access access);
    void   declareTemplate(cxx::Decl* d, Scope* in, cxx::Access access);
    void   declareTemplateMemberDefinition(Symbol* tmpl, Symbol* cls, Symbol* mt);
    bool   memberDefinitionFits(Symbol* tmpl, Symbol* cls, cxx::Decl* def, Scope* mscope);   // row G113
    void   declareExplicitInstantiation(cxx::Decl* d, Scope* in);
    void   explicitlyInstantiate(Symbol* fn);
    void   explicitlyInstantiateMembers(Symbol* cls, int depth);
    Symbol* classTemplateOfQualifier(const cxx::QualifiedName& n, Scope* in);
    void   completeClass(Symbol* cls);          // layout, vtable, implicit members
    void   layoutClass(Symbol* cls);
    void   markInUnion(const Type* t, int depth);
    Symbol* findClassSymbolForQualifier(const cxx::QualifiedName& n, Scope* from);
    Scope* scopeForQualifier(const cxx::QualifiedName& n, Scope* from);
    Symbol* injectedTemplate(Symbol* s, const cxx::NameComponent& c) const;   // the template an injected name with arguments names
    Symbol* explicitSpecialization(Symbol* primary, const std::string& key, const std::vector<const Type*>& types, const std::vector<int64>& ints, Scope* in, const cxx::Loc& loc, bool& tookOver);

    // bodies
    // order: where the body stands among the class definitions of the unit (Symbol::defOrder), for cl's
    // member-pointer models (memberPointerSizeUse)
    // specOrder: the explicit specialisations declared before the body (0x7FFFFFFF for an instantiation's, which
    // is compiled after the unit)
    // seq: the number of symbols where it was queued in the declaration pass, for what its names see (row G187;
    // -1: made by an instantiation or while bodies are analysed)
    struct PendingBody { Symbol* fn; cxx::Decl* def; Scope* scope; int order; int specOrder; int seq; };
    void   queueBody(PendingBody pb);
    void   memberPointerSizeUse(const Type* t);
    void   analyzeBodies();
    // implicit instantiation (C++98 14.7.1): a non-virtual member function of a class template instantiation,
    // and a function template specialisation, is analysed tentatively; errors in its body count only when it
    // is reachable from code that is not itself tentative
    bool   isLazyMember(const Symbol* fn) const;
    // (row G134) of those, the ordinary member functions are analysed only once used (14.7.1/1, /9): their bodies wait
    // in m_parked until noteUse names them. Not the special members, conversion functions, operator=, new and delete,
    // which code generation calls without sema seeing a use, nor a function template's specialisation (made by a use)
    bool   parksBody(const Symbol* fn) const;
    void   noteUse(Symbol* used);           // m_currentFunction (0 at namespace scope) refers to used
    void   releaseBody(Symbol* fn);         // queues the body m_deferred holds for fn
    // 14.7.3/6. specializationUse: s (a class, a function, a static data member) is needed defined here: in the
    // declaration pass an implicit instantiation is marked used, so that an explicit specialisation declared
    // later is refused (S110, cl C2908); in a body, an explicit specialisation declared after the body is. A
    // class that only instantiating another one needs waits on that one (needsOnUse): cppparse instantiates a
    // class when it is named, the standard when it is used. classNeeded: the same for the class of a type
    void   specializationUse(Symbol* s);
    void   classNeeded(const Type* t);
    void   markInstantiationUsed(Symbol* s);
    void   discardInstantiation(Symbol* cls);
    void   declareStaticMemberSpecialization(cxx::Decl* d, cxx::Decl* inner, cxx::Declarator* dcl, Scope* in);
    // access control (clause 11) and the other checks of the 2026-10-15 review's M12
    bool   accessible(Symbol* member, Scope* from, Symbol* through);
    // through: the class of the object expression ("b.x": B) or of the qualifier of a pointer to member ("&B::x"),
    // the class itself where a complete object is created (11.5); 0 for the implicit this
    void   accessCheck(Symbol* member, const cxx::Loc& loc, Scope* from, Symbol* through = 0);
    // 11/4: a member type (a typedef, a nested class or enumeration, a member class template) named by a type
    // specifier is a member like the others. Checked where the context is known: in bodies, in the member
    // declarations of a class, and for a declaration at namespace scope once the function or member it declares is
    // known (11/5: the names in a member's definition outside its class are checked as in the class; a friend's
    // own declaration may name them): flushTypeAccess then checks what was held back since mark
    void   memberTypeAccess(Symbol* s, const cxx::Loc& loc, Scope* in, Symbol* through = 0);   // through: the class of the qualifier that names s
    // the member types among the components of n's qualifier are access-checked, each in the class before it
    // ("A::Priv::Inner" names Priv in A); returns the class the qualifier denotes, 0 when it is none
    Symbol* qualifierAccess(const cxx::QualifiedName& n, Scope* in, const cxx::Loc& loc);
    void   flushTypeAccess(size_t mark, Symbol* fn, Symbol* cls);
    void   destructorAccess(const Type* t, const cxx::Loc& loc, Scope* in);
    // the destructor of a base or member that cls's implicit destructor cannot reach (12.4/5), 0 when it reaches all
    Symbol* implicitDestructorBlocked(Symbol* cls, int depth);
    std::map<Symbol*, Symbol*> m_implicitDtorBlocked;   // what implicitDestructorBlocked found, by class
    // 11.2: a member named in class n, which derives from the member's class owner. accessIn: the member's access as
    // a member of n (0 public, 1 protected, 2 private, 3 none), from its declared access and the base specifiers on
    // the way, the most accessible path counting (11.7); member (0 for the invented public member that stands for a
    // base class) is looked up among the using-declarations. accessibleNamedIn: the four rules of 11.2/4 for a
    // reference made in contexts (the classes whose member the code is; friends count through isFriendOf)
    int    accessIn(Symbol* n, Symbol* owner, cxx::Access declared, Symbol* member, int depth);
    bool   accessibleNamedIn(Symbol* n, Symbol* owner, cxx::Access declared, Symbol* member, const std::vector<Symbol*>& contexts, int depth);
    void   accessContexts(Scope* from, std::vector<Symbol*>& contexts);
    // a conversion from a derived class to a base (a pointer, a reference, the object itself) needs the base to be
    // accessible where it is made (11.2/4)
    void   baseConversionAccess(const Type* from, const Type* to, const cxx::Loc& loc, Scope* in);
    void   baseClassAccess(Symbol* derived, Symbol* base, const cxx::Loc& loc, Scope* in, bool isStaticCast);   // S150 when base is not an accessible base of derived at loc
    void   deallocationAccess(const Type* t, bool isArray, const cxx::Loc& loc, Scope* in);   // the class's operator delete or delete[] a delete- or new-expression names
    void   friendFunctionTemplate(Symbol* cls, const cxx::QualifiedName& n, Scope* in);
    bool   isFriendOf(Symbol* x, Symbol* cls);
    void   abstractCheck(const Type* t, const cxx::Loc& loc);
    bool   assignmentDeleted(Symbol* cls);
    void   narrowingWarning(cxx::Expr* from, const Type* to, const char* what);
    // the warnings cl gives at /W4 that need the whole body (functionWarnings runs after analyzeFunctionBody)
    void   functionWarnings(Symbol* fn, cxx::Decl* def, size_t diagMark);
    bool   mayFallThrough(cxx::Stmt* s);
    bool   hasJump(cxx::Stmt* s, bool wantContinue);
    bool   hasDefault(cxx::Stmt* s);
    bool   generatesCode(cxx::Stmt* s);
    bool   isNoreturnCall(cxx::Expr* e);
    void   unreachableCheck(cxx::Stmt* s);
    void   uninitStmt(cxx::Stmt* s, std::set<Symbol*>& assigned);
    void   uninitDecl(cxx::Decl* d, std::set<Symbol*>& assigned);
    void   uninitExpr(cxx::Expr* e, std::set<Symbol*>& assigned, bool write);
    void   reportUsedFailedMembers();       // releases the held diagnostics of every member reachable from real code
    void   analyzeFunctionBody(Symbol* fn, cxx::Decl* def, Scope* enclosing);
    void   stmt(cxx::Stmt* s, Scope* in, Symbol* fn);
    void   localDecl(cxx::Decl* d, Scope* in, bool isHandler = false);
    void   handlerOrder(cxx::Stmt* tryStmt);   // S161: a handler after catch (...); S162: a handler an earlier one hides
    const Type* handlerType(const Type* t, const cxx::Loc& at);   // 15.3/2: an array or function is a pointer; S163: an incomplete type (15.3/1)

    // lookup
    Symbol*  lookupUnqualified(const std::string& name, Scope* from, bool typesOnly, std::vector<Symbol*>* all);
    bool     lookupInScope(Scope* s, const std::string& name, bool typesOnly, std::vector<Symbol*>& out, std::set<Scope*>& seen);
    bool     lookupMember(Symbol* cls, const std::string& name, std::vector<Symbol*>& out, int depth = 0);
    bool     memberLookupAmbiguous(Symbol* cls, const std::string& name);   // 10.2/2 (cl C2385)
    bool     ambiguousMemberName(const cxx::QualifiedName& n, Symbol* s, Scope* in, const cxx::Loc& loc);   // reports S144
    Symbol*  resolveName(const cxx::QualifiedName& n, Scope* from, bool typesOnly, std::vector<Symbol*>* overloads);
    // argument-dependent lookup (3.4.2): the namespaces associated with a type, and the functions named name
    // declared in the namespaces associated with the arguments' types (in-class friend definitions among them)
    void     associatedNamespaces(const Type* t, std::vector<Scope*>& out, int depth);
    void     adlCandidates(const std::string& name, const std::vector<cxx::Expr*>& args, size_t firstArg, std::vector<Symbol*>& cands);

    // types
    const Type* namedType(const cxx::QualifiedName& n, Scope* in, const std::string& elaborated, const cxx::Loc& loc);
    const Type* instantiateClassTemplate(Symbol* tmpl, const std::vector<cxx::TemplateArg>& args, Scope* from, const cxx::Loc& loc);
    // the instantiation of tmpl for the arguments given; into: an instantiation made before, declared again in its
    // symbol (reinstantiateDependents)
    const Type* instantiateClassFor(Symbol* tmpl, const std::vector<const Type*>& types, const std::vector<int64>& ints, const std::vector<Symbol*>& syms, const std::string& key, const cxx::Loc& loc, Symbol* into);
    void   dependentInstantiations(Symbol* cls, std::vector<Symbol*>& out);
    void   reinstantiateDependents(Symbol* cls, int depth);
    // params: the template's parameters, whose types the value arguments are converted to (0: as written)
    // syms: the members pointer-to-member arguments name (&C::m; 0 for the other arguments)
    bool   templateArgText(const std::vector<cxx::TemplateArg>& args, Scope* from, std::vector<const Type*>& types, std::vector<int64>& ints, std::string& text, const std::vector<Symbol*>* params = 0, std::vector<Symbol*>* syms = 0);
    Symbol* memberPointerArg(cxx::Expr* x, const Symbol* param);   // &C::m as a template argument (14.3.2/1), 0 when it is not one
    void   bindMemberArg(Symbol* b, Symbol* m);
    static bool anyMemberArg(const std::vector<Symbol*>& syms);
    bool   derivesFrom(Symbol* derived, Symbol* base, int* offset, int depth = 0);
    int    baseSubobjects(Symbol* derived, Symbol* base);   // subobjects of base in derived (C2594 / C2385 when > 1)
    int    compareBaseConversions(const Conversion& a, const Conversion& b);   // 13.3.3.2/4: the nearer base is the better one

    // expressions
    const Type* expr(cxx::Expr* e, Scope* in);
    const Type* exprName(cxx::Expr* e, Scope* in);
    const Type* exprMember(cxx::Expr* e, Scope* in);
    const Type* exprCall(cxx::Expr* e, Scope* in);
    const Type* exprBinary(cxx::Expr* e, Scope* in);
    cxx::Expr*  boolContext(cxx::Expr* e, Scope* in);
    cxx::Expr*  integralContext(cxx::Expr* e, Scope* in);
    void        conditionDeclConversion(cxx::Stmt* s, Scope* in);
    cxx::Expr*  converted(cxx::Expr* e, const Conversion& c, Scope* in);
    void        noteCtor(cxx::Expr* e, const Type* to, Scope* in);   // row G182
    Symbol*     derivedSourceCtor(cxx::Expr* e, const Type* cls, Scope* in);   // row G195
    bool        copyConstructorOf(const Symbol* f, const Symbol* cls);
    void        noteCtorArguments(std::vector<cxx::Expr*>& args, size_t firstArg, const Type* ft, Scope* in);
    void        promoteVariadic(std::vector<cxx::Expr*>& args, size_t firstArg, const Type* ft);
    const Type* exprUnary(cxx::Expr* e, Scope* in);
    const Type* exprAssign(cxx::Expr* e, Scope* in);
    const Type* exprNew(cxx::Expr* e, Scope* in);
    const Type* exprCast(cxx::Expr* e, Scope* in, const Type* to, bool checked);
    bool        dynamicCastCheck(cxx::Expr* e, const Type* to);
    Symbol*     stdClass(const char* name);       // std::type_info, std::bad_cast when declared
    bool        floatingConstant(cxx::Expr* e, double& v, bool toFloating, int depth);
    const Type* valueType(cxx::Expr* e);          // lvalue-to-rvalue: the type after decay, without top-level cv
    // brace initialisation of aggregates: elided braces become explicit InitList nodes and every element
    // initializer is converted to its element type
    bool        isAggregate(const Type* t);
    long        braceCount(const Type* t, const std::vector<cxx::Expr*>& items);   // elements of an array of unknown bound
    cxx::Expr*  braceInit(const Type* t, std::vector<cxx::Expr*>& items, size_t& pos, Scope* in, const cxx::Loc& loc, long* count);
    cxx::Expr*  braceElement(const Type* t, std::vector<cxx::Expr*>& items, size_t& pos, Scope* in);
    bool        literalForCharArray(const Type* u, cxx::Expr* it);
    void        braceDeclInit(Symbol* var, cxx::Initializer& init, Scope* in);
    const Type* completedArray(const Type* t, const cxx::Initializer& init);
    bool   completeForSizeof(const Type* t, Scope* in, const cxx::Loc& loc);   // false, with S113, for an incomplete type
    bool   constantValue(cxx::Expr* e, int64& out);
    int64 fitConstant(int64 v, const Type* t) const { return foldedConstant(m_types, v, t); }
    int64 constantIn(int64 v, const Type* from, const Type* to) const { return convertedConstant(m_types, v, from, to); }
    int64 exprConstantIn(const cxx::Expr* e, const Type* to) const { return convertedConstant(m_types, e->semaValue, e->semaType, to); }
    void      foldBinary(cxx::Expr* e, const std::string& op, const Type* l, const Type* r, const Type* rt);
    // the type a non-type template parameter is bound with in an instantiation: its declared integral type, else int
    const Type* valueParamType(const Symbol* param) const { return param && param->type && param->type->isIntegral() ? m_types.unqualified(param->type) : m_types.basic(Type::Int); }
    Symbol* classOperator(const std::string& op, cxx::Expr* e, const std::vector<cxx::Expr*>& operands, Scope* in, const Type*& result);
    void    lookupOperatorFunctions(const std::string& name, Scope* from, std::vector<Symbol*>& out);
    // 13.6: the built-in candidates of an operator for these operands (13.3.1.2/3), per family, from the types the
    // operands reach (a class operand: its non-template conversion functions' results, 13.3.1.2/7)
    void    builtinCandidates(const std::string& op, const std::vector<cxx::Expr*>& operands, const std::vector<Symbol*>& nonMembers, std::vector<Symbol*>& out);
    void    reachableTypes(cxx::Expr* operand, std::vector<const Type*>& out);
    void    lvalueReachableTypes(cxx::Expr* operand, std::vector<const Type*>& out);
    Symbol* builtinOperator(const std::string& op, const Type* result, const std::vector<const Type*>& params);   // 13.3.1.2/3: the non-member candidates of ordinary lookup
    // explicitArgs: the template arguments written on the call (f<int>(x)), bound before deduction; report: which
    // failures are errors, no viable function (S107) and an ambiguous best one (S106; row G188), or neither (a probe)
    enum { ReportNone = 0, ReportNoViable = 1, ReportAmbiguous = 2, ReportAll = 3 };
    Symbol* resolveOverload(const std::vector<Symbol*>& cands, const std::vector<cxx::Expr*>& args, size_t firstArg, cxx::Expr* thisExpr, Scope* in, const cxx::Loc& loc, const std::string& what, int report, const std::vector<cxx::TemplateArg>* explicitArgs = 0, const Type* objectType = 0, bool operands = false);
    Conversion implicitObject(cxx::Expr* object, Symbol* f);   // an operator's first operand to a member's implied object parameter
    // 13.3.3/1: < 0 f is the better candidate, > 0 g, 0 neither (argument conversions in order, the object's exact
    // binding, then non-template and more specialised template)
    int compareCandidates(Symbol* f, const std::vector<Conversion>& fc, bool fx, Symbol* g, const std::vector<Conversion>& gc, bool gx);
    // the type of a data member named alone in a member function, this->m (const in a const member function)
    const Type* implicitMemberType(const Symbol* s);
    // the conversion functions of a class and of its bases that are not hidden, the class's own first (row G58)
    void conversionFunctions(Symbol* cls, std::vector<const Type*> hidden, std::vector<Symbol*>& out, int depth);
    // row G100: the specialisations of the conversion function templates of a class and of its bases that are not
    // hidden, deduced for the target type (14.8.2.3), the class's own first; conversionSpecialisation deduces one
    void conversionTemplates(Symbol* cls, const Type* target, std::vector<std::string> hidden, std::vector<Symbol*>& out, int depth);
    Symbol* conversionSpecialisation(Symbol* tmpl, const Type* target);
    // of two conversion functions whose results convert equally well: > 0 f is better, < 0 cur, 0 neither (13.3.3/1)
    int conversionTieBreak(Symbol* cur, Symbol* f);
    int chooseConversionFunction(const std::vector<Symbol*>& cands, const std::vector<Conversion>& convs, bool srcConst, bool& tied);
    Conversion convert(cxx::Expr* from, const Type* to, Scope* in);
    Conversion convertType(const Type* from, bool lvalue, bool nullConstant, const Type* to, Scope* in, bool allowUser);
    // the template arguments written after a function template's name ("tfn<char>"): bound to its first parameters, and
    // fixed for the deduction of the others (14.8.1/1, /2); false when they do not fit it
    bool    bindExplicitArguments(Symbol* tmpl, const std::vector<cxx::TemplateArg>& args, Scope* in, std::map<std::string, const Type*>& bind, std::map<std::string, int64>& ints, std::map<std::string, Symbol*>& members);
    Symbol* specializationNamed(const cxx::QualifiedName& name, const std::vector<Symbol*>& all, Scope* in);
    Symbol* instantiateFunctionTemplate(Symbol* tmpl, const std::vector<cxx::Expr*>& args, size_t firstArg, Scope* in, const cxx::Loc& loc, const std::vector<cxx::TemplateArg>* explicitArgs = 0);
    Symbol* instantiateBoundFunctionTemplate(Symbol* tmpl, std::map<std::string, const Type*>& bind, std::map<std::string, int64>& ints);
    bool   matchFunctionTemplate(Symbol* tmpl, cxx::Declarator* dcl, const Type* ft, Scope* in, std::map<std::string, const Type*>& bind, std::map<std::string, int64>& ints);
    bool   atLeastAsSpecialized(Symbol* a, Symbol* b);   // 14.5.5.2: b's parameters deduce from a's with a's parameters unique types
    Scope* syntheticScope(Symbol* tmpl, Scope* parent);   // binds tmpl's parameters to unique synthetic classes and values (row G32)
    bool   typeIsSynthetic(const Type* t, int depth);
    bool   partialAtLeastAsSpecialized(Symbol* tmpl, Symbol* p1, Symbol* p2);   // 14.5.4.2
    bool   ambiguousClassUse(const Type* t, const cxx::Loc& loc);   // S166 for an instantiation no partial specialisation is chosen for
    bool   patternIsArguments(Symbol* spec, const std::map<std::string, const Type*>& bind, const std::map<std::string, int64>& ibind, const std::vector<const Type*>& types, bool strict = false, const std::vector<int64>* ints = 0);   // 14.5.4.1
    bool   partialSpecMatches(Symbol* tmpl, Symbol* ps, const std::vector<const Type*>& types, const std::vector<int64>& ints, const std::vector<Symbol*>& syms, std::map<std::string, const Type*>& b, std::map<std::string, int64>& ib, bool strict);
    bool   defaultTemplateArgument(Symbol* tmpl, size_t i, const std::vector<const Type*>& types, const std::vector<int64>& ints, const std::vector<Symbol*>& syms, const Type*& t, int64& v);
    static bool typeHasError(const Type* t);
    void   declareFunctionSpecialization(cxx::Decl* d, cxx::Decl* inner, cxx::Declarator* dcl, Scope* in, cxx::Access access);
    bool   deduce(const cxx::Param* p, const Type* argType, Scope* tscope, std::map<std::string, const Type*>& bindings, std::map<std::string, int64>& ints);
    // a template-id (Box<T, N>) against an instantiation: of tmpl when the name was qualified, else of the template
    // of the component's name
    bool   deduceTemplateId(const cxx::NameComponent& c, Symbol* tmpl, const Type* a, Scope* tscope, std::map<std::string, const Type*>& bindings, std::map<std::string, int64>& ints);
    const Type* resultOfCall(Symbol* fn);

    // diagnostics
    void error(const cxx::Loc& loc, const char* code, const std::string& msg);
    void warning(const cxx::Loc& loc, const char* code, const std::string& msg);
    std::string where(const cxx::Loc& loc) const;

    TypeTable&                 m_types;
    Program&                   m_prog;
    std::vector<Diag>          m_diags;
    SemaStats                  m_stats;
    std::vector<std::string>   m_files;
    std::vector<PendingBody>   m_pending;
    Symbol*                    m_currentFunction;
    Symbol*                    m_currentClass;
    struct DelayedAccess { Symbol* member; cxx::Loc loc; Scope* from; Symbol* through; };
    std::vector<std::pair<Symbol*, Symbol*> >* m_qualifierTrace;   // scopeForQualifier notes here each component found in a class, with that class
    bool                       m_typeAccess;      // member types named now are access-checked (memberTypeAccess)
    bool                       m_delayTypeAccess; // and held back until the declaration's function or member is known
    std::vector<DelayedAccess> m_delayedAccess;
    int                        m_loopDepth, m_switchDepth, m_depth;
    std::vector<Symbol*>       m_locals;          // the scalar locals of the body being analysed (functionWarnings)
    std::set<Symbol*>          m_uninitCandidates;
    bool                       m_hasGoto;         // the body has a goto: no flow warnings
    int                        m_classOrder;      // class definitions begun so far in the declaration pass
    int                        m_varOrder;        // definitions of variables of static storage so far (Symbol::defOrder, row G96)
    bool                       m_linkageExtern;   // declaring the one declaration of extern "C" without braces (as if extern, 7.5/7; row G110)
    int                        m_bodyOrder;       // the order of the body being analysed (-1: declaration pass)
    int                        m_initSeq;         // the Symbol::declSeq of the variable whose initialiser is analysed (-1: none)
    int                        m_declSeqEnd;      // the number of symbols when the declaration pass ended (analyzeBodies)
    // (row G187) the body analysed sees the namespace-scope declarations with a lower Symbol::declSeq only (-1: all;
    // bodyLookupLimit), as a name is looked up where it is used (3.4.1/1, /4, 3.4.2): lookupInScope, adlCandidates
    int                        m_lookupLimit;
    int    bodyLookupLimit(const Symbol* fn, Scope* enclosing) const;
    int    lookupLimitAt(int seq, Scope* enclosing) const;
    bool   laterThanUse(const Symbol* s) const { return m_lookupLimit >= 0 && s->declSeq >= m_lookupLimit && s->declSeq < m_declSeqEnd && !s->fromInstantiation; }
    // the same for a place seq in the unit (a using-directive's, a using-declaration's, a friend's namespace declaration)
    bool   laterPlace(int seq) const { return m_lookupLimit >= 0 && seq >= m_lookupLimit && seq < m_declSeqEnd; }
    void   markInstantiated(size_t firstSymbol);
    int                        m_specOrder;       // explicit specialisations declared so far
    int                        m_bodySpecOrder;   // those declared before the body being analysed
    std::vector<Symbol*>       m_instantiating;   // the class instantiations being declared, innermost last
    std::set<Symbol*>          m_specReported;    // explicit specialisations reported as declared after a use
    int                        m_definingDepth;   // class definitions open
    std::set<std::string>      m_reportedUnknown;
    std::set<std::string>      m_fixedTemplateParams;   // the template parameters given explicitly on the call being deduced (not deduced, converted)
    std::map<std::string, Symbol*> m_boundMembers;      // the pointer-to-member arguments given explicitly to the function template being instantiated, by parameter
    bool                       m_strictDeduce;          // partial ordering: a const in the parameter needs a const in the argument
    bool                       m_argDeduce;             // a partial specialisation's pattern against a template argument: the type as it is, top-level qualifiers too
    bool                       m_patternDeduce;         // a partial specialisation's pattern: a class template-id in it may leave the template's defaults out (row G135)
    bool                       m_directInit;            // a cast's direct-initialisation: a converting constructor before a conversion function (13.3.1.3)
    bool                       m_deferBodies;           // a specialisation's body goes to m_deferred, not to the queue (resolveOverload's operands)
    bool                       m_noConversionTemplates; // conversion function templates are no candidates (a const reference's temporary, row G83)
    int                        m_instantiationDepth;    // class template instantiations nested (cl stops at 1000: C2999)
    int                        m_syntheticCount;        // synthetic classes and values made so far (syntheticScope)
    std::map<std::pair<Symbol*, Symbol*>, bool> m_partialOrder;   // partialAtLeastAsSpecialized's answers (they do not depend on the arguments)
    std::set<Symbol*>          m_ambiguityReported;     // instantiations S166 was reported for
    bool                       m_instantiationOverflow; // the limit was reported once
    bool                       m_lateMemberDefinition;  // declaring a member definition for instantiations made before it (row G134)
    std::map<Symbol*, std::set<Symbol*> > m_uses;          // function (0: namespace scope) -> functions it refers to
    std::set<Symbol*>                     m_lazyMembers;   // members analysed tentatively
    std::map<Symbol*, PendingBody>        m_parked;        // their bodies not needed yet (Symbol::bodyParked; row G134)
    std::map<std::string, Symbol*>        m_builtins;      // the built-in operator candidates made, by signature (owned)
    std::map<Symbol*, PendingBody>        m_deferred;      // specialisations made for an operator's candidates, not used yet (releaseBody)
    std::map<Symbol*, std::vector<Diag> > m_held;          // their held-back diagnostics
    // nodes sema adds to the tree (instantiation copies, conversion wrappers) live in the translation
    // unit's arena when one is given, so they outlive this object; m_cloneArena is the fallback
    cxx::CxxArena*                m_externalArena;
    cxx::CxxArena                 m_cloneArena;
    cxx::CxxArena&                nodeArena() { return m_externalArena ? *m_externalArena : m_cloneArena; }
    std::vector<cxx::Decl*>       m_ownedDecls;        // rewritten copies of out-of-line template member definitions
    std::vector<cxx::Declarator*> m_ownedDeclarators;
};

} // namespace sema
} // namespace cppparse

#endif
