// BackEnd.hpp - the phases from IR to assembly, shared by the version 3 and version 6 front ends:
// local optimisation, inlining/unrolling, SSA, VM64 lowering and x86-64 code generation, each
// per function on the worker pool except inlining.
//
// Strict C++98.
#ifndef CPPPARSE_BACKEND_HPP
#define CPPPARSE_BACKEND_HPP

#include "Ir.hpp"
#include "X86.hpp"

#include <map>
#include <string>
#include <vector>

namespace cppparse {

struct BackEndOptions {
    int  optLevel;
    int  threads;
    bool x86;
    bool irText;    // the IR dumps (before, SSA form, after) for BackEndResult::irText; they are text only
    bool vmText;    // the VM64 lowering, which is BackEndResult::asmText and its two counts and nothing else
    BackEndOptions() : optLevel(0), threads(1), x86(true), irText(true), vmText(true) {}
};

struct BackEndResult {
    std::string irText;         // before/SSA/after dumps of every function (empty without BackEndOptions::irText)
    std::string log;            // optimisation log lines
    std::string asmText;        // VM64 listing (empty without BackEndOptions::vmText, and asmInstructions and spills 0)
    std::string x86Text;        // MASM, when x86 was requested
    std::map<std::string, std::string> symbolNames;   // x86 symbol -> readable name, for the map file
    int  irBefore, irAfter, asmInstructions, spills;
    long tLocal, tInter, tSsa, tLower;
    // --times, by millisecondsPrecise: the three optimiser phases (the SSA phase with the dump of the SSA form where
    // the IR is listed), code generation (x86-64 alone), and the listings' share of the back end: the IR's other
    // dumps, the VM64 lowering, the texts put together
    double msLocal, msInter, msSsa, msCode, msListings;
    BackEndResult() : irBefore(0), irAfter(0), asmInstructions(0), spills(0), tLocal(0), tInter(0), tSsa(0), tLower(0),
                      msLocal(0), msInter(0), msSsa(0), msCode(0), msListings(0) {}
};

// x86 may be 0 when no x86-64 output is wanted; its vtables, globals and names must be registered before
void runBackEnd(std::vector<IrFunction*>& functions, X86Module* x86, const BackEndOptions& opt, BackEndResult& out);

} // namespace cppparse

#endif
