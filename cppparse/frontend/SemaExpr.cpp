// SemaExpr.cpp - version 6 stage 3: expressions, conversions, overload resolution, statements, bodies.
#include "Sema.hpp"
#include "Literal.hpp"
#include "PathUtil.hpp"
#include "TargetTls.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sstream>

namespace cppparse {
namespace sema {

// the value of an integer literal (decimal, 0x hexadecimal or 0 octal, suffixes ignored), modulo 2^64;
// *overflow is set when it does not fit in 64 bits
uint64 integerLiteralValue(const std::string& text, bool* overflow)
{
    int radix = 10;
    size_t i = 0;
    if (text.size() > 1 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) { radix = 16; i = 2; }
    else if (text.size() > 1 && text[0] == '0') { radix = 8; i = 1; }
    uint64 v = 0;
    for (; i < text.size(); ++i) {
        const char c = text[i];
        const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 99;
        if (d >= radix) break;
        if (overflow && v > (uint64Max - static_cast<uint64>(d)) / static_cast<uint64>(radix)) *overflow = true;
        v = v * static_cast<uint64>(radix) + static_cast<uint64>(d);
    }
    return v;
}

namespace {

std::string numText(int64 v) { std::ostringstream s; s << v; return s.str(); }

bool isNullConstant(const cxx::Expr* e)
{
    return e && e->semaConst && e->semaValue == 0 && e->semaType && e->semaType->isIntegral() && e->semaType->kind != Type::Enum;
}

// an integer operation of a type of the given size and signedness folded on constants of that type, modulo 2^N as
// cl folds it; the caller fits the result to the type. False when it does not fold: a division by zero or of the
// most negative value by -1, a 64-bit shift count outside 0..63 (a 32-bit one is taken modulo 32, as the shl and
// sar that folded it before). count: the right operand of a shift, in its own type
bool foldIntegerOp(const std::string& op, int64 a, int64 b, int size, bool isUnsigned, int64& r)
{
    const bool wide = size > 4;
    const uint64 mask = wide ? uint64Max : 0xFFFFFFFFu;
    const uint64 ua = static_cast<uint64>(a) & mask, ub = static_cast<uint64>(b) & mask;
    // the signed views, sign-extended from the type's width
    const int64 sa = wide ? a : static_cast<int64>(static_cast<int>(static_cast<unsigned int>(ua)));
    const int64 sb = wide ? b : static_cast<int64>(static_cast<int>(static_cast<unsigned int>(ub)));
    const int64 minimum = wide ? int64Min : (-2147483647 - 1);
    uint64 u = 0;
    if (op == "+") u = ua + ub;
    else if (op == "-") u = ua - ub;
    else if (op == "*") u = ua * ub;
    else if (op == "/" || op == "%") {
        if (ub == 0 || (!isUnsigned && sb == -1 && sa == minimum)) return false;
        if (isUnsigned) u = op == "/" ? ua / ub : ua % ub;
        else u = static_cast<uint64>(op == "/" ? sa / sb : sa % sb);
    }
    else if (op == "<<" || op == ">>") {
        int64 n = b;
        if (wide && (n < 0 || n > 63)) return false;
        if (!wide) n &= 31;
        if (op == "<<") u = ua << n;
        else u = isUnsigned ? ua >> n : static_cast<uint64>(sa >> n);
    }
    else if (op == "&") u = ua & ub;
    else if (op == "|") u = ua | ub;
    else if (op == "^") u = ua ^ ub;
    else return false;
    r = static_cast<int64>(u & mask);
    return true;
}

bool isStringInit(const Type* array, const cxx::Initializer& init)
{
    if (!array || array->kind != Type::Array || !array->inner) return false;
    const Type::Kind k = array->inner->kind;
    if (k != Type::Char && k != Type::SChar && k != Type::UChar && k != Type::WChar) return false;
    return (init.kind == cxx::Initializer::Assign || init.kind == cxx::Initializer::Parens) && init.args.size() == 1
        && init.args[0]->kind == cxx::Expr::StringLit;
}

bool aggregateType(const Type* t)
{
    if (!t) return false;
    if (t->kind == Type::Reference) t = t->inner;
    if (t->kind == Type::Array) return true;
    if (t->kind != Type::Class || !t->decl || !t->decl->isDefinition) return false;
    const Symbol* c = t->decl;
    return !c->hasUserCtor && c->bases.empty() && !c->isPolymorphic;
}

bool functionTemplateName(cxx::Expr* e);   // (both below, with functionNameOf)
std::string operandText(cxx::Expr* e, const Type* t);

// the reference member that stays without an object when the aggregate member m, or an object of class cls, gets no
// initialiser: m itself or one inside it; 0 when there is none
const Symbol* uninitialisedReferenceOf(const Symbol* cls, int depth);
const Symbol* uninitialisedReference(const Symbol* m, int depth)
{
    if (!m->type || depth > 32) return 0;
    if (m->type->kind == Type::Reference) return m;
    const Type* e = m->type;
    while (e->kind == Type::Array) e = e->inner;
    return e->kind == Type::Class && e->decl && aggregateType(e) ? uninitialisedReferenceOf(e->decl, depth + 1) : 0;
}
const Symbol* uninitialisedReferenceOf(const Symbol* cls, int depth)
{
    for (size_t i = 0; i < cls->fields.size(); ++i) {
        const Symbol* r = uninitialisedReference(cls->fields[i], depth);
        if (r) return r;
        if (cls->isUnion) break;
    }
    return 0;
}

// how many initializers an element of type t takes when its braces are elided (a reference to an aggregate: one)
long scalarSlots(const Type* t, int depth)
{
    if (t && t->kind == Type::Reference) return 1;
    if (!t || depth > 32 || !aggregateType(t)) return 1;
    if (t->kind == Type::Array) return t->arraySize > 0 ? t->arraySize * scalarSlots(t->inner, depth + 1) : 1;
    long n = 0;
    const std::vector<Symbol*>& f = t->decl->fields;
    for (size_t i = 0; i < f.size(); ++i) { n += scalarSlots(f[i]->type, depth + 1); if (t->decl->isUnion) break; }
    return n > 0 ? n : 1;
}

// 4.4/4, 4.4/5: s converts to d by a qualification conversion, both the pointees (or members) of the pointer types
// converted (int** to const int* const*: s int*, d const int* const): every level keeps the source's qualifiers, and
// a level that adds one has const at every level above it, up to the first
bool qualificationConvertible(TypeTable& types, const Type* s, const Type* d)
{
    bool constAbove = true;
    for (;;) {
        if ((s->isConst && !d->isConst) || (s->isVolatile && !d->isVolatile)) return false;
        if ((s->isConst != d->isConst || s->isVolatile != d->isVolatile) && !constAbove) return false;
        constAbove = constAbove && d->isConst;
        const Type* su = types.unqualified(s);
        const Type* du = types.unqualified(d);
        if (su == du) return true;
        if (su->kind == Type::Pointer && du->kind == Type::Pointer) { s = su->inner; d = du->inner; continue; }
        if (su->kind == Type::MemberPointer && du->kind == Type::MemberPointer && su->memberClass == du->memberClass && su->inner->kind != Type::Function) { s = su->inner; d = du->inner; continue; }
        return false;
    }
}

// 13.3.3.2/3: of two qualification conversions to similar types, the one whose target's cv-qualification signature
// is a proper subset of the other's is better (int** to int* const* beats int** to const int* const*, int M::* to
// const int M::* beats int M::* to const volatile int M::*), and of two reference bindings to one type the less
// qualified one; negative: a better, positive: b better
int compareQualifications(TypeTable& types, const Type* a, const Type* b)
{
    if (!a || !b || a->kind != b->kind) return 0;
    const bool refs = a->kind == Type::Reference;
    if (!refs && a->kind != Type::Pointer && (a->kind != Type::MemberPointer || a->memberClass != b->memberClass)) return 0;
    a = a->inner; b = b->inner;
    bool aMore = false, bMore = false;
    for (;;) {
        aMore = aMore || (a->isConst && !b->isConst) || (a->isVolatile && !b->isVolatile);
        bMore = bMore || (b->isConst && !a->isConst) || (b->isVolatile && !a->isVolatile);
        const Type* au = types.unqualified(a);
        const Type* bu = types.unqualified(b);
        if (au == bu) break;
        if (refs || au->kind != bu->kind || (au->kind != Type::Pointer && (au->kind != Type::MemberPointer || au->memberClass != bu->memberClass))) return 0;
        a = au->inner; b = bu->inner;
    }
    return aMore == bMore ? 0 : aMore ? 1 : -1;
}

} // namespace

bool Sema::isAggregate(const Type* t)
{
    return aggregateType(t);
}

// counted on the syntax alone, so that the size is known where the variable is declared
long Sema::braceCount(const Type* t, const std::vector<cxx::Expr*>& items)
{
    const long slots = aggregateType(t->inner) ? scalarSlots(t->inner, 0) : 1;
    long n = 0;
    for (size_t i = 0; i < items.size(); ++n) {
        if (items[i]->kind == cxx::Expr::InitList || slots == 1) ++i;
        else i += static_cast<size_t>(slots);
    }
    return n;
}

const Type* Sema::completedArray(const Type* t, const cxx::Initializer& init)
{
    if (!t || t->kind != Type::Array || t->arraySize >= 0) return t;
    if (isStringInit(t, init) || (init.kind == cxx::Initializer::Brace && init.args.size() == 1 && literalForCharArray(t, init.args[0])))
        return m_types.array(t->inner, stringLiteralLength(init.args[0]->text) + 1);   // char s[] = "...", char s[] = { "..." }
    if (init.kind != cxx::Initializer::Brace) return t;
    return m_types.array(t->inner, braceCount(t, init.args));
}

// the operand type of sizeof (references already removed) must be complete (C++98 5.3.3; cl C2027, C2070): a class
// only declared, a class whose own member declarations are still being read, void or a function type is an error.
// A defined class that is not laid out yet is laid out here, so that its size is the real one
bool Sema::completeForSizeof(const Type* t, Scope* in, const cxx::Loc& loc)
{
    while (t && t->kind == Type::Array) t = t->inner;
    if (!t) return true;
    if (t->kind == Type::Void) { error(loc, "S113", "sizeof of void"); return false; }
    if (t->kind == Type::Function) { error(loc, "S113", "sizeof of a function type"); return false; }
    classNeeded(t);
    if (t->kind != Type::Class || !t->decl || t->decl->layoutDone || t->decl->isDependentContext) return true;
    Symbol* cls = t->decl;
    bool beingDefined = false;
    for (Scope* s = in; s && !beingDefined; s = s->parent) if (s->kind == Scope::Class && s->owner == cls) beingDefined = true;
    if (!cls->isDefinition || beingDefined) { if (!beingDefined && ambiguousClassUse(cls->type, loc)) return false; error(loc, "S113", "sizeof of incomplete class '" + cls->qualifiedName() + "'"); return false; }
    layoutClass(cls);
    return true;
}

// the initializers from items[pos] on initialise an object of aggregate type t
cxx::Expr* Sema::braceInit(const Type* t, std::vector<cxx::Expr*>& items, size_t& pos, Scope* in, const cxx::Loc& loc, long* count)
{
    cxx::Expr* list = nodeArena().expr(cxx::Expr::InitList, loc);
    const Type* u = m_types.unqualified(m_types.unref(t));
    list->semaType = u;
    long n = 0;
    if (u->kind == Type::Array) {
        for (; pos < items.size() && (u->arraySize < 0 || n < u->arraySize); ++n) list->kids.push_back(braceElement(u->inner, items, pos, in));
    } else if (u->kind == Type::Class && u->decl) {
        const std::vector<Symbol*>& f = u->decl->fields;
        size_t i = 0;
        for (; i < f.size() && pos < items.size(); ++i) {
            list->kids.push_back(braceElement(f[i]->type, items, pos, in));
            if (u->decl->isUnion) break;
        }
        // 8.5.1/8: a reference member the list leaves out, its own or a member aggregate's, is ill-formed
        if (!u->decl->isUnion) for (; i < f.size(); ++i) {
            const Symbol* r = uninitialisedReference(f[i], 0);
            if (r) { error(loc, "S123", "reference member '" + r->qualifiedName() + "' is not initialised (cl C3852)"); break; }
        }
    }
    if (u->kind == Type::Array && u->arraySize >= 0 && n < u->arraySize) {
        const Type* e = u->inner;
        while (e->kind == Type::Array) e = e->inner;
        const Symbol* r = e->kind == Type::Class && e->decl && aggregateType(e) ? uninitialisedReferenceOf(e->decl, 0) : 0;
        if (r) error(loc, "S123", "reference member '" + r->qualifiedName() + "' of element " + numText(n) + " is not initialised (cl C2280)");
    }
    if (count) *count = n;
    return list;
}

// a string literal as the initializer of a char (wchar_t) array element of a brace list: "struct N { char n[6]; } g =
// { "ab" }", also inside its own braces (8.5.2); it must fit with its terminator
bool Sema::literalForCharArray(const Type* u, cxx::Expr* it)
{
    if (!it || it->kind != cxx::Expr::StringLit || !u || u->kind != Type::Array || !u->inner) return false;
    const Type::Kind k = m_types.unqualified(u->inner)->kind;
    return k == Type::Char || k == Type::SChar || k == Type::UChar || k == Type::WChar;
}

cxx::Expr* Sema::braceElement(const Type* t, std::vector<cxx::Expr*>& items, size_t& pos, Scope* in)
{
    cxx::Expr* it = items[pos];
    const Type* u = m_types.unqualified(m_types.unref(t));
    if (t->kind == Type::Reference) {
        // a reference member is initialised as a reference (8.5.3, row G219): one initializer, whatever it refers to; in
        // braces of its own, as cl takes it, one too
        ++pos;
        if (it->kind == cxx::Expr::InitList && it->kids.size() == 1) it = it->kids[0];
        if (it->kind == cxx::Expr::InitList) { error(it->loc, "S105", "a reference of type " + t->text() + " is initialised by one expression, not by a brace list"); return it; }
        if (it->kind == cxx::Expr::Error) return it;
        if (!it->semaType) expr(it, in);
        if (u->kind == Type::Dependent || u->kind == Type::Error) return it;
        Conversion c = convert(it, t, in);
        const Type* vt = valueType(it);
        if (c.rank == Conversion::None && ((vt->kind != Type::Error && vt->kind != Type::Dependent) || functionTemplateName(it))) error(it->loc, "S105", "cannot initialise a reference member of type " + t->text() + " from " + operandText(it, vt));
        return converted(it, c, in);
    }
    if (it->kind == cxx::Expr::InitList) {
        ++pos;
        if (isAggregate(u) && !(it->kids.size() == 1 && literalForCharArray(u, it->kids[0]))) {
            size_t p = 0;
            cxx::Expr* list = braceInit(u, it->kids, p, in, it->loc, 0);
            if (p < it->kids.size()) error(it->loc, "S105", "too many initialisers for " + u->text());
            return list;
        }
        if (it->kids.size() != 1) { error(it->loc, "S105", "a braced initialiser of " + u->text() + " needs exactly one element"); return it; }
        it = it->kids[0];
    } else {
        if (it->kind != cxx::Expr::Error && !it->semaType) expr(it, in);
        if (isAggregate(u) && it->kind != cxx::Expr::Error && m_types.unqualified(valueType(it)) != u && !literalForCharArray(u, it)) {
            // braces elided: the element takes as many initializers as it needs
            size_t before = pos;
            cxx::Expr* list = braceInit(u, items, pos, in, it->loc, 0);
            if (pos == before) { error(it->loc, "S105", "cannot initialise an element of type " + u->text()); ++pos; }
            return list;
        }
        ++pos;
    }
    if (it->kind == cxx::Expr::Error) return it;
    if (!it->semaType) expr(it, in);
    if (literalForCharArray(u, it)) {
        const Type* lt = m_types.unref(it->semaType);
        if (lt && lt->kind == Type::Array && m_types.sizeOf(lt->inner) != m_types.sizeOf(u->inner)) error(it->loc, "S105", "cannot initialise an element of type " + u->text() + " from " + lt->text());
        else if (u->arraySize >= 0 && stringLiteralLength(it->text) + 1 > u->arraySize) error(it->loc, "S105", "string literal too long for an element of type " + u->text());
        return it;
    }
    if (u->kind == Type::Dependent || u->kind == Type::Error) return it;
    Conversion c = convert(it, u, in);
    const Type* vt = valueType(it);
    if (c.rank == Conversion::None && vt->kind != Type::Error && vt->kind != Type::Dependent) error(it->loc, "S105", "cannot initialise an element of type " + u->text() + " from " + vt->text());
    return converted(it, c, in);
}

// "T x = { ... }": the declarator's arguments become the fully braced elements of x
void Sema::braceDeclInit(Symbol* var, cxx::Initializer& init, Scope* in)
{
    const Type* t = m_types.unref(var->type);
    if (t->isDependent() || t->kind == Type::Error) {
        for (size_t a = 0; a < init.args.size(); ++a) if (init.args[a]->kind != cxx::Expr::Error && init.args[a]->kind != cxx::Expr::InitList) expr(init.args[a], in);
        return;
    }
    if (!isAggregate(t)) {
        if (init.args.size() != 1 || init.args[0]->kind == cxx::Expr::InitList) { if (!init.args.empty()) error(var->loc, "S105", "brace initialiser for '" + var->name + "' of non-aggregate type " + t->text()); return; }
        size_t pos = 0;
        init.args[0] = braceElement(t, init.args, pos, in);
        var->init = init.args[0];
        return;
    }
    if (init.args.size() == 1 && literalForCharArray(t, init.args[0])) {
        // "char s[4] = { "ab" };": the literal in braces initialises the array as the unbraced form does (8.5.2/1)
        if (!init.args[0]->semaType) expr(init.args[0], in);
        if (t->arraySize >= 0 && stringLiteralLength(init.args[0]->text) + 1 > t->arraySize) error(var->loc, "S105", "string literal too long for '" + var->name + "'");
        init.kind = cxx::Initializer::Assign;
        var->init = init.args[0];
        if (t->arraySize < 0) var->type = m_types.array(t->inner, stringLiteralLength(init.args[0]->text) + 1);
        return;
    }
    size_t pos = 0;
    long n = 0;
    cxx::Expr* list = braceInit(t, init.args, pos, in, var->loc, &n);
    if (pos < init.args.size()) error(var->loc, "S105", "too many initialisers for '" + var->name + "'");
    init.args = list->kids;
    var->init = init.args.empty() ? 0 : init.args[0];
    if (t->kind == Type::Array && t->arraySize < 0) var->type = m_types.array(t->inner, n);
}

const Type* Sema::valueType(cxx::Expr* e)
{
    if (!e || !e->semaType) return m_types.error();
    const Type* t = e->semaType;
    if (t->kind == Type::Reference) t = t->inner;
    if (t->kind == Type::Array || t->kind == Type::Function) return m_types.decay(t);
    if (t->kind == Type::Class) return t;
    return m_types.unqualified(t);
}

// e = l op r on two integer constants, folded in the result type rt: the operands converted to it first (5/9), a
// shift's count promoted in its own type (5.8/1); see foldIntegerOp
void Sema::foldBinary(cxx::Expr* e, const std::string& op, const Type* l, const Type* r, const Type* rt)
{
    const bool shift = op == "<<" || op == ">>";
    const int64 a = constantIn(e->kids[0]->semaValue, l, rt);
    const int64 b = constantIn(e->kids[1]->semaValue, r, shift ? m_types.promoted(r) : rt);
    int64 v = 0;
    e->semaConst = foldIntegerOp(op, a, b, m_types.sizeOf(rt), rt->isUnsigned(), v);
    e->semaValue = e->semaConst ? fitConstant(v, rt) : 0;
}

bool Sema::constantValue(cxx::Expr* e, int64& out)
{
    if (!e) return false;
    if (!e->semaType) expr(e, m_prog.global);
    if (e->semaConst) { out = e->semaValue; return true; }
    return false;
}

// see Sema.hpp: the representation of a folded integer constant of type t
int64 foldedConstant(const TypeTable& types, int64 v, const Type* t)
{
    if (isSyntheticValue(v)) return v;   // (a value made up by partial ordering, row G32)
    t = types.unref(t);
    if (!t || !t->isIntegral()) return v;
    if (t->kind == Type::Bool) return v != 0;
    const bool isUnsigned = t->isUnsigned() || t->kind == Type::WChar;
    switch (types.sizeOf(t)) {
    case 1: return isUnsigned ? static_cast<int64>(static_cast<unsigned char>(v)) : static_cast<int64>(static_cast<signed char>(v));
    case 2: return isUnsigned ? static_cast<int64>(static_cast<unsigned short>(v)) : static_cast<int64>(static_cast<short>(v));
    case 4: return static_cast<int64>(static_cast<int>(static_cast<unsigned int>(static_cast<uint64>(v) & 0xFFFFFFFFu)));
    default: return v;
    }
}

// the constant v of type from as a value of type to (4.7): an unsigned type of 4 bytes widens with zeros
int64 convertedConstant(const TypeTable& types, int64 v, const Type* from, const Type* to)
{
    if (isSyntheticValue(v)) return v;
    from = types.unref(from);
    if (from && from->isIntegral() && (from->isUnsigned() || from->kind == Type::WChar) && types.sizeOf(from) == 4)
        v = static_cast<int64>(static_cast<uint64>(v) & 0xFFFFFFFFu);
    return foldedConstant(types, v, to);
}

namespace { int compareConversions(TypeTable& types, const Conversion& a, const Conversion& b); }

Conversion Sema::convertType(const Type* from, bool lvalue, bool nullConstant, const Type* to, Scope* in, bool allowUser)
{
    Conversion c;
    c.target = to;
    if (!from || !to) return c;
    if (from->kind == Type::Error || to->kind == Type::Error || from->kind == Type::Dependent || to->kind == Type::Dependent) { c.rank = Conversion::Exact; return c; }
    if (to->kind == Type::Reference) {
        const Type* ref = to->inner;
        const Type* src = from->kind == Type::Reference ? from->inner : from;
        bool srcLvalue = lvalue || from->kind == Type::Reference;
        const Type* ru = m_types.unqualified(ref);
        const Type* su = m_types.unqualified(src);
        bool cvOk = (!src->isConst || ref->isConst) && (!src->isVolatile || ref->isVolatile);
        // the cv-qualifiers of an array are those of its elements (8.3.4): double[4] binds to const double (&)[4]
        bool sameArray = false;
        if (su->kind == Type::Array && ru->kind == Type::Array) {
            const Type* se = su; const Type* re = ru;
            while (se->kind == Type::Array && re->kind == Type::Array && se->arraySize == re->arraySize) { se = se->inner; re = re->inner; }
            if (se->kind != Type::Array && re->kind != Type::Array && m_types.unqualified(se) == m_types.unqualified(re)) {
                sameArray = true;
                cvOk = cvOk && (!se->isConst || re->isConst) && (!se->isVolatile || re->isVolatile);
            }
        }
        if (ru == su || sameArray || (su->kind == Type::Array && ru->kind == Type::Array && su->inner == ru->inner)) {
            if (srcLvalue && cvOk) { c.rank = Conversion::Exact; c.qualification = ru != su || src->isConst != ref->isConst; return c; }
            // const T& binds a temporary; never one of an object of the type with qualifiers the reference lacks
            // (8.5.3/5: a volatile lvalue is no candidate for a const T&; row G120, which row G218's ranking of two
            // reference bindings turned from S106 into the wrong function)
            if (ref->isConst && !ref->isVolatile && (cvOk || (!srcLvalue && su->kind != Type::Class))) { c.rank = Conversion::Exact; return c; }
            return c;
        }
        if (ru->kind == Type::Class && su->kind == Type::Class && su->decl && ru->decl && derivesFrom(su->decl, ru->decl, 0) && baseSubobjects(su->decl, ru->decl) <= 1) {
            if (srcLvalue && cvOk) { c.rank = Conversion::Standard; c.derivedToBase = true; return c; }
            if (ref->isConst && cvOk) { c.rank = Conversion::Standard; c.derivedToBase = true; return c; }
            return c;
        }
        if (allowUser && su->kind == Type::Class && su->decl && su->decl->members && !src->isVolatile) {
            // (a volatile object: no conversion function binds it, a member function keeps no volatile, row G42)
            // 8.5.3/5, 13.3.1.6: a class object binds directly to the lvalue a conversion function's reference result
            // names when its type is reference-compatible with the referenced type (the same, or a class derived from
            // it, with no more cv-qualifiers); a template deduces from the whole reference ("const int& r = g;" with
            // "operator U&()" is U = const int). Row G83: "int& r = d;" with "operator int&()" was refused, and
            // a const reference bound a temporary copy of the result
            const bool objConst = src->isConst;
            std::vector<Symbol*> cands;
            conversionFunctions(su->decl, std::vector<const Type*>(), cands, 0);
            if (!m_noConversionTemplates) conversionTemplates(su->decl, to, std::vector<std::string>(), cands, 0);
            std::vector<Conversion> convs(cands.size());
            bool any = false;
            for (size_t i = 0; i < cands.size(); ++i) {
                Symbol* f = cands[i];
                if (objConst && !f->type->constMethod) continue;
                const Type* r = f->type->inner;
                if (!r || r->kind != Type::Reference || !r->inner) continue;
                const Type* t2 = r->inner;
                const Type* t2u = m_types.unqualified(t2);
                bool same = t2u == ru;
                if (!same && t2u->kind == Type::Array && ru->kind == Type::Array) {
                    // an array's cv-qualifiers are its elements' (8.3.4): "const A3& c = ar;" through "operator A3&()"
                    const Type* te = t2u; const Type* re = ref;
                    while (te->kind == Type::Array && m_types.unqualified(re)->kind == Type::Array && te->arraySize == m_types.unqualified(re)->arraySize) { te = te->inner; re = m_types.unqualified(re)->inner; }
                    if (te->kind != Type::Array && m_types.unqualified(te) == m_types.unqualified(re)) { same = true; t2 = te; }
                }
                const bool base = !same && ru->kind == Type::Class && t2u->kind == Type::Class && ru->decl && t2u->decl && derivesFrom(t2u->decl, ru->decl, 0) && baseSubobjects(t2u->decl, ru->decl) <= 1;
                if (!same && !base) continue;
                const Type* rq = ref;
                if (t2 != r->inner) { rq = m_types.unqualified(ref); while (rq->kind == Type::Array) rq = rq->inner; }   // (the elements of an array)
                if ((t2->isConst && !rq->isConst) || (t2->isVolatile && !rq->isVolatile)) continue;
                convs[i].rank = same ? Conversion::Exact : Conversion::Standard;
                convs[i].derivedToBase = base;
                convs[i].qualification = t2->isConst != rq->isConst || t2->isVolatile != rq->isVolatile;
                convs[i].target = to;
                any = true;
            }
            if (any) {
                bool tied = false;
                const int k = chooseConversionFunction(cands, convs, objConst, tied);
                // (the binding to a base kept for 13.3.3.2/4: f(const B&) beats f(const A&) through "operator D&()")
                if (k >= 0) { c.rank = Conversion::UserDefined; c.userFunction = cands[k]; c.second = convs[k].rank; c.derivedToBase = convs[k].derivedToBase; c.tied = tied; return c; }
            }
        }
        if (ref->isConst && !ref->isVolatile) {
            // a temporary of the referenced type made by a conversion: copy-initialised as an unqualified T1, so that a
            // template deduces from it ("const int& r = v;" with "operator U()" is U = int; 13.3.1.6, 8.5.3/5)
            Conversion inner = convertType(src, srcLvalue, nullConstant, ru, in, allowUser);
            if (inner.rank != Conversion::None) { inner.target = to; if (inner.rank < Conversion::Standard) inner.rank = Conversion::Standard; return inner; }
        }
        return c;
    }
    const Type* src = from->kind == Type::Reference ? from->inner : from;
    if (src->kind == Type::Array || src->kind == Type::Function) src = m_types.decay(src);
    // a const class object: its conversion functions are candidates only when they are const ones, and of a
    // non-const object a non-const one binds the implied object argument better (13.3.1.5, 13.3.1/4, 13.3.3.2/3;
    // row G67: the non-const one was taken for a const object)
    const bool srcConst = src->kind == Type::Class && src->isConst;
    src = m_types.unqualified(src);
    const Type* dst = m_types.unqualified(to);
    if (src == dst) { c.rank = Conversion::Exact; return c; }
    if (dst->kind == Type::Class) {
        if (src->kind == Type::Class && src->decl && dst->decl && derivesFrom(src->decl, dst->decl, 0) && baseSubobjects(src->decl, dst->decl) <= 1) { c.rank = Conversion::Standard; c.derivedToBase = true; return c; }
        if (!allowUser || !dst->decl || !dst->decl->members) return c;
        // converting constructor: of those the operand converts to the parameter of, the one it converts to best
        // (13.3.1.4, 13.3.3; row G182: the first declared was taken, S(int) before S(double) for a float); of two
        // equally good ones the first declared stays
        std::vector<Symbol*> ctors;
        lookupMember(dst->decl, dst->decl->ctorName(), ctors);
        Conversion bestInner;
        for (size_t i = 0; i < ctors.size(); ++i) {
            Symbol* f = ctors[i];
            if (f->kind != Symbol::Function || !f->isConstructor || f->isExplicit || f->params.empty() || f->requiredParams > 1) continue;
            const Type* p0 = f->params[0]->type;
            if (f->isImplicit) continue;
            Conversion inner = convertType(from, lvalue, nullConstant, p0, in, false);
            if (inner.rank == Conversion::None) continue;
            if (c.userFunction) {
                int k = compareConversions(m_types, inner, bestInner);
                if (k == 0) k = compareBaseConversions(inner, bestInner);
                if (k >= 0) continue;
            }
            c.rank = Conversion::UserDefined; c.userFunction = f; bestInner = inner;
        }
        if (src->kind == Type::Class && src->decl && src->decl->members) {
            const Conversion ctorConv = c;
            c = Conversion(); c.target = to;
            bool settled = false;
            // a conversion function of the source class (or of a base) to the target class, or to a class
            // derived from it (its result is then converted to the base)
            // (those of the class and of its bases not hidden, row G58: one to the class itself before one to a
            // derived class)
            std::vector<Symbol*> cands;
            conversionFunctions(src->decl, std::vector<const Type*>(), cands, 0);
            if (!m_noConversionTemplates) conversionTemplates(src->decl, to, std::vector<std::string>(), cands, 0);
            int chosenPass = -1;
            for (int pass = 0; pass < 2 && !settled; ++pass) {
                for (size_t i = 0; i < cands.size(); ++i) {
                    Symbol* f = cands[i];
                    if (srcConst && !f->type->constMethod) continue;
                    const Type* rt = m_types.unqualified(m_types.unref(f->type->inner));
                    if (pass == 0 ? rt == dst : (rt->kind == Type::Class && rt->decl && rt != dst && derivesFrom(rt->decl, dst->decl, 0))) {
                        // one that binds the object better: a non-const one for a non-const object, of two declared
                        // in one class (across classes cl does not compare the binding of the object), both
                        // templates or neither; else of two whose results are equally good a non-template before a
                        // template's specialisation (row G100: cl's order)
                        if (c.userFunction) {
                            const bool curSpec = c.userFunction->instantiatedFrom && c.userFunction->instantiatedFrom->kind == Symbol::FunctionTemplate;
                            const bool fSpec = f->instantiatedFrom && f->instantiatedFrom->kind == Symbol::FunctionTemplate;
                            const bool objectRule = !srcConst && c.userFunction->type->constMethod != f->type->constMethod && c.userFunction->ownerClass == f->ownerClass;
                            bool take;
                            if (curSpec == fSpec) take = objectRule ? !f->type->constMethod : (chosenPass == pass && conversionTieBreak(c.userFunction, f) > 0);
                            // a non-template and a specialisation (cl): the non-template that binds the object
                            // better wins; otherwise of the same pass the non-template (row G100)
                            else if (objectRule && !(fSpec ? c.userFunction : f)->type->constMethod) take = !fSpec;
                            else take = chosenPass == pass && conversionTieBreak(c.userFunction, f) > 0;
                            if (!take) continue;
                        }
                        c.rank = Conversion::UserDefined; c.userFunction = f; c.second = rt == dst ? Conversion::Exact : Conversion::Standard; c.secondToBase = rt != dst;
                        chosenPass = pass;
                    }
                }
                // (the object's binding before the result, 13.3.3/1: of a non-const object a non-const function to
                // a derived class beats a const one of the same class to the class itself; row G91: the first pass
                // ended the search)
                if (c.userFunction && (pass == 1 || srcConst || !c.userFunction->type->constMethod)) settled = true;
            }
            // 13.3.1.4: the converting constructors of the target class and the conversion functions of the
            // operand's class are candidates of one overload resolution; the operand is compared against the
            // constructor's first parameter and the function's implied object parameter (row G194: the constructor
            // was taken whenever one converted). Then the conversion from the function's result (13.3.3/1), then a
            // non-template before a specialisation; neither better: ambiguous, no conversion (cl C2440, C2664)
            // (a cast is a direct-initialisation, 13.3.1.3: the constructors alone, the operand's conversion function
            // reaching them only through the copy constructor; row G194's review)
            if (!c.userFunction || (m_directInit && ctorConv.userFunction)) return ctorConv;
            if (!ctorConv.userFunction) return c;
            Symbol* fn = c.userFunction;
            const Type* objType = fn->ownerClass ? m_types.classType(fn->ownerClass) : src;
            const Conversion objConv = convertType(from, true, false, m_types.reference(m_types.qualified(objType, fn->type->constMethod, false)), in, false);
            const Type* p0 = ctorConv.userFunction->params[0]->type;
            const Conversion argConv = convertType(from, lvalue, nullConstant, p0, in, false);
            int k = compareConversions(m_types, objConv, argConv);
            if (k == 0) k = compareBaseConversions(objConv, argConv);
            if (k == 0 && c.second != Conversion::Exact) k = 1;   // the function's result converted to a base: the constructor's is the class itself
            if (k == 0) {
                const bool fSpec = fn->instantiatedFrom && fn->instantiatedFrom->kind == Symbol::FunctionTemplate;
                const bool cSpec = ctorConv.userFunction->instantiatedFrom && ctorConv.userFunction->instantiatedFrom->kind == Symbol::FunctionTemplate;
                if (fSpec != cSpec) k = fSpec ? 1 : -1;
            }
            if (k < 0) return c;
            if (k > 0) return ctorConv;
            Conversion none; none.target = to;
            return none;
        }
        return c;
    }
    if (src->kind == Type::Class) {
        if (!allowUser || !src->decl || !src->decl->members) return c;
        // conversion operator to the target (or to something that converts to it): the one whose result converts
        // best (13.3.3/1: operator double() over operator int() for a double target)
        // The candidates are the conversion functions of the class and of its bases that are not hidden (13.3.1.5,
        // 12.3.2/5: one hides a base's to the same type only; row G58: B::operator double beside D::operator int
        // was no candidate for a double target), the class's own first
        // and the specialisations of its conversion function templates deduced for the target (14.8.2.3, row G100)
        // and the specialisations of its conversion function templates deduced for the target (14.8.2.3, row G100);
        // chooseConversionFunction orders them
        std::vector<Symbol*> cands;
        conversionFunctions(src->decl, std::vector<const Type*>(), cands, 0);
        if (!m_noConversionTemplates) conversionTemplates(src->decl, to, std::vector<std::string>(), cands, 0);
        std::vector<Conversion> convs(cands.size());
        for (size_t i = 0; i < cands.size(); ++i) {
            Symbol* f = cands[i];
            if (srcConst && !f->type->constMethod) continue;
            convs[i] = convertType(f->type->inner, f->type->inner->kind == Type::Reference, false, to, in, false);
        }
        bool tied = false;
        const int k = chooseConversionFunction(cands, convs, srcConst, tied);
        if (k >= 0) { c.rank = Conversion::UserDefined; c.userFunction = cands[k]; c.second = convs[k].rank; c.pointerToBool = convs[k].pointerToBool; c.secondToBase = convs[k].derivedToBase; c.secondQualification = convs[k].qualification; c.secondToVoid = convs[k].pointerToVoid; c.tied = tied; }
        return c;
    }
    if (dst->kind == Type::Bool) {
        if (src->isArithmetic() || src->isPointer() || src->kind == Type::MemberPointer) { c.rank = Conversion::Standard; c.pointerToBool = !src->isArithmetic(); return c; }
        return c;
    }
    if (dst->isArithmetic()) {
        if (src->kind == Type::Enum) { c.rank = dst->kind == Type::Int ? Conversion::Promotion : Conversion::Standard; return c; }
        if (!src->isArithmetic()) return c;
        if (m_types.promoted(src) == dst && src != dst) { c.rank = Conversion::Promotion; return c; }
        c.rank = Conversion::Standard;
        return c;
    }
    if (dst->kind == Type::Enum) return c;
    if (dst->kind == Type::Pointer) {
        if (src->kind == Type::NullPtr || nullConstant) { c.rank = Conversion::Standard; return c; }
        if (src->kind != Type::Pointer) return c;
        const Type* sp = src->inner; const Type* dp = dst->inner;
        bool cvOk = (!sp->isConst || dp->isConst) && (!sp->isVolatile || dp->isVolatile);
        if (!cvOk) return c;
        const Type* spu = m_types.unqualified(sp); const Type* dpu = m_types.unqualified(dp);
        if (spu == dpu) { c.rank = Conversion::Exact; c.qualification = sp != dp; return c; }
        if (dpu->kind == Type::Void) { c.rank = Conversion::Standard; c.pointerToVoid = true; return c; }
        if (spu->kind == Type::Class && dpu->kind == Type::Class && spu->decl && dpu->decl && derivesFrom(spu->decl, dpu->decl, 0) && baseSubobjects(spu->decl, dpu->decl) <= 1) { c.rank = Conversion::Standard; c.derivedToBase = true; return c; }
        if (qualificationConvertible(m_types, sp, dp)) { c.rank = Conversion::Exact; c.qualification = true; return c; }
        return c;
    }
    if (dst->kind == Type::MemberPointer) {
        if (src->kind == Type::NullPtr || nullConstant) { c.rank = Conversion::Standard; return c; }
        if (src->kind != Type::MemberPointer || !src->inner || !dst->inner) return c;
        // the same member type (a data member's with qualifiers added) of the same class, or of a class derived
        // from it (4.11)
        const Type* si = src->inner;
        const Type* di = dst->inner;
        const bool sameMember = si == di || (si->kind != Type::Function && di->kind != Type::Function && qualificationConvertible(m_types, si, di));
        if (!sameMember) return c;
        Symbol* sc = src->memberClass && src->memberClass->kind == Type::Class ? src->memberClass->decl : 0;
        Symbol* dc = dst->memberClass && dst->memberClass->kind == Type::Class ? dst->memberClass->decl : 0;
        if (sc == dc) { c.rank = Conversion::Exact; c.qualification = si != di; return c; }
        if (sc && dc && derivesFrom(dc, sc, 0)) { c.rank = Conversion::Standard; return c; }
        return c;
    }
    return c;
}

// the conversion functions of cls and of its bases that no conversion function to the same type in a class between
// hides (12.3.2/5, 10.2), cls's own first, each once; one a using-declaration brings is cls's (row G58)
void Sema::conversionFunctions(Symbol* cls, std::vector<const Type*> hidden, std::vector<Symbol*>& out, int depth)
{
    if (!cls || !cls->members || depth > 64) return;
    std::vector<const Type*> own;
    // the class's own declare the types first: one a using-declaration brings is hidden by the class's own to the
    // same type, declared before or after it (7.3.3/12; row G58's review: "using B::operator int; operator int();")
    std::vector<const Type*> declared;
    for (size_t i = 0; i < cls->members->order.size(); ++i) {
        Symbol* f = cls->members->order[i];
        if (f->kind == Symbol::Function && f->isConversion && f->type && f->type->inner && f->ownerClass == cls) declared.push_back(f->type->inner);
    }
    for (size_t i = 0; i < cls->members->order.size(); ++i) {
        Symbol* f = cls->members->order[i];
        if (f->kind != Symbol::Function || !f->isConversion || !f->type || !f->type->inner) continue;
        bool hiddenHere = false;
        for (size_t k = 0; k < hidden.size() && !hiddenHere; ++k) hiddenHere = hidden[k] == f->type->inner;
        for (size_t k = 0; k < declared.size() && !hiddenHere && f->ownerClass != cls; ++k) hiddenHere = declared[k] == f->type->inner;
        own.push_back(f->type->inner);
        if (hiddenHere) continue;
        bool seen = false;
        for (size_t k = 0; k < out.size() && !seen; ++k) seen = out[k] == f;
        if (!seen) out.push_back(f);
    }
    hidden.insert(hidden.end(), own.begin(), own.end());
    for (size_t b = 0; b < cls->bases.size(); ++b) conversionFunctions(cls->bases[b].cls, hidden, out, depth + 1);
}

namespace {

// the declarator of a function template's declaration (0 when it has none)
const cxx::Declarator* templateFunctionDeclarator(const Symbol* tmpl)
{
    const cxx::Decl* d = tmpl ? tmpl->declAst : 0;
    if (!d) return 0;
    const cxx::Declarator* dcl = d->kind == cxx::Decl::Function ? d->declarator : (d->declarators.empty() ? 0 : d->declarators[0].decl);
    return dcl && dcl->isFunction() ? dcl : 0;
}

// a conversion function template's conversion-type-id (0 for any other template)
const cxx::TypeId* conversionTypeId(const Symbol* tmpl)
{
    const cxx::Declarator* dcl = tmpl && tmpl->isConversion ? templateFunctionDeclarator(tmpl) : 0;
    return dcl && !dcl->name.parts.empty() ? dcl->name.parts.back().convType : 0;
}

// whether a conversion-type-id is a reference ("U&", "const U&")
bool conversionTypeIsReference(const cxx::TypeId* ct)
{
    if (!ct || !ct->decl) return false;
    for (size_t i = ct->decl->parts.size(); i > 0; --i) {
        if (ct->decl->parts[i - 1].kind == cxx::DeclaratorPart::Paren) continue;
        return ct->decl->parts[i - 1].kind == cxx::DeclaratorPart::Reference;
    }
    return false;
}

// the cv-qualifiers of the type a reference conversion-type-id refers to (1 const, 2 volatile), -1 for another
int referredCv(const cxx::TypeId* ct)
{
    if (!conversionTypeIsReference(ct)) return -1;
    size_t top = ct->decl->parts.size();
    while (top > 0 && (ct->decl->parts[top - 1].kind == cxx::DeclaratorPart::Reference || ct->decl->parts[top - 1].kind == cxx::DeclaratorPart::Paren)) --top;
    if (top == 0) return (ct->spec.isConst ? 1 : 0) | (ct->spec.isVolatile ? 2 : 0);
    const cxx::DeclaratorPart& p = ct->decl->parts[top - 1];
    if (p.kind == cxx::DeclaratorPart::Pointer || p.kind == cxx::DeclaratorPart::MemberPointer) return (p.isConst ? 1 : 0) | (p.isVolatile ? 2 : 0);
    return 0;
}

// the conversion-type-id with the template's parameters named by their place ("$0*" for "operator U*()"): two
// templates that convert to the same type have the same shape (12.3.2/5: one in a derived class hides the base's)
std::string conversionShape(const Symbol* tmpl)
{
    const cxx::TypeId* ct = conversionTypeId(tmpl);
    if (!ct) return "";
    const std::string text = ct->text();
    std::string out;
    for (size_t i = 0; i < text.size();) {
        const char ch = text[i];
        if (std::isalpha(static_cast<unsigned char>(ch)) || ch == '_' || ch == '$') {
            size_t j = i;
            while (j < text.size() && (std::isalnum(static_cast<unsigned char>(text[j])) || text[j] == '_' || text[j] == '$')) ++j;
            const std::string id = text.substr(i, j - i);
            std::string word = id;
            for (size_t k = 0; k < tmpl->templateParams.size(); ++k) if (tmpl->templateParams[k]->name == id) word = "$" + numText(static_cast<long>(k));
            out += word;
            i = j;
        } else { out += ch; ++i; }
    }
    return out;
}

} // namespace

// the conversion function templates of cls and of its bases that a template of the same conversion type in a class
// between does not hide (12.3.2/5; a non-template hides none), each deduced for target (conversionSpecialisation),
// cls's own first. Not for a switch's condition or a built-in operator's operand: cl takes no template there (C2450,
// C2676; row G100)
void Sema::conversionTemplates(Symbol* cls, const Type* target, std::vector<std::string> hidden, std::vector<Symbol*>& out, int depth)
{
    if (!cls || !cls->members || !target || depth > 64) return;
    std::vector<std::string> own;
    for (size_t i = 0; i < cls->members->order.size(); ++i) {
        Symbol* t = cls->members->order[i];
        if (t->kind != Symbol::FunctionTemplate || !t->isConversion || t->ownerClass != cls) continue;
        const std::string shape = conversionShape(t);
        bool hiddenHere = false;
        for (size_t k = 0; k < hidden.size() && !hiddenHere; ++k) hiddenHere = hidden[k] == shape;
        own.push_back(shape);
        if (hiddenHere) continue;
        Symbol* fn = conversionSpecialisation(t, target);
        if (!fn) continue;
        bool seen = false;
        for (size_t k = 0; k < out.size() && !seen; ++k) seen = out[k] == fn;
        if (!seen) out.push_back(fn);
    }
    hidden.insert(hidden.end(), own.begin(), own.end());
    for (size_t b = 0; b < cls->bases.size(); ++b) conversionTemplates(cls->bases[b].cls, target, hidden, out, depth + 1);
}

// the specialisation of the conversion function template tmpl that converts to target (14.8.2.3, with CWG 322 as cl
// takes it): P is the conversion-type-id without its reference, A the target without its top-level cv-qualifiers and
// then without its reference (a const int& target deduces U = const int from "operator U&()"). The specialisation's
// result must then be A, or, A being a reference, A with fewer cv-qualifiers, or a pointer that a qualification
// conversion makes A (14.8.2.3/4: "operator U*()" is no candidate for an int, "operator const U&()" none for an
// int&). 0 when deduction or substitution fails
Symbol* Sema::conversionSpecialisation(Symbol* tmpl, const Type* target)
{
    const cxx::TypeId* ct = conversionTypeId(tmpl);
    if (!ct || !target) return 0;
    const bool refA = target->kind == Type::Reference;
    const Type* a = refA ? target->inner : m_types.unqualified(target);
    if (!a || a->kind == Type::Error || a->kind == Type::Dependent || a->kind == Type::Void) return 0;
    // the referred type's cv-qualifiers count only against a reference P: "static_cast<const int&>(v)" through
    // "operator U()" is operator<int> (14.8.2.3/2-3, cl)
    if (refA && !conversionTypeIsReference(ct)) a = m_types.unqualified(a);
    cxx::Param p; p.spec = ct->spec; p.decl = ct->decl;
    Scope* tscope = tmpl->templateParams.empty() ? 0 : tmpl->templateParams[0]->scope;
    std::map<std::string, const Type*> bind; std::map<std::string, int64> ints;
    const std::set<std::string> savedFixed = m_fixedTemplateParams;
    const bool savedArg = m_argDeduce, savedStrict = m_strictDeduce;
    m_fixedTemplateParams.clear();
    m_argDeduce = true;      // A as it is: its cv-qualifiers were dealt with here
    m_strictDeduce = false;
    const size_t diagMark = m_diags.size();
    const std::set<std::string> savedUnknown = m_reportedUnknown;
    const bool ok = deduce(&p, a, tscope, bind, ints);
    m_fixedTemplateParams = savedFixed; m_argDeduce = savedArg; m_strictDeduce = savedStrict;
    if (m_diags.size() > diagMark) { m_diags.resize(diagMark); m_reportedUnknown = savedUnknown; }
    if (!ok || bind.size() + ints.size() < tmpl->templateParams.size()) return 0;
    Symbol* fn = instantiateBoundFunctionTemplate(tmpl, bind, ints);
    if (!fn || !fn->type || fn->type->kind != Type::Function || !fn->type->inner) return 0;
    // a specialisation of a member template has the template's access (11/4; row G100: a private conversion function
    // template was callable from anywhere)
    if (tmpl->ownerClass) fn->access = tmpl->access;
    const Type* r = fn->type->inner;
    const Type* da = r->kind == Type::Reference ? r->inner : r;
    if (!refA) { if (da->kind == Type::Array || da->kind == Type::Function) da = m_types.decay(da); da = m_types.unqualified(da); }
    if (da == a) return fn;
    if (refA && m_types.unqualified(da) == m_types.unqualified(a) && (!da->isConst || a->isConst) && (!da->isVolatile || a->isVolatile)) return fn;
    const Type* du = m_types.unqualified(da);
    const Type* au = m_types.unqualified(a);
    if (du->kind == Type::Pointer && au->kind == Type::Pointer && du->inner && au->inner && qualificationConvertible(m_types, du->inner, au->inner)) return fn;
    if (du->kind == Type::MemberPointer && au->kind == Type::MemberPointer && du->memberClass == au->memberClass && du->inner && au->inner &&
        du->inner->kind != Type::Function && qualificationConvertible(m_types, du->inner, au->inner)) return fn;
    return 0;
}

// the conversion function convertType takes of cands, whose results convert to the target by convs (rank None: not
// a candidate), as cl chooses (13.3.3/1; row G100): the implied object argument first, of two declared in one class
// that are both templates or neither (a non-const one for a non-const object; across a base and a derived class cl
// decides by the results, row G67's review); of a non-template and a specialisation, the non-template when it binds the
// object better; then the better result (an exact one, one that is no conversion to a base, one without a
// qualification); then conversionTieBreak. tied: neither of the best two is better (row G88 does not diagnose it).
// -1 when there is none
int Sema::chooseConversionFunction(const std::vector<Symbol*>& cands, const std::vector<Conversion>& convs, bool srcConst, bool& tied)
{
    int chosen = -1;
    tied = false;
    for (size_t i = 0; i < cands.size() && i < convs.size(); ++i) {
        Symbol* f = cands[i];
        const Conversion& inner = convs[i];
        if (inner.rank == Conversion::None) continue;
        if (chosen < 0) { chosen = static_cast<int>(i); tied = false; continue; }
        Symbol* cur = cands[static_cast<size_t>(chosen)];
        const Conversion& best = convs[static_cast<size_t>(chosen)];
        const bool curSpec = cur->instantiatedFrom && cur->instantiatedFrom->kind == Symbol::FunctionTemplate;
        const bool fSpec = f->instantiatedFrom && f->instantiatedFrom->kind == Symbol::FunctionTemplate;
        if (!srcConst && cur->type->constMethod != f->type->constMethod && cur->ownerClass == f->ownerClass) {
            if (curSpec == fSpec) { if (!f->type->constMethod) { chosen = static_cast<int>(i); tied = false; } continue; }
            Symbol* nonTemplate = curSpec ? f : cur;
            if (!nonTemplate->type->constMethod) { if (nonTemplate == f) { chosen = static_cast<int>(i); tied = false; } continue; }
        }
        // (13.3.3.2/4: a result converted to bool that is no pointer is the better one, operator int() before operator
        // void*() for a bool target, whichever is declared first; part of row G200, which row G167's built-in ! && ||
        // made an ambiguity)
        if (inner.rank == best.rank && inner.pointerToBool != best.pointerToBool) { if (best.pointerToBool) { chosen = static_cast<int>(i); tied = false; } continue; }
        if (inner.rank < best.rank || (inner.rank == best.rank && ((best.derivedToBase && !inner.derivedToBase) || (best.qualification && !inner.qualification && best.derivedToBase == inner.derivedToBase)))) { chosen = static_cast<int>(i); tied = false; }
        else if (inner.rank == best.rank && inner.derivedToBase == best.derivedToBase && inner.qualification == best.qualification) {
            const int t = conversionTieBreak(cur, f);
            if (t > 0) { chosen = static_cast<int>(i); tied = false; }
            else if (t == 0) tied = true;
        }
    }
    return chosen;
}

// of two conversion functions whose results convert to the target equally well (13.3.3/1, in cl's order, CWG 495): a
// non-template function beats a template's specialisation, and of two specialisations the one of the more
// specialised template wins, the templates ordered by their conversion types (14.5.5.2/3). > 0: f is better, < 0:
// cur is, 0: neither (two templates neither orders are ambiguous for cl; row G88 keeps the first)
int Sema::conversionTieBreak(Symbol* cur, Symbol* f)
{
    if (!cur || !f) return 0;
    Symbol* ct = cur->instantiatedFrom && cur->instantiatedFrom->kind == Symbol::FunctionTemplate ? cur->instantiatedFrom : 0;
    Symbol* ft = f->instantiatedFrom && f->instantiatedFrom->kind == Symbol::FunctionTemplate ? f->instantiatedFrom : 0;
    if ((ct != 0) != (ft != 0)) return ft ? -1 : 1;
    if (!ct || ct == ft) return 0;
    const bool fMore = atLeastAsSpecialized(ft, ct);
    const bool cMore = atLeastAsSpecialized(ct, ft);
    if (fMore && !cMore) return 1;
    if (cMore && !fMore) return -1;
    if (fMore && cMore) {
        // both references to types that deduce from each other: the more cv-qualified referred type is the more
        // specialised ("operator const U&()" before "operator U&()"; 14.5.5.2 with CWG 214, as cl)
        const int fc = referredCv(conversionTypeId(ft)), cc = referredCv(conversionTypeId(ct));
        if (fc >= 0 && cc >= 0 && fc != cc) {
            if ((fc & cc) == cc) return 1;
            if ((fc & cc) == fc) return -1;
        }
    }
    return 0;
}

namespace {

// the name in "f", "(f)", "&f" when it names a function or a function template (0 otherwise)
cxx::Expr* functionNameOf(cxx::Expr* e)
{
    while (e && e->kind == cxx::Expr::Paren && e->kids.size() == 1) e = e->kids[0];
    if (e && e->kind == cxx::Expr::Unary && e->text == "&" && e->kids.size() == 1) e = e->kids[0];
    while (e && e->kind == cxx::Expr::Paren && e->kids.size() == 1) e = e->kids[0];
    if (!e || e->kind != cxx::Expr::Name || !e->semaSym) return 0;
    return e->semaSym->kind == Symbol::Function || e->semaSym->kind == Symbol::FunctionTemplate ? e : 0;
}

// e names a function template, none of whose specialisations is chosen: its type is the error type, though nothing was
// reported for it
bool functionTemplateName(cxx::Expr* e)
{
    const cxx::Expr* n = functionNameOf(e);
    return n && n->semaSym->kind == Symbol::FunctionTemplate;
}

// an operand that does not convert, for its error: the type, or the function template's name
std::string operandText(cxx::Expr* e, const Type* t)
{
    return functionTemplateName(e) ? "the function template '" + functionNameOf(e)->name.text() + "', none of whose specialisations has that type" : t->text();
}

} // namespace

Conversion Sema::convert(cxx::Expr* from, const Type* to, Scope* in)
{
    if (!from->semaType) expr(from, in);
    // 13.4, 14.8.2.2: the name of an overloaded function or of a function template converts to a pointer or reference
    // to function of the type of one of them, a template's specialisation deduced from the target's parameter types
    // ("cout << endl"); without a function type to choose by, a template's name converts to nothing
    cxx::Expr* fe = functionNameOf(from);
    const bool explicitly = fe && fe->name.parts.back().hasTemplateArgs;
    if (fe && explicitly && fe->semaSym->kind == Symbol::Function) fe = 0;   // "tfn<char>": one function already (exprName), converted as its name is
    if (fe) {
        std::vector<Symbol*> all;
        resolveName(fe->name, in, false, &all);
        bool templ = false;
        for (size_t i = 0; i < all.size(); ++i) templ = templ || all[i]->kind == Symbol::FunctionTemplate;
        const Type* target = m_types.unref(to);
        if (target && target->kind == Type::Pointer) target = target->inner;
        const bool fnTarget = target && target->kind == Type::Function;
        if (templ || (all.size() > 1 && fnTarget)) {
            Conversion r;
            if (!fnTarget) return r;
            const std::set<std::string> savedFixed = m_fixedTemplateParams;
            m_fixedTemplateParams.clear();
            // a non-template function first: it is preferred to a template's specialisation (13.4/4; row G60's review:
            // "template<class T> int tu(T); int tu(int* const); int (*u)(int* const) = tu;" took tu<int*>)
            for (size_t i = 0; i < all.size() && !r.function && !explicitly; ++i)
                if (all[i]->kind == Symbol::Function && !all[i]->instantiatedFrom && m_types.plainFunction(all[i]->type) == target) r.function = all[i];   // (the target has no top-level cv on its parameters, row G60)
            // (of several templates with such a specialisation the most specialised, 13.4/4)
            for (size_t i = 0; i < all.size() && (!r.function || r.function->instantiatedFrom); ++i) {
                Symbol* s = all[i];
                if (s->kind == Symbol::Function && (explicitly || r.function)) continue;
                if (s->kind == Symbol::Function) { if (m_types.plainFunction(s->type) == target) r.function = s; continue; }
                if (s->kind != Symbol::FunctionTemplate || !s->declAst) continue;
                cxx::Declarator* d = s->declAst->kind == cxx::Decl::Function ? s->declAst->declarator : (s->declAst->declarators.empty() ? 0 : s->declAst->declarators[0].decl);
                if (!d || !d->isFunction()) continue;
                const cxx::DeclaratorPart* fp = d->functionPart();
                if (fp->params.size() != target->params.size() || fp->variadic != target->variadic) continue;
                Scope* tscope = s->templateParams.empty() ? 0 : s->templateParams[0]->scope;
                std::map<std::string, const Type*> bind; std::map<std::string, int64> ints; std::map<std::string, Symbol*> members;
                bool ok = true;
                m_fixedTemplateParams.clear();
                if (explicitly) ok = bindExplicitArguments(s, fe->name.parts.back().templateArgs, in, bind, ints, members);   // the others deduced (14.8.1/2)
                for (size_t k = 0; k < fp->params.size() && ok; ++k) ok = fp->params[k] && deduce(fp->params[k], target->params[k], tscope, bind, ints);
                if (ok && bind.size() + ints.size() < s->templateParams.size()) {
                    // a parameter only the result type names, the arguments written and the parameter types leaving it open:
                    // "int (*p)(int) = conv<int>;" with "template <class T, class U> U conv(T);" (14.8.2.2)
                    cxx::Param result;
                    cxx::Declarator rd = *d;
                    while (!rd.parts.empty() && rd.parts.back().kind == cxx::DeclaratorPart::Paren) rd.parts.pop_back();
                    if (rd.parts.empty() || rd.parts.back().kind != cxx::DeclaratorPart::Function) continue;
                    rd.parts.pop_back();
                    result.spec = s->declAst->spec; result.decl = &rd; result.loc = fe->loc;
                    const bool savedArg = m_argDeduce;
                    m_argDeduce = true;   // (the type as it is, no argument's decay)
                    ok = deduce(&result, target->inner, tscope, bind, ints);
                    m_argDeduce = savedArg;
                }
                if (!ok || bind.size() + ints.size() < s->templateParams.size()) continue;
                m_boundMembers = members;
                m_fixedTemplateParams.clear();   // (as in specializationNamed; and for the ordering below)
                Symbol* inst = instantiateBoundFunctionTemplate(s, bind, ints);
                if (!inst || m_types.plainFunction(inst->type) != target) continue;
                if (!r.function || (r.function != inst && atLeastAsSpecialized(s, r.function->instantiatedFrom) && !atLeastAsSpecialized(r.function->instantiatedFrom, s))) r.function = inst;
            }
            m_fixedTemplateParams = savedFixed;
            if (r.function) { r.rank = Conversion::Exact; r.target = to; }
            return r;
        }
    }
    Conversion c = convertType(from->semaType, from->semaLvalue, isNullConstant(from), to, in, true);
    if (c.rank == Conversion::None && to && from->semaType) {
        // 4.2/2: a string literal converts to char* (wchar_t* for L"..."), deprecated but valid C++98; for the ranking
        // it is an array-to-pointer conversion followed by a qualification conversion: f(const char*) beats f(char*)
        cxx::Expr* lit = from;
        while (lit->kind == cxx::Expr::Paren && lit->kids.size() == 1) lit = lit->kids[0];
        const Type* dst = m_types.unqualified(to);
        const Type* src = m_types.unref(from->semaType);
        if (lit->kind == cxx::Expr::StringLit && dst->kind == Type::Pointer && dst->inner && !dst->inner->isConst && src->kind == Type::Array && src->inner
            && m_types.unqualified(dst->inner) == m_types.unqualified(src->inner)) {
            c.rank = Conversion::Exact; c.qualification = true; c.target = to;
        }
        // a converting constructor template of the target class ("template <class U, class W> pair(const pair<U, W>&)":
        // pair<K, V> to map's pair<const K, V>), deduced from the argument (13.3.1.4; a reference target binds the
        // temporary it makes)
        const Type* cls = m_types.unqualified(m_types.unref(to));
        if (c.rank == Conversion::None && cls->kind == Type::Class && cls->decl && cls->decl->members && (to->kind != Type::Reference || to->inner->isConst)) {
            std::vector<Symbol*> ctors;
            lookupMember(cls->decl, cls->decl->ctorName(), ctors);
            for (size_t i = 0; i < ctors.size() && c.rank == Conversion::None; ++i) {
                if (ctors[i]->kind != Symbol::FunctionTemplate || ctors[i]->ownerClass != cls->decl) continue;
                std::vector<cxx::Expr*> one(1, from);
                Symbol* inst = instantiateFunctionTemplate(ctors[i], one, 0, in, from->loc, 0);
                if (!inst || inst->isExplicit || inst->params.empty() || inst->requiredParams > 1) continue;
                Conversion inner = convertType(from->semaType, from->semaLvalue, isNullConstant(from), inst->params[0]->type, in, false);
                if (inner.rank != Conversion::None) { c.rank = Conversion::UserDefined; c.userFunction = inst; c.target = to; }
            }
        }
    }
    else if (c.rank == Conversion::UserDefined && c.userFunction && c.userFunction->ownerClass && to && from->semaType && (to->kind != Type::Reference || to->inner->isConst)
             && (c.userFunction->isConstructor || (m_types.unqualified(m_types.unref(to))->kind == Type::Class && m_types.unqualified(m_types.unref(to))->decl
                 && !(to->kind == Type::Reference && c.userFunction->type->inner && c.userFunction->type->inner->kind == Type::Reference)))) {
        // (not beside a conversion function whose reference result a reference binds directly, 8.5.3/5: no
        // constructor is a candidate there)
        // beside the ordinary converting constructor chosen, a constructor template's specialisation deduced from the
        // operand is a candidate too (13.3.1.4): it is taken when the operand converts to its parameter better
        // (13.3.3/1: a non-template is preferred between equal conversions only; row G182's review: `Any a = 5;` with
        // Any(double) beside template <class U> Any(const U&) is the template's Any<int>)
        // (beside a conversion function of the operand's class chosen, row G194: compared against the binding of its
        // implied object parameter, a template's specialisation then losing a tie to it, 13.3.3/1)
        Symbol* fn = c.userFunction->isConstructor ? 0 : c.userFunction;
        Symbol* cd = fn ? m_types.unqualified(m_types.unref(to))->decl : c.userFunction->ownerClass;
        std::vector<Symbol*> ctors;
        lookupMember(cd, cd->ctorName(), ctors);
        Conversion best;
        bool haveBest = false;
        if (fn) {
            best = convertType(from->semaType, true, false, m_types.reference(m_types.qualified(m_types.classType(fn->ownerClass), fn->type->constMethod, false)), in, false);
            haveBest = true;
        }
        for (size_t i = 0; i < ctors.size(); ++i) {
            if (ctors[i]->kind != Symbol::FunctionTemplate || ctors[i]->ownerClass != cd) continue;
            if (!haveBest) { best = convertType(from->semaType, from->semaLvalue, isNullConstant(from), c.userFunction->params[0]->type, in, false); haveBest = true; }
            std::vector<cxx::Expr*> one(1, from);
            Symbol* inst = instantiateFunctionTemplate(ctors[i], one, 0, in, from->loc, 0);
            if (!inst || inst->isExplicit || inst->params.empty() || inst->requiredParams > 1) continue;
            Conversion inner = convertType(from->semaType, from->semaLvalue, isNullConstant(from), inst->params[0]->type, in, false);
            if (inner.rank == Conversion::None) continue;
            int k = compareConversions(m_types, inner, best);
            if (k == 0) k = compareBaseConversions(inner, best);
            if (k == 0 && fn && c.userFunction == fn && c.second != Conversion::Exact) k = -1;   // the function's result converted to a base
            if (fn && c.userFunction == fn && m_directInit) k = -1;   // a cast: a constructor that takes the operand before the copy constructor the function reaches (13.3.1.3)
            if (k < 0) { c.userFunction = inst; c.second = Conversion().second; best = inner; }
        }
    }
    return c;
}

// the converting constructor an implicit conversion of e to a class, or to a reference to one, goes through is noted
// on e (cxx::Expr::semaCtor), where no call of converted() notes it: IrGen::materialize builds the object with it
void Sema::noteCtor(cxx::Expr* e, const Type* to, Scope* in)
{
    if (!e || !e->semaType || !to) return;
    const Type* tu = m_types.unqualified(m_types.unref(to));
    if (tu->kind != Type::Class || !tu->decl || !tu->decl->isDefinition) return;
    Conversion c = convert(e, to, in);
    if (c.userFunction && c.userFunction->isConstructor) { noteUse(c.userFunction); e->semaCtor = c.userFunction; }
    else if (c.derivedToBase && to->kind != Type::Reference) { Symbol* f = derivedSourceCtor(e, tu, in); if (f) { noteUse(f); e->semaCtor = f; } }
}

// the copy-initialisation of an object of class cls from e, an object of a class derived from it, is a call of the
// constructor overload resolution chooses among the converting constructors (8.5/14, 13.3.1.3, 12.3.1/2: not an
// explicit one) with e as the argument; that constructor when it is not a copy constructor (row G195: `B b = d;`, an
// argument by value and `return d;` copied the base part by B(const B&) beside B(const D&)), 0 otherwise: the base
// part is copied by the copy constructor
Symbol* Sema::derivedSourceCtor(cxx::Expr* e, const Type* cls, Scope* in)
{
    cls = cls ? m_types.unqualified(cls) : 0;
    if (!e || !e->semaType || !cls || cls->kind != Type::Class || !cls->decl || !cls->decl->members) return 0;
    std::vector<Symbol*> found, ctors;
    lookupMember(cls->decl, cls->decl->ctorName(), found);
    bool other = false;
    for (size_t i = 0; i < found.size(); ++i) {
        Symbol* f = found[i];
        if (f->isExplicit || (f->kind != Symbol::Function && f->kind != Symbol::FunctionTemplate)) continue;
        if (f->kind == Symbol::FunctionTemplate && f->declAst && f->declAst->spec.isExplicit) continue;   // (the template's own flag is its declaration's)
        if (f->kind == Symbol::Function && (!f->isConstructor || copyConstructorOf(f, cls->decl))) { if (f->isConstructor) ctors.push_back(f); continue; }
        ctors.push_back(f);
        other = true;
    }
    if (!other) return 0;   // the copy constructors alone: copied as before
    std::vector<cxx::Expr*> one(1, e);
    const int resolved = m_stats.callsResolved, ambiguous = m_stats.callsAmbiguous;
    Symbol* f = resolveOverload(ctors, one, 0, 0, in, e->loc, cls->decl->name, ReportNone);
    m_stats.callsResolved = resolved; m_stats.callsAmbiguous = ambiguous;
    if (!f || one[0] != e || copyConstructorOf(f, cls->decl)) return 0;
    accessCheck(f, e->loc, in, cls->decl);   // a constructor is a member like the others (11/4; a private C(const D&))
    return f;
}

// f is a copy constructor of cls: its first parameter a reference to (cv) cls, the others defaulted (12.8/2)
bool Sema::copyConstructorOf(const Symbol* f, const Symbol* cls)
{
    if (!f || !f->isConstructor || !f->type || f->type->kind != Type::Function || f->type->params.empty() || f->requiredParams > 1) return false;
    const Type* p = f->type->params[0];
    if (!p || p->kind != Type::Reference || !p->inner) return false;
    const Type* pu = m_types.unqualified(p->inner);
    return pu->kind == Type::Class && pu->decl == cls;
}

// the arguments of a call through a pointer or a reference to function, or a pointer to member function, which no
// overload resolution converts (row G182: `fp(0)` for `int (*fp)(Str)` left the Str unbuilt)
void Sema::noteCtorArguments(std::vector<cxx::Expr*>& args, size_t firstArg, const Type* ft, Scope* in)
{
    if (!ft || ft->kind != Type::Function) return;
    for (size_t a = firstArg; a < args.size() && a - firstArg < ft->params.size(); ++a) noteCtor(args[a], ft->params[a - firstArg], in);
}

const Type* Sema::resultOfCall(Symbol* fn)
{
    if (!fn || !fn->type || fn->type->kind != Type::Function) return m_types.error();
    return fn->type->inner;
}

namespace {

// a and b are one function: the same symbol, or a block-scope declaration of a function of the enclosing namespace and
// that namespace's own declaration (3.5/6: `bool operator<(const P&, const P&);` declared again in main is found there
// by ordinary lookup and in the namespace by argument-dependent lookup; the review of row G188: the two tied)
// a built-in candidate of 13.6/23 (! && ||): its operands are converted to bool as a condition's are
bool logicalBuiltin(const Symbol* f) { return f->isBuiltin && (f->name == "operator!" || f->name == "operator&&" || f->name == "operator||"); }

bool sameFunction(const Symbol* a, const Symbol* b)
{
    if (a == b) return true;
    if (a->kind != Symbol::Function || b->kind != Symbol::Function || a->ownerClass || b->ownerClass || a->name != b->name || a->type != b->type || !a->scope || !b->scope) return false;
    const Symbol* local = !a->scope->isNamespaceLike() ? a : (!b->scope->isNamespaceLike() ? b : 0);
    const Symbol* other = local == a ? b : a;
    if (!local || !other->scope->isNamespaceLike()) return false;
    Scope* ns = local->scope;
    while (ns && !ns->isNamespaceLike()) ns = ns->parent;
    return ns == other->scope;
}

struct Viable { Symbol* fn; std::vector<Conversion> convs; bool exactThis; };   // a candidate of resolveOverload

// the standard conversion after a user-defined conversion's function, as a conversion of its own
Conversion afterFunction(const Conversion& c)
{
    Conversion s;
    s.rank = c.second; s.target = c.target; s.pointerToBool = c.pointerToBool; s.derivedToBase = c.secondToBase || c.derivedToBase;
    s.qualification = c.secondQualification; s.pointerToVoid = c.secondToVoid;
    return s;
}

int compareConversions(TypeTable& types, const Conversion& a, const Conversion& b)
{
    // negative: a better, positive: b better, 0: indistinguishable
    if (a.rank != b.rank) return a.rank < b.rank ? -1 : 1;
    if (a.rank == Conversion::Standard || a.rank == Conversion::Exact) {
        // 13.3.3.2/4: a conversion of a pointer or a pointer to member to bool is worse than one that is none (row
        // G182: of BV(bool) and BV(const void*) a pointer takes the second; f(bool) beside f(const void*) was
        // ambiguous for a pointer argument)
        if (a.pointerToBool != b.pointerToBool) return a.pointerToBool ? 1 : -1;
        // 13.3.3.2/4: a conversion to a base (Derived* to Base*, Derived to Base&) beats the other standard
        // conversions of the same rank, to void* and to bool
        if (a.derivedToBase != b.derivedToBase) return a.derivedToBase ? -1 : 1;
        // a qualification conversion (4.4) is worse than none; the cv-qualifiers a reference binding adds are no
        // conversion (13.3.3.1.4/1): they count against another reference binding only (13.3.3.2/3; row G218: f(U)
        // with U = S took a non-const S before f(const S&), and `a = b` a template operator=(U) before the copy
        // assignment)
        const bool aRef = a.target && a.target->kind == Type::Reference, bRef = b.target && b.target->kind == Type::Reference;
        const bool aConv = a.qualification && !aRef, bConv = b.qualification && !bRef;
        if (aConv != bConv) return aConv ? 1 : -1;
        if (aConv && !a.derivedToBase) return compareQualifications(types, a.target, b.target);
        // the same pointer conversion to void* with different qualifiers added (char* to void* beats char* to const void*)
        if (a.pointerToVoid && b.pointerToVoid) return compareQualifications(types, a.target, b.target);
        if (aRef && bRef && a.target->inner && b.target->inner) {
            // two reference bindings to types that differ in top-level cv-qualifiers only (an array's are its
            // elements', 8.3.4): the less qualified one, also of two bindings to a base (f(B&) beats f(const B&)
            // for a D lvalue); references to different types are not ordered here
            const Type* x = a.target->inner; const Type* y = b.target->inner;
            bool xc = false, xv = false, yc = false, yv = false;
            for (;;) {
                xc = xc || x->isConst; xv = xv || x->isVolatile; yc = yc || y->isConst; yv = yv || y->isVolatile;
                const Type* xu = types.unqualified(x); const Type* yu = types.unqualified(y);
                if (xu->kind == Type::Array && yu->kind == Type::Array && xu->arraySize == yu->arraySize && xu->inner && yu->inner) { x = xu->inner; y = yu->inner; continue; }
                if (xu == yu) {
                    const bool xInY = (!xc || yc) && (!xv || yv), yInX = (!yc || xc) && (!yv || xv);
                    if (xInY && !yInX) return -1;
                    if (yInX && !xInY) return 1;
                }
                break;
            }
        }
    }
    // 13.3.3.2/3: two sequences through the same conversion function are ordered as the standard conversions after it
    // are (operator int() to int beats it to double; operator Dn*() to const Bs* beats it to const void* and to bool;
    // operator int*() to int* beats it to const int*, so a[1] and f(a) of a class with that and operator const int*()
    // const take the int*, row G269; operator int&() to int& beats it to const int&, row G83)
    if (a.rank == Conversion::UserDefined && a.userFunction && a.userFunction == b.userFunction) {
        Conversion x = afterFunction(a), y = afterFunction(b);
        // (one that another conversion function reaches as well is ambiguous, 13.3.3.1/10, and which was kept says nothing:
        // no qualification and no void* is compared then; the review of row G269)
        if (a.tied || b.tied) x.qualification = y.qualification = x.pointerToVoid = y.pointerToVoid = false;
        return compareConversions(types, x, y);
    }
    return 0;
}

} // namespace

// 13.3.3.2/4: of two conversions of one class to two of its bases (the object, a pointer to it or a reference bound to
// it) the one to the base that derives from the other is better: with C from B from A, C to B beats C to A, C* to B*
// beats C* to A* (what tells f(forward_iterator_tag) from f(input_iterator_tag) for a bidirectional iterator).
// Negative: a better, positive: b better, 0: indistinguishable
int Sema::compareBaseConversions(const Conversion& a, const Conversion& b)
{
    const bool oneFunction = a.rank == Conversion::UserDefined && a.userFunction && a.userFunction == b.userFunction && !a.tied && !b.tied;   // (the conversions after it, row G269)
    if (!(a.derivedToBase || (oneFunction && a.secondToBase)) || !(b.derivedToBase || (oneFunction && b.secondToBase)) || a.rank != b.rank || !a.target || !b.target) return 0;
    const Type* ta = m_types.unref(a.target);
    const Type* tb = m_types.unref(b.target);
    if (ta->kind == Type::Pointer && tb->kind == Type::Pointer) { ta = ta->inner; tb = tb->inner; }
    ta = m_types.unqualified(ta);
    tb = m_types.unqualified(tb);
    if (ta == tb || ta->kind != Type::Class || tb->kind != Type::Class || !ta->decl || !tb->decl) return 0;
    if (derivesFrom(ta->decl, tb->decl, 0)) return -1;
    if (derivesFrom(tb->decl, ta->decl, 0)) return 1;
    return 0;
}

// 13.3.3/1: negative when the candidate f (its argument conversions fc, its object bound exactly: fx) is better than
// g, positive when g is better, 0 when neither is: each argument's conversion not worse and one better (the object's
// exact binding counts as an argument), else a non-template before a template's specialisation, else the
// specialisation of the more specialised template (14.5.5.2)
int Sema::compareCandidates(Symbol* f, const std::vector<Conversion>& fc, bool fx, Symbol* g, const std::vector<Conversion>& gc, bool gx)
{
    int better = 0, worse = 0;
    for (size_t a = 0; a < fc.size() && a < gc.size(); ++a) {
        int c = compareConversions(m_types, fc[a], gc[a]);
        if (c == 0) c = compareBaseConversions(fc[a], gc[a]);
        if (c < 0) ++better; else if (c > 0) ++worse;
    }
    // (a static member's implied object parameter takes no part in the comparison, 13.3.1/4)
    if (fx != gx && !f->isStatic && !g->isStatic) { if (fx) ++better; else ++worse; }
    if (better > 0 && worse == 0) return -1;
    if (worse > 0 && better == 0) return 1;
    if (better > 0 || worse > 0) return 0;
    const bool fInst = f->instantiatedFrom != 0, gInst = g->instantiatedFrom != 0;
    if (fInst != gInst) return gInst ? -1 : 1;
    if (fInst && gInst && f->instantiatedFrom != g->instantiatedFrom) {
        const bool fMore = atLeastAsSpecialized(f->instantiatedFrom, g->instantiatedFrom);
        const bool gMore = atLeastAsSpecialized(g->instantiatedFrom, f->instantiatedFrom);
        if (fMore && !gMore) return -1;
        if (gMore && !fMore) return 1;
    }
    return 0;
}

// 13.3.1/4, /5: the conversion of an operator's first operand to the implied object parameter of the member candidate
// f, a reference to f's class with f's cv (a member found in a base: to the base). An object of the class binds it
// exactly, an object of a class derived from it by a derived-to-base conversion (13.3.3.1.4/1); no user-defined
// conversion and no temporary, but an rvalue binds it as an lvalue would; a const object no non-const member. A
// member function keeps no volatile (row G42): a volatile object is bound as a non-volatile one, as before
namespace {

// 13.3.1/4: the class of a member candidate's implied object parameter: the member's own class, or for a member a
// using-declaration brings into a class derived from it, that class (the first one from the object's class through
// its bases that declares the member or names it, or the template it is a specialisation of, in a using-declaration; row G166's review: `using B::operator=;`
// made `d = 5` ambiguous beside D's implicit copy assignment, the base's object binding counted as a conversion)
Symbol* implicitObjectClass(Symbol* objectClass, Symbol* f)
{
    std::vector<Symbol*> todo(1, objectClass);
    for (size_t i = 0; i < todo.size() && i < 256; ++i) {
        Symbol* c = todo[i];
        if (!c) continue;
        if (c == f->ownerClass) return c;
        if (!f->isConversion && (std::find(c->usingMembers.begin(), c->usingMembers.end(), f) != c->usingMembers.end() || (f->instantiatedFrom && std::find(c->usingMembers.begin(), c->usingMembers.end(), f->instantiatedFrom) != c->usingMembers.end()))) return c;
        for (size_t k = 0; k < c->bases.size(); ++k) todo.push_back(c->bases[k].cls);
    }
    return f->ownerClass;
}

} // namespace

Conversion Sema::implicitObject(cxx::Expr* object, Symbol* f)
{
    Conversion c;
    if (!object || !object->semaType || !f->ownerClass || !f->type || f->type->kind != Type::Function) return c;
    const Type* ot = m_types.unref(object->semaType);
    const Type* ou = m_types.unqualified(ot);
    if (ou->kind != Type::Class || !ou->decl) return c;
    if (ot->isConst && !f->type->constMethod) return c;
    Symbol* cls = implicitObjectClass(ou->decl, f);
    c.target = m_types.reference(m_types.qualified(m_types.classType(cls), f->type->constMethod, false));
    if (ou->decl == cls) { c.rank = Conversion::Exact; c.qualification = f->type->constMethod && !ot->isConst; return c; }
    if (derivesFrom(ou->decl, cls, 0) && baseSubobjects(ou->decl, cls) <= 1) { c.rank = Conversion::Standard; c.derivedToBase = true; return c; }
    return c;
}

Symbol* Sema::resolveOverload(const std::vector<Symbol*>& cands, const std::vector<cxx::Expr*>& args, size_t firstArg, cxx::Expr* thisExpr, Scope* in, const cxx::Loc& loc, const std::string& what, int report, const std::vector<cxx::TemplateArg>* explicitArgs, const Type* objectType, bool operands)
{
    // operands (13.3.1.2/3, rows G166 and G188): the arguments are an operator's operands, the first of them the
    // implied object argument of a member candidate (13.3.1/4, /5; implicitObject), which converts operands 1 on;
    // a non-member candidate converts every operand. Both kinds are then compared argument by argument
    size_t nargs = args.size() - firstArg;
    for (size_t a = firstArg; a < args.size(); ++a) if (!args[a]->semaType) expr(args[a], in);
    for (size_t a = firstArg; a < args.size(); ++a) if (args[a]->semaType && args[a]->semaType->kind == Type::Dependent && !functionNameOf(args[a])) return cands.empty() || cands[0]->isBuiltin ? 0 : cands[0];

    std::vector<Viable> viable;
    // one entity reached twice is one candidate: "using namespace std; printf(...)" finds ::printf directly and
    // again through the using-declaration "using ::printf;" in std
    std::vector<Symbol*> all;
    for (size_t i = 0; i < cands.size(); ++i) {
        bool seen = false;
        for (size_t k = 0; k < all.size() && !seen; ++k) seen = sameFunction(all[k], cands[i]);
        if (!seen) all.push_back(cands[i]);
    }
    const size_t candidates = all.size();
    // function templates: deduce and instantiate, then take part like ordinary functions
    for (size_t i = 0; i < all.size(); ++i) {
        if (all[i]->kind == Symbol::FunctionTemplate) {
            // (an operator's member template deduces from the operands after the object; the body of a specialisation
            // is queued only when it is used: noteUse; the iomanip inserters deduce from any operand, stage 1 of the
            // design of rows G166 and G167)
            const bool member = operands && all[i]->ownerClass && !all[i]->isStatic;
            if (member && nargs == 0) continue;
            const bool savedDefer = m_deferBodies;
            m_deferBodies = operands;
            Symbol* inst = instantiateFunctionTemplate(all[i], args, firstArg + (member ? 1 : 0), in, loc, explicitArgs);
            m_deferBodies = savedDefer;
            // a constructor template is never instantiated to copy an object of its class (12.8/3): X(X) is no
            // candidate (row G218: `template <class U> E(U)` copied an E instead of E(const E&))
            if (inst && inst->isConstructor && inst->ownerClass && inst->type && inst->type->kind == Type::Function && !inst->type->params.empty() && inst->requiredParams <= 1) {
                const Type* p0 = inst->type->params[0];
                if (p0 && p0->kind != Type::Reference && m_types.unqualified(p0)->kind == Type::Class && m_types.unqualified(p0)->decl == inst->ownerClass) inst = 0;
            }
            if (inst) all.push_back(inst);
        }
    }
    for (size_t i = 0; i < all.size(); ++i) {
        Symbol* f = all[i];
        if (f->kind != Symbol::Function || !f->type || f->type->kind != Type::Function) continue;
        if (explicitArgs && !f->instantiatedFrom) continue;   // f<int>(x) names a template: no plain function is a candidate
        const Type* ft = f->type;
        const size_t off = operands && f->ownerClass && !f->isStatic && !f->isConstructor ? 1 : 0;
        if (nargs < off) continue;
        const size_t np = nargs - off;
        if (np < static_cast<size_t>(f->requiredParams) || (np > ft->params.size() && !ft->variadic)) continue;
        Viable v; v.fn = f; v.exactThis = true;
        bool ok = true;
        if (off) {
            Conversion c = implicitObject(args[firstArg], f);
            if (c.rank == Conversion::None) continue;
            v.convs.push_back(c);
        } else if (thisExpr && f->ownerClass && !f->isStatic && !f->isConstructor) {
            // the object's type: the object expression's, or the one the caller gives for a callee that is a name
            // (a named object called with operator(), the implicit this), whose own type is the function's
            const Type* ot = objectType ? objectType : m_types.unref(thisExpr->semaType);
            if (ot && ot->kind == Type::Pointer) ot = ot->inner;
            if (ot && ot->isConst && !ft->constMethod) continue;
            if (ot && !ot->isConst && ft->constMethod) v.exactThis = false;
        }
        // (a built-in candidate takes no conversion function template, as cl: row G100; but ! && || convert their
        // operands to bool as a condition does, templates included: the review of row G167)
        const bool savedNoTemplates = m_noConversionTemplates;
        if (f->isBuiltin && !logicalBuiltin(f)) m_noConversionTemplates = true;
        for (size_t a = off; a < nargs && ok; ++a) {
            Conversion c;
            if (a - off < ft->params.size()) c = convert(args[firstArg + a], ft->params[a - off], in);
            else { c.rank = Conversion::Ellipsis; }
            if (c.rank == Conversion::None) ok = false;
            v.convs.push_back(c);
        }
        m_noConversionTemplates = savedNoTemplates;
        if (ok) viable.push_back(v);
    }
    bool anyErrorArg = false;
    for (size_t a = firstArg; a < args.size(); ++a) if (args[a]->semaType && args[a]->semaType->kind == Type::Error && !functionTemplateName(args[a])) anyErrorArg = true;
    if (viable.empty()) {
        if ((report & ReportNoViable) && !anyErrorArg) {
            std::string sig;
            for (size_t a = firstArg; a < args.size(); ++a) sig += (a > firstArg ? ", " : "") + (args[a]->semaType ? valueType(args[a])->text() : std::string("?"));
            error(loc, "S107", "no matching function for call to " + what + "(" + sig + ")" + (candidates == 0 ? "" : " among " + numText(static_cast<long>(candidates)) + " candidate(s)"));
        }
        return 0;
    }
    // 13.3.3/2: the best viable function is better than every other one (13.3.3/1); the one a pass of pairwise
    // comparisons leaves is checked against all the others, and when one of them is as good or better in some
    // argument and worse in another, or indistinguishable, the call is ambiguous (row G188: `g2(e, e)` with
    // g2(E, int) and g2(int, E) called the first)
    size_t best = 0;
    for (size_t i = 1; i < viable.size(); ++i)
        if (compareCandidates(viable[i].fn, viable[i].convs, viable[i].exactThis, viable[best].fn, viable[best].convs, viable[best].exactThis) < 0) best = i;
    bool ambiguous = false;
    for (size_t i = 0; i < viable.size() && !ambiguous; ++i)
        if (i != best && compareCandidates(viable[best].fn, viable[best].convs, viable[best].exactThis, viable[i].fn, viable[i].convs, viable[i].exactThis) >= 0) ambiguous = true;
    if (ambiguous && !anyErrorArg) {
        if (report & ReportAmbiguous) error(loc, "S106", "call to " + what + " is ambiguous");
        ++m_stats.callsAmbiguous;
    }
    // (the object of a member operator is no argument: never converted, bound as it is)
    const size_t off = operands && viable[best].fn->ownerClass && !viable[best].fn->isStatic && !viable[best].fn->isConstructor ? 1 : 0;
    for (size_t a = off; a < nargs; ++a) {
        if (report == ReportAll && a - off < viable[best].fn->type->params.size()) narrowingWarning(args[firstArg + a], viable[best].fn->type->params[a - off], "argument");
        // an argument converted through a conversion operator is wrapped in place (the vector is the call's own operand list)
        cxx::Expr* w = converted(args[firstArg + a], viable[best].convs[a], in);
        if (w != args[firstArg + a]) const_cast<std::vector<cxx::Expr*>&>(args)[firstArg + a] = w;
    }
    promoteVariadic(const_cast<std::vector<cxx::Expr*>&>(args), firstArg + off, viable[best].fn->type);
    ++m_stats.callsResolved;
    return viable[best].fn;
}

namespace {

// the parameter's written type names a template parameter of tscope that is not among the fixed ones (given
// explicitly on the call): only then is there anything to deduce from the argument (14.8.2.1); a qualified name
// (T::type) is a non-deduced context
bool specMentionsOpen(const cxx::DeclSpec& spec, const Scope* tscope, const std::set<std::string>& fixed);
bool declaratorMentionsOpen(const cxx::Declarator* d, const Scope* tscope, const std::set<std::string>& fixed)
{
    if (!d) return false;
    for (size_t i = 0; i < d->parts.size(); ++i)
        for (size_t k = 0; k < d->parts[i].params.size(); ++k)
            if (d->parts[i].params[k] && (specMentionsOpen(d->parts[i].params[k]->spec, tscope, fixed) || declaratorMentionsOpen(d->parts[i].params[k]->decl, tscope, fixed))) return true;
    return false;
}
bool specMentionsOpen(const cxx::DeclSpec& spec, const Scope* tscope, const std::set<std::string>& fixed)
{
    if (spec.kind != cxx::DeclSpec::Named || !tscope) return false;
    if (spec.name.parts.size() == 1 && !spec.name.global && !spec.name.parts[0].hasTemplateArgs) {
        const std::vector<Symbol*>* v = tscope->find(spec.name.parts[0].ident);
        if (v) for (size_t k = 0; k < v->size(); ++k) if ((*v)[k]->kind == Symbol::TemplateParam) return !fixed.count(spec.name.parts[0].ident);
        return false;
    }
    if (spec.name.parts.size() != 1) return false;
    const cxx::NameComponent& c = spec.name.parts[0];
    for (size_t k = 0; k < c.templateArgs.size(); ++k) {
        const cxx::TemplateArg& ta = c.templateArgs[k];
        if (ta.type && (specMentionsOpen(ta.type->spec, tscope, fixed) || declaratorMentionsOpen(ta.type->decl, tscope, fixed))) return true;
        if (ta.expr && ta.expr->kind == cxx::Expr::Name && ta.expr->name.parts.size() == 1) {
            const std::vector<Symbol*>* v = tscope->find(ta.expr->name.parts[0].ident);
            if (v) for (size_t q = 0; q < v->size(); ++q) if ((*v)[q]->kind == Symbol::TemplateParam && !fixed.count(ta.expr->name.parts[0].ident)) return true;
        }
    }
    return false;
}

} // namespace

bool Sema::deduce(const cxx::Param* p, const Type* argType, Scope* tscope, std::map<std::string, const Type*>& bindings, std::map<std::string, int64>& ints)
{
    // nothing to deduce: the parameter's type is fixed by the explicit arguments (or mentions no parameter); the
    // argument must convert to the substituted type later
    if (!m_fixedTemplateParams.empty() && !specMentionsOpen(p->spec, tscope, m_fixedTemplateParams) && !declaratorMentionsOpen(p->decl, tscope, m_fixedTemplateParams)) return true;
    // walks the parameter's declarator against the argument type
    const Type* a = argType;
    if (a->kind == Type::Reference) a = a->inner;
    const cxx::Declarator* d = p->decl;
    std::vector<cxx::DeclaratorPart> parts;
    if (d) parts = d->parts;
    // reference parameters bind the argument as is (arrays stay arrays); value parameters see the decayed type
    bool byRef = !parts.empty() && parts.back().kind == cxx::DeclaratorPart::Reference;
    // (a template argument matched against a partial specialisation's pattern is no function argument: it is taken as it is)
    if (!byRef && !m_argDeduce) { if (a->kind == Type::Array || a->kind == Type::Function) a = m_types.decay(a); a = m_types.unqualified(a); }
    // peel the declarator from the outside in
    for (size_t i = parts.size(); i > 0; --i) {
        const cxx::DeclaratorPart& pt = parts[i - 1];
        if (pt.kind == cxx::DeclaratorPart::Paren) continue;
        if (pt.kind == cxx::DeclaratorPart::Reference) { if (a->kind == Type::Reference) a = a->inner; continue; }
        if (pt.kind == cxx::DeclaratorPart::Pointer) {
            if (a->kind != Type::Pointer) return false;
            if ((m_strictDeduce || m_patternDeduce) && ((pt.isConst && !a->isConst) || (pt.isVolatile && !a->isVolatile))) return false;
            a = a->inner;
            continue;
        }
        if (pt.kind == cxx::DeclaratorPart::MemberPointer) {
            // R (T::*)(A): the class deduces from the member pointer's class, the member's type from its target
            if (a->kind != Type::MemberPointer || !a->memberClass || !a->inner) return false;
            const cxx::QualifiedName& mc = pt.memberClass;
            bool classParam = false;
            if (mc.parts.size() == 1 && !mc.global && tscope) { const std::vector<Symbol*>* v = tscope->find(mc.parts[0].ident); if (v) for (size_t k = 0; k < v->size(); ++k) if ((*v)[k]->kind == Symbol::TemplateParam) classParam = true; }
            if (classParam && !m_fixedTemplateParams.count(mc.parts[0].ident)) {
                std::map<std::string, const Type*>::iterator it = bindings.find(mc.parts[0].ident);
                const Type* bound = m_types.unqualified(a->memberClass);
                if (it == bindings.end()) bindings[mc.parts[0].ident] = bound;
                else if (it->second != bound) return false;
            } else if (!classParam) {
                const Type* ct = namedType(mc, tscope ? tscope : m_prog.global, "", p->loc);
                if (!ct || m_types.unqualified(ct) != m_types.unqualified(a->memberClass)) return false;
            }
            a = a->inner;
            continue;
        }
        if (pt.kind == cxx::DeclaratorPart::Function) {
            // R (*)(A, B): the parameters deduce from the function type's, the rest from its result (14.8.2.4); a
            // member function's const must match its pointer's
            if (a->kind != Type::Function || pt.params.size() != a->params.size() || pt.variadic != a->variadic) return false;
            if (pt.isConst != a->constMethod) return false;
            for (size_t k = 0; k < pt.params.size(); ++k) if (!pt.params[k] || !deduce(pt.params[k], a->params[k], tscope, bindings, ints)) return false;
            a = a->inner;
            continue;
        }
        if (pt.kind == cxx::DeclaratorPart::Array) {
            if (a->kind != Type::Array && a->kind != Type::Pointer) return false;
            // the bound: "T (&a)[N]" deduces N from an array argument (14.8.2.4); a constant bound must match
            cxx::Expr* bound = pt.arraySize;
            bool boundIsParam = false;
            if (bound && bound->kind == cxx::Expr::Name && bound->name.parts.size() == 1 && !bound->name.global && tscope) {
                const std::vector<Symbol*>* v = tscope->find(bound->name.parts[0].ident);
                if (v) for (size_t k = 0; k < v->size(); ++k) if ((*v)[k]->kind == Symbol::TemplateParam) boundIsParam = true;
            }
            if (boundIsParam) {
                if (a->kind != Type::Array || a->arraySize < 0) return false;   // a pointer carries no bound
                const std::string& pn = bound->name.parts[0].ident;
                std::map<std::string, int64>::iterator it = ints.find(pn);
                // (a bound partial ordering made up is its value again: applyDeclarator, row G32)
                const int64 n = (m_strictDeduce || m_patternDeduce) && a->arraySize >= 0x40000000 && a->arraySize < 0x40000000 + (static_cast<int64>(1) << 24) ? syntheticValueBase() + (a->arraySize - 0x40000000) : a->arraySize;
                if (it == ints.end()) ints[pn] = n;
                else if (it->second != n) return false;
            } else if (bound && byRef && a->kind == Type::Array && a->arraySize >= 0) {
                int64 n;
                if (constantValue(bound, n) && n != a->arraySize) return false;
            }
            // an array of const elements: the qualifiers are the element's (3.9.3/2), "T (&)[N]" from "abc" is const char
            a = a->kind == Type::Array && (a->isConst || a->isVolatile) ? m_types.qualified(a->inner, a->isConst, a->isVolatile) : a->inner;
            continue;
        }
        return false;
    }
    const cxx::DeclSpec& spec = p->spec;
    // (a pattern's cv-qualifiers too: A<const T[N]> is no A<int[4]>; row G32)
    if ((m_strictDeduce || m_patternDeduce) && ((spec.isConst && !a->isConst) || (spec.isVolatile && !a->isVolatile))) return false;
    if (spec.isConst && a->isConst) a = m_types.qualified(m_types.unqualified(a), false, a->isVolatile);
    // only the nested-name-specifier of a qualified name is a non-deduced context (14.8.2.4/4): "ns::Box<T>",
    // "::Box<T>" and "std::vector<T>" deduce from their last component like "Box<T>", the template the qualifier
    // names; a qualifier with template arguments of its own (typename Id<T>::type, Outer<T>::In<U>) teaches nothing,
    // the argument must convert to the substituted type
    if (spec.kind == cxx::DeclSpec::Named && (spec.name.parts.size() > 1 || spec.name.global)) {
        bool qualifierArgs = false;
        for (size_t k = 0; k + 1 < spec.name.parts.size(); ++k) if (spec.name.parts[k].hasTemplateArgs) qualifierArgs = true;
        if (qualifierArgs || !spec.name.parts.back().hasTemplateArgs) return true;
        cxx::QualifiedName q = spec.name;
        q.parts.back().hasTemplateArgs = false;
        q.parts.back().templateArgs.clear();
        Symbol* tmpl = resolveName(q, tscope ? tscope : m_prog.global, true, 0);
        if (!tmpl || tmpl->kind != Symbol::ClassTemplate) return true;   // not a class template: checked by the conversion
        return deduceTemplateId(spec.name.parts.back(), tmpl, a, tscope, bindings, ints);
    }
    if (spec.kind == cxx::DeclSpec::Named && spec.name.parts.size() == 1 && !spec.name.global) {
        const cxx::NameComponent& c = spec.name.parts[0];
        // a template parameter?
        bool isParam = false;
        if (tscope) { const std::vector<Symbol*>* v = tscope->find(c.ident); if (v) for (size_t k = 0; k < v->size(); ++k) if ((*v)[k]->kind == Symbol::TemplateParam) isParam = true; }
        if (isParam && !c.hasTemplateArgs && m_fixedTemplateParams.count(c.ident)) return true;   // given explicitly: not deduced, converted
        if (isParam && !c.hasTemplateArgs) {
            std::map<std::string, const Type*>::iterator it = bindings.find(c.ident);
            // T is what is left of the argument's type without the qualifiers the parameter spells (14.8.2.1,
            // 14.8.2.4): "T&" from a const int is const int, "T*" from a const char* const char, "const T&" int. A
            // by-value parameter's argument lost its top-level qualifiers above
            const Type* bound = m_types.qualified(m_types.unqualified(a), a->isConst && !spec.isConst, a->isVolatile && !spec.isVolatile);
            if (it == bindings.end()) { bindings[c.ident] = bound; return true; }
            return it->second == bound;
        }
        if (c.hasTemplateArgs) return deduceTemplateId(c, 0, a, tscope, bindings, ints);
    }
    // a concrete type names no parameter: nothing to deduce (the argument must convert to it, which overload
    // resolution checks); in partial ordering it must match
    // (and in a partial specialisation's pattern: Flag<int, I> is no Flag<char, 0>, patternIsArguments skips a pattern
    // with a value in it; row G32)
    if (!m_strictDeduce && !m_patternDeduce) return true;
    const Type* pt = typeOf(spec, tscope ? tscope : m_prog.global);
    return m_types.unqualified(pt) == m_types.unqualified(a) || pt->kind == Type::Error;
}

bool Sema::deduceTemplateId(const cxx::NameComponent& c, Symbol* tmpl, const Type* a, Scope* tscope, std::map<std::string, const Type*>& bindings, std::map<std::string, int64>& ints)
{
    // Class<T, N> against an instantiation of the same template: the template the qualifier named (tmpl), or for
    // an unqualified name the template of that name
    if (a->kind != Type::Class || !a->decl || !a->decl->instantiatedFrom) return false;
    if (tmpl ? a->decl->instantiatedFrom != tmpl : a->decl->instantiatedFrom->name != c.ident) return false;
    // (in a partial specialisation's pattern the template's defaults may be left out: patternIsArguments compares the
    // whole type then; row G135: K<std::map<K1, V> > for a map with its default comparator and allocator)
    if (c.templateArgs.size() > a->decl->templateArgs.size() || (c.templateArgs.size() < a->decl->templateArgs.size() && !m_patternDeduce)) return false;
    // the arguments of the instantiation are template arguments, taken as they are: "pair<U, W>" from a
    // pair<const int, long> is U = const int (14.8.2.4)
    const bool savedArg = m_argDeduce;
    for (size_t k = 0; k < c.templateArgs.size(); ++k) {
        const cxx::TemplateArg& ta = c.templateArgs[k];
        if (ta.type) {
            cxx::Param sub; sub.spec = ta.type->spec; sub.decl = ta.type->decl;
            if (!a->decl->templateArgs[k]) return false;
            m_argDeduce = true;
            const bool ok = deduce(&sub, a->decl->templateArgs[k], tscope, bindings, ints);
            m_argDeduce = savedArg;
            if (!ok) return false;
        }
        else if (ta.expr) {
            // a parameter of this template is deduced; any other argument is a value that must match: a
            // literal, or a parameter of the enclosing class template bound in its instantiation
            // ("Matrix<T, R, K>" in a member template of Matrix<T, R, C>), evaluated where the template is
            const bool single = ta.expr->kind == cxx::Expr::Name && ta.expr->name.parts.size() == 1;
            const std::string pn = single ? ta.expr->name.parts[0].ident : std::string("");
            bool np = false;
            if (single && tscope) { const std::vector<Symbol*>* v = tscope->find(pn); if (v) np = !v->empty(); }
            if (np) {
                if (a->decl->templateArgs[k]) {
                    cxx::Param sub; sub.spec.kind = cxx::DeclSpec::Named; sub.spec.name = ta.expr->name;
                    m_argDeduce = true;
                    const bool ok = deduce(&sub, a->decl->templateArgs[k], tscope, bindings, ints);
                    m_argDeduce = savedArg;
                    if (!ok) return false;
                }
                else if (ints.count(pn) && ints[pn] != a->decl->templateIntArgs[k]) return false;
                else ints[pn] = a->decl->templateIntArgs[k];
            } else {
                // (in a partial specialisation's pattern a value computed from its parameters, "Arr<T, N + 1>", is
                // checked by patternIsArguments once they are bound: a copy analysed here; row G32's stage 2)
                cxx::Expr* x = ta.expr;
                if (m_patternDeduce) { x = cxx::cloneExpr(ta.expr, nodeArena()); const bool fa = m_argDeduce, fp = m_patternDeduce, fs = m_strictDeduce; m_argDeduce = m_patternDeduce = m_strictDeduce = false; if (tscope) expr(x, tscope); m_argDeduce = fa; m_patternDeduce = fp; m_strictDeduce = fs; }
                else if (!ta.expr->semaType && tscope) expr(ta.expr, tscope);
                int64 v;
                if (!constantValue(x, v)) { if (m_patternDeduce && !a->decl->templateArgs[k]) continue; return false; }
                if (a->decl->templateArgs[k] || v != a->decl->templateIntArgs[k]) return false;
            }
        } else return false;
    }
    // the arguments a pattern's template-id leaves out must be the template's defaults (row G135)
    for (size_t k = c.templateArgs.size(); k < a->decl->templateArgs.size(); ++k) {
        const Type* dt = 0; int64 dv = 0;
        if (!defaultTemplateArgument(a->decl->instantiatedFrom, k, a->decl->templateArgs, a->decl->templateIntArgs, a->decl->templateSymArgs, dt, dv)) return false;
        if (dt ? dt != a->decl->templateArgs[k] : (a->decl->templateArgs[k] != 0 || dv != a->decl->templateIntArgs[k])) return false;
    }
    return true;
}

namespace {
// (row G187) what an instantiation declares sees the whole unit, as before, whatever body it is made from
struct UnlimitedLookup {
    int& limit; int saved;
    explicit UnlimitedLookup(int& l) : limit(l), saved(l) { limit = -1; }
    ~UnlimitedLookup() { limit = saved; }
private:
    UnlimitedLookup& operator=(const UnlimitedLookup&);
};
}

bool Sema::bindExplicitArguments(Symbol* tmpl, const std::vector<cxx::TemplateArg>& args, Scope* in, std::map<std::string, const Type*>& bind, std::map<std::string, int64>& ints, std::map<std::string, Symbol*>& members)
{
    std::vector<const Type*> etypes; std::vector<int64> eints; std::vector<Symbol*> esyms; std::string etext;
    if (args.size() > tmpl->templateParams.size() || !templateArgText(args, in, etypes, eints, etext, &tmpl->templateParams, &esyms)) return false;
    for (size_t i = 0; i < etypes.size(); ++i) {
        const std::string& pn = tmpl->templateParams[i]->name;
        const bool typeParam = tmpl->templateParams[i]->type && tmpl->templateParams[i]->type->kind == Type::Dependent;
        if (typeParam != (etypes[i] != 0)) return false;   // a type for a value parameter or the other way round
        if (etypes[i]) bind[pn] = etypes[i]; else { ints[pn] = eints[i]; if (esyms[i]) members[pn] = esyms[i]; }
        m_fixedTemplateParams.insert(pn);
    }
    return true;
}

// the one function a template-id names when its arguments leave nothing to deduce and fit one of the function templates
// found only (14.8.1; "tfn<char>", "&S::st<int>", "ns::in<num<3> >"): an lvalue for that specialisation, whose address
// needs no target type to choose it; 0 when the context chooses (13.4; Sema::convert)
Symbol* Sema::specializationNamed(const cxx::QualifiedName& name, const std::vector<Symbol*>& all, Scope* in)
{
    const std::vector<cxx::TemplateArg>& args = name.parts.back().templateArgs;
    Symbol* found = 0;
    bool open = false;
    const std::set<std::string> savedFixed = m_fixedTemplateParams;
    UnlimitedLookup unlimited(m_lookupLimit);
    for (size_t i = 0; i < all.size() && !open; ++i) {
        if (all[i]->kind != Symbol::FunctionTemplate) continue;
        m_fixedTemplateParams.clear();
        std::map<std::string, const Type*> bind; std::map<std::string, int64> ints; std::map<std::string, Symbol*> members;
        if (!bindExplicitArguments(all[i], args, in, bind, ints, members)) continue;
        if (args.size() < all[i]->templateParams.size()) { open = true; continue; }
        m_boundMembers = members;
        m_fixedTemplateParams.clear();   // (the arguments are bound: what the signature's classes deduce is theirs, a partial specialisation's own T too)
        Symbol* inst = instantiateBoundFunctionTemplate(all[i], bind, ints);
        if (!inst || inst == found) continue;
        if (found) open = true;
        found = inst;
    }
    m_fixedTemplateParams = savedFixed;
    return open ? 0 : found;
}

Symbol* Sema::instantiateFunctionTemplate(Symbol* tmpl, const std::vector<cxx::Expr*>& args, size_t firstArg, Scope* in, const cxx::Loc& loc, const std::vector<cxx::TemplateArg>* explicitArgs)
{
    (void)loc;
    UnlimitedLookup unlimited(m_lookupLimit);
    cxx::Decl* decl = tmpl->declAst;
    if (!decl) return 0;
    cxx::Declarator* dcl = decl->kind == cxx::Decl::Function ? decl->declarator : (decl->declarators.empty() ? 0 : decl->declarators[0].decl);
    if (!dcl || !dcl->isFunction()) return 0;
    const cxx::DeclaratorPart* fp = dcl->functionPart();
    Scope* tscope = tmpl->templateParams.empty() ? 0 : tmpl->templateParams[0]->scope;
    std::map<std::string, const Type*> bind; std::map<std::string, int64> ints;
    size_t nargs = args.size() - firstArg;
    if (nargs > fp->params.size() && !fp->variadic) return 0;
    for (size_t k = nargs; k < fp->params.size(); ++k) if (!fp->params[k]->defaultValue) return 0;   // too few arguments: not a candidate, no instantiation
    // the template arguments written on the call bind the first parameters (14.8.1); they are not deduced
    const std::set<std::string> savedFixed = m_fixedTemplateParams;
    m_fixedTemplateParams.clear();
    std::map<std::string, Symbol*> members;   // the pointer-to-member arguments (&C::m), by parameter
    if (explicitArgs && !explicitArgs->empty() && !bindExplicitArguments(tmpl, *explicitArgs, in, bind, ints, members)) { m_fixedTemplateParams = savedFixed; return 0; }
    for (size_t a = 0; a < nargs && a < fp->params.size(); ++a) {
        if (!args[firstArg + a]->semaType) expr(args[firstArg + a], in);
        const Type* at = args[firstArg + a]->semaType;
        if (!at || at->kind == Type::Error || !deduce(fp->params[a], at, tscope, bind, ints)) { m_fixedTemplateParams = savedFixed; return 0; }
    }
    m_fixedTemplateParams = savedFixed;
    m_boundMembers = members;
    return instantiateBoundFunctionTemplate(tmpl, bind, ints);
}

// the specialisation of the function template tmpl for the parameters bound in bind (types) and ints (values):
// the one made before for them, or a new one, its declaration a copy of the template's in a scope that binds the
// parameters, with the body queued for analysis
Symbol* Sema::instantiateBoundFunctionTemplate(Symbol* tmpl, std::map<std::string, const Type*>& bind, std::map<std::string, int64>& ints)
{
    std::map<std::string, Symbol*> members;   // pointer-to-member arguments, given by instantiateFunctionTemplate
    members.swap(m_boundMembers);
    cxx::Decl* decl = tmpl->declAst;
    if (!decl) return 0;
    std::string key = "<";
    for (size_t i = 0; i < tmpl->templateParams.size(); ++i) {
        const std::string& pn = tmpl->templateParams[i]->name;
        if (i) key += ", ";
        if (bind.count(pn)) key += bind[pn]->text();
        else if (members.count(pn)) key += "&" + members[pn]->qualifiedName();
        else if (ints.count(pn)) { ints[pn] = fitConstant(ints[pn], valueParamType(tmpl->templateParams[i])); key += numText(ints[pn]); }   // in the parameter's type
        else return 0;                                   // not every parameter deduced
    }
    key += ">";
    std::map<std::string, Symbol*>::iterator it = tmpl->instantiations.find(key);
    if (it != tmpl->instantiations.end()) { if (!m_deferBodies) releaseBody(it->second); return it->second; }
    Scope* parent = tmpl->ownerClass ? tmpl->ownerClass->members : (tmpl->scope && tmpl->scope->kind == Scope::TemplateParams ? tmpl->scope->parent : tmpl->scope);
    Scope* iscope = m_prog.newScope(Scope::Instantiation, parent, tmpl);
    // a friend function template defined in a class is in the lexical scope of that class (11.4/5): the unqualified
    // names of its body find the class's members, while the specialisation stays a function of the namespace
    Scope* lexical = tmpl->templateParams.empty() ? 0 : tmpl->templateParams[0]->scope;   // the template parameter scope
    // (and, the class being an instantiation of a class template, that template's arguments and the injected class name)
    if (!tmpl->ownerClass && lexical && lexical->parent && lexical->parent->kind == Scope::Class && decl->kind == cxx::Decl::Function && decl->spec.isFriend)
        for (Scope* ls = lexical->parent; ls && !ls->isNamespaceLike(); ls = ls->parent) iscope->usingDirectives.push_back(ls);
    for (size_t i = 0; i < tmpl->templateParams.size(); ++i) {
        const std::string& pn = tmpl->templateParams[i]->name;
        Symbol* b = m_prog.newSymbol(bind.count(pn) ? Symbol::Typedef : Symbol::Enumerator, pn, iscope);
        if (bind.count(pn)) b->type = bind[pn]; else if (members.count(pn)) bindMemberArg(b, members[pn]); else { b->type = valueParamType(tmpl->templateParams[i]); b->hasConstValue = true; b->constValue = ints[pn]; }
    }
    cxx::Decl* copy = cxx::cloneDecl(decl, nodeArena());   // annotations belong to this instantiation
    if (copy->kind != cxx::Decl::Function) copy->declarators.resize(1);
    cxx::Declarator* dcopy = copy->kind == cxx::Decl::Function ? copy->declarator : copy->declarators[0].decl;
    // the instantiation is declared in the instantiation scope under the class (or namespace): a member template
    // defined out of class ("Box<int>::conv") drops the qualifier of its definition
    if (dcopy->name.parts.size() > 1) { cxx::NameComponent last = dcopy->name.parts.back(); dcopy->name.parts.clear(); dcopy->name.parts.push_back(last); dcopy->name.global = false; }
    dcopy->name.parts.back().ident = tmpl->name + key;
    dcopy->name.parts.back().hasTemplateArgs = false;
    // substitution: a parameter or result type that does not exist for these arguments (typename T::type with no
    // such member) is no error, the template is just not a candidate (14.8.2/2, SFINAE)
    const size_t diagMark = m_diags.size();
    const std::set<std::string> savedUnknown = m_reportedUnknown;
    // (no access check of the member types the signature names: an error here would be a failed substitution, and
    // the specialisation that might be their friend does not exist yet)
    const bool savedTypeAccess = m_typeAccess;
    m_typeAccess = false;
    const Type* base = typeOf(copy->spec, iscope);
    std::vector<Symbol*> params;
    const Type* ft = applyDeclarator(base, *dcopy, iscope, &params);
    m_typeAccess = savedTypeAccess;
    bool substitutionFailed = false;
    if (ft && ft->kind == Type::Function) {
        for (size_t k = 0; k < ft->params.size(); ++k) if (typeHasError(ft->params[k])) substitutionFailed = true;
        if (copy->spec.hasType() && typeHasError(ft->inner)) substitutionFailed = true;   // a constructor template has no result type
    }
    if (substitutionFailed) { m_diags.resize(diagMark); m_reportedUnknown = savedUnknown; return 0; }
    Symbol* fn = declareFunction(copy, dcopy, copy->spec, iscope, cxx::AccessPublic, ft, params);
    if (!fn) return 0;
    fn->instantiatedFrom = tmpl;
    fn->ownerClass = tmpl->ownerClass;
    fn->isDependentContext = false;
    // a conversion function template's specialisation is named as cl spells it, "operator<int> int&": declareFunction
    // named every one "operator U&", and the code generator told them apart by name (row G100)
    if (tmpl->isConversion && fn->isConversion && fn->type && fn->type->kind == Type::Function && fn->type->inner) fn->name = "operator" + key + " " + fn->type->inner->text();
    if (tmpl->ownerClass && tmpl->name == tmpl->ownerClass->ctorName()) {
        // a constructor template: declared in the instantiation scope, so declareFunction did not see the class
        fn->isConstructor = true;
        fn->type = m_types.function(m_types.basic(Type::Void), fn->type->params, fn->type->variadic, fn->type->constMethod);
    }
    for (size_t i = 0; i < tmpl->templateParams.size(); ++i) {
        const std::string& pn = tmpl->templateParams[i]->name;
        fn->templateArgs.push_back(bind.count(pn) ? bind[pn] : 0);
        fn->templateIntArgs.push_back(ints.count(pn) ? ints[pn] : 0);
        fn->templateSymArgs.push_back(members.count(pn) ? members[pn] : 0);
    }
    tmpl->instantiations[key] = fn;
    ++m_stats.functionInstantiations;
    if (copy->kind == cxx::Decl::Function) {
        fn->hasBody = true; fn->definition = copy;
        PendingBody pb; pb.fn = fn; pb.def = copy; pb.scope = iscope;
        // (the candidate of an operator is queued once it is used: releaseBody)
        // (and, like a tentatively analysed one, is generated only when it is used: isLazyInstantiation)
        if (m_deferBodies) { m_deferred[fn] = pb; fn->isLazyInstantiation = true; } else queueBody(pb);
    }
    return fn;
}

// t, or a part of it, is the error type (a substitution that failed)
bool Sema::typeHasError(const Type* t)
{
    if (!t) return false;
    if (t->kind == Type::Error) return true;
    if (t->inner && typeHasError(t->inner)) return true;
    for (size_t i = 0; i < t->params.size(); ++i) if (typeHasError(t->params[i])) return true;
    return false;
}

// partial ordering of function templates (14.5.5.2): a is at least as specialised as b when every parameter of b
// can be deduced from a's parameter types with a's template parameters replaced by unique types (a const in b's
// parameter needs a const in a's)
bool Sema::atLeastAsSpecialized(Symbol* a, Symbol* b)
{
    if (!a || !b || !a->declAst || !b->declAst) return false;
    cxx::Declarator* ad = a->declAst->kind == cxx::Decl::Function ? a->declAst->declarator : (a->declAst->declarators.empty() ? 0 : a->declAst->declarators[0].decl);
    cxx::Declarator* bd = b->declAst->kind == cxx::Decl::Function ? b->declAst->declarator : (b->declAst->declarators.empty() ? 0 : b->declAst->declarators[0].decl);
    if (!ad || !bd || !ad->isFunction() || !bd->isFunction()) return false;
    const cxx::DeclaratorPart* afp = ad->functionPart();
    const cxx::DeclaratorPart* bfp = bd->functionPart();
    // two conversion function templates are ordered by their conversion types (14.5.5.2/3), without their
    // references and top-level cv-qualifiers (14.8.2.4/2-3; row G100: "operator const U*()" is more specialised than
    // "operator U*()")
    const cxx::TypeId* act = conversionTypeId(a);
    const cxx::TypeId* bct = conversionTypeId(b);
    if (act || bct) {
        if (!act || !bct) return false;
        cxx::Param ap; ap.spec = act->spec; ap.decl = act->decl;
        cxx::Param bp; bp.spec = bct->spec;
        cxx::Declarator bdecl;
        if (bct->decl) bdecl = *bct->decl;
        // b's top-level cv-qualifiers go: those of its type, or of its outermost pointer (the reference is skipped by deduce)
        size_t top = bdecl.parts.size();
        while (top > 0 && (bdecl.parts[top - 1].kind == cxx::DeclaratorPart::Reference || bdecl.parts[top - 1].kind == cxx::DeclaratorPart::Paren)) --top;
        if (top == 0) { bp.spec.isConst = false; bp.spec.isVolatile = false; }
        else if (bdecl.parts[top - 1].kind == cxx::DeclaratorPart::Pointer || bdecl.parts[top - 1].kind == cxx::DeclaratorPart::MemberPointer) { bdecl.parts[top - 1].isConst = false; bdecl.parts[top - 1].isVolatile = false; }
        bp.decl = bct->decl ? &bdecl : 0;
        Scope* ascope = a->templateParams.empty() ? 0 : a->templateParams[0]->scope;
        Scope* unique = syntheticScope(a, ascope && ascope->parent ? ascope->parent : m_prog.global);
        const size_t diagMark = m_diags.size();
        const std::set<std::string> savedUnknown = m_reportedUnknown;
        const Type* at = typeOf(ap.spec, unique);
        if (ap.decl) at = applyDeclarator(at, *ap.decl, unique, 0);
        if (at->kind == Type::Reference) at = at->inner;
        at = m_types.unqualified(at);
        Scope* bscope = b->templateParams.empty() ? 0 : b->templateParams[0]->scope;
        std::map<std::string, const Type*> bb; std::map<std::string, int64> bi;
        const bool savedStrict = m_strictDeduce, savedArg = m_argDeduce;
        const std::set<std::string> savedFixed = m_fixedTemplateParams;
        m_strictDeduce = true; m_argDeduce = true; m_fixedTemplateParams.clear();
        const bool ok = !typeHasError(at) && deduce(&bp, at, bscope, bb, bi);
        m_strictDeduce = savedStrict; m_argDeduce = savedArg; m_fixedTemplateParams = savedFixed;
        m_diags.resize(diagMark); m_reportedUnknown = savedUnknown;
        return ok;
    }
    // 14.5.5.2/3: a member template ordered against a non-member one (an operator's candidates, row G166) has a first
    // parameter put in front of its own, a reference to its class with its cv
    const bool aMember = a->ownerClass && !a->isStatic && !a->isConstructor, bMember = b->ownerClass && !b->isStatic && !b->isConstructor;
    const size_t aOff = aMember && !bMember ? 1 : 0, bOff = bMember && !aMember ? 1 : 0;
    if (afp->params.size() + aOff != bfp->params.size() + bOff) return false;
    // (a's parameters unique: synthetic classes and values that nothing else spells and nothing emits, row G32; every
    // value was 1 and every class $unique<i>: f(Arr<T, N>) beside f(Arr<T, 1>) was ambiguous, and instantiations over
    // $unique0 were emitted)
    Scope* ascope = a->templateParams.empty() ? 0 : a->templateParams[0]->scope;
    Scope* unique = syntheticScope(a, ascope && ascope->parent ? ascope->parent : m_prog.global);
    Scope* bscope = b->templateParams.empty() ? 0 : b->templateParams[0]->scope;
    std::map<std::string, const Type*> bb; std::map<std::string, int64> bi;
    const size_t diagMark = m_diags.size();
    const bool savedStrict = m_strictDeduce;
    m_strictDeduce = true;
    bool ok = true;
    if (aOff) ok = !bfp->params.empty() && bfp->params[0] && deduce(bfp->params[0], m_types.reference(m_types.qualified(m_types.classType(a->ownerClass), afp->isConst, false)), bscope, bb, bi);
    for (size_t k = 0; k < afp->params.size() && ok; ++k) {
        const cxx::Param* ap = afp->params[k];
        const Type* at = typeOf(ap->spec, unique);
        if (ap->decl) at = applyDeclarator(at, *ap->decl, unique, 0);
        if (typeHasError(at)) { ok = false; break; }
        // (b's inserted first parameter names no template parameter of b: it is not used to order them, as cl does and
        // as CWG 1391 says; strict C++98 needs a's first parameter to be that class, and `template <class T, class U>
        // bool operator<(const SP<T>&, const SP<U>&)` beside `template <class U> bool SP<int>::operator<(const U&)
        // const` would be ambiguous: row G166's review)
        if (bOff && k == 0) continue;
        const size_t kb = k + aOff - bOff;
        if (kb >= bfp->params.size() || !bfp->params[kb] || !deduce(bfp->params[kb], at, bscope, bb, bi)) ok = false;
    }
    m_strictDeduce = savedStrict;
    m_diags.resize(diagMark);
    return ok;
}

namespace {

// 13.3.1.2/3: f has a parameter of an operand's enumeration type, or a reference to it, in that operand's place; and
// no parameter of an enumeration type takes an operand of another type (nothing converts to an enumeration
// implicitly, 4.5, 7.2/9: `A | 2` is the built-in operator beside `E operator|(E, E)`), no reference a volatile
// operand it is not volatile for (8.5.3/5)
bool enumOperandParameter(TypeTable& types, const Symbol* f, const std::vector<cxx::Expr*>& operands)
{
    if (!f->type || f->type->kind != Type::Function) return false;
    bool any = false;
    for (size_t a = 0; a < operands.size() && a < f->type->params.size(); ++a) {
        const Type* oq = operands[a]->semaType ? types.unref(operands[a]->semaType) : 0;
        const Type* ot = oq ? types.unqualified(oq) : 0;
        const Type* pq = f->type->params[a];
        const Type* pt = pq ? types.unqualified(types.unref(pq)) : 0;
        if (!ot || !pt) continue;
        if (pt->kind == Type::Enum && pt != ot) return false;
        if (oq->isVolatile && pq->kind == Type::Reference && pq->inner && !pq->inner->isVolatile) return false;
        if (ot->kind == Type::Enum && pt == ot) any = true;
    }
    return any;
}

} // namespace

// the built-in operator candidate `result operator@(params)` of 13.6, made once per signature: a function symbol in no
// scope and not among the program's symbols, never chosen as an expression's function (classOperator hands the
// operands back to the built-in operator instead) and never generated
Symbol* Sema::builtinOperator(const std::string& op, const Type* result, const std::vector<const Type*>& params)
{
    // (keyed by the types themselves: two enumerations of one name, one local, have one text; the review)
    std::ostringstream ks;
    ks << op << "(";
    for (size_t i = 0; i < params.size(); ++i) ks << (i ? "," : "") << static_cast<const void*>(params[i]);
    ks << ")";
    const std::string key = ks.str();
    std::map<std::string, Symbol*>::iterator it = m_builtins.find(key);
    if (it != m_builtins.end()) return it->second;
    Symbol* s = new Symbol;
    s->kind = Symbol::Function;
    s->name = "operator" + op;
    s->type = m_types.function(result, params, false, false);
    s->isBuiltin = true;
    s->isOperator = true;
    s->requiredParams = static_cast<int>(params.size());
    s->declSeq = -1;
    m_builtins[key] = s;
    return s;
}

// the types an operand reaches for the built-in candidates: its own (after the lvalue-to-rvalue, array-to-pointer and
// function-to-pointer conversions, without cv), or for a class operand the results of the non-template conversion
// functions of its class and its bases that are not hidden and that the object's cv allows (13.3.1.2/7; a conversion
// function template makes no built-in candidate, as for cl, row G100)
void Sema::reachableTypes(cxx::Expr* operand, std::vector<const Type*>& out)
{
    if (!operand || !operand->semaType) return;
    const Type* t = m_types.unref(operand->semaType);
    const Type* u = m_types.unqualified(t);
    std::vector<const Type*> found;
    if (u->kind == Type::Class && u->decl) {
        std::vector<Symbol*> fs;
        conversionFunctions(u->decl, std::vector<const Type*>(), fs, 0);
        for (size_t i = 0; i < fs.size(); ++i) {
            Symbol* f = fs[i];
            if (f->kind != Symbol::Function || !f->type || f->type->kind != Type::Function || !f->type->inner) continue;
            if (t->isConst && !f->type->constMethod) continue;
            found.push_back(m_types.unqualified(m_types.decay(m_types.unref(f->type->inner))));
        }
    } else found.push_back(m_types.unqualified(m_types.decay(t)));
    for (size_t i = 0; i < found.size(); ++i) if (std::find(out.begin(), out.end(), found[i]) == out.end()) out.push_back(found[i]);
}

// the modifiable lvalues an operand reaches, for the built-in ++ -- and compound assignments (13.6/3-5, /18-22): a
// non-class lvalue that is not const, its own type; a class operand, the referred-to types of the non-template
// conversion functions that return a reference to a non-const type (row G83: `++d` through `operator int&()`)
void Sema::lvalueReachableTypes(cxx::Expr* operand, std::vector<const Type*>& out)
{
    if (!operand || !operand->semaType) return;
    const Type* t = m_types.unref(operand->semaType);
    const Type* u = m_types.unqualified(t);
    if (u->kind == Type::Class && u->decl) {
        std::vector<Symbol*> fs;
        conversionFunctions(u->decl, std::vector<const Type*>(), fs, 0);
        for (size_t i = 0; i < fs.size(); ++i) {
            Symbol* f = fs[i];
            if (f->kind != Symbol::Function || !f->type || f->type->kind != Type::Function || !f->type->inner || f->type->inner->kind != Type::Reference) continue;
            if (t->isConst && !f->type->constMethod) continue;
            const Type* r = f->type->inner->inner;
            if (!r || r->isConst || r->kind == Type::Function || r->kind == Type::Array) continue;
            if (std::find(out.begin(), out.end(), r) == out.end()) out.push_back(r);   // volatile kept (13.6/3: VQ T&)
        }
    } else if (operand->semaLvalue && !t->isConst && t->kind != Type::Array && t->kind != Type::Function) {
        if (std::find(out.begin(), out.end(), t) == out.end()) out.push_back(t);
    }
}

namespace {

// 13.6/2: the promoted arithmetic types: the promoted integral types, float, double and long double
const Type* promotedArithmetic(TypeTable& types, const Type* t)
{
    if (!t || !t->isArithmetic()) return 0;
    return t->isFloating() ? types.unqualified(t) : types.promoted(t);
}

void addUnique(std::vector<const Type*>& v, const Type* t) { if (t && std::find(v.begin(), v.end(), t) == v.end()) v.push_back(t); }

} // namespace

// 13.6 per family, from the types the operands reach (13.3.1.2/3, /7): /12 the arithmetic operators and comparisons
// for each pair of promoted arithmetic types reached; /17 the integral ones (% & ^ | << >>) for promoted integral
// types (a floating type reached makes none: `x % 2` through operator double() is refused, as cl's C2676); /13 and /14
// a pointer to an object type plus or minus ptrdiff_t, the difference of two pointers; /15 the comparisons of two
// pointers of a type either operand reaches (a null pointer constant converts to it) and of two operands of one
// enumeration; /16 == and != of pointers to members; /23 ! && ||. A candidate with the parameter-type-list of a
// non-template non-member candidate is left out (13.3.1.2/3: `bool operator<(E, E)` is the user's)
void Sema::builtinCandidates(const std::string& op, const std::vector<cxx::Expr*>& operands, const std::vector<Symbol*>& nonMembers, std::vector<Symbol*>& out)
{
    std::vector<Symbol*> made;
    const Type* boolT = m_types.basic(Type::Bool);
    const Type* pd = m_types.ptrdiffType();
    if (operands.size() == 1) {
        if (op == "!") made.push_back(builtinOperator(op, boolT, std::vector<const Type*>(1, boolT)));
        // (stage 3, row G83) 13.6/8-10: unary + over the promoted arithmetic types and the pointers, - over the
        // promoted arithmetic ones, ~ over the promoted integral ones; /6, /7: * over the pointers to an object or a
        // function type
        if (op == "+" || op == "-" || op == "~" || op == "*") {
            std::vector<const Type*> r0;
            reachableTypes(operands[0], r0);
            for (size_t i = 0; i < r0.size(); ++i) {
                const Type* pa = promotedArithmetic(m_types, r0[i]);
                if (pa && op != "*" && (op != "~" || pa->isIntegral())) made.push_back(builtinOperator(op, pa, std::vector<const Type*>(1, pa)));
                if (r0[i]->kind == Type::Pointer && r0[i]->inner && (op == "+" || (op == "*" && m_types.unqualified(r0[i]->inner)->kind != Type::Void)))
                    made.push_back(builtinOperator(op, op == "*" ? m_types.reference(r0[i]->inner) : r0[i], std::vector<const Type*>(1, r0[i])));
            }
        }
        // /3-5: prefix ++ and -- over the modifiable lvalues of an arithmetic type (-- not of bool) and of a pointer to
        // an object type
        if (op == "++" || op == "--") {
            std::vector<const Type*> l0;
            lvalueReachableTypes(operands[0], l0);
            for (size_t i = 0; i < l0.size(); ++i) {
                const Type* u = m_types.unqualified(l0[i]);
                const bool ok = (u->isArithmetic() && u->kind != Type::Enum && !(op == "--" && u->kind == Type::Bool)) || (u->kind == Type::Pointer && u->inner && u->inner->kind != Type::Function && m_types.unqualified(u->inner)->kind != Type::Void);
                if (ok) made.push_back(builtinOperator(op, m_types.reference(l0[i]), std::vector<const Type*>(1, m_types.reference(l0[i]))));
            }
        }
    } else if (operands.size() == 2 && (op == "++" || op == "--")) {
        // the postfix forms, the literal 0 their second operand: VQ T operator++(VQ T&, int)
        std::vector<const Type*> l0;
        lvalueReachableTypes(operands[0], l0);
        for (size_t i = 0; i < l0.size(); ++i) {
            const Type* u = m_types.unqualified(l0[i]);
            const bool ok = (u->isArithmetic() && u->kind != Type::Enum && !(op == "--" && u->kind == Type::Bool)) || (u->kind == Type::Pointer && u->inner && u->inner->kind != Type::Function && m_types.unqualified(u->inner)->kind != Type::Void);
            std::vector<const Type*> ps; ps.push_back(m_types.reference(l0[i])); ps.push_back(m_types.basic(Type::Int));
            if (ok) made.push_back(builtinOperator(op, u, ps));
        }
    } else if (operands.size() == 2 && op == "[]") {
        // /13: T& operator[](T*, ptrdiff_t) and T& operator[](ptrdiff_t, T*) over the pointers to an object type
        std::vector<const Type*> r0, r1;
        reachableTypes(operands[0], r0);
        reachableTypes(operands[1], r1);
        for (size_t i = 0; i < r0.size(); ++i)
            if (r0[i]->kind == Type::Pointer && r0[i]->inner && r0[i]->inner->kind != Type::Function && m_types.unqualified(r0[i]->inner)->kind != Type::Void) {
                std::vector<const Type*> ps; ps.push_back(r0[i]); ps.push_back(pd);
                made.push_back(builtinOperator(op, m_types.reference(r0[i]->inner), ps));
            }
        for (size_t i = 0; i < r1.size(); ++i)
            if (r1[i]->kind == Type::Pointer && r1[i]->inner && r1[i]->inner->kind != Type::Function && m_types.unqualified(r1[i]->inner)->kind != Type::Void) {
                std::vector<const Type*> ps; ps.push_back(pd); ps.push_back(r1[i]);
                made.push_back(builtinOperator(op, m_types.reference(r1[i]->inner), ps));
            }
    } else if (operands.size() == 2 && op == "->*") {
        // /11: CV12 T& operator->*(CV1 C1*, CV2 T C2::*) where C1 is C2 or derived from it
        std::vector<const Type*> r0, r1;
        reachableTypes(operands[0], r0);
        reachableTypes(operands[1], r1);
        for (size_t i = 0; i < r0.size(); ++i) {
            if (r0[i]->kind != Type::Pointer || !r0[i]->inner) continue;
            const Type* c1 = m_types.unqualified(r0[i]->inner);
            if (c1->kind != Type::Class || !c1->decl) continue;
            for (size_t k = 0; k < r1.size(); ++k) {
                if (r1[k]->kind != Type::MemberPointer || !r1[k]->inner || !r1[k]->memberClass || r1[k]->memberClass->kind != Type::Class || !r1[k]->memberClass->decl) continue;
                Symbol* c2 = r1[k]->memberClass->decl;
                if (c1->decl != c2 && !derivesFrom(c1->decl, c2, 0)) continue;
                const Type* res = r1[k]->inner->kind == Type::Function ? r1[k]->inner : m_types.reference(m_types.qualified(r1[k]->inner, r0[i]->inner->isConst, r0[i]->inner->isVolatile));
                std::vector<const Type*> ps; ps.push_back(r0[i]); ps.push_back(r1[k]);
                made.push_back(builtinOperator(op, res, ps));
            }
        }
    } else if (operands.size() == 2 && op.size() >= 2 && op[op.size() - 1] == '=' && op != "==" && op != "!=" && op != "<=" && op != ">=" && op != "=") {
        // /18-22: the compound assignments whose left operand is no class (a class left operand takes no built-in
        // candidate: 13.3.1.2/4): VQ L& operator@=(VQ L&, R), the left operand's own type L (no user-defined
        // conversion and no temporary), R the promoted arithmetic types the right operand reaches; for + and - a
        // pointer L with ptrdiff_t; for % & ^ | << >> the integral ones
        const std::string bop = op.substr(0, op.size() - 1);
        const Type* lt0 = operands[0]->semaType ? m_types.unqualified(m_types.unref(operands[0]->semaType)) : 0;
        if (lt0 && lt0->kind != Type::Class) {
            std::vector<const Type*> l0, r1;
            lvalueReachableTypes(operands[0], l0);
            reachableTypes(operands[1], r1);
            const bool integralOp = bop == "%" || bop == "&" || bop == "^" || bop == "|" || bop == "<<" || bop == ">>";
            for (size_t i = 0; i < l0.size(); ++i) {
                const Type* u = m_types.unqualified(l0[i]);
                if (u->kind == Type::Enum) continue;
                if (u->isArithmetic() && (!integralOp || u->isIntegral()))
                    for (size_t k = 0; k < r1.size(); ++k) {
                        const Type* pa = promotedArithmetic(m_types, r1[k]);
                        if (!pa || (integralOp && !pa->isIntegral())) continue;
                        std::vector<const Type*> ps; ps.push_back(m_types.reference(l0[i])); ps.push_back(pa);
                        made.push_back(builtinOperator(op, m_types.reference(l0[i]), ps));
                    }
                if (u->kind == Type::Pointer && (bop == "+" || bop == "-") && u->inner && u->inner->kind != Type::Function && m_types.unqualified(u->inner)->kind != Type::Void) {
                    std::vector<const Type*> ps; ps.push_back(m_types.reference(l0[i])); ps.push_back(pd);
                    made.push_back(builtinOperator(op, m_types.reference(l0[i]), ps));
                }
            }
        }
    } else if (operands.size() == 2) {
        if (op == "&&" || op == "||") made.push_back(builtinOperator(op, boolT, std::vector<const Type*>(2, boolT)));
        const bool arith = op == "*" || op == "/" || op == "+" || op == "-";
        const bool compare = op == "<" || op == ">" || op == "<=" || op == ">=" || op == "==" || op == "!=";
        const bool integral = op == "%" || op == "&" || op == "^" || op == "|" || op == "<<" || op == ">>";
        if (arith || compare || integral) {
            std::vector<const Type*> r0, r1;
            reachableTypes(operands[0], r0);
            reachableTypes(operands[1], r1);
            std::vector<const Type*> a0, a1, p0, p1, ptrs, mptrs, enums;
            for (size_t i = 0; i < r0.size(); ++i) {
                const Type* pa = promotedArithmetic(m_types, r0[i]);
                if (pa && (!integral || pa->isIntegral())) addUnique(a0, pa);
                if (r0[i]->kind == Type::Pointer) { addUnique(p0, r0[i]); addUnique(ptrs, r0[i]); }
                if (r0[i]->kind == Type::MemberPointer) addUnique(mptrs, r0[i]);
            }
            for (size_t i = 0; i < r1.size(); ++i) {
                const Type* pa = promotedArithmetic(m_types, r1[i]);
                if (pa && (!integral || pa->isIntegral())) addUnique(a1, pa);
                if (r1[i]->kind == Type::Pointer) { addUnique(p1, r1[i]); addUnique(ptrs, r1[i]); }
                if (r1[i]->kind == Type::MemberPointer) addUnique(mptrs, r1[i]);
                if (r1[i]->kind == Type::Enum && std::find(r0.begin(), r0.end(), r1[i]) != r0.end()) addUnique(enums, r1[i]);
            }
            for (size_t i = 0; i < a0.size(); ++i)
                for (size_t k = 0; k < a1.size(); ++k) {
                    std::vector<const Type*> ps; ps.push_back(a0[i]); ps.push_back(a1[k]);
                    const Type* res = compare ? boolT : (op == "<<" || op == ">>") ? a0[i] : m_types.arithmeticResult(a0[i], a1[k]);
                    made.push_back(builtinOperator(op, res, ps));
                }
            if (op == "+" || op == "-")
                for (size_t i = 0; i < p0.size(); ++i) {
                    if (!p0[i]->inner || p0[i]->inner->kind == Type::Function || m_types.unqualified(p0[i]->inner)->kind == Type::Void) continue;
                    std::vector<const Type*> ps; ps.push_back(p0[i]); ps.push_back(pd);
                    made.push_back(builtinOperator(op, p0[i], ps));
                }
            if (op == "+")
                for (size_t i = 0; i < p1.size(); ++i) {
                    if (!p1[i]->inner || p1[i]->inner->kind == Type::Function || m_types.unqualified(p1[i]->inner)->kind == Type::Void) continue;
                    std::vector<const Type*> ps; ps.push_back(pd); ps.push_back(p1[i]);
                    made.push_back(builtinOperator(op, p1[i], ps));
                }
            if (op == "-" || compare)
                for (size_t i = 0; i < ptrs.size(); ++i) {
                    const bool object = ptrs[i]->inner && ptrs[i]->inner->kind != Type::Function && m_types.unqualified(ptrs[i]->inner)->kind != Type::Void;
                    if (op == "-" && !object) continue;
                    made.push_back(builtinOperator(op, op == "-" ? pd : boolT, std::vector<const Type*>(2, ptrs[i])));
                }
            if (op == "==" || op == "!=")
                for (size_t i = 0; i < mptrs.size(); ++i) made.push_back(builtinOperator(op, boolT, std::vector<const Type*>(2, mptrs[i])));
            if (compare)
                for (size_t i = 0; i < enums.size(); ++i) made.push_back(builtinOperator(op, boolT, std::vector<const Type*>(2, enums[i])));
        }
    }
    for (size_t i = 0; i < made.size(); ++i) {
        bool same = std::find(out.begin(), out.end(), made[i]) != out.end();
        for (size_t k = 0; k < nonMembers.size() && !same; ++k) {
            const Symbol* n = nonMembers[k];
            same = n->kind == Symbol::Function && !n->instantiatedFrom && n->type && n->type->kind == Type::Function && n->type->params == made[i]->type->params;
        }
        if (!same) out.push_back(made[i]);
    }
}

// 13.3.1.2/3: the non-member candidates of an operator are found by unqualified lookup in the expression's context
// with the member functions ignored: the class scopes on the way are passed over (row G166: inside a member function
// of a class with an operator@ of its own the lookup stopped at the class, and the namespace's operators were left to
// argument-dependent lookup); the first enclosing scope that declares a non-member of that name ends it
void Sema::lookupOperatorFunctions(const std::string& name, Scope* from, std::vector<Symbol*>& out)
{
    for (Scope* s = from; s; s = s->parent) {
        if (s->kind == Scope::Class) continue;
        std::vector<Symbol*> found;
        std::set<Scope*> seen;
        lookupInScope(s, name, false, found, seen);
        bool any = false;
        for (size_t i = 0; i < found.size(); ++i)
            if ((found[i]->kind == Symbol::Function || found[i]->kind == Symbol::FunctionTemplate) && !found[i]->ownerClass) { out.push_back(found[i]); any = true; }
        if (any) return;
    }
}

Symbol* Sema::classOperator(const std::string& op, cxx::Expr* e, const std::vector<cxx::Expr*>& operands, Scope* in, const Type*& result)
{
    // 13.3.1.2/3: the member candidates of the first operand's class and the non-member candidates of ordinary and
    // argument-dependent lookup are one set, resolved in one overload resolution with the first operand as the
    // members' implied object argument (row G166: the members were resolved first, and a viable one was taken however
    // much better a non-member was)
    // (an operand of type void is no argument: `(nothing(), e)` deduced T = void for `operator,(T, E)`)
    for (size_t a = 0; a < operands.size(); ++a) if (operands[a]->semaType && m_types.unref(operands[a]->semaType)->kind == Type::Void) return 0;
    const Type* lt = m_types.unref(operands[0]->semaType);
    std::string name = "operator" + op;
    std::vector<Symbol*> members;
    if (lt && lt->kind == Type::Class && lt->decl) {
        std::vector<Symbol*> found;
        lookupMember(lt->decl, name, found);
        for (size_t i = 0; i < found.size(); ++i) if ((found[i]->kind == Symbol::Function || found[i]->kind == Symbol::FunctionTemplate) && !found[i]->isStatic) members.push_back(found[i]);
    }
    std::vector<Symbol*> free;
    // (operator= is a member always, 13.5.3)
    if (op != "=") {
        std::vector<Symbol*> cands;
        lookupOperatorFunctions(name, in, cands);
        // argument-dependent lookup: the namespaces associated with the operands' types (those of the classes, their
        // bases and template arguments; in-class friend definitions among the functions found)
        adlCandidates(name, operands, 0, cands);
        for (size_t i = 0; i < cands.size(); ++i) if ((cands[i]->kind == Symbol::Function || cands[i]->kind == Symbol::FunctionTemplate) && !cands[i]->ownerClass) free.push_back(cands[i]);
    }
    // when no operand is of class type (an enumeration operand: row G170), a non-member candidate is one with a
    // parameter of an operand's enumeration type or a reference to it in that operand's place (13.3.1.2/3); a
    // template's specialisation is checked once it is deduced
    bool anyClass = false;
    for (size_t a = 0; a < operands.size(); ++a) { const Type* ot = operands[a]->semaType ? m_types.unref(operands[a]->semaType) : 0; if (ot && ot->kind == Type::Class) anyClass = true; }
    if (!anyClass) {
        // and one declared before the expression (3.4.1): function bodies are analysed after the unit's declarations,
        // so an operator function declared after the definition of the function the expression is in is left out
        // (`a = (E)(a | b);` in an operator|= written before operator| is the built-in |; Symbol::defSeq); in
        // an instantiation's body the ones declared up to the instantiation are found (14.6.4.2); a namespace-scope
        // variable's initialiser sees those declared before the variable; a declaration in a block scope and what
        // an instantiation declares (a friend defined in a class template) come later and are seen
        const int seen = m_currentFunction ? m_currentFunction->defSeq : m_initSeq;
        std::vector<Symbol*> kept;
        for (size_t i = 0; i < free.size(); ++i) {
            if (seen >= 0 && free[i]->declSeq >= seen && free[i]->declSeq < m_declSeqEnd) continue;
            if (free[i]->kind == Symbol::FunctionTemplate || enumOperandParameter(m_types, free[i], operands)) kept.push_back(free[i]);
        }
        free.swap(kept);
    }
    // (no operand of class type and no user-declared candidate: the built-in operator, as before)
    if (!anyClass && members.empty() && free.empty()) return 0;
    std::vector<Symbol*> cands(members);
    cands.insert(cands.end(), free.begin(), free.end());
    // the built-in candidates of 13.6 (row G167: a user-declared operator was called through two user-defined
    // conversions where the built-in one needs one, `1 + i` with `operator+(const L&, int)` beside `I::operator int()`,
    // and `bb || t` did not short-circuit); `,`, unary & and -> have none (13.3.1.2/9)
    builtinCandidates(op, operands, free, cands);
    if (cands.empty()) return 0;
    std::vector<cxx::Expr*> args(operands);
    std::string what = name;
    if (!free.empty() || members.empty()) what = name; else what = lt->decl->name + "::" + name;
    Symbol* f = resolveOverload(cands, args, 0, 0, in, e->loc, what, ReportAmbiguous, 0, 0, true);
    if (!f) return 0;
    if (f->isBuiltin) {
        // the built-in operator: the operands converted to its parameters through conversion functions take their
        // places (wrapped in their calls, typed by their results), and the caller applies the built-in operator to
        // them; an operand whose conversion to the parameter is ambiguous makes the expression ill-formed (13.3.3.1/10)
        for (size_t a = 0; a < args.size(); ++a) {
            if (args[a] != operands[a] && a < e->kids.size() && e->kids[a] == operands[a]) e->kids[a] = args[a];
            const Type* ot = operands[a]->semaType ? m_types.unqualified(m_types.unref(operands[a]->semaType)) : 0;
            if (ot && ot->kind == Type::Class && a < f->type->params.size()) {
                const bool savedNoTemplates = m_noConversionTemplates;
                if (!logicalBuiltin(f)) m_noConversionTemplates = true;
                Conversion c = convert(operands[a], f->type->params[a], in);
                m_noConversionTemplates = savedNoTemplates;
                if (c.tied) error(e->loc, "S106", "ambiguous conversion from " + ot->text() + " to " + f->type->params[a]->text() + " for the built-in " + name);
            }
        }
        return 0;
    }
    const bool member = f->ownerClass && !f->isStatic;
    if (!member && !anyClass && !enumOperandParameter(m_types, f, operands)) return 0;
    // an operand converted through a conversion function is wrapped as a call's argument is: the wrapped node takes the
    // operand's place in the expression (row G145: `o << n` passed n's bytes as the int)
    for (size_t a = 0; a < args.size(); ++a) if (args[a] != operands[a] && a < e->kids.size() && e->kids[a] == operands[a]) e->kids[a] = args[a];
    // an operator function is a member like the others (11/4): checked once it is chosen, through the object's class
    // (11.5)
    if (member && !f->isImplicit && lt && lt->kind == Type::Class) accessCheck(f, e->loc, in, lt->decl);
    result = resultOfCall(f);
    return f;
}

// a non-static data member named alone in a member function is this->m (9.3.1/3): in a const member function an
// object of the const class, so the member is const too (9.3.2/1, 5.2.5/4), unless it is mutable or a reference
// (row G52: f(1), f.m(1), pick(f), f[1] chose the non-const overloads)
const Type* Sema::implicitMemberType(const Symbol* s)
{
    if (!s->type || !s->ownerClass || s->isStatic || s->isMutable || s->type->kind == Type::Reference) return s->type;
    if (!m_currentFunction || m_currentFunction->isStatic || !m_currentFunction->type || !m_currentFunction->type->constMethod) return s->type;
    return m_types.qualified(s->type, true, false);
}

const Type* Sema::exprName(cxx::Expr* e, Scope* in)
{
    std::vector<Symbol*> all;
    Symbol* s = resolveName(e->name, in, false, &all);
    if (!s) {
        ++m_stats.namesUnresolved;
        std::string text = e->name.text();
        // a member of an instantiation no partial specialisation was chosen for (row G32)
        if (e->name.parts.size() > 1) { cxx::QualifiedName q = e->name; q.parts.pop_back(); const size_t mark = m_diags.size(); const Type* qt = namedType(q, in, "", e->loc); m_diags.resize(mark); if (qt && ambiguousClassUse(qt, e->loc)) return m_types.error(); }
        if (!m_reportedUnknown.count(text)) { m_reportedUnknown.insert(text); error(e->loc, "S101", "undeclared identifier '" + text + "'"); }
        return m_types.error();
    }
    ++m_stats.namesResolved;
    if (s->memberArg) {
        // a template parameter bound to a pointer to member (template <int P::*M>, M = &P::a): the expression is
        // &P::a, the member named with its class, already resolved
        Symbol* m = s->memberArg;
        cxx::Expr* n = nodeArena().expr(cxx::Expr::Name, e->loc);
        cxx::NameComponent cls; cls.ident = m->ownerClass->name;
        cxx::NameComponent mem; mem.ident = m->name;
        n->name.parts.push_back(cls); n->name.parts.push_back(mem);
        n->semaSym = m; n->semaType = m->type; n->semaLvalue = true;
        e->kind = cxx::Expr::Unary; e->text = "&"; e->name = cxx::QualifiedName(); e->kids.clear(); e->kids.push_back(n);
        return exprUnary(e, in);
    }
    e->semaSym = s;
    if (ambiguousMemberName(e->name, s, in, e->loc)) return m_types.error();
    if (e->name.parts.size() > 2) qualifierAccess(e->name, in, e->loc);   // "A::Priv::value": Priv is named in A
    if (s->kind == Symbol::Variable || s->kind == Symbol::Enumerator) {
        // a static member or an enumerator named with a qualifier is named in the qualifier's class (11.2)
        Symbol* naming = 0;
        if (e->name.parts.size() > 1 && (s->isStatic || s->kind == Symbol::Enumerator)) { Scope* q = scopeForQualifier(e->name, in); if (q && q->kind == Scope::Class && q->owner) naming = q->owner; }
        accessCheck(s, e->loc, in, naming);
    }
    switch (s->kind) {
    case Symbol::Variable:
        e->semaLvalue = true;
        s->isUsed = true;
        if (s->hasConstValue) { e->semaConst = true; e->semaValue = s->constValue; }
        return implicitMemberType(s);
    case Symbol::Enumerator:
        e->semaConst = true; e->semaValue = s->constValue;
        return s->type;
    case Symbol::Function: case Symbol::FunctionTemplate:
        // an overload set: the call (or the address-of) chooses; until then the first declaration's type
        e->semaLvalue = true;
        if (e->name.parts.back().hasTemplateArgs) {
            // a template-id that names one specialisation is that function wherever it is used: passed, assigned, cast,
            // called through its address, given to a deduced parameter (row G224)
            if (Symbol* one = specializationNamed(e->name, all, in)) {
                e->semaSym = one;
                noteUse(one);
                return one->type ? one->type : m_types.error();
            }
        }
        return s->type ? s->type : m_types.error();
    case Symbol::TemplateParam:
        if (s->type && s->type->kind == Type::Dependent) return s->type;
        e->semaConst = s->hasConstValue; e->semaValue = s->constValue;
        return s->type ? s->type : m_types.basic(Type::Int);
    case Symbol::Class: case Symbol::Typedef: case Symbol::Enum: case Symbol::ClassTemplate:
        // a type used where a value is expected: the caller (call / cast) handles it; here it is an error
        return s->kind == Symbol::Typedef ? s->type : s->kind == Symbol::Class ? m_types.classType(s) : s->kind == Symbol::Enum ? m_types.enumType(s) : m_types.error();
    default: return m_types.error();
    }
}

const Type* Sema::exprMember(cxx::Expr* e, Scope* in)
{
    const Type* ot = expr(e->kids[0], in);
    const Type* t = m_types.unref(ot);
    if (e->arrowMember) {
        // operator->: the object becomes the operand of a unary node that calls it and yields the pointer; applied
        // again while the result is a class with operator-> (13.5.6: until a pointer comes out)
        for (int depth = 0; depth < 32 && t->kind == Type::Class && t->decl; ++depth) {
            std::vector<Symbol*> ops; lookupMember(t->decl, "operator->", ops);
            if (ops.empty()) break;
            cxx::Expr* w = nodeArena().expr(cxx::Expr::Unary, e->kids[0]->loc);
            w->text = "->";
            w->kids.push_back(e->kids[0]);
            w->semaSym = ops[0];
            w->semaType = resultOfCall(ops[0]);
            noteUse(ops[0]);
            accessCheck(ops[0], e->loc, in, t->decl);
            e->kids[0] = w;
            t = m_types.unref(w->semaType);
        }
        if (t->kind != Type::Pointer) { if (t->kind != Type::Error && t->kind != Type::Dependent) error(e->loc, "S117", "'->' applied to a non-pointer of type " + t->text()); return t->kind == Type::Dependent ? t : m_types.error(); }
        t = t->inner;
    }
    if (t->kind == Type::Dependent || t->kind == Type::Error) return t;
    const std::string& name = e->name.parts.back().ident;
    bool destructorName = !name.empty() && name[0] == '~';
    if (t->kind != Type::Class || !t->decl) {
        // p->~T() on a scalar: a pseudo-destructor call, nothing to resolve
        if (destructorName) return m_types.function(m_types.basic(Type::Void), std::vector<const Type*>(), false, false);
        error(e->loc, "S112", "member access on a non-class type " + t->text());
        return m_types.error();
    }
    Symbol* cls = t->decl;
    if (!cls->isDefinition) { if (!ambiguousClassUse(cls->type, e->loc)) error(e->loc, "S113", "incomplete class '" + cls->qualifiedName() + "'"); return m_types.error(); }
    classNeeded(t);
    std::vector<Symbol*> out;
    if (destructorName) lookupMember(cls, "~" + cls->ctorName(), out);   // however the type was spelled (a typedef, a template parameter)
    else if (e->name.parts.size() > 1) { Scope* q = scopeForQualifier(e->name, cls->members); if (q && q->kind == Scope::Class) lookupMember(q->owner, name, out); }
    else lookupMember(cls, name, out);
    if (out.empty()) {
        ++m_stats.namesUnresolved;
        std::string key = cls->qualifiedName() + "::" + name;
        if (!m_reportedUnknown.count(key)) { m_reportedUnknown.insert(key); error(e->loc, "S102", "'" + cls->qualifiedName() + "' has no member '" + name + "'"); }
        return m_types.error();
    }
    ++m_stats.namesResolved;
    Symbol* s = out[0];
    e->semaSym = s;
    if (!destructorName && (s->kind == Symbol::Variable || s->kind == Symbol::Function || s->kind == Symbol::FunctionTemplate)) {
        // a non-static member of a base held more than once, or declarations from different bases that do not hide
        // one another (10.2/2, cl C2385); the class that names the member is the qualifier's ("d.B::a") or the object's
        Symbol* naming = cls;
        if (e->name.parts.size() > 1) { Scope* q = scopeForQualifier(e->name, cls->members); if (q && q->kind == Scope::Class && q->owner) naming = q->owner; }
        bool ambiguous = memberLookupAmbiguous(naming, name);
        bool nonStatic = false;
        for (size_t k = 0; k < out.size(); ++k) if (!out[k]->isStatic && out[k]->kind != Symbol::Enumerator) nonStatic = true;
        if (!ambiguous && nonStatic && s->ownerClass && naming != s->ownerClass && baseSubobjects(naming, s->ownerClass) > 1) ambiguous = true;
        // the object's own class must hold the naming class once ("d.B::a" with two B in d)
        if (!ambiguous && nonStatic && naming != cls && baseSubobjects(cls, naming) > 1) ambiguous = true;
        if (ambiguous) { error(e->loc, "S144", "ambiguous access of '" + name + "' in '" + cls->qualifiedName() + "' (cl C2385)"); e->semaSym = 0; return m_types.error(); }
    }
    if (s->kind == Symbol::Variable || s->kind == Symbol::Enumerator) accessCheck(s, e->loc, in, cls);
    if (s->kind == Symbol::Variable) {
        e->semaLvalue = true;
        if (s->hasConstValue) { e->semaConst = true; e->semaValue = s->constValue; }
        const Type* ft = s->type;
        if (!s->isStatic && !s->isMutable && ft->kind != Type::Reference) ft = m_types.qualified(ft, t->isConst, t->isVolatile);
        return ft;
    }
    if (s->kind == Symbol::Enumerator) { e->semaConst = true; e->semaValue = s->constValue; return s->type; }
    if (s->kind == Symbol::Function || s->kind == Symbol::FunctionTemplate) { e->semaLvalue = true; return s->type ? s->type : m_types.error(); }
    return s->kind == Symbol::Typedef ? s->type : m_types.error();
}

const Type* Sema::exprCall(cxx::Expr* e, Scope* in)
{
    // "(f)(x)", "(e.scale)(x)": the parentheses do not change what is called
    // (but argument-dependent lookup is for an unqualified name that is the postfix-expression itself, 3.4.2/1)
    const bool parenthesised = e->kids[0]->kind == cxx::Expr::Paren;
    while (e->kids[0]->kind == cxx::Expr::Paren && e->kids[0]->kids.size() == 1) e->kids[0] = e->kids[0]->kids[0];
    cxx::Expr* callee = e->kids[0];
    std::vector<Symbol*> cands;
    cxx::Expr* thisExpr = 0;
    const Type* objectType = 0;
    std::string what;
    if (callee->kind == cxx::Expr::Name) {
        Symbol* s = resolveName(callee->name, in, false, &cands);
        if (s && s->kind == Symbol::Variable) s->isUsed = true;
        if (s && callee->name.parts.size() > 2) qualifierAccess(callee->name, in, callee->loc);
        what = callee->name.text();
        // argument-dependent lookup (3.4.2): the functions of the namespaces associated with the arguments' types
        // join the candidates, unless ordinary lookup found a class member, a block-scope declaration or something
        // that is not a function (then only those count)
        bool adl = callee->name.parts.size() == 1 && !callee->name.global && !parenthesised;
        for (size_t k = 0; k < cands.size() && adl; ++k) {
            Symbol* c = cands[k];
            if ((c->kind != Symbol::Function && c->kind != Symbol::FunctionTemplate) || c->ownerClass || c->isLocal || !c->scope || !c->scope->isNamespaceLike()) adl = false;
        }
        if (adl) {
            for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in);
            adlCandidates(callee->name.last(), e->kids, 1, cands);
            if (!s && !cands.empty()) s = cands[0];
        }
        if (!s) {
            for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in);
            ++m_stats.namesUnresolved;
            if (!m_reportedUnknown.count(what)) { m_reportedUnknown.insert(what); error(e->loc, "S103", "call to undeclared function '" + what + "'"); }
            return m_types.error();
        }
        if (ambiguousMemberName(callee->name, s, in, e->loc)) {
            for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in);
            return m_types.error();
        }
        if (s->kind == Symbol::Class) {
            // a function with the same name as a class hides the class in a call ("stat(path, &st)")
            std::vector<Symbol*> fns;
            for (size_t k = 0; k < cands.size(); ++k) if (cands[k]->kind == Symbol::Function || cands[k]->kind == Symbol::FunctionTemplate) fns.push_back(cands[k]);
            if (!fns.empty()) { s = fns[0]; cands = fns; }
        }
        if (s->kind == Symbol::Class || s->kind == Symbol::Typedef || s->kind == Symbol::ClassTemplate) {
            // T(args): a functional cast / constructor call the parser could not tell from a call ("M::value_type(k, v)"
            // with M a typedef of a class): the node becomes the functional cast, its operands the arguments
            const Type* t = s->kind == Symbol::Typedef ? s->type : s->kind == Symbol::Class ? m_types.classType(s) : namedType(callee->name, in, "", e->loc);
            e->kids.erase(e->kids.begin());
            e->kind = cxx::Expr::FunctionalCast;
            e->type = 0;
            return exprCast(e, in, t, true);
        }
        if (s->kind == Symbol::Variable) {
            // a function pointer, or a class with operator()
            const Type* vt = m_types.unref(s->type);
            callee->semaSym = s; callee->semaType = s->type;
            if (vt->kind == Type::Pointer && vt->inner->kind == Type::Function) { for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in); noteCtorArguments(e->kids, 1, vt->inner, in); promoteVariadic(e->kids, 1, vt->inner); return vt->inner->inner; }
            // a reference to a function ("int (&cb)(int)"): called as the function it refers to (5.2.2/1)
            if (vt->kind == Type::Function && s->type->kind == Type::Reference) { for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in); noteCtorArguments(e->kids, 1, vt, in); promoteVariadic(e->kids, 1, vt); return vt->inner; }
            if (vt->kind == Type::Class && vt->decl) { cands.clear(); lookupMember(vt->decl, "operator()", cands); thisExpr = callee; objectType = m_types.unref(implicitMemberType(s)); what = vt->decl->name + "::operator()"; }
            else { for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in); if (vt->kind != Type::Dependent && vt->kind != Type::Error) error(e->loc, "S118", "'" + what + "' is not a function"); return m_types.error(); }
        }
        // a member function called from within a member function: the implicit this
        // (any non-static member function or member template among the candidates: the first may be a template or
        // static, "template<class T> int u(T) const; int u(int);")
        bool memberCands = false;
        for (size_t k = 0; k < cands.size() && !memberCands; ++k)
            memberCands = cands[k]->ownerClass && (cands[k]->kind == Symbol::Function || cands[k]->kind == Symbol::FunctionTemplate) && !cands[k]->isStatic;
        if (!thisExpr && memberCands && m_currentClass) {
            thisExpr = callee;
            // *this: const in a const member function (9.3.2/1)
            objectType = m_types.classType(m_currentClass);
            if (m_currentFunction && m_currentFunction->type && m_currentFunction->type->constMethod) objectType = m_types.qualified(objectType, true, false);
        }
        // the callee's type is the function's (IrGen reads a named object's type from its symbol); the object's cv
        // goes to the overload resolution apart (row G52: const F cx; cx(2) chose the non-const operator())
        callee->semaType = cands.empty() ? m_types.error() : cands[0]->type;
    } else if (callee->kind == cxx::Expr::Member) {
        const Type* mt = exprMember(callee, in);
        Symbol* s = callee->semaSym;
        if (!s) {
            for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in);
            if (mt && mt->kind == Type::Function && !callee->name.parts.empty() && !callee->name.last().empty() && callee->name.last()[0] == '~') return m_types.basic(Type::Void);   // pseudo-destructor
            return m_types.error();
        }
        what = (callee->kids[0]->semaType ? m_types.unref(callee->kids[0]->semaType)->text() : std::string("?")) + "::" + callee->name.parts.back().ident;
        if (s->kind == Symbol::Function || s->kind == Symbol::FunctionTemplate) {
            const Type* ot = m_types.unref(callee->kids[0]->semaType);
            if (callee->arrowMember && ot && ot->kind == Type::Pointer) ot = ot->inner;
            if (ot && ot->kind == Type::Class && ot->decl) { if (callee->name.parts.size() > 1) { Scope* q = scopeForQualifier(callee->name, ot->decl->members); if (q && q->kind == Scope::Class) lookupMember(q->owner, s->name, cands); } else lookupMember(ot->decl, s->name, cands); }
            thisExpr = callee->kids[0];
        } else {
            // a data member: a function pointer (called through its value) or a class with operator()
            callee->semaType = mt;
            const Type* vt = m_types.unref(mt);
            // a reference to a function: its result is the function's (the call's type was the error type, read as an int)
            if (vt->kind == Type::Function) { for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in); noteCtorArguments(e->kids, 1, vt, in); promoteVariadic(e->kids, 1, vt); if (vt->inner->kind == Type::Reference) e->semaLvalue = true; return vt->inner; }
            if (vt->kind == Type::Pointer && vt->inner->kind == Type::Function) { for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in); noteCtorArguments(e->kids, 1, vt->inner, in); promoteVariadic(e->kids, 1, vt->inner); return vt->inner->inner; }
            if (vt->kind == Type::Class && vt->decl) { lookupMember(vt->decl, "operator()", cands); thisExpr = callee; }
            else { for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in); return vt->kind == Type::Dependent ? vt : m_types.error(); }
        }
    } else {
        const Type* ct = m_types.unref(expr(callee, in));
        for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in);
        if (ct->kind == Type::Pointer && ct->inner->kind == Type::Function) { noteCtorArguments(e->kids, 1, ct->inner, in); promoteVariadic(e->kids, 1, ct->inner); return ct->inner->inner; }
        if (ct->kind == Type::Function) { noteCtorArguments(e->kids, 1, ct, in); promoteVariadic(e->kids, 1, ct); return ct->inner; }
        if (ct->kind == Type::Class && ct->decl) { lookupMember(ct->decl, "operator()", cands); thisExpr = callee; what = "operator()"; }
        else { if (ct->kind != Type::Dependent && ct->kind != Type::Error) error(e->loc, "S118", "called object is not a function"); return ct->kind == Type::Dependent ? ct : m_types.error(); }
    }
    for (size_t a = 1; a < e->kids.size(); ++a) if (!e->kids[a]->semaType) expr(e->kids[a], in);
    const std::vector<cxx::TemplateArg>* explicitArgs = (callee->kind == cxx::Expr::Name || callee->kind == cxx::Expr::Member) && !callee->name.parts.empty() && callee->name.parts.back().hasTemplateArgs ? &callee->name.parts.back().templateArgs : 0;
    Symbol* f = resolveOverload(cands, e->kids, 1, thisExpr, in, e->loc, what, ReportAll, explicitArgs, objectType);
    if (!f) return m_types.error();
    e->semaSym = f;
    if (f->ownerClass) {
        // "obj.f()", "p->f()": the object's class (11.5)
        Symbol* through = 0;
        if (callee->kind == cxx::Expr::Member && !callee->kids.empty() && callee->kids[0]->semaType) {
            const Type* ot = m_types.unref(callee->kids[0]->semaType);
            if (callee->arrowMember && ot->kind == Type::Pointer) ot = ot->inner;
            if (ot->kind == Type::Class) through = ot->decl;
        }
        // "D::sf()": a static member function is named in the qualifier's class (11.2)
        else if (callee->kind == cxx::Expr::Name && callee->name.parts.size() > 1 && f->isStatic) { Scope* q = scopeForQualifier(callee->name, in); if (q && q->kind == Scope::Class && q->owner) through = q->owner; }
        accessCheck(f, e->loc, in, through);
    }
    const Type* r = resultOfCall(f);
    if (r->kind == Type::Reference) e->semaLvalue = true;
    // the temporary a call returns and the parameters it copies its arguments to are destroyed by the caller (12.2/1
    // holds even where the temporary is elided)
    else destructorAccess(r, e->loc, in);
    if (f->type && f->type->kind == Type::Function)
        for (size_t p = 0; p < f->type->params.size(); ++p) if (f->type->params[p]->kind != Type::Reference) destructorAccess(f->type->params[p], e->loc, in);
    return r;
}

// a class of namespace std by name (type_info, bad_cast), 0 when it is not declared (the header is not included)
Symbol* Sema::stdClass(const char* name)
{
    const std::vector<Symbol*>* ns = m_prog.global->find("std");
    if (!ns) return 0;
    for (size_t i = 0; i < ns->size(); ++i) {
        Symbol* n = (*ns)[i];
        if (n->kind != Symbol::Namespace || !n->members) continue;
        const std::vector<Symbol*>* v = n->members->find(name);
        if (v) for (size_t k = 0; k < v->size(); ++k) if ((*v)[k]->kind == Symbol::Class && (*v)[k]->isDefinition) return (*v)[k];
    }
    return 0;
}

// 5.2.7: dynamic_cast<T>(v) converts to a pointer or reference to a class, or to void*; a conversion to a base is
// static; anything else (a cast down or across, to void*) needs a polymorphic operand and, for a reference, the
// std::bad_cast it throws
bool Sema::dynamicCastCheck(cxx::Expr* e, const Type* to)
{
    const Type* vt = valueType(e->kids[0]);
    if (vt->kind == Type::Dependent || vt->kind == Type::Error) return true;
    const Type* srcClass = 0;
    const Type* target = 0;
    if (to->kind == Type::Pointer) {
        target = m_types.unqualified(to->inner);
        if (vt->kind != Type::Pointer) { error(e->loc, "S147", "dynamic_cast to a pointer needs a pointer operand, not " + vt->text()); return false; }
        srcClass = m_types.unqualified(vt->inner);
    } else if (to->kind == Type::Reference) {
        target = m_types.unqualified(to->inner);
        srcClass = m_types.unqualified(m_types.unref(e->kids[0]->semaType));
    } else { error(e->loc, "S147", "dynamic_cast converts to a pointer or reference to a class, or to void*, not to " + to->text()); return false; }
    if (!srcClass || srcClass->kind != Type::Class || !srcClass->decl) { error(e->loc, "S147", "the operand of dynamic_cast must be a class, not " + srcClass->text()); return false; }
    if (!target || (target->kind != Type::Class && !(to->kind == Type::Pointer && target->kind == Type::Void))) { error(e->loc, "S147", "dynamic_cast converts to a pointer or reference to a class, or to void*, not to " + to->text()); return false; }
    if (target->kind == Type::Class && target->decl && (target->decl == srcClass->decl || derivesFrom(srcClass->decl, target->decl, 0))) return true;   // static
    if (!srcClass->decl->isPolymorphic) { error(e->loc, "S147", "'" + srcClass->decl->qualifiedName() + "' is not a polymorphic type: dynamic_cast needs a class with a virtual function (cl C2683)"); return false; }
    if (target->kind == Type::Class && target->decl && !target->decl->isDefinition) { error(e->loc, "S113", "incomplete class '" + target->decl->qualifiedName() + "' in a dynamic_cast"); return false; }
    if (to->kind == Type::Reference && !stdClass("bad_cast")) { error(e->loc, "S146", "dynamic_cast to a reference throws std::bad_cast: include <typeinfo>"); return false; }
    return true;
}

const Type* Sema::exprCast(cxx::Expr* e, Scope* in, const Type* to, bool checked)
{
    // e->kids are the operands (one for casts, any number for a functional cast)
    for (size_t k = 0; k < e->kids.size(); ++k) expr(e->kids[k], in);
    if (!to || to->kind == Type::Error) return m_types.error();
    if (to->kind == Type::Dependent) return to;
    const Type* tu = m_types.unref(to);
    if (e->kind == cxx::Expr::NamedCast && e->text == "dynamic_cast" && e->kids.size() == 1 && e->kids[0]->semaType && !dynamicCastCheck(e, to)) return m_types.error();
    if (e->kids.size() == 1 && e->kids[0]->semaType) {
        // a cast between a class and one of its bases held more than once (up or down; cl C2594)
        const Type* fu = m_types.unqualified(m_types.unref(e->kids[0]->semaType));
        const Type* toc = m_types.unqualified(tu);
        if (fu->kind == Type::Pointer && toc->kind == Type::Pointer) { fu = m_types.unqualified(fu->inner); toc = m_types.unqualified(toc->inner); }
        else if (to->kind != Type::Reference && toc->kind != Type::Class) fu = 0;
        if (fu && toc && fu->kind == Type::Class && toc->kind == Type::Class && fu->decl && toc->decl && fu != toc) {
            Symbol* d = derivesFrom(fu->decl, toc->decl, 0) ? fu->decl : derivesFrom(toc->decl, fu->decl, 0) ? toc->decl : 0;
            Symbol* b = d == fu->decl ? toc->decl : fu->decl;
            if (d && baseSubobjects(d, b) > 1) {
                error(e->loc, "S143", "ambiguous conversions from '" + e->kids[0]->semaType->text() + "' to '" + to->text() + "': '" + d->qualifiedName() + "' has more than one '" + b->qualifiedName() + "' (cl C2594)");
                return m_types.error();
            }
            // static_cast of a pointer or a reference up to a base or down from it needs the base to be accessible
            // (5.2.9/2 converts as an initialisation does; /5 and /8 say it of the way down); a C-style cast may
            // reach an inaccessible base (5.4/7). A cast to the base class itself is checked as the copy it is
            if (d && e->kind == cxx::Expr::NamedCast && e->text == "static_cast" && (to->kind == Type::Reference || m_types.unqualified(tu)->kind == Type::Pointer))
                baseClassAccess(d, b, e->loc, in, true);
        }
    }
    // a C-style cast and static_cast convert as an initialisation does (5.4/5, 5.2.9/2): a class operand goes
    // through its conversion function, a class target through a constructor; reinterpret_cast and const_cast
    // do not (the reference forms keep their address semantics below)
    const bool explicitConv = checked || (e->kids.size() == 1 && (e->kind == cxx::Expr::Cast || (e->kind == cxx::Expr::NamedCast && e->text == "static_cast")));
    if (tu->kind == Type::Class && tu->decl && (checked || (explicitConv && to->kind != Type::Reference))) {
        if (!tu->decl->isDefinition) { if (!ambiguousClassUse(tu, e->loc)) error(e->loc, "S113", "incomplete class '" + tu->decl->qualifiedName() + "' in a cast"); return to; }
        std::vector<Symbol*> ctors;
        lookupMember(tu->decl, tu->decl->ctorName(), ctors);
        if (e->kids.size() == 1) {
            // a single operand may also be a conversion operator of its class
            const bool savedDirect = m_directInit;
            m_directInit = true;
            Conversion c = convert(e->kids[0], tu, in);
            m_directInit = savedDirect;
            if (c.rank == Conversion::UserDefined && c.userFunction && !c.userFunction->isConstructor) {
                e->semaSym = c.userFunction;
                const Type* ot = m_types.unqualified(valueType(e->kids[0]));
                accessCheck(c.userFunction, e->loc, in, ot->kind == Type::Class ? ot->decl : 0);
                return to;
            }
        }
        Symbol* f = resolveOverload(ctors, e->kids, 0, 0, in, e->loc, tu->decl->name + "::" + tu->decl->name, ReportAll);
        accessCheck(f, e->loc, in, tu->decl);
        destructorAccess(tu, e->loc, in);   // the temporary is destroyed here as well
        if (f) e->semaSym = f;
        return to;
    }
    if (e->kids.size() == 1 && explicitConv) {
        const Type* operandClass = e->kids[0]->semaType ? m_types.unqualified(m_types.unref(e->kids[0]->semaType)) : 0;
        Conversion c;
        if (to->kind == Type::Reference && operandClass && operandClass->kind == Type::Class) {
            // a cast of a class object to a reference initialises the reference (5.2.9/2, 5.4/5): bound directly to
            // the lvalue a conversion function returns, or a const reference to a temporary (13.3.1.6, 8.5.3/5; row
            // G83: an "operator int()" beside "operator int&()" tied for "(int&)x"); a conversion function template
            // deduces from the whole target ("static_cast<const int&>(g)" is "operator U&()" with U = const int; row
            // G100: the cast read the object itself)
            c = convert(e->kids[0], to, in);
            if (c.rank != Conversion::None && c.userFunction && c.userFunction->isConstructor && !c.userFunction->isExplicit) {
                // through a converting constructor of the referenced class: the const reference refers to a temporary
                // built by it (5.2.9/2, 8.5.3/5; row G147: `static_cast<const SU&>(u)` with `SU(const U&)` read u's
                // bytes as an SU)
                // (not between a class and its base: `static_cast<const D&>(b)` is the cast down of 5.2.9/5 and refers
                // to the object, whatever constructor D(const B&) or template <class T> D(const T&) there is)
                const bool related = operandClass->decl && tu->decl && (derivesFrom(tu->decl, operandClass->decl, 0) || derivesFrom(operandClass->decl, tu->decl, 0));
                if (!related && tu->kind == Type::Class && tu->decl && c.userFunction->ownerClass == tu->decl && to->inner && to->inner->isConst && !to->inner->isVolatile) {
                    e->semaSym = c.userFunction;
                    noteUse(c.userFunction);
                    accessCheck(c.userFunction, e->loc, in, tu->decl);
                    return to;
                }
            }
            if (!c.userFunction || !c.userFunction->isConversion) {
                // no conversion function binds it: a static_cast through one by value has no lvalue to bind (cl
                // C2440; a cast down to a derived class is 5.2.9/5's), a C-style cast reinterprets the object (5.4/5)
                const bool down = tu->kind == Type::Class && tu->decl && operandClass->decl && tu->decl != operandClass->decl && derivesFrom(tu->decl, operandClass->decl, 0);
                if (e->kind == cxx::Expr::NamedCast && e->text == "static_cast" && !down && c.rank == Conversion::None) {
                    Conversion byValue = convert(e->kids[0], tu, in);
                    if (byValue.userFunction && byValue.userFunction->isConversion) {
                        error(e->loc, "S105", "cannot convert " + e->kids[0]->semaType->text() + " to " + to->text() + ": '" + byValue.userFunction->qualifiedName() + "' returns no lvalue of that type (cl C2440)");
                        return m_types.error();
                    }
                }
                c = Conversion();
            }
        } else {
            c = convert(e->kids[0], tu, in);
            // an operand that is no class cast to a const reference to a class: the temporary its converting
            // constructor builds too (row G147: `static_cast<const S&>(i)` with `S(int)` took the int for the address)
            if (to->kind == Type::Reference && tu->kind == Type::Class && tu->decl && c.rank != Conversion::None && c.userFunction && c.userFunction->isConstructor && !c.userFunction->isExplicit &&
                c.userFunction->ownerClass == tu->decl && to->inner && to->inner->isConst && !to->inner->isVolatile) {
                e->semaSym = c.userFunction;
                noteUse(c.userFunction);
                accessCheck(c.userFunction, e->loc, in, tu->decl);
                return to;
            }
        }
        if (checked && c.rank == Conversion::None && tu->isScalar() && !valueType(e->kids[0])->isScalar() && valueType(e->kids[0])->kind != Type::Class)
            error(e->loc, "S105", "cannot convert " + valueType(e->kids[0])->text() + " to " + tu->text());
        // a C-style cast to a reference whose static_cast would be ambiguous is a reinterpret_cast (5.4/5, cl: the
        // object's own bytes; row G94's review: "(const long long&)b" with operator int() and operator long())
        if (c.userFunction && c.userFunction->isConversion && !(c.tied && e->kind == cxx::Expr::Cast && to->kind == Type::Reference)) {
            e->semaSym = c.userFunction;
            const Type* ot = m_types.unqualified(valueType(e->kids[0]));
            accessCheck(c.userFunction, e->loc, in, ot->kind == Type::Class ? ot->decl : 0);
        }
        if (checked && e->kids[0]->semaConst && tu->isIntegral()) { e->semaConst = true; e->semaValue = exprConstantIn(e->kids[0], tu); }
    }
    if (e->kids.size() == 1 && e->kids[0]->semaConst && tu->isIntegral() && !checked) { e->semaConst = true; e->semaValue = exprConstantIn(e->kids[0], tu); }
    // a floating constant cast to an integral type is an integral constant expression (5.19), folded as cl folds
    // it: modulo 2^N ((int)3e9 is B2D05E00h, (long long)-9.3e18 all of its 64 bits)
    const Type* iu = m_types.unqualified(tu);
    if (e->kids.size() == 1 && !e->semaConst && !e->semaSym && iu->isIntegral() && e->kids[0]->semaType && m_types.unref(e->kids[0]->semaType)->isFloating()) {
        double d = 0, raw = 0;
        uint64 bits = 0;
        if (floatingConstant(e->kids[0], d, false, 0)) {
            if (iu->kind == Type::Bool) { e->semaConst = true; e->semaValue = d != 0; }
            else if (foldFloatToInteger(d, m_types.sizeOf(iu) * 8, iu->isUnsigned(), bits, raw)) { e->semaConst = true; e->semaValue = fitConstant(static_cast<int64>(bits), iu); }
        }
    }
    return to;
}

// the value of an arithmetic constant expression of a floating type, or of an integer constant on its way to one,
// as cl folds it (IrGen::foldArith gives the same values): C++98 takes a floating literal cast to an integral type
// as an integral constant expression; cl also "(int)(2.0 * 1.5)", "(int)-2.5" and a const double initialised by
// a constant. toFloating: e is converted to a floating type next, where a folded cast of a floating constant to an
// integer has its untruncated value ((unsigned char)300.0 + 0.5 is 300.5, as cl)
bool Sema::floatingConstant(cxx::Expr* e, double& v, bool toFloating, int depth)
{
    if (!e || depth > 64 || !e->semaType) return false;
    const Type* t = m_types.unqualified(m_types.unref(e->semaType));
    if (!t->isArithmetic()) return false;
    cxx::Expr* x = e;
    while (x->kids.size() == 1 && !x->semaSym && (x->kind == cxx::Expr::Paren || (toFloating && x->kind == cxx::Expr::Unary && x->text == "+" && x->kids[0]->semaType
                                                   && m_types.unqualified(m_types.unref(x->semaType)) == m_types.unqualified(m_types.unref(x->kids[0]->semaType)))))
        x = x->kids[0];
    const bool cast = (x->kind == cxx::Expr::Cast || (x->kind == cxx::Expr::NamedCast && x->text == "static_cast") || x->kind == cxx::Expr::FunctionalCast) && x->kids.size() == 1 && !x->semaSym;
    const Type* xt = x->semaType ? m_types.unqualified(m_types.unref(x->semaType)) : t;
    if (cast && xt->isIntegral() && xt->kind != Type::Bool && x->kids[0]->semaType && m_types.unref(x->kids[0]->semaType)->isFloating()) {
        double d = 0, raw = 0;
        uint64 bits = 0;
        if (!floatingConstant(x->kids[0], d, false, depth + 1) || !foldFloatToInteger(d, m_types.sizeOf(xt) * 8, xt->isUnsigned(), bits, raw)) return false;
        v = toFloating ? raw : xt->isUnsigned() ? static_cast<double>(bits) : static_cast<double>(static_cast<int64>(bits));
        return true;
    }
    if (t->isIntegral() && e->semaConst) {
        v = static_cast<double>(e->semaValue);
        if (t->isUnsigned() && v < 0) v += m_types.sizeOf(t) <= 4 ? 4294967296.0 : 18446744073709551616.0;
        return true;
    }
    switch (e->kind) {
    case cxx::Expr::FloatLit: v = floatingLiteralValue(e->text, t->kind == Type::Float); break;
    case cxx::Expr::Paren:
        if (e->kids.size() != 1 || !floatingConstant(e->kids[0], v, false, depth + 1)) return false;
        break;
    case cxx::Expr::Unary:
        if (e->kids.size() != 1 || e->semaSym || (e->text != "-" && e->text != "+") || !floatingConstant(e->kids[0], v, false, depth + 1)) return false;
        if (e->text == "-") v = -v;
        break;
    case cxx::Expr::Binary: {
        double a = 0, b = 0;
        if (!t->isFloating() || e->kids.size() != 2 || e->semaSym || !floatingConstant(e->kids[0], a, true, depth + 1) || !floatingConstant(e->kids[1], b, true, depth + 1)) return false;
        // the usual arithmetic conversions: double if either operand is, else float
        const Type* ta = m_types.unref(e->kids[0]->semaType);
        const Type* tb = m_types.unref(e->kids[1]->semaType);
        const bool single = ta->kind != Type::Double && ta->kind != Type::LongDouble && tb->kind != Type::Double && tb->kind != Type::LongDouble;
        if (single) { a = static_cast<float>(a); b = static_cast<float>(b); }
        if (e->text == "+") v = a + b;
        else if (e->text == "-") v = a - b;
        else if (e->text == "*") v = a * b;
        else if (e->text == "/" && b != 0) v = a / b;
        else return false;
        if (single) v = static_cast<float>(v);
        break;
    }
    case cxx::Expr::Cast: case cxx::Expr::NamedCast: case cxx::Expr::FunctionalCast:
        if (e->kids.size() != 1 || e->semaSym || (e->kind == cxx::Expr::NamedCast && e->text != "static_cast")) return false;
        if (!floatingConstant(e->kids[0], v, t->isFloating(), depth + 1)) return false;
        break;
    case cxx::Expr::Name: {
        Symbol* s = e->semaSym;
        if (!t->isFloating() || !s || s->kind != Symbol::Variable || s->isParam || !s->init || !s->type || !s->type->isConst || s->type->isVolatile) return false;
        cxx::Expr* init = s->init;
        if (!init->semaType) {
            // a namespace-scope initializer is analysed after the declarations: a literal is read as it stands
            bool negative = false;
            while (init->kids.size() == 1 && (init->kind == cxx::Expr::Paren || (init->kind == cxx::Expr::Unary && (init->text == "-" || init->text == "+")))) {
                if (init->kind == cxx::Expr::Unary && init->text == "-") negative = !negative;
                init = init->kids[0];
            }
            if (init->kind != cxx::Expr::FloatLit || init->text.empty()) return false;
            const char last = init->text[init->text.size() - 1];
            v = floatingLiteralValue(init->text, last == 'f' || last == 'F');
            if (negative) v = -v;
        } else if (!floatingConstant(init, v, true, depth + 1)) return false;
        break;
    }
    default:
        return false;
    }
    if (v != v) return false;
    if (t->kind == Type::Float) { v = static_cast<float>(v); return true; }
    if (t->isFloating()) return true;
    if (t->kind == Type::Bool) { v = v != 0 ? 1 : 0; return true; }
    if (t->kind == Type::Enum) return false;
    double raw = 0;
    uint64 bits = 0;
    if (!foldFloatToInteger(v, m_types.sizeOf(t) * 8, t->isUnsigned(), bits, raw)) return false;
    v = t->isUnsigned() ? static_cast<double>(bits) : static_cast<double>(static_cast<int64>(bits));
    return true;
}

const Type* Sema::exprNew(cxx::Expr* e, Scope* in)
{
    for (size_t p = 0; p < e->placement.size(); ++p) expr(e->placement[p], in);
    const Type* t = typeOf(e->type->spec, in);
    const Type* full = t;
    bool newArray = false;
    if (e->type->decl) {
        cxx::Declarator d = *e->type->decl;
        if (!d.parts.empty() && d.parts.back().kind == cxx::DeclaratorPart::Array) {
            // new T[n]: the bound is a run-time value and the result points at an element
            newArray = true;
            if (d.parts.back().arraySize) expr(d.parts.back().arraySize, in);
            d.parts.pop_back();
        }
        full = applyDeclarator(t, d, in, 0);
    }
    for (size_t k = 0; k < e->kids.size(); ++k) expr(e->kids[k], in);
    abstractCheck(full, e->loc);
    // a placement new (new (std::nothrow) T, new (arena, 4) T[n], new (buf) T) calls the operator new or new[] that takes
    // (size_t, the arguments...): the call replaces the arguments and yields the address. One address that selects
    // the reserved form (18.4.1.3: operator new(size_t, void*)), or nothing when <new> is not included, stays the
    // address itself. An array's size is known when the code is generated, which replaces the first argument
    if (!e->placement.empty()) {
        const bool addressOnly = e->placement.size() == 1 && (valueType(e->placement[0])->kind == Type::Pointer || valueType(e->placement[0])->kind == Type::NullPtr);
        bool anyError = false;
        for (size_t p = 0; p < e->placement.size(); ++p) if (!e->placement[p]->semaType || e->placement[p]->semaType->kind == Type::Error || e->placement[p]->semaType->kind == Type::Dependent) anyError = true;
        if (anyError) return m_types.pointer(full);
        const Type* cu0 = m_types.unqualified(full);
        const bool ofArray = newArray || cu0->kind == Type::Array;
        while (cu0->kind == Type::Array) cu0 = m_types.unqualified(cu0->inner);
        const char* const opName = ofArray ? "operator new[]" : "operator new";
        classNeeded(cu0);
        if (cu0->kind == Type::Class && cu0->decl && !cu0->decl->isDefinition) { if (ambiguousClassUse(cu0, e->loc)) return m_types.pointer(full); error(e->loc, "S113", "new of incomplete class '" + cu0->decl->qualifiedName() + "'"); return m_types.pointer(full); }
        // the class's own operator new (its own or inherited) hides the global ones (12.5/2), unless ::new
        std::vector<Symbol*> cands;
        if (!e->globalScope && cu0->kind == Type::Class && cu0->decl) lookupMember(cu0->decl, opName, cands);
        const bool ownOperators = !cands.empty();
        if (cands.empty()) {
            const std::vector<Symbol*>* v = m_prog.global->find(opName);
            if (v) for (size_t k = 0; k < v->size(); ++k) if ((*v)[k]->kind == Symbol::Function && !(*v)[k]->ownerClass) cands.push_back((*v)[k]);
        }
        cxx::Expr* sz = nodeArena().expr(cxx::Expr::IntLit, e->loc);
        const long oneSize = ofArray ? 0 : (m_types.sizeOf(cu0) > 0 ? m_types.sizeOf(cu0) : 1);
        sz->text = intToString(oneSize);
        sz->semaType = m_types.sizeType(); sz->semaConst = true; sz->semaValue = oneSize;
        std::vector<cxx::Expr*> args;
        args.push_back(sz);
        for (size_t p = 0; p < e->placement.size(); ++p) args.push_back(e->placement[p]);
        Symbol* f = cands.empty() && addressOnly ? 0 : resolveOverload(cands, args, 0, 0, in, e->loc, opName, !addressOnly || ownOperators ? ReportAll : ReportNone);
        const Type* ft = f ? f->type : 0;
        const bool reserved = f && !f->ownerClass && ft && ft->kind == Type::Function && ft->params.size() == 2 && !ft->variadic
            && ft->params[1]->kind == Type::Pointer && m_types.unqualified(ft->params[1]->inner)->kind == Type::Void;
        if (!f && !(addressOnly && !ownOperators)) return m_types.pointer(full);
        if (f && !(addressOnly && reserved)) {
        cxx::Expr* callee = nodeArena().expr(cxx::Expr::Name, e->loc);
        cxx::NameComponent nc; nc.ident = opName; callee->name.parts.push_back(nc);
        callee->semaSym = f; callee->semaType = f->type;
        cxx::Expr* c = nodeArena().expr(cxx::Expr::Call, e->loc);
        c->kids.push_back(callee);
        for (size_t a = 0; a < args.size(); ++a) c->kids.push_back(args[a]);
        c->semaSym = f; c->semaType = m_types.pointer(m_types.basic(Type::Void));
        noteUse(f);
        if (f->ownerClass) accessCheck(f, e->loc, in);
        e->placement.assign(1, c);
        }
    } else if (!e->globalScope) {
        // a plain new of a class that declares operator new (new[] for an array), its own or inherited: the class's
        // operators hide the global ones (3.4, 5.3.4/9), so one of them must take the size alone. A class with
        // placement forms only has none, and "new C" is ill-formed (cl C2660); IrGen calls the one-parameter form
        const Type* cu0 = m_types.unqualified(full);
        const bool ofArray = newArray || cu0->kind == Type::Array;
        while (cu0->kind == Type::Array) cu0 = m_types.unqualified(cu0->inner);
        if (cu0->kind == Type::Class && cu0->decl && cu0->decl->isDefinition && !cu0->decl->isDependentContext) {
            const char* const opName = ofArray ? "operator new[]" : "operator new";
            classNeeded(cu0);
            std::vector<Symbol*> cands;
            lookupMember(cu0->decl, opName, cands);
            if (!cands.empty()) {
                cxx::Expr* sz = nodeArena().expr(cxx::Expr::IntLit, e->loc);
                const long oneSize = m_types.sizeOf(cu0) > 0 ? m_types.sizeOf(cu0) : 1;
                sz->text = intToString(oneSize);
                sz->semaType = m_types.sizeType(); sz->semaConst = true; sz->semaValue = oneSize;
                std::vector<cxx::Expr*> args;
                args.push_back(sz);
                Symbol* own = resolveOverload(cands, args, 0, 0, in, e->loc, opName, ReportAll);   // S107 when none takes the size alone
                accessCheck(own, e->loc, in);
            }
            deallocationAccess(cu0, ofArray, e->loc, in);   // called when the constructor throws
        }
    }
    if (newArray) { e->semaSym = 0; return m_types.pointer(full); }
    if (full->kind == Type::Array) { e->semaSym = 0; e->semaOperand = full; return m_types.pointer(full->inner); }   // new A3, a typedef of an array: IrGen takes the bound from semaOperand
    const Type* cu = m_types.unqualified(full);
    classNeeded(cu);
    if (cu->kind == Type::Class && cu->decl) {
        if (!cu->decl->isDefinition) { if (ambiguousClassUse(cu, e->loc)) return m_types.pointer(full); error(e->loc, "S113", "new of incomplete class '" + cu->decl->qualifiedName() + "'"); return m_types.pointer(full); }
        std::vector<Symbol*> ctors;
        lookupMember(cu->decl, cu->decl->ctorName(), ctors);
        Symbol* f = resolveOverload(ctors, e->kids, 0, 0, in, e->loc, cu->decl->name + "::" + cu->decl->name, ReportAll);
        accessCheck(f, e->loc, in, cu->decl);
        if (f) e->semaSym = f;
    } else if (e->kids.size() == 1) {
        Conversion c = convert(e->kids[0], cu, in);
        if (c.rank == Conversion::None) error(e->loc, "S105", "cannot initialise " + cu->text() + " from " + valueType(e->kids[0])->text());
    }
    return m_types.pointer(full);
}

const Type* Sema::exprUnary(cxx::Expr* e, Scope* in)
{
    const std::string& op = e->text;
    const Type* ot = expr(e->kids[0], in);
    const Type* t = m_types.unref(ot);
    if (t->kind == Type::Dependent) return t;
    if (t->kind == Type::Error) return t;
    if (t->kind == Type::Class && op == "&" && t->decl && t->decl->isDefinition && !(m_lookupLimit >= 0 && t->decl->endSeq > m_lookupLimit && t->decl->endSeq < m_declSeqEnd)
        && !(e->kids[0]->kind == cxx::Expr::Name && e->kids[0]->name.parts.size() > 1 && e->kids[0]->semaSym && e->kids[0]->semaSym->ownerClass && !e->kids[0]->semaSym->isStatic)) {
        // a user-declared operator& of a complete class, a member or a non-member, is called (5.3.1/4, 13.3.1.2; row
        // G174: the address was taken without it); with none viable the built-in & applies (13.3.1.2/9), as for a
        // class not yet defined where the body is (its endSeq after the body's lookup limit) and for &C::m, which
        // names a member
        const Type* r = 0;
        std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]);
        Symbol* f = classOperator(op, e, ops, in, r);
        if (f) { e->semaSym = f; if (r->kind == Type::Reference) e->semaLvalue = true; return r; }
    }
    if (t->kind == Type::Class && op != "&") {
        const Type* r = 0;
        std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]);
        Symbol* f = classOperator(op, e, ops, in, r);
        if (f) { e->semaSym = f; if (r->kind == Type::Reference) e->semaLvalue = true; return r; }
        // a built-in candidate was chosen (13.6/3-10, row G83): the operand converted by its conversion function took
        // its place (`-d`, `~d`, `+d`, `*p`, `++d` through `operator int&()`), and the built-in operator applies below
        ot = e->kids[0]->semaType;
        t = m_types.unref(ot);
        // without an operator! of its own, the class operand of ! is converted to bool (5.3.1/8), as a condition is
        if (t->kind == Type::Class && op != "!") { error(e->loc, "S109", "no operator" + op + " for " + t->text()); return m_types.error(); }
    }
    if (t->kind == Type::Enum && (op == "+" || op == "-" || op == "~" || op == "!" || op == "*" || op == "++" || op == "--")) {
        // an operand of enumeration type takes a user-declared operator too (13.3.1.2/1; row G170: `~e` and `++e`
        // applied the built-in operator beside `E operator~(E)` and `E& operator++(E&)`); without one, the
        // built-in operator below
        const Type* r = 0;
        std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]);
        Symbol* f = classOperator(op, e, ops, in, r);
        if (f) { e->semaSym = f; if (r->kind == Type::Reference) e->semaLvalue = true; return r; }
    }
    if (op == "*") {
        const Type* v = valueType(e->kids[0]);
        if (v->kind != Type::Pointer) { error(e->loc, "S119", "dereference of a non-pointer of type " + v->text()); return m_types.error(); }
        e->semaLvalue = true;
        return v->inner;
    }
    if (op == "&") {
        Symbol* s = e->kids[0]->semaSym;
        if (s && (s->kind == Symbol::Function || s->kind == Symbol::Variable) && s->ownerClass && !s->isStatic && e->kids[0]->kind == cxx::Expr::Name && e->kids[0]->name.parts.size() > 1) {
            // "&B::m": a pointer to member is formed through the class that names it (11.5: "&D::m" in a member of D)
            Scope* q = scopeForQualifier(e->kids[0]->name, in);
            if (q && q->kind == Scope::Class && q->owner) accessCheck(s, e->loc, in, q->owner);
        }
        if (s && s->kind == Symbol::Function && s->ownerClass && !s->isStatic && e->kids[0]->kind == cxx::Expr::Name && e->kids[0]->name.parts.size() > 1)
            return m_types.memberPointer(m_types.classType(s->ownerClass), s->type);
        // the address of a function: only when the operand names it ("&f", "&C::f"), not when it calls one ("&v[i]")
        if (s && (s->kind == Symbol::Function || s->kind == Symbol::FunctionTemplate) && (e->kids[0]->kind == cxx::Expr::Name || e->kids[0]->kind == cxx::Expr::Member)) return m_types.pointer(s->type);
        if (!e->kids[0]->semaLvalue && ot->kind != Type::Function) { error(e->loc, "S108", "address of a non-lvalue"); return m_types.error(); }
        if (e->kids[0]->semaSym && e->kids[0]->semaSym->kind == Symbol::Variable && e->kids[0]->kind == cxx::Expr::Name && e->kids[0]->name.parts.size() > 1 && e->kids[0]->semaSym->isMember && !e->kids[0]->semaSym->isStatic)
            return m_types.memberPointer(m_types.classType(e->kids[0]->semaSym->ownerClass), e->kids[0]->semaSym->type);
        return m_types.pointer(t);
    }
    if (op == "++" || op == "--") {
        if (!e->kids[0]->semaLvalue) { error(e->loc, "S108", "operand of " + op + " is not an lvalue"); return m_types.error(); }
        if (t->isConst) { error(e->loc, "S104", "cannot modify a const value"); return m_types.error(); }
        if (!t->isArithmetic() && t->kind != Type::Pointer || t->kind == Type::Bool && op == "--") { error(e->loc, "S109", "invalid operand for " + op + ": " + t->text()); return m_types.error(); }
        e->semaLvalue = true;
        return t;
    }
    const Type* v = valueType(e->kids[0]);
    if (op == "!") {
        if (v->kind == Type::Class) { e->kids[0] = boolContext(e->kids[0], in); v = valueType(e->kids[0]); }
        if (!v->isScalar()) { error(e->loc, "S109", "operand of ! must be scalar, not " + v->text()); return m_types.error(); }
        if (e->kids[0]->semaConst) { e->semaConst = true; e->semaValue = !e->kids[0]->semaValue; }
        return m_types.basic(Type::Bool);
    }
    if (op == "~") {
        if (!v->isIntegral()) { error(e->loc, "S109", "operand of ~ must be integral, not " + v->text()); return m_types.error(); }
        if (e->kids[0]->semaConst) { e->semaConst = true; e->semaValue = fitConstant(~exprConstantIn(e->kids[0], m_types.promoted(v)), m_types.promoted(v)); }
        return m_types.promoted(v);
    }
    // 5.3.1/6, 13.6/8: unary + also takes a pointer (`+p`, `+vp` through operator void*&())
    if (op == "+" && m_types.unref(v)->kind == Type::Pointer) return m_types.unqualified(m_types.unref(v));
    if (!v->isArithmetic()) { error(e->loc, "S109", "operand of unary " + op + " must be arithmetic, not " + v->text()); return m_types.error(); }
    if (e->kids[0]->semaConst) { e->semaConst = true; const Type* pv = m_types.promoted(v); const int64 x = exprConstantIn(e->kids[0], pv); e->semaValue = fitConstant(op == "-" ? static_cast<int64>(static_cast<uint64>(0) - static_cast<uint64>(x)) : x, pv); }
    const Type* uv = m_types.unqualified(m_types.unref(v));
    return uv->kind == Type::Float ? uv : m_types.promoted(v);   // the integral promotions only: -f is a float
}

// a class object in a boolean context (conditions, !, &&, ||): wrapped in a cast node that calls its
// conversion operator, so later stages see an ordinary scalar operand
cxx::Expr* Sema::boolContext(cxx::Expr* e, Scope* in)
{
    const Type* t = valueType(e);
    if (!t || t->kind != Type::Class || !t->decl) return e;
    Conversion c = convertType(t, e->semaLvalue, false, m_types.basic(Type::Bool), in, true);
    if (c.rank == Conversion::None || !c.userFunction) { error(e->loc, "S109", "no conversion from " + t->text() + " to bool"); return e; }
    cxx::Expr* w = nodeArena().expr(cxx::Expr::Cast, e->loc);
    w->kids.push_back(e);
    w->semaSym = c.userFunction;
    noteUse(c.userFunction);
    accessCheck(c.userFunction, e->loc, in, t->decl);
    w->semaType = c.userFunction->type && c.userFunction->type->kind == Type::Function ? c.userFunction->type->inner : m_types.basic(Type::Bool);
    return w;
}

// a class object as a switch's condition: wrapped in a cast node that calls its conversion function to an integral or
// enumeration type (6.4.2/2: the conversion functions of the class and of its bases not hidden, row G58's
// candidates; a const object takes const ones only, and of two in one class a non-const object takes the non-const
// one, as convertType does, row G67); row G87: the first scalar conversion function of the class's own members was
// called, and "switch (d)" was refused
cxx::Expr* Sema::integralContext(cxx::Expr* e, Scope* in)
{
    const Type* t = valueType(e);
    if (!t || t->kind != Type::Class || !t->decl || !t->decl->members) return e;
    const Type* src = e->semaType && e->semaType->kind == Type::Reference ? e->semaType->inner : e->semaType;
    const bool srcConst = src && src->isConst;
    std::vector<Symbol*> cands, viable;
    conversionFunctions(t->decl, std::vector<const Type*>(), cands, 0);
    for (size_t i = 0; i < cands.size(); ++i) {
        Symbol* f = cands[i];
        if (!f->type || f->type->kind != Type::Function || !f->type->inner) continue;
        if (srcConst && !f->type->constMethod) continue;
        const Type* rt = m_types.unqualified(m_types.unref(f->type->inner));
        if (rt->isIntegral() || rt->kind == Type::Enum) viable.push_back(f);
    }
    // of a non-const object a non-const function beats a const one of the same class; of the rest the first (the
    // class's own before its bases'). Any other pair is ambiguous for cl (C2450: operator int() const beside operator
    // long() const, or a base's beside a derived class's), not diagnosed here (row G88): a member function keeps no
    // volatile (row G42), so "operator int() const" and "operator long() const volatile" would look ambiguous
    Symbol* chosen = 0;
    for (size_t i = 0; i < viable.size() && !chosen; ++i) {
        bool beaten = false;
        for (size_t k = 0; k < viable.size() && !beaten; ++k)
            beaten = k != i && !srcConst && viable[i]->type->constMethod && !viable[k]->type->constMethod && viable[i]->ownerClass == viable[k]->ownerClass;
        if (!beaten) chosen = viable[i];
    }
    if (!chosen) { error(e->loc, "S109", "no conversion from " + t->text() + " to an integral type (cl C2450)"); return e; }
    cxx::Expr* w = nodeArena().expr(cxx::Expr::Cast, e->loc);
    w->kids.push_back(e);
    w->semaSym = chosen;
    noteUse(chosen);
    accessCheck(chosen, e->loc, in, t->decl);
    w->semaType = chosen->type->inner;
    return w;
}

// the condition of if, while or for that declares a variable of class type: the variable converted to bool as
// "if (x)" converts it (6.4/2, 13.3.1.5: a base's conversion function too), kept in s->expr for the code generator
// (row G82: it took the first scalar conversion function among the class's own members); a switch's to an integral
// type (integralContext, row G87)
void Sema::conditionDeclConversion(cxx::Stmt* s, Scope* in)
{
    s->expr = 0;
    if (!s->decl || s->decl->declarators.empty() || !s->decl->declarators[0].decl) return;
    Symbol* v = s->decl->declarators[0].decl->semaSym;
    if (!v || v->kind != Symbol::Variable || !v->type) return;
    const Type* u = m_types.unqualified(m_types.unref(v->type));
    if (u->kind != Type::Class || !u->decl) return;
    cxx::Expr* n = nodeArena().expr(cxx::Expr::Name, s->decl->loc);
    cxx::NameComponent nc; nc.ident = v->name; n->name.parts.push_back(nc);
    n->semaSym = v; n->semaType = v->type; n->semaLvalue = true;
    cxx::Expr* w = s->kind == cxx::Stmt::Switch ? integralContext(n, in) : boolContext(n, in);
    if (w != n) s->expr = w;
}

// the arguments that match "..." of the function type ft get the default argument promotions (5.2.2/7): float
// becomes double and the integral promotions apply; a cast node to the promoted type makes it explicit for the
// later stages (a float travelled as its own bits)
void Sema::promoteVariadic(std::vector<cxx::Expr*>& args, size_t firstArg, const Type* ft)
{
    if (!ft || ft->kind != Type::Function || !ft->variadic) return;
    for (size_t a = firstArg + ft->params.size(); a < args.size(); ++a) {
        cxx::Expr* x = args[a];
        if (!x || !x->semaType) continue;
        const Type* v = valueType(x);
        if (!v->isArithmetic()) continue;
        const Type* p = m_types.promoted(v);
        if (p == v) continue;
        cxx::Expr* w = nodeArena().expr(cxx::Expr::Cast, x->loc);
        w->kids.push_back(x);
        w->semaType = p;
        if (x->semaConst && p->isIntegral()) { w->semaConst = true; w->semaValue = exprConstantIn(x, p); }
        args[a] = w;
    }
}

// an operand converted through a conversion operator: wrapped in a cast node that calls it (a converting
// constructor is applied by the IR generator where the object is built, so the operand stays as it is)
cxx::Expr* Sema::converted(cxx::Expr* e, const Conversion& c, Scope* in)
{
    if (c.function) {
        // the function the target's type chose (13.4): the name, its parentheses and an & around it take it on
        noteUse(c.function);
        std::vector<cxx::Expr*> path;
        for (cxx::Expr* x = e; x; x = x->kind != cxx::Expr::Name && x->kids.size() == 1 ? x->kids[0] : 0) path.push_back(x);
        for (size_t i = path.size(); i > 0; --i) {
            cxx::Expr* x = path[i - 1];
            if (x->kind == cxx::Expr::Name) { x->semaSym = c.function; x->semaType = c.function->type; }
            else x->semaType = x->kind == cxx::Expr::Unary ? m_types.pointer(path[i]->semaType) : path[i]->semaType;
        }
        return e;
    }
    noteUse(c.userFunction);                    // a conversion operator, or a converting constructor
    // the converting constructor chosen is the operand's: IrGen::materialize builds the object with it (row G182: it
    // chose one itself, and none for a null pointer constant or a pointer to a bool parameter)
    if (e) e->semaCtor = c.userFunction && c.userFunction->isConstructor ? c.userFunction : 0;
    if (e && c.derivedToBase && !c.userFunction && c.target && c.target->kind != Type::Reference && m_types.unqualified(c.target)->kind == Type::Class) {
        // an object of a derived class copy-initialises its base's class through the constructor chosen (8.5/14; row
        // G195): no conversion to the base is made when that is not a copy constructor
        if (Symbol* f = derivedSourceCtor(e, c.target, in)) { noteUse(f); e->semaCtor = f; return e; }
    }
    if (c.derivedToBase && !c.userFunction) baseConversionAccess(e->semaType, c.target, e->loc, in);   // 11.2/4
    if (!c.userFunction || !c.userFunction->isConversion) return e;
    {
        // the conversion function that was chosen is called here: a member like the others (11/4, 11.5)
        const Type* ot = e->semaType ? m_types.unqualified(m_types.unref(e->semaType)) : 0;
        accessCheck(c.userFunction, e->loc, in, ot && ot->kind == Type::Class ? ot->decl : 0);
    }
    cxx::Expr* w = nodeArena().expr(cxx::Expr::Cast, e->loc);
    w->kids.push_back(e);
    w->semaSym = c.userFunction;
    w->semaType = c.userFunction->type && c.userFunction->type->kind == Type::Function ? c.userFunction->type->inner : m_types.error();
    if (w->semaType->kind == Type::Reference) w->semaLvalue = true;
    return w;
}

const Type* Sema::exprBinary(cxx::Expr* e, Scope* in)
{
    const std::string& op = e->text;
    const Type* lt0 = expr(e->kids[0], in);
    const Type* rt0 = expr(e->kids[1], in);
    const Type* l = valueType(e->kids[0]);
    const Type* r = valueType(e->kids[1]);
    (void)lt0; (void)rt0;
    // a function template's name ("cout << endl", typed as an error) is resolved by the operator's parameter type
    const bool lTmpl = (l->kind == Type::Dependent || l->kind == Type::Error) && functionNameOf(e->kids[0]);
    const bool rTmpl = (r->kind == Type::Dependent || r->kind == Type::Error) && functionNameOf(e->kids[1]);
    if ((l->kind == Type::Dependent && !lTmpl) || (r->kind == Type::Dependent && !rTmpl)) return m_types.dependent(0);
    if ((l->kind == Type::Error && !lTmpl) || (r->kind == Type::Error && !rTmpl)) return m_types.error();
    if ((l->kind == Type::Enum || r->kind == Type::Enum) && l->kind != Type::Class && r->kind != Type::Class && op != ".*") {
        // an operand of enumeration type and none of class type: a user-declared operator with a parameter of the
        // enumeration takes the built-in operator's place (13.3.1.2/1, /3; row G170: `e | B` beside `E operator|(E,
        // E)` was the built-in int)
        const Type* res = 0;
        std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]); ops.push_back(e->kids[1]);
        if (Symbol* f = classOperator(op, e, ops, in, res)) { e->semaSym = f; if (res->kind == Type::Reference) e->semaLvalue = true; return res; }
    }
    if ((op == "&&" || op == "||") && (l->kind == Type::Class || r->kind == Type::Class)) {
        // a user-declared operator&& or operator|| (13.5, 13.3.1.2: a member of the left operand's class, or a free
        // function found by ordinary and argument-dependent lookup; valarray's) is a call: both operands are
        // evaluated, nothing short-circuits; without one the built-in operator takes the operands converted to bool
        const Type* res = 0;
        std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]); ops.push_back(e->kids[1]);
        if (Symbol* f = classOperator(op, e, ops, in, res)) { e->semaSym = f; if (res->kind == Type::Reference) e->semaLvalue = true; return res; }
        e->kids[0] = boolContext(e->kids[0], in);
        e->kids[1] = boolContext(e->kids[1], in);
        l = valueType(e->kids[0]);
        r = valueType(e->kids[1]);
    }
    if (op == "->*" && (l->kind == Type::Class || r->kind == Type::Class)) {
        // a user-declared operator->* (13.5), or the built-in one through conversion functions (13.6/11, row G83):
        // the operands converted take their places
        const Type* res = 0;
        std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]); ops.push_back(e->kids[1]);
        if (Symbol* f = classOperator(op, e, ops, in, res)) { e->semaSym = f; if (res->kind == Type::Reference) e->semaLvalue = true; return res; }
        l = valueType(e->kids[0]);
        r = valueType(e->kids[1]);
        if (l->kind == Type::Class || r->kind == Type::Class) { error(e->loc, "S109", "no operator" + op + " for " + l->text() + " and " + r->text()); return m_types.error(); }
    }
    if ((op == ".*" || op == "->*") && r->kind == Type::MemberPointer) {
        // the object's class is the member's class or derived from it; a data member yields an lvalue with the
        // object's qualifiers, a function the function type (only callable)
        const Type* objQ = op == "->*" ? (l->kind == Type::Pointer ? l->inner : 0) : m_types.unref(e->kids[0]->semaType);
        const Type* obj = objQ ? m_types.unqualified(objQ) : 0;
        if (!obj || obj->kind != Type::Class || !obj->decl) { error(e->loc, "S109", "left operand of " + op + " is not " + std::string(op == "->*" ? "a pointer to " : "") + "an object of class type"); return m_types.error(); }
        Symbol* mc = r->memberClass && r->memberClass->kind == Type::Class ? r->memberClass->decl : 0;
        if (mc && obj->decl != mc && !derivesFrom(obj->decl, mc, 0)) { error(e->loc, "S105", "cannot apply a pointer to member of '" + mc->qualifiedName() + "' to an object of '" + obj->decl->qualifiedName() + "'"); return m_types.error(); }
        if (!r->inner) return m_types.error();
        if (r->inner->kind == Type::Function) return r->inner;
        e->semaLvalue = true;
        return m_types.qualified(r->inner, objQ->isConst, objQ->isVolatile);
    }
    if (l->kind == Type::Class || r->kind == Type::Class) {
        const Type* res = 0;
        std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]); ops.push_back(e->kids[1]);
        Symbol* f = classOperator(op, e, ops, in, res);
        if (f) { e->semaSym = f; if (res->kind == Type::Reference) e->semaLvalue = true; return res; }
        // a built-in candidate was chosen (13.6, row G167): classOperator converted the class operands to its
        // parameters through their conversion functions (not a conversion function template: cl C2676, row G100); the
        // conversion of every class operand to long the built-in operator took before is gone
        l = valueType(e->kids[0]);
        r = valueType(e->kids[1]);
        if (l->kind == Type::Class || r->kind == Type::Class) {
            error(e->loc, "S109", "no operator" + op + " for " + l->text() + " and " + r->text());
            return m_types.error();
        }
    }
    bool lc = e->kids[0]->semaConst, rc = e->kids[1]->semaConst;
    int64 lv = e->kids[0]->semaValue, rv = e->kids[1]->semaValue;
    if (op == "&&" || op == "||") {
        if (!l->isScalar() || !r->isScalar()) { error(e->loc, "S109", "operands of " + op + " must be scalar"); return m_types.error(); }
        if (lc && rc) { e->semaConst = true; e->semaValue = op == "&&" ? (lv && rv) : (lv || rv); }
        return m_types.basic(Type::Bool);
    }
    if (op == "==" || op == "!=" || op == "<" || op == ">" || op == "<=" || op == ">=") {
        bool ok = (l->isArithmetic() && r->isArithmetic()) || (l->isPointer() && r->isPointer()) || (l->isPointer() && isNullConstant(e->kids[1])) || (isNullConstant(e->kids[0]) && r->isPointer())
                  || (l->kind == Type::MemberPointer && (r->kind == Type::MemberPointer || isNullConstant(e->kids[1])))
                  || (isNullConstant(e->kids[0]) && r->kind == Type::MemberPointer);
        if (ok && l->kind == Type::MemberPointer && r->kind == Type::MemberPointer && (op != "==" && op != "!=")) ok = false;
        if (!ok) { error(e->loc, "S109", "cannot compare " + l->text() + " with " + r->text()); return m_types.error(); }
        if (l->isIntegral() && r->isIntegral() && l->isUnsigned() != r->isUnsigned() && !lc && !rc && op != "==" && op != "!=") warning(e->loc, "S120", "comparison of signed and unsigned values");
        if (lc && rc) {
            e->semaConst = true;
            if (l->isArithmetic() && r->isArithmetic()) {
                // both operands in their common type (5.9/2, 5.10/1), compared as that type compares
                const Type* ct = m_types.arithmeticResult(l, r);
                const int64 x = constantIn(lv, l, ct), y = constantIn(rv, r, ct);
                if (ct->isUnsigned()) {
                    const uint64 mask = m_types.sizeOf(ct) > 4 ? uint64Max : 0xFFFFFFFFu;
                    const uint64 a = static_cast<uint64>(x) & mask, b = static_cast<uint64>(y) & mask;
                    e->semaValue = op == "==" ? a == b : op == "!=" ? a != b : op == "<" ? a < b : op == ">" ? a > b : op == "<=" ? a <= b : a >= b;
                } else e->semaValue = op == "==" ? x == y : op == "!=" ? x != y : op == "<" ? x < y : op == ">" ? x > y : op == "<=" ? x <= y : x >= y;
            } else e->semaValue = op == "==" ? lv == rv : op == "!=" ? lv != rv : op == "<" ? lv < rv : op == ">" ? lv > rv : op == "<=" ? lv <= rv : lv >= rv;
        }
        return m_types.basic(Type::Bool);
    }
    if (op == "+" || op == "-") {
        if (l->isArithmetic() && r->isArithmetic()) {
            const Type* rt = m_types.arithmeticResult(l, r);
            if (lc && rc && rt->isIntegral()) foldBinary(e, op, l, r, rt);
            return rt;
        }
        if (l->kind == Type::Pointer && r->isIntegral()) return l;
        if (op == "+" && l->isIntegral() && r->kind == Type::Pointer) return r;
        if (op == "-" && l->kind == Type::Pointer && r->kind == Type::Pointer) return m_types.ptrdiffType();
        error(e->loc, "S109", "invalid operands for " + op + ": " + l->text() + " and " + r->text());
        return m_types.error();
    }
    if (op == "*" || op == "/" || op == "%") {
        bool ok = op == "%" ? (l->isIntegral() && r->isIntegral()) : (l->isArithmetic() && r->isArithmetic());
        if (!ok) { error(e->loc, "S109", "invalid operands for " + op + ": " + l->text() + " and " + r->text()); return m_types.error(); }
        const Type* rt = m_types.arithmeticResult(l, r);
        if (lc && rc) {
            if ((op == "/" || op == "%") && rv == 0) warning(e->loc, "S121", "division by zero");
            else if (rt->isIntegral()) foldBinary(e, op, l, r, rt);
        }
        return rt;
    }
    if (op == "&" || op == "|" || op == "^" || op == "<<" || op == ">>") {
        if (!l->isIntegral() || !r->isIntegral()) { error(e->loc, "S109", "operands of " + op + " must be integral, not " + l->text() + " and " + r->text()); return m_types.error(); }
        const Type* rt = (op == "<<" || op == ">>") ? m_types.promoted(l) : m_types.arithmeticResult(l, r);
        if (lc && rc) foldBinary(e, op, l, r, rt);
        return rt;
    }
    if (op == ".*" || op == "->*") {
        const Type* obj = op == "->*" ? (l->kind == Type::Pointer ? l->inner : l) : m_types.unref(e->kids[0]->semaType);
        if (r->kind != Type::MemberPointer) { error(e->loc, "S109", "right operand of " + op + " is not a pointer to member"); return m_types.error(); }
        (void)obj;
        e->semaLvalue = true;
        return r->inner;
    }
    error(e->loc, "S109", "unknown operator " + op);
    return m_types.error();
}

const Type* Sema::exprAssign(cxx::Expr* e, Scope* in)
{
    const std::string& op = e->text;
    const Type* lt = expr(e->kids[0], in);
    expr(e->kids[1], in);
    const Type* l = m_types.unref(lt);
    if (l->kind == Type::Dependent || l->kind == Type::Error) return l;
    const Type* r = valueType(e->kids[1]);
    if (r->kind == Type::Dependent) return l;
    if (l->kind == Type::Class) {
        const Type* res = 0;
        std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]); ops.push_back(e->kids[1]);
        Symbol* f = classOperator(op, e, ops, in, res);
        if (f && f->isImplicit && !f->deletedWhy.empty() && l->decl) { error(e->loc, "S152", "'" + l->decl->qualifiedName() + "::operator=' cannot be generated: '" + l->decl->name + "' has " + f->deletedWhy + " (cl C2582)"); return m_types.error(); }
        // (classOperator checked its access) the result is an lvalue when the operator returns a reference, as any
        // call's (row G126: `int operator=(int)` was one whatever it returns)
        if (f) { e->semaSym = f; e->semaLvalue = res && res->kind == Type::Reference; return res; }
        error(e->loc, "S109", "no operator" + op + " for " + l->text() + " and " + r->text());
        return m_types.error();
    }
    if (op != "=" && (l->kind == Type::Enum || r->kind == Type::Enum || r->kind == Type::Class)) {
        // a compound assignment whose left operand is no class: a free operator function for an enumeration or a
        // class operand (13.3.1.2/1; row G170: `e |= C` beside `E& operator|=(E&, E)` was the built-in one, `i += x`
        // with `int operator+=(int&, const X&)` refused); operator= itself is a member function always (13.5.3)
        const Type* res = 0;
        std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]); ops.push_back(e->kids[1]);
        if (Symbol* f = classOperator(op, e, ops, in, res)) { e->semaSym = f; e->semaLvalue = res && res->kind == Type::Reference; return res; }
        // the built-in compound assignment (13.6/18-22, row G83: `x += d`): the right operand converted by its
        // conversion function took its place
        r = valueType(e->kids[1]);
    }
    if (!e->kids[0]->semaLvalue) { error(e->loc, "S108", "left side of " + op + " is not an lvalue"); return m_types.error(); }
    if (l->isConst) { error(e->loc, "S104", "assignment to a const value of type " + l->text()); return m_types.error(); }
    if (l->kind == Type::Array) { error(e->loc, "S104", "an array cannot be assigned"); return m_types.error(); }
    if (op == "=") {
        Conversion c = convert(e->kids[1], l, in);
        if (c.rank == Conversion::None && (r->kind != Type::Error || functionTemplateName(e->kids[1]))) error(e->loc, "S105", "cannot convert " + operandText(e->kids[1], r) + " to " + l->text() + " in assignment");
        narrowingWarning(e->kids[1], l, "=");
        e->kids[1] = converted(e->kids[1], c, in);
    } else {
        std::string bop = op.substr(0, op.size() - 1);
        bool ok;
        if (bop == "+" || bop == "-") ok = (l->isArithmetic() && r->isArithmetic()) || (l->kind == Type::Pointer && r->isIntegral());
        else if (bop == "*" || bop == "/") ok = l->isArithmetic() && r->isArithmetic();
        else ok = l->isIntegral() && r->isIntegral();
        if (!ok && r->kind != Type::Error) error(e->loc, "S109", "invalid operands for " + op + ": " + l->text() + " and " + r->text());
    }
    e->semaLvalue = true;
    return l;
}

const Type* Sema::expr(cxx::Expr* e, Scope* in)
{
    if (!e) return m_types.error();
    if (e->semaType) return e->semaType;
    ++m_stats.expressionsTyped;
    // the compiler runs on a 512 MB stack (driver/main.cpp): an expression nested deeper than this is refused, not
    // silently typed as an error (cl's limits lie beyond 5000 parentheses)
    if (++m_depth > 50000) { --m_depth; if (m_depth == 50000) error(e->loc, "S149", "expression nested too deeply (more than 50000 levels)"); return e->semaType = m_types.error(); }
    const Type* t = m_types.error();
    switch (e->kind) {
    case cxx::Expr::IntLit: {
        std::string s = e->text;
        bool u = false; int l = 0;
        while (!s.empty() && (s[s.size() - 1] == 'u' || s[s.size() - 1] == 'U' || s[s.size() - 1] == 'l' || s[s.size() - 1] == 'L')) { if (s[s.size() - 1] == 'u' || s[s.size() - 1] == 'U') u = true; else ++l; s.erase(s.size() - 1); }
        // the type is the first of int, (unsigned int for hexadecimal and octal), long, unsigned long, long
        // long, unsigned long long that holds the value, as cl does
        bool overflow = false;
        const uint64 v = integerLiteralValue(e->text, &overflow);
        const bool hexOct = s.size() > 1 && s[0] == '0';
        const bool wide = v > 0xFFFFFFFFu;
        const bool fitsSigned = v <= 0x7FFFFFFFu;
        Type::Kind k;
        if (l >= 2 || wide) k = u || v > static_cast<uint64>(int64Max) ? Type::ULongLong : Type::LongLong;
        else if (u) k = l ? Type::ULong : Type::UInt;
        else if (l) k = fitsSigned ? Type::Long : Type::ULong;
        else k = fitsSigned ? Type::Int : (hexOct ? Type::UInt : Type::ULong);
        if (overflow) warning(e->loc, "S127", "integer constant " + e->text + " does not fit in 64 bits: only its low 64 bits are kept");
        t = m_types.basic(k);
        e->semaConst = true;
        e->semaValue = fitConstant(static_cast<int64>(v), t);
        break;
    }
    case cxx::Expr::FloatLit: { char last = e->text.empty() ? 0 : e->text[e->text.size() - 1]; t = m_types.basic(last == 'f' || last == 'F' ? Type::Float : last == 'l' || last == 'L' ? Type::LongDouble : Type::Double); break; }
    case cxx::Expr::CharLit: {
        // char is signed, as with cl; a multicharacter constant ('ab') is an int
        int count = 0;
        e->semaConst = true;
        e->semaValue = charLiteralValue(e->text, count);
        t = m_types.basic(e->text[0] == 'L' ? Type::WChar : count > 1 ? Type::Int : Type::Char);
        break;
    }
    case cxx::Expr::StringLit: {
        std::vector<unsigned long> units;
        const bool wide = stringLiteralUnits(e->text, units);
        const long n = static_cast<long>(units.size());
        t = m_types.array(m_types.qualified(m_types.basic(wide ? Type::WChar : Type::Char), true, false), n + 1);
        e->semaLvalue = true;
        break;
    }
    case cxx::Expr::BoolLit: t = m_types.basic(Type::Bool); e->semaConst = true; e->semaValue = e->text == "true"; break;
    case cxx::Expr::This: {
        Symbol* cls = m_currentClass;
        if (!cls || !m_currentFunction || m_currentFunction->isStatic) { error(e->loc, "S122", "'this' outside a non-static member function"); break; }
        const Type* ct = m_types.classType(cls);
        if (m_currentFunction->type && m_currentFunction->type->constMethod) ct = m_types.qualified(ct, true, false);
        t = m_types.pointer(ct);
        break;
    }
    case cxx::Expr::Name: t = exprName(e, in); break;
    case cxx::Expr::Paren: t = expr(e->kids[0], in); e->semaLvalue = e->kids[0]->semaLvalue; e->semaConst = e->kids[0]->semaConst; e->semaValue = e->kids[0]->semaValue; e->semaSym = e->kids[0]->semaSym; break;
    case cxx::Expr::Unary: t = exprUnary(e, in); break;
    case cxx::Expr::PostIncDec: {
        const Type* ot = m_types.unref(expr(e->kids[0], in));
        if (ot->kind == Type::Class) {
            // the postfix form is operator++(int): a literal 0 is its second operand (kept as kids[1])
            if (e->kids.size() < 2) {
                cxx::Expr* zero = nodeArena().expr(cxx::Expr::IntLit, e->loc);
                zero->text = "0";
                expr(zero, in);
                e->kids.push_back(zero);
            }
            const Type* r = 0;
            std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]); ops.push_back(e->kids[1]);
            Symbol* f = classOperator(e->text, e, ops, in, r);
            if (f) { e->semaSym = f; t = r; break; }
            // the built-in postfix operator (13.6/3-5, row G83): the operand converted by its conversion function to a
            // reference took its place, and the literal 0 goes
            const Type* nt = m_types.unref(e->kids[0]->semaType);
            if (nt->kind == Type::Class) { error(e->loc, "S109", "no postfix operator" + e->text + " for " + ot->text()); break; }
            e->kids.pop_back();
            if (!e->kids[0]->semaLvalue) { error(e->loc, "S108", "operand of " + e->text + " is not an lvalue"); break; }
            if (nt->isConst) { error(e->loc, "S104", "cannot modify a const value"); break; }
            t = m_types.unqualified(nt);
            break;
        }
        if (ot->kind == Type::Enum) {
            // an enumeration operand: a user-declared operator++(E&, int) (row G170), with the literal 0 as above;
            // without one the built-in operator
            cxx::Expr* zero = nodeArena().expr(cxx::Expr::IntLit, e->loc);
            zero->text = "0";
            expr(zero, in);
            const Type* r = 0;
            std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]); ops.push_back(zero);
            if (e->kids.size() < 2) e->kids.push_back(zero); else e->kids[1] = zero;
            Symbol* f = classOperator(e->text, e, ops, in, r);
            if (f) { e->semaSym = f; t = r; break; }
            e->kids.pop_back();
        }
        if (ot->kind == Type::Dependent || ot->kind == Type::Error) { t = ot; break; }
        if (!e->kids[0]->semaLvalue) { error(e->loc, "S108", "operand of " + e->text + " is not an lvalue"); break; }
        if (ot->isConst) { error(e->loc, "S104", "cannot modify a const value"); break; }
        t = m_types.unqualified(ot);
        break;
    }
    case cxx::Expr::Binary: t = exprBinary(e, in); break;
    case cxx::Expr::Assign: t = exprAssign(e, in); break;
    case cxx::Expr::Cond: {
        expr(e->kids[0], in); e->kids[0] = boolContext(e->kids[0], in);
        const Type* a = expr(e->kids[1], in); const Type* b = expr(e->kids[2], in);
        const Type* av = valueType(e->kids[1]); const Type* bv = valueType(e->kids[2]);
        if (!valueType(e->kids[0])->isScalar() && valueType(e->kids[0])->kind != Type::Dependent && valueType(e->kids[0])->kind != Type::Error) error(e->loc, "S109", "condition of ?: must be scalar");
        if (av->kind == Type::Dependent || bv->kind == Type::Dependent) { t = av; break; }
        const Type* ar = m_types.unref(a);
        const Type* br = m_types.unref(b);
        // two lvalues of one scalar type, one of them const: an lvalue of the const type (5.16/3, /4, row G130: `const
        // int& r = t ? i : ci;` bound a copy); not with a const variable whose initialiser is a constant, which cl folds
        // to its value before it looks at the conditional (string::npos has no storage either), nor with a volatile
        // operand (row G221)
        double folded = 0;
        const bool constArm = ar != br && ar->isScalar() && br->isScalar() && !ar->isVolatile && !br->isVolatile && m_types.unqualified(ar) == m_types.unqualified(br)
            && !e->kids[1]->semaConst && !e->kids[2]->semaConst && !(ar->isFloating() && (floatingConstant(e->kids[1], folded, true, 0) || floatingConstant(e->kids[2], folded, true, 0)));
        if (e->kids[1]->semaLvalue && e->kids[2]->semaLvalue && (ar == br || constArm || (ar->kind == Type::Class && m_types.unqualified(ar) == m_types.unqualified(br)))) {
            // two lvalues of one type that differ in cv-qualification: an lvalue of the more qualified type
            e->semaLvalue = true;
            t = m_types.qualified(m_types.unqualified(ar), ar->isConst || br->isConst, ar->isVolatile || br->isVolatile);
        }
        else if (av == bv) t = av;
        else if (av->isArithmetic() && bv->isArithmetic()) t = m_types.arithmeticResult(av, bv);
        else if (av->isPointer() && (bv->isPointer() || isNullConstant(e->kids[2]))) t = av->kind == Type::NullPtr ? bv : av;
        else if (bv->isPointer() && isNullConstant(e->kids[1])) t = bv;
        else if (av->kind == Type::Class && bv->kind == Type::Class && av->decl && bv->decl && (derivesFrom(av->decl, bv->decl, 0) || derivesFrom(bv->decl, av->decl, 0))) t = derivesFrom(av->decl, bv->decl, 0) ? bv : av;
        else if (av->kind == Type::Error || bv->kind == Type::Error) t = m_types.error();
        else {
            Conversion c1 = convert(e->kids[2], av, in); Conversion c2 = convert(e->kids[1], bv, in);
            // (the operand converted through a converting constructor keeps the one chosen, as converted() notes it;
            // row G182: `t ? s : 0` with Str(const char*) left the temporary unbuilt)
            if (c1.rank != Conversion::None) { t = av; if (c1.userFunction && c1.userFunction->isConstructor) { noteUse(c1.userFunction); e->kids[2]->semaCtor = c1.userFunction; } }
            else if (c2.rank != Conversion::None) { t = bv; if (c2.userFunction && c2.userFunction->isConstructor) { noteUse(c2.userFunction); e->kids[1]->semaCtor = c2.userFunction; } }
            else error(e->loc, "S109", "incompatible operands in ?: " + av->text() + " and " + bv->text());
        }
        if (e->kids[0]->semaConst && e->kids[1]->semaConst && e->kids[2]->semaConst) { e->semaConst = true; e->semaValue = exprConstantIn(e->kids[0]->semaValue ? e->kids[1] : e->kids[2], t); }
        break;
    }
    case cxx::Expr::Comma: {
        expr(e->kids[0], in); t = expr(e->kids[1], in);
        const Type* l = valueType(e->kids[0]); const Type* r = valueType(e->kids[1]);
        if (l->kind == Type::Class || r->kind == Type::Class || l->kind == Type::Enum || r->kind == Type::Enum) {
            // a user-defined operator, (13.3.1.2: a member of the left operand's class, or a free function found by
            // ordinary and argument-dependent lookup; for enumeration operands row G170's candidates) takes the
            // place of the built-in comma
            const Type* res = 0;
            std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]); ops.push_back(e->kids[1]);
            Symbol* f = classOperator(",", e, ops, in, res);
            if (f) { e->semaSym = f; e->semaLvalue = res->kind == Type::Reference; t = res; break; }
        }
        e->semaLvalue = e->kids[1]->semaLvalue;
        break;
    }
    case cxx::Expr::Call: t = exprCall(e, in); break;
    case cxx::Expr::Index: {
        const Type* bt = expr(e->kids[0], in); expr(e->kids[1], in);
        const Type* b = m_types.unref(bt); const Type* i = valueType(e->kids[1]);
        if (b->kind == Type::Class || (i->kind == Type::Class && b->kind != Type::Dependent)) {
            const Type* r = 0; std::vector<cxx::Expr*> ops; ops.push_back(e->kids[0]); ops.push_back(e->kids[1]);
            Symbol* f = classOperator("[]", e, ops, in, r);
            if (f) { e->semaSym = f; t = r; if (r->kind == Type::Reference) e->semaLvalue = true; break; }
            // the built-in [] (13.6/13, row G83): `a[d]` with `operator int*()` or a class index converted by its
            // conversion function, in place
            b = m_types.unref(e->kids[0]->semaType); i = valueType(e->kids[1]);
            if (b->kind == Type::Class || i->kind == Type::Class) { error(e->loc, "S109", "no operator[] for " + b->text() + " and " + i->text()); break; }
        }
        if (b->kind == Type::Dependent || i->kind == Type::Dependent) { t = m_types.dependent(0); break; }
        const Type* bv = valueType(e->kids[0]);
        if (bv->kind == Type::Pointer && i->isIntegral()) { t = bv->inner; e->semaLvalue = true; }
        else if (i->kind == Type::Pointer && bv->isIntegral()) { t = i->inner; e->semaLvalue = true; }
        else if (bv->kind != Type::Error && i->kind != Type::Error) error(e->loc, "S109", "cannot index " + bv->text() + " with " + i->text());
        break;
    }
    case cxx::Expr::Member: t = exprMember(e, in); break;
    case cxx::Expr::Cast: case cxx::Expr::NamedCast: case cxx::Expr::FunctionalCast: {
        if (e->kind == cxx::Expr::FunctionalCast && e->type && e->type->spec.kind == cxx::DeclSpec::Named && (!e->type->decl || e->type->decl->parts.empty())) {
            // "f(args)" parsed as a cast because f is also a type: a visible function of that name hides the type
            std::vector<Symbol*> all;
            resolveName(e->type->spec.name, in, false, &all);
            bool isFunction = false;
            for (size_t k = 0; k < all.size(); ++k) if ((all[k]->kind == Symbol::Function && !all[k]->isConstructor) || all[k]->kind == Symbol::FunctionTemplate) isFunction = true;   // inside a class its constructors carry the class name
            if (isFunction) {
                cxx::Expr* callee = nodeArena().expr(cxx::Expr::Name, e->loc);
                callee->name = e->type->spec.name;
                e->kind = cxx::Expr::Call;
                e->kids.insert(e->kids.begin(), callee);
                e->type = 0;
                t = exprCall(e, in);
                break;
            }
        }
        const Type* to = typeOf(e->type->spec, in);
        if (e->type->decl) to = applyDeclarator(to, *e->type->decl, in, 0);
        t = exprCast(e, in, to, e->kind == cxx::Expr::FunctionalCast);
        if (e->kind != cxx::Expr::FunctionalCast && e->kids.size() == 1 && e->kids[0]->semaConst && to->isIntegral()) { e->semaConst = true; e->semaValue = exprConstantIn(e->kids[0], to); }
        if (to->kind == Type::Reference) e->semaLvalue = true;
        break;
    }
    case cxx::Expr::SizeofExpr: { expr(e->kids[0], in); const Type* ot = m_types.unref(e->kids[0]->semaType); t = m_types.sizeType(); memberPointerSizeUse(ot); if (ot->kind != Type::Dependent && ot->kind != Type::Error && completeForSizeof(ot, in, e->loc)) { e->semaConst = true; e->semaValue = m_types.sizeOf(ot); } break; }
    case cxx::Expr::SizeofType: {
        const Type* st = typeOf(e->type->spec, in);
        if (e->type->decl) st = applyDeclarator(st, *e->type->decl, in, 0);
        st = m_types.unref(st);                 // sizeof(T&) is sizeof(T) (5.3.3/2)
        t = m_types.sizeType();
        memberPointerSizeUse(st);
        if (st->kind != Type::Dependent && st->kind != Type::Error && completeForSizeof(st, in, e->loc)) { e->semaConst = true; e->semaValue = m_types.sizeOf(st); }
        break;
    }
    case cxx::Expr::New: t = exprNew(e, in); break;
    case cxx::Expr::Delete: { expr(e->kids[0], in); const Type* pt = valueType(e->kids[0]); if (pt->kind != Type::Pointer && pt->kind != Type::Dependent && pt->kind != Type::Error) error(e->loc, "S109", "delete of a non-pointer of type " + pt->text()); if (pt->kind == Type::Pointer) { destructorAccess(pt->inner, e->loc, in); if (!e->globalScope) deallocationAccess(pt->inner, e->arrayDelete, e->loc, in); } t = m_types.basic(Type::Void); break; }
    case cxx::Expr::Throw:
        if (!e->kids.empty()) {
            expr(e->kids[0], in);
            // the exception object is a copy of the operand (15.1/3): an lvalue of a class is copied by the copy
            // constructor, which must be accessible (15.1/5)
            const Type* xt = e->kids[0]->semaType ? m_types.unqualified(valueType(e->kids[0])) : 0;
            if (xt && xt->kind == Type::Class && xt->decl && xt->decl->isDefinition && !xt->decl->isDependentContext && e->kids[0]->semaLvalue) {
                std::vector<Symbol*> ctors;
                lookupMember(xt->decl, xt->decl->ctorName(), ctors);
                for (size_t i = 0; i < ctors.size(); ++i) {
                    Symbol* c = ctors[i];
                    if (c->kind != Symbol::Function || c->isImplicit || !c->type || c->type->kind != Type::Function || c->type->params.size() != 1) continue;
                    const Type* p0 = c->type->params[0];
                    if (p0->kind == Type::Reference && m_types.unqualified(p0->inner) == xt) { accessCheck(c, e->loc, in, xt->decl); break; }
                }
            }
        }
        t = m_types.basic(Type::Void); break;
    case cxx::Expr::Typeid: {
        // 5.2.8: an lvalue of type const std::type_info; typeid(type-id) and typeid(expr) of a non-polymorphic
        // operand name the static type (IrGen evaluates the operand only when it is a polymorphic class lvalue)
        if (e->type) { const Type* ot = typeOf(e->type->spec, in); if (e->type->decl) ot = applyDeclarator(ot, *e->type->decl, in, 0); e->semaOperand = ot; }
        else if (!e->kids.empty()) { expr(e->kids[0], in); e->semaOperand = e->kids[0]->semaType; }
        Symbol* ti = stdClass("type_info");
        if (!ti) { error(e->loc, "S146", "typeid needs std::type_info: include <typeinfo> (cl C2027)"); t = m_types.error(); break; }
        // a std::type_info the program defines itself is not the class of the type descriptors (<typeinfo>'s, laid
        // out as vcruntime's: its _Data member holds the names); to cl the result's class is then undefined
        if (!ti->members || !ti->members->find("_Data")) { error(e->loc, "S146", "typeid: this 'std::type_info' is the program's own, not the one <typeinfo> defines: use of undefined type 'type_info' (cl C2027)"); t = m_types.error(); break; }
        t = m_types.reference(m_types.qualified(m_types.classType(ti), true, false));
        e->semaLvalue = true;
        break;
    }
    case cxx::Expr::InitList: error(e->loc, "S105", "a braced list is not an expression"); t = m_types.error(); break;
    case cxx::Expr::Error: t = m_types.error(); break;
    }
    --m_depth;
    e->semaType = t ? t : m_types.error();
    noteUse(e->semaSym);                        // a call, an operator, a named or address-taken function
    if (e->semaType->kind == Type::Class || e->semaType->kind == Type::Reference) classNeeded(m_types.unref(e->semaType));   // an object of class type: a complete class
    return e->semaType;
}

void Sema::localDecl(cxx::Decl* d, Scope* in, bool isHandler)
{
    if (d->kind == cxx::Decl::Class) { Symbol* c = declareClass(d->classDef, in, cxx::AccessPublic, 0); if (d->spec.thread) error(d->spec.loc, TargetTls::code(), TargetTls::message(TargetTls::BlockScope, c ? c->name : std::string("(unnamed)"))); return; }
    if (d->kind == cxx::Decl::Enum) { declareEnum(d->enumDef, in, cxx::AccessPublic); return; }
    if (d->kind != cxx::Decl::Simple) { declare(d, in, cxx::AccessPublic); return; }
    Symbol* defined = 0;
    if (d->spec.kind == cxx::DeclSpec::Class && d->spec.classDef) defined = declareClass(d->spec.classDef, in, cxx::AccessPublic, 0);
    else if (d->spec.kind == cxx::DeclSpec::Enum && d->spec.enumDef) defined = declareEnum(d->spec.enumDef, in, cxx::AccessPublic);
    const Type* base = defined ? m_types.qualified(defined->kind == Symbol::Class ? m_types.classType(defined) : m_types.enumType(defined), d->spec.isConst, d->spec.isVolatile) : typeOf(d->spec, in);
    for (size_t i = 0; i < d->declarators.size(); ++i) {
        cxx::InitDeclarator& id = d->declarators[i];
        cxx::Declarator* dcl = id.decl;
        if (!dcl) continue;
        std::vector<Symbol*> params;
        const Type* t = completedArray(applyDeclarator(base, *dcl, in, &params), id.init);
        if (isHandler) t = handlerType(t, dcl->loc);
        const std::string& name = dcl->name.parts.empty() ? std::string("") : dcl->name.parts.back().ident;
        // __declspec(thread) at block scope, a static local or an extern declaration among them (docs/design-selfhost.md 4.1)
        if (d->spec.thread) error(dcl->loc, TargetTls::code(), TargetTls::message(TargetTls::BlockScope, name));
        if (d->spec.isTypedef) { Symbol* td = m_prog.newSymbol(Symbol::Typedef, name, in); td->type = t; td->loc = dcl->loc; dcl->semaSym = td; continue; }
        if (t->kind == Type::Function) { declareFunction(d, dcl, d->spec, in, cxx::AccessPublic, t, params); continue; }
        if (d->spec.isExtern && id.init.kind == cxx::Initializer::None) {
            // a block-scope extern declaration names the variable of the enclosing namespace (C++98 3.5/7): no
            // storage, no construction here; one not declared there yet is declared there
            Scope* ns = in;
            while (ns && !ns->isNamespaceLike()) ns = ns->parent;
            Symbol* global = 0;
            const std::vector<Symbol*>* found = ns ? ns->find(name) : 0;
            if (found) for (size_t k = 0; k < found->size() && !global; ++k) if ((*found)[k]->kind == Symbol::Variable) global = (*found)[k];
            if (!global && ns) {
                global = m_prog.newSymbol(Symbol::Variable, name, ns);
                global->type = t; global->loc = dcl->loc; global->isExtern = true;
                ++m_stats.variables;
            }
            if (global) { in->add(global); dcl->semaSym = global; continue; }
        }
        // C4456 / C4457: a local hiding a local or a parameter of the same function (the scopes up to the function's)
        for (Scope* s = in->parent; s && !name.empty(); s = s->parent) {
            if (s->kind != Scope::Block && s->kind != Scope::Function) break;
            const std::vector<Symbol*>* v = s->find(name);
            Symbol* hidden = 0;
            if (v) for (size_t k = 0; k < v->size() && !hidden; ++k) if ((*v)[k]->kind == Symbol::Variable && (*v)[k]->isLocal) hidden = (*v)[k];
            if (hidden) { warning(dcl->loc, "S158", "declaration of '" + name + "' hides " + (hidden->isParam ? "function parameter (cl C4457)" : "previous local declaration (cl C4456)")); break; }
            if (s->kind == Scope::Function) break;
        }
        Symbol* var = m_prog.newSymbol(Symbol::Variable, name, in);
        var->type = t; var->loc = dcl->loc; var->isLocal = true; var->isStatic = d->spec.isStatic; var->isExtern = d->spec.isExtern;
        var->declAlign = d->spec.align;
        if (t->kind != Type::Reference && !d->spec.isExtern) abstractCheck(t, dcl->loc);
        // cl realigns the stack frame for such a local; this back end lays locals out by their type only
        if (d->spec.align > 0 && !d->spec.isStatic && !d->spec.isExtern)
            warning(dcl->loc, "S129", "__declspec(align(" + intToString(d->spec.align) + ")) on a local variable is not supported and is ignored");
        dcl->semaSym = var;
        ++m_stats.variables;
        const Type* tu = m_types.unref(t);
        if (tu->kind == Type::Class && tu->decl && !tu->decl->isDefinition && t->kind != Type::Reference && !ambiguousClassUse(tu, dcl->loc)) error(dcl->loc, "S113", "variable of incomplete type '" + tu->text() + "'");
        if (t->kind != Type::Reference && !d->spec.isExtern) classNeeded(t);
        if (t->kind != Type::Reference && !d->spec.isExtern) destructorAccess(t, dcl->loc, in);   // destroyed at the end of its scope, or after main
        if (!isHandler && !var->isStatic && !var->isExtern && t->kind != Type::Reference && tu->kind != Type::Class && tu->kind != Type::Error && tu->kind != Type::Dependent) {
            const Type* el = tu; while (el->kind == Type::Array) el = el->inner;
            if (el->kind != Type::Class) m_locals.push_back(var);
        }
        if (id.init.kind == cxx::Initializer::None) {
            if (isHandler || tu->kind == Type::Error) continue;
            if (t->kind == Type::Reference) error(dcl->loc, "S123", "reference '" + name + "' is not initialised");
            else if (tu->kind == Type::Class && tu->decl && tu->decl->isDefinition && !tu->decl->hasDefaultCtor && tu->decl->hasUserCtor) error(dcl->loc, "S107", "no default constructor for '" + tu->text() + "'");
            else if (tu->kind == Type::Class && tu->decl && tu->decl->isDefinition && tu->decl->hasUserCtor && !var->isStatic) {
                std::vector<Symbol*> ctors;
                lookupMember(tu->decl, tu->decl->ctorName(), ctors);
                std::vector<cxx::Expr*> none;
                Symbol* chosen = resolveOverload(ctors, none, 0, 0, in, dcl->loc, tu->decl->name + "::" + tu->decl->name, ReportNone);
                if (chosen) accessCheck(chosen, dcl->loc, in, tu->decl);
            }
            else if (t->isConst && t->kind != Type::Reference && tu->kind != Type::Class) error(dcl->loc, "S123", "const variable '" + name + "' is not initialised");
            continue;
        }
        if (id.init.kind == cxx::Initializer::Brace) { braceDeclInit(var, id.init, in); continue; }
        for (size_t a = 0; a < id.init.args.size(); ++a) expr(id.init.args[a], in);
        if (tu->kind == Type::Class && tu->decl && tu->decl->isDefinition && t->kind != Type::Reference) {
            std::vector<Symbol*> ctors;
            lookupMember(tu->decl, tu->decl->ctorName(), ctors);
            if (id.init.kind == cxx::Initializer::Assign && id.init.args.size() == 1) {
                Conversion c = convert(id.init.args[0], tu, in);
                if (c.rank == Conversion::None) error(dcl->loc, "S105", "cannot initialise '" + name + "' of type " + tu->text() + " from " + valueType(id.init.args[0])->text());
                else id.init.args[0] = converted(id.init.args[0], c, in);
            } else {
                var->initCtor = resolveOverload(ctors, id.init.args, 0, 0, in, dcl->loc, tu->decl->name + "::" + tu->decl->name, ReportAll);
                noteUse(var->initCtor);
                accessCheck(var->initCtor, dcl->loc, in, tu->decl);
            }
            continue;
        }
        if (tu->kind == Type::Error || tu->kind == Type::Dependent) { var->init = id.init.args.empty() ? 0 : id.init.args[0]; continue; }
        if (isStringInit(t, id.init)) {
            // char s[N] = "...": the literal's characters, then zeros; it must fit with its terminator, as in C++
            if (t->arraySize >= 0 && stringLiteralLength(id.init.args[0]->text) + 1 > t->arraySize) error(dcl->loc, "S105", "string literal too long for '" + name + "'");
            var->init = id.init.args[0];
            continue;
        }
        if (id.init.args.size() == 1) {
            Conversion c = convert(id.init.args[0], t, in);
            if (c.rank == Conversion::None && (valueType(id.init.args[0])->kind != Type::Error || functionTemplateName(id.init.args[0]))) error(dcl->loc, "S105", "cannot initialise '" + name + "' of type " + t->text() + " from " + operandText(id.init.args[0], valueType(id.init.args[0])));
            narrowingWarning(id.init.args[0], t, "initializing");
            id.init.args[0] = converted(id.init.args[0], c, in);
            if (t->isConst && id.init.args[0]->semaConst && t->isIntegral()) { var->hasConstValue = true; var->constValue = exprConstantIn(id.init.args[0], t); }
        } else if (!id.init.args.empty()) error(dcl->loc, "S105", "too many initialisers for '" + name + "'");
        var->init = id.init.args.empty() ? 0 : id.init.args[0];
    }
}

void Sema::stmt(cxx::Stmt* s, Scope* in, Symbol* fn)
{
    if (!s) return;
    switch (s->kind) {
    case cxx::Stmt::Compound: {
        Scope* b = m_prog.newScope(Scope::Block, in, fn);
        for (size_t i = 0; i < s->kids.size(); ++i) stmt(s->kids[i], b, fn);
        break;
    }
    case cxx::Stmt::ExprStmt: expr(s->expr, in); break;
    case cxx::Stmt::DeclStmt: localDecl(s->decl, in); break;
    case cxx::Stmt::If: case cxx::Stmt::While: case cxx::Stmt::Switch: case cxx::Stmt::DoWhile: {
        Scope* b = m_prog.newScope(Scope::Block, in, fn);
        if (s->decl) { localDecl(s->decl, b); conditionDeclConversion(s, b); }
        else if (s->expr) {
            expr(s->expr, b);
            if (s->kind != cxx::Stmt::Switch && s->expr->kind == cxx::Expr::Assign && s->expr->text == "=") warning(s->expr->loc, "S159", "assignment used as a condition (cl C4706)");
            s->expr = s->kind == cxx::Stmt::Switch ? integralContext(s->expr, b) : boolContext(s->expr, b);
            const Type* ct = valueType(s->expr);
            if (!ct->isScalar() && ct->kind != Type::Error && ct->kind != Type::Dependent && !(s->kind == cxx::Stmt::Switch && ct->kind == Type::Class)) error(s->loc, "S109", "condition of type " + ct->text() + " is not convertible to bool");
        }
        if (s->kind == cxx::Stmt::While || s->kind == cxx::Stmt::DoWhile) ++m_loopDepth;
        if (s->kind == cxx::Stmt::Switch) ++m_switchDepth;
        for (size_t i = 0; i < s->kids.size(); ++i) stmt(s->kids[i], b, fn);
        if (s->kind == cxx::Stmt::While || s->kind == cxx::Stmt::DoWhile) --m_loopDepth;
        if (s->kind == cxx::Stmt::Switch) --m_switchDepth;
        break;
    }
    case cxx::Stmt::For: {
        Scope* b = m_prog.newScope(Scope::Block, in, fn);
        if (s->init) stmt(s->init, b, fn);
        if (s->decl) { localDecl(s->decl, b); conditionDeclConversion(s, b); }
        else if (s->expr) {
            expr(s->expr, b);
            if (s->expr->kind == cxx::Expr::Assign && s->expr->text == "=") warning(s->expr->loc, "S159", "assignment used as a condition (cl C4706)");
            s->expr = boolContext(s->expr, b);
        }
        if (s->expr2) expr(s->expr2, b);
        ++m_loopDepth;
        for (size_t i = 0; i < s->kids.size(); ++i) stmt(s->kids[i], b, fn);
        --m_loopDepth;
        break;
    }
    case cxx::Stmt::Break: if (m_loopDepth == 0 && m_switchDepth == 0) error(s->loc, "S124", "break outside a loop or switch"); break;
    case cxx::Stmt::Continue: if (m_loopDepth == 0) error(s->loc, "S124", "continue outside a loop"); break;
    case cxx::Stmt::Return: {
        const Type* rt = fn && fn->type && fn->type->kind == Type::Function ? fn->type->inner : m_types.basic(Type::Void);
        if (s->expr) {
            expr(s->expr, in);
            if (rt->kind == Type::Void) { if (valueType(s->expr)->kind != Type::Void && valueType(s->expr)->kind != Type::Error) error(s->loc, "S125", "a void function returns a value"); }
            else if (rt->kind != Type::Dependent && rt->kind != Type::Error) {
                Conversion c = convert(s->expr, rt, in);
                if (c.rank == Conversion::None && ((valueType(s->expr)->kind != Type::Error && valueType(s->expr)->kind != Type::Dependent) || functionTemplateName(s->expr))) error(s->loc, "S105", "cannot convert " + operandText(s->expr, valueType(s->expr)) + " to the return type " + rt->text());
                narrowingWarning(s->expr, rt, "return");
                s->expr = converted(s->expr, c, in);
            }
        } else if (rt->kind != Type::Void && rt->kind != Type::Dependent && rt->kind != Type::Error && !(fn && (fn->isConstructor || fn->isDestructor))) error(s->loc, "S125", "return without a value in a function returning " + rt->text());
        break;
    }
    case cxx::Stmt::Goto: m_hasGoto = true; break;
    case cxx::Stmt::Asm: m_hasGoto = true; break;   // no flow warnings around assembler either
    case cxx::Stmt::Empty: case cxx::Stmt::Error: break;
    case cxx::Stmt::Label: case cxx::Stmt::Default: for (size_t i = 0; i < s->kids.size(); ++i) stmt(s->kids[i], in, fn); break;
    case cxx::Stmt::Case: {
        expr(s->expr, in);
        int64 v;
        if (!constantValue(s->expr, v) && valueType(s->expr)->kind != Type::Dependent) error(s->loc, "S114", "case label is not a constant");
        if (m_switchDepth == 0) error(s->loc, "S124", "case outside a switch");
        for (size_t i = 0; i < s->kids.size(); ++i) stmt(s->kids[i], in, fn);
        break;
    }
    case cxx::Stmt::Try: for (size_t i = 0; i < s->kids.size(); ++i) stmt(s->kids[i], in, fn); handlerOrder(s); break;
    case cxx::Stmt::Handler: {
        Scope* b = m_prog.newScope(Scope::Block, in, fn);
        if (s->decl) localDecl(s->decl, b, true);
        for (size_t i = 0; i < s->kids.size(); ++i) stmt(s->kids[i], b, fn);
        break;
    }
    }
}

// The type of a handler's exception-declaration (15.3). "Array of T" and "function returning T" are "pointer to T"
// and "pointer to function returning T" (15.3/2), as for a parameter: the handler's variable is that pointer, and so
// is the type the handler is matched by (an unnamed `catch (void ())` stopped the compiler, a named one declared a
// function; `catch (int a[3])` was matched as an array, which nothing thrown is). The type shall not be incomplete,
// nor a pointer or a reference to an incomplete type, cv void* apart (15.3/1): S163, and the type is the error type
// from there on. An incomplete class, void and an array of unknown bound are the incomplete types; a pointer to a
// pointer to one, a reference to a pointer to one and a pointer to a member of one are complete. cl 19.52 refuses the
// type itself (C2687) and the reference (C2316) and takes the pointer without a word; clang refuses all three
const Type* Sema::handlerType(const Type* t, const cxx::Loc& at)
{
    if (!t || t->kind == Type::Error || t->isDependent()) return t;
    if (t->kind == Type::Array) t = m_types.pointer(t->inner);
    else if (t->kind == Type::Function) t = m_types.pointer(t);
    const bool reference = t->kind == Type::Reference;
    const Type* object = reference ? t->inner : t;
    const bool pointer = !reference && object && object->kind == Type::Pointer;
    const Type* to = pointer ? object->inner : object;
    if (!to || to->kind == Type::Error || to->isDependent()) return t;
    if (pointer && to->isVoid()) return t;
    const bool incomplete = to->isVoid() || (to->kind == Type::Class && to->decl && !to->decl->isDefinition) || (to->kind == Type::Array && to->arraySize < 0);
    if (!incomplete) return t;
    error(at, "S163", "'" + t->text() + "': a handler cannot catch " + (pointer ? "a pointer to " : reference ? "a reference to " : "") + "the incomplete type '" + to->text()
        + "' (C++98 15.3/1; " + (pointer ? "cl accepts it" : reference ? "cl C2316" : "cl C2687") + ")");
    return m_types.error();
}

// The handlers of one try block, in their order (15.3). A handler after catch (...) is ill-formed (15.3/6: S161,
// cl C2311). A handler that an earlier one of the block hides is valid and never entered (15.3/5), so it is a warning
// (S162) where cl reports it: for the same type, cv-qualifiers and references apart (cl makes these errors: C2312,
// C2313 when the earlier one is the reference, C2315 when the later one is), for a class after an unambiguous public
// base class of it and for a pointer to one after a pointer to the other (cl's warning C4286), and for a pointer
// after one to the same type with more qualifiers (C2312). Given only where 15.3/3 says the earlier handler catches
// everything the later one would: cl's C4286 for a private or ambiguous base and for `B*` before `const D*` is not
// repeated. Not given where cl is silent though the handler is dead (`D&` before `const D&`, `B` before `D&`,
// `void*` before a pointer, a reference to a pointer before a pointer to a derived class)
void Sema::handlerOrder(cxx::Stmt* tryStmt)
{
    std::vector<cxx::Stmt*> hs;
    for (size_t i = 0; i < tryStmt->kids.size(); ++i) if (tryStmt->kids[i] && tryStmt->kids[i]->kind == cxx::Stmt::Handler) hs.push_back(tryStmt->kids[i]);
    std::vector<const Type*> types(hs.size(), static_cast<const Type*>(0));
    for (size_t i = 0; i < hs.size(); ++i) {
        const cxx::Decl* d = hs[i]->decl;
        if (hs[i]->catchAll || !d || d->kind != cxx::Decl::Simple || d->declarators.empty() || !d->declarators[0].decl) continue;
        const Symbol* var = d->declarators[0].decl->semaSym;
        if (var && var->kind == Symbol::Variable && var->type && !var->type->isDependent()) types[i] = var->type;
    }
    for (size_t i = 1; i < hs.size(); ++i) {
        size_t all = i;
        for (size_t k = 0; k < i && all == i; ++k) if (hs[k]->catchAll) all = k;
        if (all != i) {
            error(hs[i]->loc, "S161", "a handler after 'catch (...)' on line " + intToString(hs[all]->loc.line) + ": '...' must be the last handler of its try block (C++98 15.3/6; cl C2311)");
            continue;
        }
        if (!types[i]) continue;
        const bool ref2 = types[i]->kind == Type::Reference;
        const Type* u2 = m_types.decay(m_types.unref(types[i]));
        const Type* v2 = m_types.unqualified(u2);
        if (v2->kind == Type::Error) continue;
        for (size_t k = 0; k < i; ++k) {
            if (!types[k]) continue;
            const bool ref1 = types[k]->kind == Type::Reference;
            const Type* u1 = m_types.decay(m_types.unref(types[k]));
            const Type* v1 = m_types.unqualified(u1);
            const char* how = 0;
            if (v1 == v2) {
                // two references: cl reports the later one only when it has no qualifier the earlier one lacks
                if (ref1 && ref2 && ((u2->isConst && !u1->isConst) || (u2->isVolatile && !u1->isVolatile))) continue;
                how = ref2 && !ref1 ? "reference is caught by '%' (cl C2315)" : ref1 && !ref2 ? "is caught by reference ('%') (cl C2313)" : "is caught by '%' (cl C2312)";
            } else {
                const Type* c1 = v1; const Type* c2 = v2;
                bool pointers = false;
                if (v1->kind == Type::Pointer && v2->kind == Type::Pointer && !ref1 && !ref2 && v1->inner && v2->inner) {
                    // a qualification conversion of the pointer thrown: the earlier pointee has every qualifier of the later
                    if ((v2->inner->isConst && !v1->inner->isConst) || (v2->inner->isVolatile && !v1->inner->isVolatile)) continue;
                    c1 = m_types.unqualified(v1->inner); c2 = m_types.unqualified(v2->inner);
                    pointers = true;
                }
                if (pointers && c1 == c2) how = "is caught by '%' (cl C2312)";
                else if (c1->kind == Type::Class && c2->kind == Type::Class && c1->decl && c2->decl && c1->decl != c2->decl && c2->decl->isDefinition
                         && (pointers || ref1 || !ref2)
                         && derivesFrom(c2->decl, c1->decl, 0) && baseSubobjects(c2->decl, c1->decl) == 1
                         && accessIn(c2->decl, c1->decl, cxx::AccessPublic, 0, 0) == 0) how = "is caught by base class ('%') (cl C4286)";
            }
            if (!how) continue;
            std::string text = how;
            const size_t at = text.find('%');
            text = text.substr(0, at) + types[k]->text() + text.substr(at + 1);
            const size_t tail = text.rfind(" (cl");
            warning(hs[i]->loc, "S162", "'" + types[i]->text() + "': " + text.substr(0, tail) + " on line " + intToString(hs[k]->loc.line) + ": the handler is never entered" + text.substr(tail));
            break;
        }
    }
}

// (row G187) the namespace-scope declarations a function body sees (3.4.1/1, /4, 3.4.2): those before its definition,
// for a function defined in a class those up to the end of the outermost class (3.3.6/1, 3.4.1/8, /9); -1, all of
// them, for an instantiation's member and a function template's specialisation (cl looks their names up where they
// are instantiated) and for a body analysed after the declaration pass (a local class's member)
int Sema::bodyLookupLimit(const Symbol* fn, Scope* enclosing) const
{
    if (fn->instantiatedFrom || fn->isDependentContext) return -1;
    return lookupLimitAt(fn->defSeq, enclosing);
}

// the same for what was declared where seq symbols existed, in the scope enclosing (a default argument, an initialiser
// of namespace scope or of a static member: their names are bound there, 8.3.6/5, 3.4.1/13, 9.4.2/2)
int Sema::lookupLimitAt(int seq, Scope* enclosing) const
{
    if (seq < 0) return -1;
    if (seq >= m_declSeqEnd) {
        // analysed after the declaration pass: a local class's member (or its default argument) sees what the body
        // the class is declared in sees
        for (Scope* s = enclosing; s; s = s->parent) {
            if (s->kind == Scope::Instantiation || s->kind == Scope::TemplateParams) return -1;
            if (s->kind == Scope::Class && s->owner && s->owner->outerLimit >= 0) return s->owner->outerLimit;
        }
        return -1;
    }
    int limit = seq;
    for (Scope* s = enclosing; s; s = s->parent) {
        if (s->kind == Scope::Instantiation || s->kind == Scope::TemplateParams) return -1;
        if (s->kind != Scope::Class || !s->owner) continue;
        const Symbol* c = s->owner;
        if (c->instantiatedFrom || c->isImplicitInstantiation || c->isDependentContext || c->specOrder > 0) return -1;
        if (c->endSeq > limit) limit = c->endSeq;
    }
    return limit;
}

void Sema::analyzeFunctionBody(Symbol* fn, cxx::Decl* def, Scope* enclosing)
{
    Scope* fs = m_prog.newScope(Scope::Function, enclosing, fn);
    const int savedLimit = m_lookupLimit;
    m_lookupLimit = bodyLookupLimit(fn, enclosing);
    fn->body = fs;
    for (size_t i = 0; i < fn->params.size(); ++i) {
        Symbol* p = fn->params[i];
        if (!p->name.empty()) { p->scope = fs; fs->add(p); }
        p->isLocal = true;
    }
    Symbol* savedFn = m_currentFunction; Symbol* savedClass = m_currentClass;
    m_currentFunction = fn; m_currentClass = fn->ownerClass;
    int savedLoop = m_loopDepth, savedSwitch = m_switchDepth;
    m_loopDepth = 0; m_switchDepth = 0;
    std::vector<Symbol*> savedLocals; savedLocals.swap(m_locals);
    const bool savedGoto = m_hasGoto; m_hasGoto = false;
    const size_t diagMark = m_diags.size();
    // 10.4/3: no parameter or result of an abstract class (checked at the definition, as cl's C2259)
    for (size_t i = 0; i < fn->params.size(); ++i) if (fn->params[i]->type && fn->params[i]->type->kind != Type::Reference) abstractCheck(fn->params[i]->type, fn->loc);
    if (fn->type && fn->type->kind == Type::Function && fn->type->inner && fn->type->inner->kind != Type::Reference && fn->type->inner->kind != Type::Pointer) abstractCheck(fn->type->inner, fn->loc);
    for (size_t i = 0; i < def->memInits.size(); ++i) {
        cxx::MemInit& mi = def->memInits[i];
        for (size_t a = 0; a < mi.args.size(); ++a) expr(mi.args[a], fs);
        if (!fn->ownerClass) continue;
        std::vector<Symbol*> out;
        if (mi.name.parts.size() == 1) { const std::vector<Symbol*>* v = fn->ownerClass->members->find(mi.name.parts[0].ident); if (v) out = *v; }
        Symbol* target = out.empty() ? 0 : out[0];
        const Type* tt = 0;
        if (target && target->kind == Symbol::Variable) tt = target->type;
        else {
            const Type* bt = namedType(mi.name, fs, "", mi.loc);
            if (bt->kind == Type::Class) tt = bt;
            else if (bt->kind != Type::Dependent && bt->kind != Type::Error) { error(mi.loc, "S126", "'" + mi.name.text() + "' is neither a member nor a base"); continue; }
        }
        if (!tt) continue;
        const Type* tu = m_types.unref(tt);
        if (tu->kind == Type::Class && tu->decl && tu->decl->isDefinition) {
            std::vector<Symbol*> ctors; lookupMember(tu->decl, tu->decl->ctorName(), ctors);
            Symbol* chosen = resolveOverload(ctors, mi.args, 0, 0, fs, mi.loc, tu->decl->name + "::" + tu->decl->name, ReportAll);
            noteUse(chosen);
            mi.semaSym = chosen;
            // a reference member's temporary is built by the converting constructor the reference's initialisation
            // chooses (8.5.3/5, 13.3.1.4; row G182: `const Str& a; H() : a(0)` left it unbuilt)
            if (tt->kind == Type::Reference && mi.args.size() == 1) noteCtor(mi.args[0], tt, fs);
        } else if (mi.args.size() == 1) {
            Conversion c = convert(mi.args[0], tt, fs);
            if (c.rank == Conversion::None && (valueType(mi.args[0])->kind != Type::Error || functionTemplateName(mi.args[0]))) error(mi.loc, "S105", "cannot initialise '" + mi.name.text() + "' of type " + tt->text() + " from " + operandText(mi.args[0], valueType(mi.args[0])));
            // a reference member bound through a conversion function that returns a reference: the call, as a
            // declaration's (row G94: "Holder(R& r) : i(r)" bound the member to r itself); a reference to a scalar
            // through any conversion function, its result then bound or converted into a temporary (row G101:
            // "const int& i; H1(X& x) : i(x)" with operator int() bound x's bytes)
            else if (tt->kind == Type::Reference && c.userFunction && c.userFunction->isConversion && c.userFunction->type &&
                     c.userFunction->type->kind == Type::Function && c.userFunction->type->inner &&
                     ((c.userFunction->type->inner->kind == Type::Reference && m_types.unqualified(c.userFunction->type->inner->inner) == m_types.unqualified(tt->inner)) ||
                      tu->kind != Type::Class))
                mi.args[0] = converted(mi.args[0], c, fs);
        }
    }
    stmt(def->body, fs, fn);
    functionWarnings(fn, def, diagMark);
    m_locals.swap(savedLocals);
    m_hasGoto = savedGoto;
    m_loopDepth = savedLoop; m_switchDepth = savedSwitch;
    m_currentFunction = savedFn; m_currentClass = savedClass;
    m_lookupLimit = savedLimit;
    ++m_stats.functionsDefined;
}

bool Sema::isLazyMember(const Symbol* fn) const
{
    if (fn->kind != Symbol::Function || fn->isVirtual) return false;   // the vtable needs every virtual member
    if (fn->isExplicitInstantiation) return false;                      // named by an explicit instantiation definition (14.7.2)
    // a function template specialisation exists only because something referred to it, and that something may
    // itself be a member nobody uses (Vector<Vector<double, 3>, 3>::normalized calling operator/)
    if (fn->instantiatedFrom && fn->instantiatedFrom->kind == Symbol::FunctionTemplate) return true;
    // a member of an implicit instantiation, or of a class nested in one
    for (const Symbol* c = fn->ownerClass; c; c = (c->scope && c->scope->kind == Scope::Class) ? c->scope->owner : 0)
        if (c->isImplicitInstantiation) return true;
    return false;
}

bool Sema::parksBody(const Symbol* fn) const
{
    if (fn->kind != Symbol::Function || fn->isVirtual || fn->isExplicitInstantiation || fn->specOrder > 0) return false;   // (an explicit specialisation is the program's own)
    if (fn->isConstructor || fn->isDestructor || fn->isConversion || fn->isImplicit) return false;
    if (fn->instantiatedFrom && fn->instantiatedFrom->kind == Symbol::FunctionTemplate) return false;
    if (fn->name == "operator=" || fn->name.compare(0, 12, "operator new") == 0 || fn->name.compare(0, 15, "operator delete") == 0) return false;
    for (const Symbol* c = fn->ownerClass; c; c = (c->scope && c->scope->kind == Scope::Class) ? c->scope->owner : 0)
        if (c->isImplicitInstantiation) return true;
    return false;   // (a friend an instantiation defines has no owner class)
}

// the body of a specialisation made for an operator's candidate (resolveOverload's operands) is queued once the
// specialisation is used or made again for another call
void Sema::releaseBody(Symbol* fn)
{
    if (m_deferred.empty()) return;
    std::map<Symbol*, PendingBody>::iterator d = m_deferred.find(fn);
    if (d == m_deferred.end()) return;
    PendingBody pb = d->second;
    m_deferred.erase(d);
    queueBody(pb);
}

void Sema::noteUse(Symbol* used)
{
    if (used && used->kind == Symbol::Function) releaseBody(used);
    if (used && used->kind == Symbol::Function) {
        // (row G134) a member whose body waits is analysed now, after the body that uses it
        used->bodyNeeded = true;
        if (used->bodyParked) {
            used->bodyParked = false;
            std::map<Symbol*, PendingBody>::iterator p = m_parked.find(used);
            if (p != m_parked.end()) { m_pending.push_back(p->second); m_parked.erase(p); }
        }
    }
    if (used && used->kind == Symbol::Function) { m_uses[m_currentFunction].insert(used); if (used->specOrder > 0 || used->instantiatedFrom || used->ownerClass) specializationUse(used); }
    else if (used && used->kind == Symbol::Variable && used->isMember && used->isStatic) specializationUse(used);
}

const std::vector<Diag>* Sema::heldDiagnostics(Symbol* fn) const
{
    std::map<Symbol*, std::vector<Diag> >::const_iterator it = m_held.find(fn);
    return it == m_held.end() ? 0 : &it->second;
}

void Sema::reportUsedFailedMembers()
{
    if (m_held.empty()) return;
    // everything that is not a tentatively analysed member is real code; walk what it uses
    std::vector<Symbol*> work;
    std::set<Symbol*> reached;
    for (std::map<Symbol*, std::set<Symbol*> >::iterator it = m_uses.begin(); it != m_uses.end(); ++it)
        if (!m_lazyMembers.count(it->first)) work.push_back(it->first);
    while (!work.empty()) {
        Symbol* f = work.back(); work.pop_back();
        std::map<Symbol*, std::set<Symbol*> >::iterator u = m_uses.find(f);
        if (u == m_uses.end()) continue;
        for (std::set<Symbol*>::iterator g = u->second.begin(); g != u->second.end(); ++g)
            if (m_lazyMembers.count(*g) && reached.insert(*g).second) work.push_back(*g);
    }
    // a used member's errors are real (in symbol creation order, so the output does not depend on addresses)
    for (size_t i = 0; i < m_prog.symbols.size(); ++i) {
        Symbol* f = m_prog.symbols[i];
        if (!reached.count(f) || !m_held.count(f)) continue;
        const std::vector<Diag>& held = m_held[f];
        m_diags.insert(m_diags.end(), held.begin(), held.end());
    }
}

void Sema::analyzeBodies()
{
    // (in a body and in an initialiser the context of a member type's name is known: memberTypeAccess)
    const bool savedTypeAccess = m_typeAccess;
    m_typeAccess = true;
    m_declSeqEnd = static_cast<int>(m_prog.symbols.size());
    // instantiations may queue more bodies while others are analysed
    for (size_t i = 0; i < m_pending.size(); ++i) {
        PendingBody pb = m_pending[i];
        m_lookupLimit = -1;
        // (nothing of an instantiation partial ordering made up is analysed: it is never used nor emitted; row G32)
        bool synthetic = inSyntheticClass(pb.fn);
        for (Scope* sc = pb.scope; sc && !synthetic; sc = sc->parent) synthetic = sc->owner && sc->owner->isSynthetic;
        if (synthetic) continue;
        m_bodyOrder = pb.order;
        m_bodySpecOrder = pb.specOrder;
        if (pb.fn->kind == Symbol::Function) {
            if (pb.fn->body) continue;
            if (!isLazyMember(pb.fn)) { analyzeFunctionBody(pb.fn, pb.def, pb.scope); continue; }
            // tentative: errors are held back until the member turns out to be used
            m_lazyMembers.insert(pb.fn);
            pb.fn->isLazyInstantiation = true;
            // (row G134) an ordinary member nothing has used yet waits until something does (noteUse queues it again)
            if (!pb.fn->bodyNeeded && parksBody(pb.fn)) {
                if (m_parked.insert(std::make_pair(pb.fn, pb)).second) pb.fn->bodyParked = true;
                continue;
            }
            size_t mark = m_diags.size();
            analyzeFunctionBody(pb.fn, pb.def, pb.scope);
            bool failed = false;
            for (size_t k = mark; k < m_diags.size(); ++k) if (m_diags[k].severity == Diag::Error) failed = true;
            if (failed) {
                pb.fn->instantiationFailed = true;
                m_held[pb.fn].assign(m_diags.begin() + static_cast<long>(mark), m_diags.end());
                m_diags.resize(mark);
            }
            continue;
        }
        // a namespace-scope or static member variable initializer
        Symbol* var = pb.fn;
        if (!var->init) continue;
        Scope* scope = var->ownerClass ? var->ownerClass->members : pb.scope;
        // every argument of "T x(a, b)": the declarator's initializer holds them all
        std::vector<cxx::Expr*> args;
        args.push_back(var->init);
        cxx::InitDeclarator* idp = 0;
        if (pb.def) for (size_t k = 0; k < pb.def->declarators.size(); ++k) if (pb.def->declarators[k].decl && pb.def->declarators[k].decl->semaSym == var && !pb.def->declarators[k].init.args.empty()) { idp = &pb.def->declarators[k]; args = idp->init.args; break; }
        Symbol* savedClass = m_currentClass;
        m_currentClass = var->ownerClass;
        // (row G187) the names of a default argument or an initialiser written in the unit are those declared before it
        if (!var->isDependentContext) m_lookupLimit = lookupLimitAt(pb.seq, var->isParam ? pb.scope : scope);
        if (idp && idp->init.kind == cxx::Initializer::Brace) {
            braceDeclInit(var, idp->init, scope);
            m_currentClass = savedClass;
            if (var->init && var->type->isConst && var->init->semaConst && var->type->isIntegral()) { var->hasConstValue = true; var->constValue = exprConstantIn(var->init, var->type); }
            continue;
        }
        m_initSeq = var->declSeq;
        for (size_t k = 0; k < args.size(); ++k) expr(args[k], scope);
        m_initSeq = -1;
        m_currentClass = savedClass;
        const Type* tu = m_types.unref(var->type);
        // (a reference to a class is initialised as a reference, below: its initialiser converted as a local
        // reference's is, a conversion function's call wrapped; row G121: taken for a constructor call of the class,
        // `const R& r = xx;` with `X::operator R()` never called the function and read a zeroed R)
        if (var->type->kind != Type::Reference && tu->kind == Type::Class && tu->decl && tu->decl->isDefinition) {
            std::vector<Symbol*> ctors;
            lookupMember(tu->decl, tu->decl->ctorName(), ctors);
            var->initCtor = resolveOverload(ctors, args, 0, 0, scope, var->loc, tu->decl->name + "::" + tu->decl->name, ReportAll);
            // an argument resolveOverload wrapped (the call of a conversion function) is the initialiser's own (row
            // G121: `R g = xx;` with `X::operator R()` passed xx's bytes to the copy constructor)
            if (idp) for (size_t k = 0; k < args.size() && k < idp->init.args.size(); ++k) idp->init.args[k] = args[k];
            if (!args.empty()) var->init = args[0];
            noteUse(var->initCtor);
            accessCheck(var->initCtor, var->loc, scope, tu->decl);
            // a default argument is built where it is used (IrGen::materialize): by the converting constructor its
            // copy-initialisation chooses (8.5/14; row G182: `int f(Str s = 0)` left the object unbuilt; a reference
            // is converted below and noted there)
            if (args.size() == 1 && var->isParam) noteCtor(var->init, var->type, scope);
        } else if (var->type->kind != Type::Array && var->init->kind != cxx::Expr::Error) {
            Conversion c = convert(var->init, var->type, pb.scope);
            if (c.rank == Conversion::None && (valueType(var->init)->kind != Type::Error || functionTemplateName(var->init))) error(var->loc, "S105", "cannot initialise '" + var->name + "' of type " + var->type->text() + " from " + operandText(var->init, valueType(var->init)));
            narrowingWarning(var->init, var->type, "initializing");
            cxx::Expr* w = converted(var->init, c, scope);
            if (w != var->init) {
                if (pb.def) for (size_t k = 0; k < pb.def->declarators.size(); ++k) if (pb.def->declarators[k].decl && pb.def->declarators[k].decl->semaSym == var && !pb.def->declarators[k].init.args.empty()) pb.def->declarators[k].init.args[0] = w;
                var->init = w;
            }
        }
        if (var->type->isConst && var->init->semaConst && var->type->isIntegral()) { var->hasConstValue = true; var->constValue = exprConstantIn(var->init, var->type); }
    }
    m_lookupLimit = -1;
    m_typeAccess = savedTypeAccess;
}

// ---- access control (C++98 clause 11) ----
// a private member is accessible in the members and friends of its class, a protected one also in the members and
// friends of the classes derived from it (the naming-class rule of 11.5 is not applied: a derived member may use a
// protected member through any object of the base). The contexts are the classes enclosing the point of use: the
// class scopes above it, the class of the function being analysed and the classes they are nested in (a nested
// class is a member, as cl and DR 45 have it). A class whose friends could not be resolved is not checked
static Symbol* classOfMember(Symbol* member)
{
    if (member->ownerClass) return member->ownerClass;
    return member->scope && member->scope->kind == Scope::Class ? member->scope->owner : 0;
}

bool Sema::isFriendOf(Symbol* x, Symbol* cls)
{
    for (size_t i = 0; i < cls->friends.size(); ++i) {
        Symbol* f = cls->friends[i];
        if (f == x || (x->instantiatedFrom && f == x->instantiatedFrom)) return true;
    }
    if (!cls->friendNames.empty() && (x->kind == Symbol::Class || x->kind == Symbol::ClassTemplate)) {
        // "friend class List;" seen before List was declared: the class of that name (its template for an instantiation)
        Symbol* named = x->instantiatedFrom ? x->instantiatedFrom : x;
        for (size_t i = 0; i < cls->friendNames.size(); ++i)
            if (cls->friendNames[i] == named->name || cls->friendNames[i] == named->qualifiedName()) return true;
    }
    // a specialisation of a function template befriended by name
    const Symbol* ft = x->kind == Symbol::Function ? x->instantiatedFrom : 0;
    if (ft && ft->kind == Symbol::FunctionTemplate && !ft->ownerClass)
        for (size_t i = 0; i < cls->friendFunctionTemplates.size(); ++i)
            if (cls->friendFunctionTemplates[i] == ft->name && cls->friendFunctionScopes[i] == ft->scope) return true;
    return false;
}

// 11.5: a protected non-static member (a constructor too) is open to a derived class, its members and friends,
// only through that class or one derived from it: through is the class of the object expression, of a pointer
// to member's qualifier, or the class itself where a complete object is created (0: the implicit this)
// the classes whose member (or whose member's member, for a nested class) the code at from is
void Sema::accessContexts(Scope* from, std::vector<Symbol*>& contexts)
{
    for (Scope* s = from; s; s = s->parent) {
        if ((s->kind == Scope::Class || s->kind == Scope::Instantiation) && s->owner && s->owner->kind == Symbol::Class) contexts.push_back(s->owner);
        if (s->kind == Scope::Function && s->owner && s->owner->ownerClass) contexts.push_back(s->owner->ownerClass);
    }
    if (m_currentClass) contexts.push_back(m_currentClass);
    if (m_currentFunction && m_currentFunction->ownerClass) contexts.push_back(m_currentFunction->ownerClass);
    for (size_t i = 0; i < contexts.size(); ++i)
        for (Scope* s = contexts[i]->scope; s; s = s->parent) if (s->kind == Scope::Class && s->owner && s->owner->kind == Symbol::Class) contexts.push_back(s->owner);
}

static int accessRank(cxx::Access a) { return a == cxx::AccessPrivate ? 2 : a == cxx::AccessProtected ? 1 : 0; }

int Sema::accessIn(Symbol* n, Symbol* owner, cxx::Access declared, Symbol* member, int depth)
{
    if (n == owner) return accessRank(declared);
    if (depth > 32) return 3;
    if (member) for (size_t i = 0; i < n->usingMembers.size(); ++i) if (n->usingMembers[i] == member) return accessRank(n->usingAccess[i]);
    int best = 3;
    for (size_t b = 0; b < n->bases.size(); ++b) {
        Symbol* bc = n->bases[b].cls;
        if (!bc || (bc != owner && !derivesFrom(bc, owner, 0))) continue;
        const int inBase = accessIn(bc, owner, declared, member, depth + 1);
        if (inBase >= 2) continue;   // private in the base, or out of reach there: no member of this class
        // a public base keeps the access, a protected one makes public protected, a private one makes both private
        const int viaBase = accessRank(n->bases[b].access);
        const int here = inBase > viaBase ? inBase : viaBase;
        if (here < best) best = here;
    }
    return best;
}

bool Sema::accessibleNamedIn(Symbol* n, Symbol* owner, cxx::Access declared, Symbol* member, const std::vector<Symbol*>& contexts, int depth)
{
    if (depth > 32) return false;
    Symbol* nt = n->instantiatedFrom;
    if (n->friendsUnknown || (nt && nt->friendsUnknown)) return true;
    const int a = accessIn(n, owner, declared, member, 0);
    if (a == 0) return true;
    // what is a member or a friend of n reaches n's private and protected members and its direct bases
    bool ofN = m_currentFunction && (isFriendOf(m_currentFunction, n) || (nt && isFriendOf(m_currentFunction, nt)));
    for (size_t i = 0; i < contexts.size() && !ofN; ++i) {
        Symbol* c = contexts[i];
        if (c == n || c->isDependentContext || isFriendOf(c, n) || (nt && isFriendOf(c, nt))) ofN = true;
    }
    if (ofN && a <= 2) return true;
    if (a == 1) {
        // protected in n: a member or friend of a class P derived from n in which the member is protected or private
        for (size_t i = 0; i < contexts.size(); ++i)
            if (derivesFrom(contexts[i], n, 0)) { const int ap = accessIn(contexts[i], owner, declared, member, 0); if (ap == 1 || ap == 2) return true; }
        for (size_t i = 0; i < m_prog.symbols.size(); ++i) {
            Symbol* p = m_prog.symbols[i];
            if (p->kind != Symbol::Class || p == n || !derivesFrom(p, n, 0)) continue;
            bool friendOfP = m_currentFunction && isFriendOf(m_currentFunction, p);
            for (size_t j = 0; j < contexts.size() && !friendOfP; ++j) friendOfP = isFriendOf(contexts[j], p);
            if (!friendOfP) continue;
            const int ap = accessIn(p, owner, declared, member, 0);
            if (ap == 1 || ap == 2) return true;
        }
    }
    // a base class of n that is accessible here (an invented public member of it would be: it has the access of the
    // base specifier), with the member accessible when named in that base
    for (size_t b = 0; b < n->bases.size(); ++b) {
        Symbol* bc = n->bases[b].cls;
        if (!bc || (bc != owner && !derivesFrom(bc, owner, 0))) continue;
        const int viaBase = accessRank(n->bases[b].access);
        bool baseOk = viaBase == 0 || ofN;
        for (size_t i = 0; i < contexts.size() && !baseOk; ++i) if (viaBase == 1 && derivesFrom(contexts[i], n, 0)) baseOk = true;   // a member of a derived class
        if (baseOk && accessibleNamedIn(bc, owner, declared, member, contexts, depth + 1)) return true;
    }
    return false;
}

bool Sema::accessible(Symbol* member, Scope* from, Symbol* through)
{
    if (!member) return true;
    const bool isPublic = member->access == cxx::AccessPublic || member->access == cxx::AccessDefault;
    Symbol* owner = classOfMember(member);
    // 11.2: named in a class that reaches the member's class through a base that is not public, the member has
    // another access. The naming class is the object's or the qualifier's (through), else the class of the member
    // function the reference is in (the implicit this) or of the class being declared
    Symbol* naming = through ? through : (m_currentFunction && m_currentFunction->ownerClass ? m_currentFunction->ownerClass : m_currentClass);
    const bool viaBases = owner && owner->kind == Symbol::Class && naming && naming != owner && naming->kind == Symbol::Class && naming->nonPublicBases
        && !naming->isDependentContext && !owner->isDependentContext && derivesFrom(naming, owner, 0);
    if (isPublic && !viaBases) return true;
    if (!owner || owner->kind != Symbol::Class || owner->friendsUnknown || owner->isDependentContext) return true;
    Symbol* ownerTemplate = owner->instantiatedFrom;
    if (ownerTemplate && ownerTemplate->friendsUnknown) return true;
    std::vector<Symbol*> contexts;
    accessContexts(from, contexts);
    if (viaBases && !accessibleNamedIn(naming, owner, member->access, member, contexts, 0)) return false;
    if (isPublic) return true;
    const bool restricted = through && ((member->kind == Symbol::Variable && member->isMember && !member->isStatic) || (member->kind == Symbol::Function && !member->isStatic));
    for (size_t i = 0; i < contexts.size(); ++i) {
        Symbol* c = contexts[i];
        if (c == owner) return true;
        if (c->isDependentContext) return true;   // the body of a template: checked in its instantiations
        if (member->access == cxx::AccessProtected && derivesFrom(c, owner, 0) && (!restricted || through == c || derivesFrom(through, c, 0))) return true;
        if (isFriendOf(c, owner) || (ownerTemplate && isFriendOf(c, ownerTemplate))) return true;
    }
    if (m_currentFunction && (isFriendOf(m_currentFunction, owner) || (ownerTemplate && isFriendOf(m_currentFunction, ownerTemplate)))) return true;
    if (member->access == cxx::AccessProtected && through && through != owner) {
        // a friend of a derived class: through that class (the object's own or one of its bases) or one derived from it
        std::vector<Symbol*> chain;
        chain.push_back(through);
        for (size_t i = 0; i < chain.size() && i < 256; ++i) for (size_t b = 0; b < chain[i]->bases.size(); ++b) if (chain[i]->bases[b].cls) chain.push_back(chain[i]->bases[b].cls);
        for (size_t i = 0; i < chain.size(); ++i) {
            Symbol* k = chain[i];
            if (k == owner || !derivesFrom(k, owner, 0)) continue;
            if (m_currentFunction && isFriendOf(m_currentFunction, k)) return true;
            for (size_t j = 0; j < contexts.size(); ++j) if (isFriendOf(contexts[j], k)) return true;
        }
    }
    // 11.2/4 of C++98 opens a protected member named in class N to "a member or friend of a class P derived from N",
    // and 11.5 ties only the non-static members to the object's class: so a static member, a static member function
    // or an enumerator is open to the friends of every class derived from its own, whichever class names it ("B::s"
    // and "D::s" in a friend of D : B). CWG 1873 took the friends of P out later, which clang follows in every mode;
    // cl keeps them. The unit's classes are searched only on the way to S150
    const bool tiedToObject = (member->kind == Symbol::Variable && member->isMember && !member->isStatic) || (member->kind == Symbol::Function && !member->isStatic);
    if (member->access == cxx::AccessProtected && !tiedToObject) {
        for (size_t i = 0; i < m_prog.symbols.size(); ++i) {
            Symbol* k = m_prog.symbols[i];
            if (k->kind != Symbol::Class || k == owner || !derivesFrom(k, owner, 0)) continue;
            if (m_currentFunction && isFriendOf(m_currentFunction, k)) return true;
            for (size_t j = 0; j < contexts.size(); ++j) if (isFriendOf(contexts[j], k)) return true;
        }
    }
    return false;
}

void Sema::accessCheck(Symbol* member, const cxx::Loc& loc, Scope* from, Symbol* through)
{
    if (!member || accessible(member, from, through)) return;
    Symbol* owner = classOfMember(member);
    // a public member can only be out of reach through a base class that is not public (11.2)
    if (member->access == cxx::AccessPublic || member->access == cxx::AccessDefault) { error(loc, "S150", "'" + owner->qualifiedName() + "::" + member->name + "': not accessible here: '" + owner->qualifiedName() + "' is reached through a private or protected base class (cl C2247)"); return; }
    error(loc, "S150", "'" + owner->qualifiedName() + "::" + member->name + "': cannot access " + (member->access == cxx::AccessPrivate ? "private" : "protected") + " member declared in class '" + owner->qualifiedName() + "' (cl C2248)");
}

void Sema::baseConversionAccess(const Type* from, const Type* to, const cxx::Loc& loc, Scope* in)
{
    // the classes of the pointers' pointees, of a reference and what it binds to, or of the objects themselves
    const Type* s = from ? m_types.unqualified(m_types.unref(from)) : 0;
    const Type* d = to ? m_types.unqualified(m_types.unref(to)) : 0;
    if (s && d && s->kind == Type::Pointer && d->kind == Type::Pointer) { s = m_types.unqualified(s->inner); d = m_types.unqualified(d->inner); }
    if (!s || !d || s->kind != Type::Class || d->kind != Type::Class || !s->decl || !d->decl || s->decl == d->decl) return;
    baseClassAccess(s->decl, d->decl, loc, in, false);
}

void Sema::baseClassAccess(Symbol* derived, Symbol* base, const cxx::Loc& loc, Scope* in, bool isStaticCast)
{
    if (!derived->nonPublicBases || derived->isDependentContext || base->isDependentContext || !derivesFrom(derived, base, 0)) return;
    std::vector<Symbol*> contexts;
    accessContexts(in, contexts);
    // (11.2/4: the base is accessible when an invented public member of it would be)
    if (accessibleNamedIn(derived, base, cxx::AccessPublic, 0, contexts, 0)) return;
    if (isStaticCast) error(loc, "S150", "static_cast between '" + derived->qualifiedName() + "' and its base class '" + base->qualifiedName() + "': the base class is not accessible here (cl C2243)");
    else error(loc, "S150", "conversion from '" + derived->qualifiedName() + "' to its base class '" + base->qualifiedName() + "': the base class is not accessible here (cl C2243)");
}

// a delete-expression frees through the operator delete (delete[] for an array) that lookup finds in the object's
// class (12.5/4), and a new-expression names the same function for the case that the constructor throws (5.3.4/18):
// a member like the others (11/4). Not for ::delete and ::new, which name the global one
void Sema::deallocationAccess(const Type* t, bool isArray, const cxx::Loc& loc, Scope* in)
{
    const Type* u = t ? m_types.unqualified(t) : 0;
    while (u && u->kind == Type::Array) { u = m_types.unqualified(u->inner); isArray = true; }
    if (!u || u->kind != Type::Class || !u->decl || !u->decl->isDefinition || u->decl->isDependentContext) return;
    std::vector<Symbol*> found;
    lookupMember(u->decl, isArray ? "operator delete[]" : "operator delete", found);
    // the usual forms (3.7.3.2/2): (void*) and (void*, size_t)
    Symbol* one = 0; Symbol* two = 0;
    for (size_t i = 0; i < found.size(); ++i) {
        Symbol* f = found[i];
        if (f->kind != Symbol::Function || !f->type || f->type->kind != Type::Function || f->type->variadic) continue;
        if (f->type->params.size() == 1 && !one) one = f;
        if (f->type->params.size() == 2 && !two && m_types.unqualified(f->type->params[1])->isIntegral()) two = f;
    }
    if (one || two) accessCheck(one ? one : two, loc, in, u->decl);
}

void Sema::memberTypeAccess(Symbol* s, const cxx::Loc& loc, Scope* in, Symbol* through)
{
    if (!m_typeAccess || !s) return;
    // a public member type is out of reach only when its class is a private or protected base of the class that the
    // qualifier names ("D1::T", 11.2)
    if (s->access != cxx::AccessPrivate && s->access != cxx::AccessProtected && !(through && through->nonPublicBases)) return;
    if (s->kind != Symbol::Typedef && s->kind != Symbol::Class && s->kind != Symbol::Enum && s->kind != Symbol::ClassTemplate) return;
    if (m_delayTypeAccess) { DelayedAccess a; a.member = s; a.loc = loc; a.from = in; a.through = through; m_delayedAccess.push_back(a); return; }
    accessCheck(s, loc, in, through);
}

Symbol* Sema::qualifierAccess(const cxx::QualifiedName& n, Scope* in, const cxx::Loc& loc)
{
    if (n.parts.size() <= 1 || !m_typeAccess) return 0;
    std::vector<std::pair<Symbol*, Symbol*> > trace;
    std::vector<std::pair<Symbol*, Symbol*> >* const saved = m_qualifierTrace;
    m_qualifierTrace = &trace;
    Scope* q = scopeForQualifier(n, in);
    m_qualifierTrace = saved;
    for (size_t i = 0; i < trace.size(); ++i) memberTypeAccess(trace[i].first, loc, in, trace[i].second);
    return q && q->kind == Scope::Class ? q->owner : 0;
}

// the checks held back while a declaration at namespace scope was typed, now that it has declared fn (a member
// function defined outside its class, or a function that may be a friend) or a static member of cls, or neither
void Sema::flushTypeAccess(size_t mark, Symbol* fn, Symbol* cls)
{
    Symbol* savedFunction = m_currentFunction;
    Symbol* savedClass = m_currentClass;
    if (fn) m_currentFunction = fn;
    if (cls) m_currentClass = cls;
    for (size_t i = mark; i < m_delayedAccess.size(); ++i) accessCheck(m_delayedAccess[i].member, m_delayedAccess[i].loc, m_delayedAccess[i].from, m_delayedAccess[i].through);
    m_delayedAccess.erase(m_delayedAccess.begin() + static_cast<std::ptrdiff_t>(mark), m_delayedAccess.end());
    m_currentFunction = savedFunction;
    m_currentClass = savedClass;
}

// an object of type t (or an array of such) is destroyed by the code at loc: a variable at the end of its scope or
// after main, a temporary, the operand of delete. Its class's destructor is a member like the others (11/4), reached
// through the object's own class (11.5); an implicit destructor is public
void Sema::destructorAccess(const Type* t, const cxx::Loc& loc, Scope* in)
{
    const Type* u = t ? m_types.unqualified(t) : 0;
    while (u && u->kind == Type::Array) u = m_types.unqualified(u->inner);
    if (!u || u->kind != Type::Class || !u->decl || !u->decl->isDefinition || u->decl->isDependentContext) return;
    std::vector<Symbol*> found;
    lookupMember(u->decl, "~" + u->decl->ctorName(), found);
    for (size_t i = 0; i < found.size(); ++i)
        if (found[i]->kind == Symbol::Function && !found[i]->isImplicit) { accessCheck(found[i], loc, in, u->decl); return; }
    // an implicit destructor is defined where it is first used, and is ill-formed when it cannot reach the
    // destructor of a base class or of a member (12.4/5)
    if (Symbol* blocked = implicitDestructorBlocked(u->decl, 0)) {
        Symbol* bo = classOfMember(blocked);
        error(loc, "S150", "'" + u->decl->qualifiedName() + "': its implicit destructor cannot access the " + (blocked->access == cxx::AccessPrivate ? "private" : "protected") + " destructor of '" + (bo ? bo->qualifiedName() : blocked->name) + "' (cl C2248)");
    }
}

Symbol* Sema::implicitDestructorBlocked(Symbol* cls, int depth)
{
    if (!cls || !cls->isDefinition || cls->isDependentContext || !cls->members || depth > 16) return 0;
    std::map<Symbol*, Symbol*>::const_iterator known = m_implicitDtorBlocked.find(cls);
    if (known != m_implicitDtorBlocked.end()) return known->second;
    m_implicitDtorBlocked[cls] = 0;   // (a class that holds itself through an array of unknown bound and the like: no second visit)
    // the classes of what the destructor destroys: the direct bases and the non-static data members (arrays of them)
    std::vector<Symbol*> parts;
    for (size_t b = 0; b < cls->bases.size(); ++b) if (cls->bases[b].cls) parts.push_back(cls->bases[b].cls);
    const size_t baseCount = parts.size();
    for (size_t f = 0; f < cls->fields.size(); ++f) {
        const Type* ft = cls->fields[f]->type ? m_types.unqualified(cls->fields[f]->type) : 0;
        while (ft && ft->kind == Type::Array) ft = m_types.unqualified(ft->inner);
        if (ft && ft->kind == Type::Class && ft->decl) parts.push_back(ft->decl);
    }
    // the destructor is a member of cls: checked as one, not as the function that uses the object
    Symbol* const savedFunction = m_currentFunction;
    Symbol* const savedClass = m_currentClass;
    m_currentFunction = 0;
    m_currentClass = cls;
    Symbol* blocked = 0;
    for (size_t p = 0; p < parts.size() && !blocked; ++p) {
        Symbol* pc = parts[p];
        if (!pc->isDefinition || pc->isDependentContext) continue;
        std::vector<Symbol*> found;
        lookupMember(pc, "~" + pc->ctorName(), found);
        Symbol* dtor = 0;
        for (size_t i = 0; i < found.size() && !dtor; ++i) if (found[i]->kind == Symbol::Function && !found[i]->isImplicit) dtor = found[i];
        // a base's destructor is reached through the object's own class (11.5), a member's through the member's
        if (dtor) { if (!accessible(dtor, cls->members, p < baseCount ? cls : pc)) blocked = dtor; }
        else blocked = implicitDestructorBlocked(pc, depth + 1);
    }
    m_currentFunction = savedFunction;
    m_currentClass = savedClass;
    m_implicitDtorBlocked[cls] = blocked;
    return blocked;
}

// 10.4/3: no object, parameter or result of an abstract class
void Sema::abstractCheck(const Type* t, const cxx::Loc& loc)
{
    if (!t) return;
    const Type* u = m_types.unqualified(t);
    while (u->kind == Type::Array) u = m_types.unqualified(u->inner);
    if (u->kind != Type::Class || !u->decl || !u->decl->isDefinition || !u->decl->isAbstract || u->decl->isDependentContext) return;
    std::string pure;
    for (size_t t2 = 0; t2 < u->decl->vftables.size() && pure.empty(); ++t2)
        for (size_t s = 0; s < u->decl->vftables[t2].fns.size() && pure.empty(); ++s) if (u->decl->vftables[t2].fns[s]->isPureVirtual) pure = u->decl->vftables[t2].fns[s]->name;
    error(loc, "S151", "'" + u->decl->qualifiedName() + "': cannot instantiate abstract class ('" + pure + "' is pure virtual) (cl C2259)");
}

bool Sema::assignmentDeleted(Symbol* cls)
{
    if (!cls || !cls->members) return false;
    const std::vector<Symbol*>* v = cls->members->find("operator=");
    if (!v) return false;
    for (size_t i = 0; i < v->size(); ++i) if ((*v)[i]->kind == Symbol::Function && (*v)[i]->isImplicit && !(*v)[i]->deletedWhy.empty()) return true;
    return false;
}

// cl's C4244 / C4305 / C4309 / C4245: an arithmetic value narrowed by an implicit conversion (a constant only when
// it does not fit); bool and enumerations aside
void Sema::narrowingWarning(cxx::Expr* from, const Type* to, const char* what)
{
    if (!from || !from->semaType || !to) return;
    if (from->kind == cxx::Expr::Paren && from->kids.size() == 1) { narrowingWarning(from->kids[0], to, what); return; }
    if (from->kind == cxx::Expr::Comma && from->kids.size() == 2) { narrowingWarning(from->kids[1], to, what); return; }
    if (from->kind == cxx::Expr::Cond && from->kids.size() == 3) { narrowingWarning(from->kids[1], to, what); narrowingWarning(from->kids[2], to, what); return; }
    const Type* f = valueType(from);
    const Type* t = m_types.unqualified(to);
    if (!f || t->kind == Type::Reference) return;
    if (!f->isArithmetic() || !t->isArithmetic() || t->kind == Type::Bool || f->kind == Type::Bool || f->kind == Type::Enum || t->kind == Type::Enum) return;
    const bool fFloat = f->isFloating(), tFloat = t->isFloating();
    const int fs = m_types.sizeOf(f), ts = m_types.sizeOf(t);
    const std::string ctx = std::string("'") + what + "': ";
    const std::string loss = ctx + "conversion from '" + f->text() + "' to '" + t->text() + "', possible loss of data (cl C4244)";
    if (fFloat && !tFloat) { warning(from->loc, "S160", loss); return; }
    if (fFloat && tFloat) {
        if (ts >= fs) return;
        double v;
        if (floatingConstant(from, v, true, 0)) warning(from->loc, "S160", ctx + "truncation from '" + f->text() + "' to '" + t->text() + "' (cl C4305)");
        else warning(from->loc, "S160", loss);
        return;
    }
    if (!fFloat && tFloat) return;
    if (ts < fs) {
        if (from->semaConst) {
            if (fs > 4) return;                              // the value travels in 32 bits: nothing to check
            const int64 v = from->semaValue;
            const int bits = ts * 8;
            const bool tUnsigned = t->isUnsigned() || t->kind == Type::WChar;
            const long lo = tUnsigned ? 0 : -(1L << (bits - 1));
            const long hi = tUnsigned ? (1L << bits) - 1 : (1L << (bits - 1)) - 1;
            if (v < lo || v > hi) warning(from->loc, "S160", ctx + "truncation of constant value (cl C4309)");
            return;
        }
        warning(from->loc, "S160", loss);
        return;
    }
    if (ts == fs && from->semaConst && !f->isUnsigned() && f->kind != Type::WChar && (t->isUnsigned() || t->kind == Type::WChar) && from->semaValue < 0)
        warning(from->loc, "S160", ctx + "conversion from '" + f->text() + "' to '" + t->text() + "', signed/unsigned mismatch (cl C4245)");
}

// ---- the warnings over a whole body: unreferenced parameters and locals (C4100, C4101, C4189), a control path
// without a return (C4715), unreachable code (C4702), an uninitialised local used (C4700) ----
void Sema::functionWarnings(Symbol* fn, cxx::Decl* def, size_t diagMark)
{
    for (size_t k = diagMark; k < m_diags.size(); ++k) if (m_diags[k].severity == Diag::Error) return;   // a body with errors: no warnings
    if (!def || !def->body || fn->isImplicit) return;
    for (size_t i = 0; i < fn->params.size(); ++i) {
        Symbol* p = fn->params[i];
        if (!p->name.empty() && !p->isUsed) warning(p->loc.line ? p->loc : fn->loc, "S153", "'" + p->name + "': unreferenced parameter (cl C4100)");
    }
    for (size_t i = 0; i < m_locals.size(); ++i) {
        Symbol* v = m_locals[i];
        if (v->isUsed || v->name.empty()) continue;
        warning(v->loc, "S154", "'" + v->name + (v->init ? "': local variable is initialized but not referenced (cl C4189)" : "': unreferenced local variable (cl C4101)"));
    }
    if (m_hasGoto) return;
    unreachableCheck(def->body);
    const Type* rt = fn->type && fn->type->kind == Type::Function ? fn->type->inner : 0;
    if (rt && rt->kind != Type::Void && rt->kind != Type::Error && rt->kind != Type::Dependent && !fn->isConstructor && !fn->isDestructor && fn->name != "main" && !fn->isNoreturn && mayFallThrough(def->body))
        warning(fn->loc, "S155", "'" + fn->name + "': not all control paths return a value (cl C4715)");
    m_uninitCandidates.clear();
    for (size_t i = 0; i < m_locals.size(); ++i) if (!m_locals[i]->init && !m_locals[i]->isParam && m_locals[i]->type && m_locals[i]->type->kind != Type::Array) m_uninitCandidates.insert(m_locals[i]);
    if (!m_uninitCandidates.empty()) { std::set<Symbol*> assigned; uninitStmt(def->body, assigned); }
}

bool Sema::isNoreturnCall(cxx::Expr* e)
{
    while (e && (e->kind == cxx::Expr::Paren || e->kind == cxx::Expr::Cast || e->kind == cxx::Expr::NamedCast) && e->kids.size() == 1) e = e->kids[0];
    return e && e->kind == cxx::Expr::Call && e->semaSym && e->semaSym->kind == Symbol::Function && e->semaSym->isNoreturn;
}

bool Sema::hasJump(cxx::Stmt* s, bool wantContinue)
{
    if (!s) return false;
    switch (s->kind) {
    case cxx::Stmt::Break: return !wantContinue;
    case cxx::Stmt::Continue: return wantContinue;
    case cxx::Stmt::While: case cxx::Stmt::For: case cxx::Stmt::DoWhile: return false;   // their own jumps
    case cxx::Stmt::Switch: if (!wantContinue) return false; break;                       // a break inside targets the switch
    default: break;
    }
    for (size_t i = 0; i < s->kids.size(); ++i) if (hasJump(s->kids[i], wantContinue)) return true;
    return false;
}

bool Sema::hasDefault(cxx::Stmt* s)
{
    if (!s) return false;
    if (s->kind == cxx::Stmt::Default) return true;
    if (s->kind == cxx::Stmt::Switch) return false;
    for (size_t i = 0; i < s->kids.size(); ++i) if (hasDefault(s->kids[i])) return true;
    return false;
}

// whether control can reach the end of the statement (a conservative flow analysis: an infinite loop ends
// only through a break, a switch with a default only through a break or a case that falls off; a label makes what
// follows reachable)
bool Sema::mayFallThrough(cxx::Stmt* s)
{
    if (!s) return true;
    switch (s->kind) {
    case cxx::Stmt::Compound: {
        bool reachable = true;
        for (size_t i = 0; i < s->kids.size(); ++i) {
            cxx::Stmt* k = s->kids[i];
            if (k->kind == cxx::Stmt::Label || k->kind == cxx::Stmt::Case || k->kind == cxx::Stmt::Default) reachable = true;
            if (reachable) reachable = mayFallThrough(k);
        }
        return reachable;
    }
    case cxx::Stmt::ExprStmt: return !(s->expr && (s->expr->kind == cxx::Expr::Throw || isNoreturnCall(s->expr)));
    case cxx::Stmt::Return: case cxx::Stmt::Goto: case cxx::Stmt::Break: case cxx::Stmt::Continue: return false;
    case cxx::Stmt::If: return mayFallThrough(s->kids.empty() ? 0 : s->kids[0]) || s->kids.size() < 2 || mayFallThrough(s->kids[1]);
    case cxx::Stmt::While: case cxx::Stmt::For: {
        const bool forever = (!s->expr && !s->decl) || (s->expr && s->expr->semaConst && s->expr->semaValue != 0);
        return !forever || hasJump(s->kids.empty() ? 0 : s->kids[0], false);
    }
    case cxx::Stmt::DoWhile: {
        cxx::Stmt* body = s->kids.empty() ? 0 : s->kids[0];
        const bool forever = s->expr && s->expr->semaConst && s->expr->semaValue != 0;
        if (hasJump(body, false)) return true;
        if (forever) return false;
        return mayFallThrough(body) || hasJump(body, true);
    }
    case cxx::Stmt::Switch: {
        cxx::Stmt* body = s->kids.empty() ? 0 : s->kids[0];
        if (!body || !hasDefault(body)) return true;
        return hasJump(body, false) || mayFallThrough(body);
    }
    case cxx::Stmt::Try: {
        bool ft = false;
        for (size_t i = 0; i < s->kids.size(); ++i) if (mayFallThrough(s->kids[i])) ft = true;
        return ft;
    }
    case cxx::Stmt::Handler: case cxx::Stmt::Label: case cxx::Stmt::Case: case cxx::Stmt::Default:
        return s->kids.empty() || mayFallThrough(s->kids[0]);
    default: return true;
    }
}

bool Sema::generatesCode(cxx::Stmt* s)
{
    if (!s) return false;
    switch (s->kind) {
    case cxx::Stmt::ExprStmt: return s->expr != 0;
    case cxx::Stmt::Return: case cxx::Stmt::If: case cxx::Stmt::While: case cxx::Stmt::DoWhile: case cxx::Stmt::For: case cxx::Stmt::Switch: case cxx::Stmt::Try: case cxx::Stmt::Goto: return true;
    case cxx::Stmt::Compound: for (size_t i = 0; i < s->kids.size(); ++i) if (generatesCode(s->kids[i])) return true; return false;
    case cxx::Stmt::DeclStmt: {
        if (!s->decl) return false;
        for (size_t i = 0; i < s->decl->declarators.size(); ++i) {
            const cxx::InitDeclarator& id = s->decl->declarators[i];
            if (id.init.kind != cxx::Initializer::None) return true;
            Symbol* v = id.decl ? id.decl->semaSym : 0;
            if (v && v->kind == Symbol::Variable && v->type && m_types.unref(v->type)->kind == Type::Class) return true;
        }
        return false;
    }
    default: return false;
    }
}

void Sema::unreachableCheck(cxx::Stmt* s)
{
    if (!s) return;
    if (s->kind == cxx::Stmt::Compound) {
        bool reachable = true, reported = false;
        for (size_t i = 0; i < s->kids.size(); ++i) {
            cxx::Stmt* k = s->kids[i];
            if (k->kind == cxx::Stmt::Label || k->kind == cxx::Stmt::Case || k->kind == cxx::Stmt::Default) reachable = true;
            if (!reachable && !reported && generatesCode(k)) { warning(k->loc, "S157", "unreachable code (cl C4702)"); reported = true; }
            if (reachable) reachable = mayFallThrough(k);
            if (k->kind == cxx::Stmt::Try) reachable = true;
            unreachableCheck(k);
        }
        return;
    }
    for (size_t i = 0; i < s->kids.size(); ++i) unreachableCheck(s->kids[i]);
    if (s->init) unreachableCheck(s->init);
}

// an uninitialised scalar local read before any statement that may assign it (textual order; the branches of an
// if, a loop body and the handlers of a try each start from the state before them, and what any of them assigns
// counts afterwards). A name passed to a non-const reference, whose address is taken, or assigned to is written
static cxx::Expr* unparen(cxx::Expr* e)
{
    while (e && e->kind == cxx::Expr::Paren && e->kids.size() == 1) e = e->kids[0];
    return e;
}

void Sema::uninitStmt(cxx::Stmt* s, std::set<Symbol*>& assigned)
{
    if (!s) return;
    switch (s->kind) {
    case cxx::Stmt::Compound: case cxx::Stmt::Label: case cxx::Stmt::Case: case cxx::Stmt::Default: case cxx::Stmt::Handler:
        for (size_t i = 0; i < s->kids.size(); ++i) uninitStmt(s->kids[i], assigned);
        break;
    case cxx::Stmt::ExprStmt: uninitExpr(s->expr, assigned, false); break;
    case cxx::Stmt::DeclStmt: uninitDecl(s->decl, assigned); break;
    case cxx::Stmt::Return: uninitExpr(s->expr, assigned, false); break;
    case cxx::Stmt::If: {
        if (s->decl) uninitDecl(s->decl, assigned); else uninitExpr(s->expr, assigned, false);
        std::set<Symbol*> a = assigned, b = assigned;
        if (s->kids.size() > 0) uninitStmt(s->kids[0], a);
        if (s->kids.size() > 1) uninitStmt(s->kids[1], b);
        assigned.insert(a.begin(), a.end()); assigned.insert(b.begin(), b.end());
        break;
    }
    case cxx::Stmt::While: case cxx::Stmt::Switch: case cxx::Stmt::DoWhile: case cxx::Stmt::For: {
        if (s->kind == cxx::Stmt::For && s->init) uninitStmt(s->init, assigned);
        if (s->kind != cxx::Stmt::DoWhile) { if (s->decl) uninitDecl(s->decl, assigned); else uninitExpr(s->expr, assigned, false); }
        std::set<Symbol*> a = assigned;
        for (size_t i = 0; i < s->kids.size(); ++i) uninitStmt(s->kids[i], a);
        if (s->kind == cxx::Stmt::DoWhile) uninitExpr(s->expr, a, false);
        if (s->kind == cxx::Stmt::For) uninitExpr(s->expr2, a, false);
        assigned.insert(a.begin(), a.end());
        break;
    }
    case cxx::Stmt::Try: {
        for (size_t i = 0; i < s->kids.size(); ++i) { std::set<Symbol*> a = assigned; uninitStmt(s->kids[i], a); assigned.insert(a.begin(), a.end()); }
        break;
    }
    default: break;
    }
}

void Sema::uninitDecl(cxx::Decl* d, std::set<Symbol*>& assigned)
{
    if (!d || d->kind != cxx::Decl::Simple) return;
    for (size_t i = 0; i < d->declarators.size(); ++i) {
        const cxx::InitDeclarator& id = d->declarators[i];
        Symbol* v = id.decl ? id.decl->semaSym : 0;
        const Type* vt = v && v->kind == Symbol::Variable ? v->type : 0;
        for (size_t a = 0; a < id.init.args.size(); ++a) {
            cxx::Expr* x = id.init.args[a];
            // a reference bound to the local, or a constructor taking it by non-const reference, writes it
            const Type* pt = 0;
            if (vt && vt->kind == Type::Reference && id.init.args.size() == 1) pt = vt;
            else if (v && v->initCtor && a < v->initCtor->params.size()) pt = v->initCtor->params[a]->type;
            const bool write = x && unparen(x)->kind == cxx::Expr::Name && pt && pt->kind == Type::Reference && !pt->inner->isConst;
            uninitExpr(x, assigned, write);
        }
    }
}

void Sema::uninitExpr(cxx::Expr* e, std::set<Symbol*>& assigned, bool write)
{
    if (!e) return;
    if (e->kind == cxx::Expr::Paren && e->kids.size() == 1) { uninitExpr(e->kids[0], assigned, write); return; }
    switch (e->kind) {
    case cxx::Expr::Name: {
        Symbol* v = e->semaSym;
        if (!v || v->kind != Symbol::Variable || !m_uninitCandidates.count(v)) return;
        if (write) { assigned.insert(v); return; }
        if (!assigned.count(v)) { warning(e->loc, "S156", "uninitialized local variable '" + v->name + "' used (cl C4700)"); assigned.insert(v); }
        return;
    }
    case cxx::Expr::Assign:
        if (e->kids.size() < 2) return;
        uninitExpr(e->kids[1], assigned, false);
        if (e->text != "=") uninitExpr(e->kids[0], assigned, false);
        if (unparen(e->kids[0])->kind == cxx::Expr::Name) uninitExpr(e->kids[0], assigned, true); else uninitExpr(e->kids[0], assigned, false);
        return;
    case cxx::Expr::Unary:
        if (e->kids.empty()) return;
        if (e->text == "&" && unparen(e->kids[0])->kind == cxx::Expr::Name) { uninitExpr(e->kids[0], assigned, true); return; }
        uninitExpr(e->kids[0], assigned, false);
        return;
    case cxx::Expr::Call: {
        if (e->kids.empty()) return;
        uninitExpr(e->kids[0], assigned, false);
        Symbol* f = e->semaSym && e->semaSym->kind == Symbol::Function ? e->semaSym : 0;
        const Type* ft = f && f->type && f->type->kind == Type::Function ? f->type : 0;
        for (size_t a = 1; a < e->kids.size(); ++a) {
            cxx::Expr* x = e->kids[a];
            const Type* pt = ft && a - 1 < ft->params.size() ? ft->params[a - 1] : 0;
            bool w = false;
            if (unparen(x)->kind == cxx::Expr::Name) w = !ft ? true : (pt && pt->kind == Type::Reference && !pt->inner->isConst);
            uninitExpr(x, assigned, w);
        }
        return;
    }
    case cxx::Expr::SizeofExpr: case cxx::Expr::SizeofType: case cxx::Expr::Typeid: return;
    default:
        if (e->semaSym && e->semaSym->kind == Symbol::Function && e->semaSym->type && e->semaSym->type->kind == Type::Function
            && (e->kind == cxx::Expr::Binary || e->kind == cxx::Expr::Unary || e->kind == cxx::Expr::PostIncDec || e->kind == cxx::Expr::Index)) {
            Symbol* f = e->semaSym;
            const size_t first = f->ownerClass && !f->isStatic ? 1 : 0;   // a member operator: kids[0] is the object
            for (size_t k = 0; k < e->kids.size(); ++k) {
                const Type* pt = k >= first && k - first < f->type->params.size() ? f->type->params[k - first] : 0;
                const bool w = unparen(e->kids[k])->kind == cxx::Expr::Name && pt && pt->kind == Type::Reference && !pt->inner->isConst;
                uninitExpr(e->kids[k], assigned, w);
            }
            return;
        }
        for (size_t i = 0; i < e->kids.size(); ++i) uninitExpr(e->kids[i], assigned, false);
        for (size_t i = 0; i < e->placement.size(); ++i) uninitExpr(e->placement[i], assigned, false);
        return;
    }
}

} // namespace sema
} // namespace cppparse
