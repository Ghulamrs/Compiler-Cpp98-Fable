// IrGen.hpp - version 6 stage 4: IR generation from the semantically analysed syntax tree.
//
// Walks every function with a body (including template instantiations and the
// implicit special members that are used) and produces IrFunctions for the
// shared back end. The IR still carries the old front end's Type objects, so
// sema types are converted through an adapter; class types get a synthesised
// ClassInfo that only names the class and its bases. Conventions are those of
// the old builder: locals are memory slots, class values are addresses, member
// access is AddrField with the sema offset, virtual calls carry the vtable slot,
// exceptions use the try-region ids. Functions returning a class by value take a
// hidden result pointer as their first parameter after 'this'.
//
// Object lifetimes: every constructed local, by-value parameter (destroyed by
// the callee, as MSVC does) and class temporary is recorded as a Cleanup with a
// "constructed" flag byte. Block scopes destroy their objects in reverse order
// on normal exit, break/continue/return unwind the scopes they leave, and
// temporaries die at the end of the full expression. A function that owns such
// objects gets a catch-all try region around its body whose handler destroys the
// objects whose flag is still set and rethrows, so destructors also run while an
// exception unwinds through the function.
//
// Strict C++98.
#ifndef CPPPARSE_IRGEN_HPP
#define CPPPARSE_IRGEN_HPP

#include "CodeBase.hpp"
#include "CvFromSema.hpp"
#include "Ir.hpp"
#include "Sema.hpp"
#include "Types.hpp"
#include "X86.hpp"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace cppparse {

class IrGen : public CvResultRule {
public:
    IrGen(sema::Program& program, sema::TypeTable& semaTypes);
    ~IrGen();

    // generates every function of the program; the IrFunctions are owned by the caller
    void generate(std::vector<IrFunction*>& out);
    // vtables, globals and (when msvc) decorated names for the x86 module
    void registerMetadata(X86Module& x86, bool msvc);
    const std::vector<std::string>& notes() const { return m_notes; }
    static std::string irName(const sema::Symbol* fn);
    int functionsGenerated() const { return m_generated; }
    // builds a local that every return statement names directly in the caller's result object (cl /O2's NRVO)
    void setNamedReturnElision(bool on) { m_nrvoEnabled = on; }
    // -g: every function gets the number of its type's description, the variables with static storage are listed
    // (docs/design-codeview.md 5.4). It fills fields nothing reads to decide anything: the code is the same without
    void setDebugInfo(CvFromSema* cv) { m_cv = cv; if (cv) cv->setResultRule(this); }
    // CvResultRule: what the description asks the code generator (a class result that comes back the C++ way)
    virtual bool plainAggregate(const sema::Type* classType) const { return podForReturn(classType, 0); }
    // --eh=table: every object with a destructor gets a try region of its own whose landing pad destroys it (cl's
    // states), no constructed flag; the setjmp model keeps the flags and one unwind handler per function
    void setEhModel(EhModel model) { m_tableEh = model != EhModelSjlj; m_clEh = model == EhModelCl; }   // the table model's regions: one per object with a destructor (cl's model has them too)
    // the preprocessor's file table (Loc::file indexes it): every function's source file for the CodeView line tables
    void setFiles(const std::vector<std::string>& files);
    // members of class template instantiations whose bodies had errors (Symbol::instantiationFailed) that the
    // generated code needs all the same, e.g. through an implicit destructor call: the unit cannot be compiled
    const std::vector<sema::Symbol*>& failedMembersUsed() const { return m_failedUsed; }
    // constructs with virtual bases --compile6 cannot generate correctly (S132): "line: message"
    const std::vector<std::string>& unsupported() const { return m_unsupported; }
    // thread-locals the target refuses (S164, docs/design-selfhost.md 4.1): an initialiser that needs code, a
    // constructor or destructor, an alignment over 16, a thread-local's address as an address constant. Errors of the
    // unit, as Sema's; nothing is written
    const std::vector<sema::Diag>& refusals() const { return m_refusals; }

private:
    std::vector<sema::Diag>    m_refusals;
    const sema::Symbol*        m_dataOwner;     // the variable with static storage whose contents staticData builds
    const sema::Symbol*        m_lastRefused;   // the variable of the last refusal (one message for it)
    void refuseTls(const sema::Symbol* var, int refusal, const std::string& detail = std::string());
    void refuseIntrinsicAddress(const sema::Symbol* fn, int line);
    struct LValue {
        enum Kind { None, Local, Global, Mem } kind;
        int         local;
        std::string global;
        int         addr;
        const sema::Type* type;      // the object's sema type (unreferenced)
        int         bitWidth;        // a bit-field (Mem only): its width (0: not a bit-field) and first bit in the unit at addr
        int         bitOffset;
        bool        ownMember;       // a member no union shares its bytes with (IrInst::ownMember)
        LValue() : kind(None), local(-1), addr(-1), type(0), bitWidth(0), bitOffset(0), ownMember(false) {}
    };
    struct LoopTargets { int breakBlock, continueBlock; size_t tryDepth, cleanupDepth; };
    struct Cleanup {
        int               slot;        // the object's local, or the local holding its address when viaPointer
        const sema::Type* type;
        bool              viaPointer;
        int               flag;        // local byte: 1 while the object is constructed
        bool              guarded;     // the normal-path destruction must test the flag (temporary of a conditional arm)
        bool              unwindOnly;  // a member built by a constructor: destroyed only when the body throws
        bool              baseSubobject;   // a base part: destroyed without its virtual bases
        std::string       abortGuard;  // a static local's initializer: its guard global, handed to _Init_thread_abort
        int               restIndex;   // >= 0: the elements [0, index) of the array at slot (viaPointer), this local the index
        int               freeKind;    // 1: frees the object whose address slot holds, 2: the array whose cookie it holds, 3: calls the placement operator delete freeCls with the saved placement arguments
        sema::Symbol*     freeCls;     // the class whose operator delete frees it (0: the global one); freeKind 3: the placement operator delete
        std::vector<int>  argSlots;    // freeKind 3: the locals holding the placement arguments, and their IR types
        std::vector<const sema::Type*> argTypes;
        int               countSlot;   // freeKind 2: the local holding the element count
        bool              noCookie;    // freeKind 2: an array without a cookie (a sized operator delete[] gets count * size)
        int               freeSize;    // freeKind: the size of the object (of an element), for the sized global operators
        int               index;       // its position in m_flagged
        int               region;      // table model: the try region whose landing pad destroys the object; -1: none yet (the flag guards it), -2: retired on the normal path
        bool              destroyOnExit;   // leaving its region on the normal path runs the destructor (not for unwindOnly cleanups except a destructor's parts)
        std::vector<int>  newer;       // table model: the flagged entries suspended under this entry's open region (an operand after the first of && or || in the condition of ?: or in a value); its pad destroys those alive, newest first, before the object
        Cleanup() : slot(-1), type(0), viaPointer(false), flag(-1), guarded(false), unwindOnly(false), baseSubobject(false), restIndex(-1), freeKind(0), freeCls(0), countSlot(-1), noCookie(false), freeSize(1), index(-1), region(-1), destroyOnExit(true) {}
    };
    struct ExitThunk {                 // destroys a global or static local at exit; registered with atexit once it is built
        sema::Symbol*     fn;
        std::string       global;      // the object's IR name
        const sema::Type* type;
    };

    // types
    const Type* oldType(const sema::Type* t);
    const ClassInfo* classInfo(sema::Symbol* cls);
    int  sizeOf(const sema::Type* t) const { return m_semaTypes.sizeOf(t); }
    // the bytes a trivial copy moves: none for an empty class, whose byte may belong to a member of the
    // derived object when it is a base subobject (MSVC places empty bases over other members)
    int  copySize(const sema::Type* t) const { return t && t->kind == sema::Type::Class && t->decl && t->decl->layoutDone && t->decl->nvSize == 0 ? 0 : sizeOf(t); }
    int  alignOf(const sema::Type* t) const { return m_semaTypes.alignOf(t); }
    bool isClassType(const sema::Type* t) const { t = m_semaTypes.unref(t); return t && t->kind == sema::Type::Class; }
    bool baseOffset(sema::Symbol* derived, sema::Symbol* base, int& offset, int depth = 0) const;   // not through virtual bases
    // MSVC's virtual bases: base is reached through the virtual base at entry index of derived's vbtable (the
    // one at its vbptrOffset), then rest bytes further; toBase converts a non-null address either way
    bool virtualBasePath(sema::Symbol* derived, sema::Symbol* base, int& index, int& rest) const;
    bool constantHasEffects(cxx::Expr* e, int depth) const;   // a folded constant whose object expression is evaluated (row G70)
    bool convRefCast(cxx::Expr* cast, const sema::Type* castType) const;   // a reference cast bound to what its conversion function returns (row G73)
    bool convTempCast(cxx::Expr* cast) const;   // a const reference cast bound to a temporary of its conversion function's result (row G94)
    bool ctorTempCast(cxx::Expr* cast) const;   // a const reference cast bound to a temporary its class's converting constructor builds (row G147)
    bool isBaseOf(sema::Symbol* derived, sema::Symbol* base) const { int o = 0, i = 0, r = 0; return baseOffset(derived, base, o) || virtualBasePath(derived, base, i, r); }
    static bool hasVbases(const sema::Symbol* cls) { return cls && !cls->vbases.empty(); }
    int  toBase(int addr, sema::Symbol* derived, sema::Symbol* base, int line);
    static std::string vbtableName(const sema::Symbol* cls, size_t t);

    // pointers to members as cl represents them (the sizes are TypeTable::sizeOf's): a data member is an int
    // offset, null -1 (kind 1); with virtual bases an int offset and the vbtable offset of the base's entry, null
    // {0, -1}; in the unspecified model (the class incomplete when a size was first needed) the offset, the vbptr's
    // offset and the vbtable offset, null {0, 0, -1}. A member function is a code pointer (a vcall thunk for a
    // virtual one), null 0 (kind 2); under multiple inheritance a code pointer and an int this adjustment; with
    // virtual bases the vbtable offset follows; in the unspecified model the vbptr's offset comes before it (null:
    // all zero, the vbtable offset -1 in the unspecified model). Every representation but the first two (kind 3)
    // lives in memory like a class object: values are addresses, copies move the bytes, and an 8-byte one travels
    // in a register as an integer, a larger one by the address of a copy and through the hidden result pointer
    struct MpLayout {
        bool function, multiple, virt, unspecified;
        int  size;
        int  adjAt, vbptrAt, vbindexAt;   // byte offsets of the fields after the pointer / offset at 0, -1 when absent
        MpLayout() : function(false), multiple(false), virt(false), unspecified(false), size(0), adjAt(-1), vbptrAt(-1), vbindexAt(-1) {}
    };
    MpLayout mpLayout(const sema::Type* t) const;
    int  mpKind(const sema::Type* t) const;
    bool byAddress(const sema::Type* u) const { return u && (u->kind == sema::Type::Class || u->kind == sema::Type::Array || mpKind(u) == 3); }
    const Type* mpClassType(int size);
    int  mpLoad(int addr, int at, const sema::Type* ft, int line);
    void mpStore(int addr, int at, int v, const sema::Type* ft, int line);
    int  mpTemp(const sema::Type* t, int line);
    int  mpNull(const sema::Type* t, int line);
    int  mpAddressOf(sema::Symbol* m, const sema::Type* t, int line);
    int  mpConvert(int v, const sema::Type* from, const sema::Type* to, int line);
    int  mpRemap(int v, const sema::Type* fu, const sema::Type* tu, sema::Symbol* fc, sema::Symbol* tc, int off, int line);   // into a class not sharing the vbptr
    int  mpConvertPath(int v, const sema::Type* fu, const sema::Type* tu, sema::Symbol* fc, sema::Symbol* tc, bool up, int off, int line);   // along a non-virtual path, any two models
    int  mpMapEntry(int idx, sema::Symbol* fc, sema::Symbol* tc, int line);   // a vbtable entry of fc as tc's
    int  mpCompare(int a, const sema::Type* ta, int b, const sema::Type* tb, bool ne, int line);
    int  mpToBool(int v, const sema::Type* t, int line);
    int  mpApply(cxx::Expr* e, int* code);
    int  mpVbaseAddress(int obj, sema::Symbol* cls, int vbindex, int line);
    int  memberPointerCall(cxx::Expr* e, cxx::Expr* callee, int sretAddr);
    bool memberPointerData(const sema::Type* t, cxx::Expr* x, std::vector<IrDataItem>& out);
    bool nullMemberPointerData(const sema::Type* t, std::vector<IrDataItem>& out, bool direct);
    void nullMemberPointers(const sema::Type* t, int addr, int line);
    std::string vcallThunk(sema::Symbol* fn);
    static int vbptrOrigin(const sema::Symbol* cls);
    bool mpPath(sema::Symbol* derived, sema::Symbol* base, int& off, int& index, int& rest) const;
    std::map<int, const Type*> m_mpTypes;
    int                        m_thisSlot;      // the local holding this (0, or 1 behind a hidden result pointer cl puts first)
    void storeVbptrs(sema::Symbol* cls, int objAddr, int line);
    sema::Symbol* namedResult(sema::Symbol* fn, cxx::Stmt* body);   // the local every return names (NRVO), or 0
    sema::Symbol* vbaseDestructor(sema::Symbol* cls);   // cl's ??_D: the destructor of a complete object
    void genVbaseDestructor(sema::Symbol* fn);
    void catchableBases(sema::Symbol* top, std::vector<sema::Symbol*>& bases, std::vector<int>& offsets) const;
    std::string throwDescriptorFor(const sema::Type* t) const;
    std::string throwInfoFor(const sema::Type* t, int line);     // cl's model: the IR name of the ThrowInfo of a thrown type, emitted once with its CatchableTypes (EhClThrowInfo)

    // special members
    sema::Symbol* findSpecial(sema::Symbol* cls, char which) const;   // 'd' default ctor, 'c' copy ctor, 'a' copy assignment, '~' destructor
    bool needsDtor(const sema::Type* t, int depth = 0) const;
    bool needsCopyCtor(const sema::Type* t, int depth = 0) const;
    bool needsCopyAssign(const sema::Type* t, int depth = 0) const;
    bool needsDefaultCtor(const sema::Type* t, int depth = 0) const;
    // MSVC x64: a class of 1, 2, 4 or 8 bytes without a non-trivial copy constructor travels in an integer
    // register; a POD-like one of those sizes is returned in rax by a non-member or static function
    const sema::Type* regParamType(const sema::Type* t) const;
    const sema::Type* regReturnType(sema::Symbol* fn, const sema::Type* rt) const;
    const sema::Type* argOperandType(const sema::Type* pt, cxx::Expr* a) const;   // the IR type an argument of a parameter of type pt travels as
    bool podForReturn(const sema::Type* t, int depth) const;
    bool copyAssignDeleted(const sema::Type* t, int depth) const;
    void callSpecial(sema::Symbol* fn, int thisPtr, int argPtr, int line, const sema::Type* srcType = 0);
    void copyBytes(int dst, int src, int size, int line);
    bool ownMember(const sema::Symbol* field) const;   // whether IrInst::ownMember holds for a load of the member
    void notePun(cxx::Expr* cast);                      // sets IrFunction::punsFloat for a cast that makes one
    void bitField(LValue& lv, const sema::Symbol* field) const;   // marks lv as the bit-field field (when it is one)
    int  loadBits(const LValue& lv, const sema::Type* t, int line);
    int  fieldValue(int bits, int offset, int width, const sema::Type* u, int line);
    int  assignedValue(const LValue& lv, int temp, const sema::Type* t, int line);
    void storeBits(const LValue& lv, int temp, const sema::Type* t, int line);
    int  bitConstant(uint64 v, const sema::Type* t, int line);
    // srcType: the type of the object copied, whose cv chooses between the copy constructors (row G68); 0: the first
    void copyConstruct(const sema::Type* t, int dst, int src, int line, const sema::Type* srcType = 0);
    sema::Symbol* findCopyCtor(sema::Symbol* cls, const sema::Type* srcType) const;
    sema::Symbol* findCopyAssign(sema::Symbol* cls, const sema::Type* srcType) const;   // likewise of operator= (row G108)
    sema::Symbol* findCopySpecial(sema::Symbol* cls, const sema::Type* srcType, bool assign) const;
    // the copy constructor (assign: the copy assignment operator) copies a const object (12.8/5, 12.8/10; rows G92, G108)
    bool constCopyable(sema::Symbol* cls, int depth, bool assign = false) const;
    void copyAssign(const sema::Type* t, int dst, int src, int line, const sema::Type* srcType = 0);
    void constructDefault(const sema::Type* t, int addr, int line);
    // T() (C++03 8.5/5, as cl): zeroed unless a user-declared constructor builds it; complete false for a base
    // subobject (only its own bytes); ctor: the constructor sema chose, or 0
    void valueInit(sema::Symbol* ctor, const sema::Type* t, int addr, bool complete, int line);
    void zeroBytes(int addr, int bytes, int line);
    void forEachElement(const sema::Type* elem, int base, int count, bool construct, int line);
    int  materialize(cxx::Expr* e, const sema::Type* t, int dst, int line);
    void destroy(const sema::Type* t, int objAddr, int line, bool viaVtable, bool complete = true);   // complete: with its virtual bases

    // RTTI (cl's data, read by vcruntime's __RTtypeid / __RTDynamicCast / __RTCastToVoid)
    int  typeidAddress(cxx::Expr* e, int line);                    // the type_info object of typeid(...)
    bool dynamicCast(cxx::Expr* e, int line, int& result);        // false: a conversion to a base, done statically
    int  vfptrSubobject(int addr, sema::Symbol* cls, int line);  // the subobject that holds the class's first vfptr
    int  vfptrSubobjectOrNull(int p, sema::Symbol* cls, int line);   // the same for a pointer that may be null
    std::string typeDescriptor(const sema::Type* t);              // the IR name of the type descriptor global, emitted once
    std::string classHierarchy(sema::Symbol* cls);                // the IR name of the class hierarchy descriptor, with its base class array and descriptors
    void rttiGlobal(const std::string& name, const std::string& decorated, const std::vector<IrDataItem>& items, bool readOnly);
    sema::Symbol* stdFunction(const char* name);                  // std::__cppparse_throw_bad_cast and the like (0 without <typeinfo>)

    // lifetimes
    int  registerCleanup(int slot, const sema::Type* t, bool viaPointer, int mode, int line);
    void runCleanup(const Cleanup& c, bool guarded, int line);
    int  cleanupAddress(const Cleanup& c, int line);
    sema::Symbol* plainDestructor(const Cleanup& c, bool guarded);
    void openScope();
    void closeScope(int line);
    void leaveScopes(size_t depth, int line);
    void endFullExpr(int line, size_t from = 0);
    void keepTemporaries(size_t from);
    // the temporary a reference bound directly to init keeps (12.2/5): moved from the full-expression's to the scope's
    void keepBoundTemporary(cxx::Expr* init, size_t from);
    void boundTemporaryTypes(cxx::Expr* x, std::vector<const sema::Type*>& types, bool& conditional);
    // a class prvalue built in static storage of the module (a static reference's temporary, rows G112, G122)
    void staticTemporary(const std::string& name, cxx::Expr* x, const sema::Type* ot, int line);
    void handlerCleanups(size_t mark, int line);
    void tryStatementCl(cxx::Stmt* s, int line);                        // a try statement in cl's exception model (--eh=cl)
    // the table model's object regions on m_tryStack: an entry e <= -2 is the cleanup m_flagged[-2 - e]
    static bool objectEntry(int e) { return e <= -2; }
    static int  entryIndex(int e) { return -2 - e; }
    void openRegion(int k, int line, bool guarded);                     // a region and its landing pad for m_flagged[k], pushed on m_tryStack; guarded: the pad tests the flag (opened at a join, where the object may not exist)
    void emitExits(size_t depth, int line);                             // leaves the regions above depth, newest first: tryend, and the destructor of an object whose region ends on the normal path
    void popTo(size_t depth, int line);                                 // emitExits, and the entries are removed
    void retireEntries(const std::vector<int>& ks, bool destroy, int line);   // ends the regions of these cleanups wherever they lie on the stack; the entries above them are closed and reopened
    void retireEntry(int k, bool destroy, int line) { std::vector<int> ks(1, k); retireEntries(ks, destroy, line); }
    void forgetEntry(int k);                                            // the cleanup leaves m_cleanups / m_temps
    void openDeferredRegions(size_t from, int line);                    // regions for the flagged cleanups registered since m_flagged[from]
    void suspendRegions(size_t from, int line, bool noteBelow);        // closes the regions of the flagged cleanups registered since m_flagged[from] without destroying them (region -1 again)
    void emitPads(int line);                                            // the object regions' landing pads (finishFunction)
    int  beginTerminateRegion(int& term, int line);
    void endTerminateRegion(int tid, int term, int line);
    int  registerFree(int ptr, sema::Symbol* cls, bool array, int count, int elemSize, int line);
    int  placementNew(cxx::Expr* callE, const sema::Type* pt, bool wantFree, int& freeK, int line, int& resultSlot, int& endBlock, int sizeTemp = -1);
    sema::Symbol* matchingPlacementDelete(sema::Symbol* opNew) const;
    void clearFlag(int index, int line);
    void returnSequence(int line);
    void finishFunction(int line);
    void scopedStmt(cxx::Stmt* s, int line);

    // functions
    void genFunction(sema::Symbol* fn);
    void genImplicit(sema::Symbol* fn);
    void genInitializer();
    void addComdatInitializer(sema::Symbol* g);
    void genComdatInitializers();
    bool registerUsedMembers();
    void nameStatic(sema::Symbol* s) { if (s->isMember) m_namedStatics.insert(s); }
    void initGlobal(sema::Symbol* g, sema::Symbol* comdatInit = 0);
    bool staticInit(sema::Symbol* var, IrGlobal& g);
    bool staticData(const sema::Type* t, const cxx::Initializer& init, std::vector<IrDataItem>& out);
    bool constantData(const sema::Type* t, cxx::Expr* x, std::vector<IrDataItem>& out, int depth);
    bool foldArith(cxx::Expr* x, double& v, int depth);
    bool foldToFloating(cxx::Expr* x, double& v, int depth);
    bool foldInteger(cxx::Expr* x, const sema::Type* to, uint64& bits, int depth);
    bool convertFolded(const sema::Type* t, double& v) const;
    bool foldableFloating(cxx::Expr* e) const;
    bool aggregateData(const sema::Type* t, const std::vector<cxx::Expr*>* elems, std::vector<IrDataItem>& out, int depth);
    bool readOnlyObject(const sema::Type* t) const;
    void registerAtExit(const std::string& global, const sema::Type* t, int line, sema::Symbol* comdat = 0, const std::string& comdatName = std::string());
    void genExitThunks();
    void drainQueue();
    void prologue(sema::Symbol* fn);
    void constructorInit(sema::Symbol* fn, cxx::Decl* def);
    void destructorCleanup(sema::Symbol* fn);
    void destructorParts(sema::Symbol* fn);
    void storeVptr(sema::Symbol* cls, int objAddr, int line);
    int  vfptrThis(sema::Symbol* fn, int thisPtr, int line);
    static std::string vtableName(const sema::Symbol* cls, size_t t);
    // cl's names of a class's vftables (MSVC 2012's scheme, as clang's MicrosoftVTableContext computes it): each vfptr's
    // path from the class down to the class that introduced it, and the bases that tell it from another of the class's
    struct VfPath {
        std::vector<sema::Symbol*> chain;     // the subobjects from the class down to the one whose own vfptr it is
        std::vector<bool>          virt;      // per step of chain: a virtual base
        std::vector<sema::Symbol*> vbases;    // the virtual bases on the way
        std::vector<sema::Symbol*> mangled;   // the bases that name the table apart (??_7D@@6BM@@@)
        sema::Symbol*              next;      // the base added to mangled when the name would be another's
        VfPath() : next(0) {}
    };
    void vfptrPaths(sema::Symbol* cls, std::vector<VfPath>& out, int depth) const;
    int  vfPathOffset(const sema::Symbol* cls, const VfPath& p) const;   // the vfptr's offset in a complete cls
    // MSVC's vector deleting destructor of a virtual destructor (what its vtable slot holds): with bit 1 of its
    // flags clear it destroys the complete object, with bit 1 set the array whose count is in the cookie before
    // it, and frees it when bit 0 is set; made on first use, generated after the other functions
    std::string deletingDestructor(sema::Symbol* dtor, X86Module& x86, bool msvc);
    void genDeletingDestructors();
    void emitVtables(sema::Symbol* cls);
    sema::Symbol* classOperatorDelete(sema::Symbol* cls, int depth, const char* name = "operator delete", size_t maxParams = 2) const;
    bool freeObject(sema::Symbol* cls, int p, int line);
    void freeArray(sema::Symbol* cls, int cookie, int count, int elemSize, int line, bool hasCookie = true);
    void freeGlobal(int p, int size, int line);
    void need(sema::Symbol* fn);
    void needCallee(sema::Symbol* fn, bool virtualCall, int thisPtr);
    int  newLocal(const std::string& name, const sema::Type* t, bool addressTaken);
    int  subobject(int objAddr, const sema::Type* objType, const std::string& name, int offset, const sema::Type* partType, int line);

    // IR emission
    int    emit(IrInst inst);
    IrInst make(IrInst::Op op, const sema::Type* type, int line);
    bool   terminated() const;
    void   br(int target, int line);
    void   condbr(int cond, int t, int f, int line);
    int    constant(int64 v, const sema::Type* t, int line);   // a value outside the 32-bit immediates of a 64-bit type: bitConstant
    int    thisTemp(int line);
    int    addressOf(const LValue& lv, int line);
    int    load(const LValue& lv, const sema::Type* t, int line);
    void   store(const LValue& lv, int temp, const sema::Type* t, int line);
    int    convert(int temp, const sema::Type* from, const sema::Type* to, int line);
    int    offsetAddress(int temp, const sema::Type* fromPtr, const sema::Type* toPtr, long delta, int line);
    int    toBool(int temp, const sema::Type* t, int line);
    int    binary(const std::string& op, int a, const sema::Type* ta, int b, const sema::Type* tb, const sema::Type* result, int line);
    void   leaveTryRegions(size_t depth, int line);

    // expressions and statements
    int    value(cxx::Expr* e);
    LValue lvalue(cxx::Expr* e);
    bool bitFieldValue(const cxx::Expr* e) const;
    bool referenceData(const sema::Type* t, cxx::Expr* x, std::vector<IrDataItem>& out);
    void refuseUnresolved(const std::string& what, int line);
    bool convertedRefCast(cxx::Expr* e) const;
    LValue builtinAssign(cxx::Expr* e, int& result);   // the right operand of = first, the left of op= first (cl)
    void   condition(cxx::Expr* e, int trueBlock, int falseBlock, bool fullExpr = true);
    void   conditionTree(cxx::Expr* e, int trueBlock, int falseBlock, bool fullExpr, bool last, int deferBefore);
    void   redirectBranches(int startBlock, size_t firstBlock, int from, int to);
    int    conditional(cxx::Expr* e, bool byAddr);
    int    call(cxx::Expr* e, int sretAddr = -1);
    int    operatorCall(cxx::Expr* e, int sretAddr = -1);   // sretAddr: where a class result is built (row G112)
    int    adjustThis(sema::Symbol* fn, int objAddr, const sema::Type* objType, int line);
    int    rvalue(int r, cxx::Expr* e, int line);
    int    conversionCall(cxx::Expr* e, int line);   // a cast through the conversion function e->semaSym, converted on to the cast's type
    int    incremented(int cur, const sema::Type* ot, bool up, int line);   // cur + 1 or cur - 1 in cur's type, as ++/-- compute it
    int    callFunction(sema::Symbol* fn, int thisPtr, int sretAddr, const std::vector<cxx::Expr*>& args, size_t firstArg, bool virtualCall, int line);
    // cl's argument order: phase 1 those that call or have side effects, right to left; phase 2 the reads, last
    void   callArguments(sema::Symbol* fn, const sema::Type* ft, const std::vector<cxx::Expr*>& args, size_t firstArg, int phase, int line, std::vector<IrOperand>& out);
    bool   readsOnly(cxx::Expr* a, const sema::Type* pt) const;
    bool   pureExpr(cxx::Expr* e, int depth) const;
    void   staticMemberObject(cxx::Expr* member);
    void   constantEffects(cxx::Expr* e, int depth);
    int    emitCall(sema::Symbol* fn, int thisPtr, int sretAddr, const std::vector<IrOperand>& argOps, bool virtualCall, int vbFlag, int line);
    int    construct(sema::Symbol* ctor, int objAddr, const std::vector<cxx::Expr*>& args, size_t firstArg, int line);
    int    argument(cxx::Expr* a, const sema::Type* paramType, int line);
    void   stmt(cxx::Stmt* s);
    int    labelBlock(const std::string& name);
    void   localDecl(cxx::Decl* d);
    int    conditionDecl(cxx::Decl* d, const sema::Type*& t, int line, cxx::Expr* chosen = 0);
    void   declLoop(cxx::Stmt* s, int cb, int next, int xb, int line);
    void   initObject(const LValue& lv, const sema::Type* t, sema::Symbol* var, cxx::InitDeclarator& id, int line);
    void   bindReference(const LValue& lv, const std::string& statics, const sema::Type* t, cxx::Expr* initE, int line);
    void   destroyAtExit(const std::string& global, const sema::Type* t, int line);
    void   initDeclaredAggregate(const sema::Type* u, int addr, const std::vector<cxx::Expr*>& elems, const LValue& lv, int line);
    void   abiResult(IrInst& r, int line);
    void   initAggregate(const sema::Type* t, int addr, const std::vector<cxx::Expr*>& elems, bool zeroRest, int line);
    int  registerPart(const std::string& name, const sema::Type* t, int addr, int line);
    int  registerElements(const sema::Type* elem, int addr, int& index, int line);
    void elementsBuilt(int index, long n, int line);
    bool partCalls(const sema::Type* t, cxx::Expr* x) const;
    bool holdsReference(const sema::Type* t, int depth) const;
    void   copyLiteral(const sema::Type* u, int addr, cxx::Expr* lit, bool zeroTail, int line);
    bool   coversAll(const sema::Type* t, const std::vector<cxx::Expr*>& elems) const;
    const sema::Type* exprType(cxx::Expr* e) const;

    sema::Program&         m_prog;
    sema::TypeTable&       m_semaTypes;
    CodeBase               m_emptyCb;
    TypeTable              m_types;
    std::map<sema::Symbol*, ClassInfo*> m_classInfos;
    std::vector<ClassInfo*> m_ownedClassInfos;
    std::map<const sema::Type*, const Type*> m_typeCache;

    std::vector<IrFunction*>* m_outList;
    std::set<sema::Symbol*>   m_done;
    std::vector<sema::Symbol*> m_queue;
    std::vector<sema::Symbol*> m_failedUsed;
    std::vector<sema::Symbol*> m_parkedUsed;       // members whose bodies sema never analysed, needed (row G134)
    std::vector<std::string>   m_notes;
    int                        m_generated;
    std::vector<sema::Symbol*> m_dynamicGlobals;   // globals built by the module's initialiser, in declaration order
    sema::Symbol*              m_initSymbol;
    std::vector<sema::Symbol*> m_comdatGlobals;    // COMDAT variables (static data members of template instantiations) with a
    std::vector<sema::Symbol*> m_comdatInits;      // dynamic initialiser, and the COMDAT initialiser function of each
    size_t                     m_comdatInitsDone;
    std::string                m_aggregateGlobal;  // the object of static storage initAggregate builds (empty: an automatic one)
    int                        m_aggregateRefs;    // the temporaries its reference members are bound to, numbered
    std::vector<int>           m_aggregateParts;   // those with a destructor: their cleanups until it is complete,
    std::vector<std::pair<std::string, const sema::Type*> > m_aggregateExits;   // and what atexit gets then
    std::set<std::string>      m_initNames;        // the names of those functions
    // static data members of class template instantiations that need code only to register their destructor (row G212):
    // they get their initialiser once the code generated names them (m_namedStatics), 14.7.1/1
    std::vector<sema::Symbol*> m_destroyedMembers;
    std::set<sema::Symbol*>    m_namedStatics;     // static data members the generated code or data refers to
    std::vector<ExitThunk>     m_exitThunks;       // destructor thunks registered with atexit; generated after the functions
    std::set<std::string>      m_rttiDone;         // the RTTI globals emitted so far (by IR name)
    size_t                     m_exitThunksDone;
    X86Module*                 m_x86;              // receives the globals that static locals become
    bool                       m_msvcNames;        // --msvc-mangling: static locals get cl's decorated names
    std::map<sema::Symbol*, std::string> m_staticNames;   // static local -> its global's IR name
    std::map<sema::Symbol*, long> m_staticBlocks;         // static local of the current function -> cl's block number
    // the constant convert() last folded from a floating one, while nothing has been emitted after it: converted
    // straight on to a floating type it is its untruncated value (raw), as cl ((double)(unsigned char)300.0 is 300)
    int                        m_rawTemp;
    const IrFunction*          m_rawFunction;
    int                        m_rawBlock;
    size_t                     m_rawEnd;
    double                     m_raw;
    void numberStaticBlocks(cxx::Stmt* s, long& next, long current);
    std::map<sema::Symbol*, sema::Symbol*> m_deleting;     // virtual destructor -> its deleting destructor
    std::vector<sema::Symbol*> m_deletingOrder;            // the virtual destructors, in the order their deleting ones were made
    size_t                     m_deletingDone;
    std::set<sema::Symbol*>    m_vtablesNeeded;            // the classes whose vfptrs a generated function stores
    std::vector<sema::Symbol*> m_vtableOrder;              // the same, in the order of the first store; their tables emitted
    size_t                     m_vtablesDone;              // up to here
    // a variadic covariant override's return thunks: no thunk can pass the unnamed arguments on, so the function's
    // body is compiled again under the thunk's name with the overridden function's return type (emitVtables asks,
    // drainQueue generates after the function itself)
    struct ReturnClone { sema::Symbol* fn; sema::Symbol* root; std::string name; };
    std::vector<ReturnClone>   m_returnClones;
    size_t                     m_returnClonesDone;
    std::string                m_cloneName;                // not empty while such a body is generated
    void genReturnClone(const ReturnClone& c);
    std::map<sema::Symbol*, sema::Symbol*> m_vbaseDtors;   // class -> its vbase destructor (??_D)
    std::map<sema::Symbol*, sema::Symbol*> m_vbaseDtorOf;  // vbase destructor -> its class
    int                        m_ctorFlag;      // the "most derived" flag the next constructor call passes (1, 0 for a base)
    int                        m_vbFlagSlot;
    std::vector<std::string>   m_unsupported;
    void unsupported(int line, const std::string& what);    // the constructor's own flag parameter, or -1
    int                        m_staticCount;
    int                        m_guardCount;    // guarded static locals so far in the function (cl's $TSS<n>)
    std::map<std::string, int> m_labels;           // goto labels of the current function -> block
    cxx::Decl*                 m_functionTryDef;   // a constructor or destructor whose body is a function-try-block (0: none)

    IrFunction*                m_out;
    sema::Symbol*              m_fn;
    int                        m_block;
    int                        m_sretSlot;
    const sema::Type*          m_retReg;        // the integer type a small class result returns in, else 0
    bool                       m_nrvoEnabled;   // named return value optimisation (-O1 and up, as cl /O2)
    CvFromSema*                m_cv;            // -g: where the types and variables are described (0: no -g)
    std::vector<std::string>   m_files;         // the preprocessor's file table as absolute Windows paths (setFiles)
    sema::Symbol*              m_nrvo;          // the local built in the hidden result object of this function, or 0
    std::map<sema::Symbol*, int> m_slots;
    std::vector<LoopTargets>   m_loops;
    std::vector<int>           m_tryStack;      // region ids, -1 inside a handler body
    int                        m_tryCount;
    std::vector<Cleanup>       m_cleanups;      // constructed objects of the open scopes, in construction order
    std::vector<size_t>        m_scopes;        // m_cleanups.size() at each open block scope
    std::vector<int>           m_scopeIds;      // a number for each open block scope (goto: the scopes it leaves)
    int                        m_scopeSerial;
    // -g (docs/design-codeview.md 5.4): the block scope the instructions made now belong to (IrInst::scope), its value
    // when each open block scope was opened (closeScope restores it), and the number of each of the function's Sema
    // block scopes that declares a variable (a lookup only: numbers are given in the order the source is generated)
    int                        m_debugScope;
    std::vector<int>           m_debugScopeSaved;
    std::map<const sema::Scope*, int> m_debugBlockOf;
    int  debugBlock(sema::Symbol* var);                     // the number of the block that declares var (0: the function's)
    void markSource(int slot, sema::Symbol* var, const std::string& name, const sema::Type* shown, int param);
    struct JumpState {                          // the scopes, objects and try regions at a goto or a label
        int                  block;             // goto: the block that leaves the scopes (forward jumps)
        int                  line;
        std::vector<int>     ids;
        std::vector<size_t>  scopes;
        std::vector<Cleanup> cleanups;
        std::vector<int>     tryStack;
    };
    std::map<std::string, JumpState>              m_labelStates;    // labels generated so far
    std::map<std::string, std::vector<JumpState> > m_pendingGotos;  // gotos to labels not generated yet
    JumpState jumpState(int block, int line) const;
    void      gotoExit(const JumpState& from, const JumpState& to, const std::string& label);
    std::vector<Cleanup>       m_temps;         // temporaries of the current full expression
    cxx::Expr*                 m_placed;        // a class prvalue already built in m_placedAt (row G122), or 0
    LValue                     m_placedAt;
    std::vector<Cleanup>       m_flagged;       // every cleanup of the function, for the unwind handlers
    std::vector<int>           m_dtorParts;     // a destructor: its members and bases (indexes into m_flagged)
    int                        m_inPad;         // > 0 while a landing pad is generated: no cleanups are registered
    int                        m_unwindId;      // the function's catch-all region
    int                        m_bodyBlock;
    bool                       m_tableEh;       // setEhModel
    bool                       m_clEh;          // cl's exception model (--eh=cl)
    int                        m_deferRegions;  // table model, > 0: a cleanup registered now gets its flag, its region later (openRegion at the join)
    std::vector<size_t>        m_scopeTry;      // table model: m_tryStack.size() at each open block scope
    struct Pad { int block, entry; bool guarded; };
    std::vector<Pad>           m_pads;   // table model: the landing pad blocks to fill; guarded: the pad tests the object's flag
    std::set<long>             m_emptyRegions;   // cl's model: the regions of flagged objects around try bodies that had none; taken out by finishFunction
};

} // namespace cppparse

#endif
