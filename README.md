# cppparse

A C++98 tool that reads a C++ project and writes a complete report about it:
the files, every preprocessor directive, all classes with their inheritance,
methods, fields and nested types, the functions with their parameters and
local variables, globals, macros, exception handling, and a class diagram.

Written in strict C++98 with no dependencies beyond the standard library and, for what C++98 cannot do (list a
directory, run threads), the host's own functions: the MSVC runtime's and Windows' on Windows, POSIX's elsewhere.
One extension of C++98 is used: `long long` (C99, C++11), which 64-bit constants and Win64's `size_t` need. The
sources name it only through `int64` and `uint64` (`cppparse/common/Int64.hpp`), the library headers only through
`__cppparse_int64` and `__cppparse_uint64` (`include/__config`; `<climits>` keeps the C99 names `LLONG_MIN`,
`LLONG_MAX` and `ULLONG_MAX` with their `LL` literals, usable in `#if`), and no `LL` literal is written elsewhere.
`sandbox\scripts\strict98.ps1` checks it: clang's C++98 front end with `-pedantic` over the own units and the runtime
(`runtime/cppparse_rt.cpp`, whose thread-locals it reads through a macro) against `include/` and `platform/` reports
no diagnostic but `long long` at those two typedef pairs.

## Input

```
cppparse [options] <input>...
```

| input                   | what happens                                                      |
|-------------------------|-------------------------------------------------------------------|
| `Project.sln`           | every C++ project in the solution is read                         |
| `Project.vcxproj`       | Visual Studio 2010 and later: file list, include dirs, defines   |
| `Project.vcproj`        | Visual Studio 2005/2008                                           |
| a folder                | scanned recursively for `.h .hpp .hxx .hh .inl` and `.cpp .cxx .cc .c`; folders named `.*` and those given with `--exclude` are skipped |
| `a.h b.cpp ...`         | the files given                                                   |

Files reached through `#include "..."` that are not part of the input are
parsed too and marked as *discovered* (disable with `--no-follow`).

## Output

Written next to the first input, or into the `-o` directory:

| file                   | content                                                         |
|------------------------|-----------------------------------------------------------------|
| `<name>-report.txt`    | the complete text report (8 sections, see below)                 |
| `<name>-health.txt`    | version 2 health check: errors, warnings, info with codes        |
| `<name>-symbols.map`   | linker-style map: modules, symbols, cross reference, unreferenced |
| `<name>-symbols.json`  | symbol table for tools (one object per symbol)                   |
| `<name>-symbols.txt`   | symbol table, tab-separated                                      |
| `<name>-ast.txt`       | version 3: annotated AST of every function body                  |
| `<name>-ir.txt`        | version 3: class layouts, IR before/after `-On`                   |
| `<name>-opt.log`       | version 3: optimisation passes and instruction counts            |
| `<name>-asm.txt`       | version 3: lowered VM64 assembly                                  |
| `<name>.asm`           | version 4: x86-64 MASM (Windows x64 ABI); `--assemble` adds `.obj` via ml64 |
| `<name>.obj`           | version 5: COFF object written by cppparse itself (`--obj`) |
| `<name>.map`           | object map: sections, every symbol's address, real size and type (see below) |
| `<name>-report.html`   | the same report as one self-contained page with the diagram      |
| `<name>-report.pdf`    | the same report as PDF: title page, diagram pages, text pages    |
| `<name>-diagram.svg`   | the class diagram picture                                       |
| `<name>-diagram.dot`   | Graphviz source: `dot -Tpng -o diagram.png <name>-diagram.dot`   |

Report sections: 1 project, 2 files with every directive, 3 classes in
detail (methods with parameters, local variables and exceptions; fields;
typedefs; enums; friends; nested classes), 4 inheritance tree, 5 global
definitions (free functions, out-of-line member definitions, global
variables, static member definitions, typedefs, enums, macros, namespaces),
6 exception handling, 7 health findings, 8 totals.

Diagram legend: solid line with hollow triangle = inherits (red when
private, orange when protected, labelled when virtual); dashed blue = has a
member of that type; dotted grey = nested in; yellow box = abstract; grey
dashed box = base class not defined in the parsed files.

## Options

```
-o <dir>         output directory
-n <name>        base name of the output files
--exclude <dir>  a folder input's scan skips this folder and everything under it (may be repeated;
                 relative to the current directory; its files can still be reached through #include)
--no-follow      do not parse #include'd files outside the input
--no-directives  omit the per-file preprocessor listing
--no-locals      omit local variables
--text-only      write only the .txt, health and symbol files
--stdout         print the text report, write nothing
--health         print the health report, write nothing
--version        print the release (6.1.62) and exit
--strict         exit code 3 when the health check finds errors (for build scripts)
-O0 .. -O3       version 3 optimisation level (default -O0)
--no-compile     skip version 3 and 4
--no-x86         do not write the x86-64 .asm file
--assemble       run ml64 on the .asm to produce the .obj (ml64 on PATH)
--obj            write the .obj with cppparse's own COFF writer (version 5)
--msvc-mangling  MSVC-compatible decorated names, so MSVC code links with plain C++ declarations
-g               version 6 (--compile6): CodeView types and variables in the object (.debug$T, and the globals,
                 constants, type names, parameters and locals in .debug$S) beside the line tables every object has, every
                 source file of the unit with its SHA-256 in the file table, and <name>-cv6.txt; the code is the same bytes with
                 and without it. Off by default (-g0); CPPPARSE_G=1 in the environment sets it (see "Debug information")
-g2              -g, and every class lists the member functions it declares, as cl's /Z7 types do (about a quarter
                 more object bytes than -g on the compiler's own sources); CPPPARSE_G=2 in the environment sets it
--sha256         print the SHA-256 of each input file's bytes ("<64 digits>  <file>") and exit: the checksum -g
                 records of a source file
-E               version 6: preprocess only and print the result (like cl /EP)
--parse6         version 6: parse with the new front end (counts, syntax errors, <name>-ast6.txt)
--sema6          version 6: --parse6 plus semantic analysis (<name>-sym6.txt)
--compile6       version 6: --sema6 plus IR generation and the back end (<name>6.asm, <name>6.obj with --obj);
                 with --obj an input <name>.asm (a listing in cppparse's MASM subset) is assembled by the COFF
                 writer alone into <name>6.obj
-I <dir>         include directory for the preprocessor
-D NAME[=value]  predefine a macro; -U NAME undefines one
-j <n>           worker threads (default: one per processor for parsing, at most 4 for compiling;
                 never more than the number of files read)
src\*.cpp        wildcard patterns are expanded by cppparse itself (more than 50 files is fine)
@list.txt        response file: paths, patterns and options separated by white space (any number per line),
                 a path with spaces in double quotes, as cl's; a line starting with '#' is a comment
-q               quiet: print only diagnostics (no statistics, no list of the files written)

listings and times (version 6, --compile6):
--listing=<kinds>  the listing files a unit writes beside its object, with commas between them: ir
                 (<name>-ir6.txt), opt (-opt6.log), vm (-asm6.txt), asm (<name>6.asm), map (<name>6.map), sym
                 (-sym6.txt), ast (-ast6.txt), cv (-cv6.txt, with -g); all, which is what is written without the
                 option, or none, the object alone. CPPPARSE_LIST in the environment sets the kinds for a run
--times          print one line for each unit with the milliseconds of its phases
```

The version 6 outputs (`--parse6`, `--sema6`, `--compile6`) of an input are named after its stem (`two_a.cpp` gives
`two_a6.obj`, `two_a-ir6.txt`, ...); `-n` names them instead, numbered `name-0`, `name-1`, ... when there are several
inputs. An output that cannot be written (a missing `-o` directory) is reported and makes the exit code 1.

**Listings** (release 6.1.61). `--compile6` writes up to eight listing files beside a unit's object: the IR before
and after the passes (`-ir6.txt`), the optimiser's log (`-opt6.log`), the VM64 lowering (`-asm6.txt`), the MASM
text the object is assembled from (`6.asm`), the object's map (`6.map`), the symbols (`-sym6.txt`), the syntax tree
(`-ast6.txt`) and with `-g` the CodeView description (`-cv6.txt`). Without `--listing` it writes them all, as every
release before did; nothing changes for a command line that does not name the option. `--listing=<kinds>` writes
the kinds named and no other, `--listing=none` the object alone (the last `--listing` on the line counts); a
listing that is not written is also removed where an earlier run left one, so that no stale file stands beside a
new object, or beside none where the unit is refused (a unit that stops at a missing include file removes
nothing, as before). The environment variable `CPPPARSE_LIST` sets the kinds for
a run without the option, as `CPPPARSE_EH` sets the exception model; the option goes before it. `--parse6` and
`--sema6` alone write their files as ever: they refuse the option and do not look at the variable, and the test
scripts take it out of their environment, since they read the listings of their own compiles. The object is the
same bytes whatever is listed: a listing is text made from what the compiler holds anyway. The
VM64 lowering is the one piece of work that is done for its listing alone (the version 6 path generates x86-64
code straight from the IR); it and the three dumps of the IR are not made when their listing is not asked for,
and the line `compile6: ... instructions` then ends there, without the VM64's two counts. For the compiler's own
units that is about a quarter of a compile, at every level (measured with `--times`, the less of two runs:
`Optimizer.cpp` at `-O2` 8.4 s with every listing, 6.4 s with `--listing=asm` or `none`, 46 MB of files against
12 and none; at `-O3` 32.2 and 22.8 s, 136 MB against 39, and 671 MB of memory against 360; `IrGen.cpp` at `-O2`
15.6 and 12.1 s, at `-O3` 36.0 and 27.4 s). The gate uses it in one place: the
self-host compiles its units with `--listing=asm` (`selfhost.ps1`, `CompileOwn`), since the generations compare the
object and the MASM listing of every unit and nothing reads the rest; its sample, whose five files are compared,
and the suite keep every listing. So the self-built compiler no longer makes the other listings of its own
sources at `-O2` and `-O3`; it makes them of the suite's programs at every level (`suite-self`). `--times` prints
one line for each unit that is compiled: the milliseconds of preprocessing, parsing, semantic analysis, IR
generation, local optimisation, inlining, the SSA passes, x86-64 code generation and the object writer, by the C
library's clock (1 ms steps), then what no phase names, the listings among it, and the total. The dumps of the IR
before and after the passes and the VM64 lowering are counted with the listings, not with the code; the dump of
the SSA form, where the IR is listed, is in the SSA figure.

## Version 2: health checker

`<name>-health.txt` (also section 7 of the reports) lists what is wrong or
risky in the code, each finding with a code, severity, location, message
and a one-line explanation. Severities: **E** will not compile or link,
**W** likely bug or risky construct, **I** worth knowing.

Each finding is written in the Visual Studio / MSBuild error format, so the
Output window, the Error List and VS Code link it to the source line:

```
1>src/main.cpp(9): error E100: include file not found: #include "Missing.h"
1>    searched next to the including file and in the project include directories
```

`1>` is the number of the finding's project, counted from 1 in solution
order (a folder or a list of files is project 1), like the prefix MSBuild
gives each project's output; the explanation line carries the same prefix.
The HTML report shows the findings with the Error List's columns: severity,
code, description, project, file, line.

| area            | codes |
|-----------------|-------|
| preprocessor    | E100 include not found, E101 unbalanced `#if`, W102 no include guard, I103 circular include |
| syntax          | E110 missing `;` after class body, W111 unrecognised construct, I112 macro invocation, E113 unterminated body |
| class design    | E120 duplicate class, E121 duplicate/self base, W122 base not defined, E123 duplicate member, E124 incomplete type, W125 virtual methods without virtual destructor, W126 static member never defined, I127 derived class still abstract, W128 hides a base virtual |
| implementation  | E130 definition without declaration (reports const/parameter mismatch), E131 duplicate definition, W132/W133 declared but never defined, E134 return type mismatch, E135 default argument repeated, E136 initializer names unknown member, W137 initializer order, W138 member not initialised |
| calls and flow  | W140 missing return, W141 return value in void, E142 wrong number of arguments, E143 no such member, E144 `.` on pointer or `->` on object, E145 no matching constructor, I146 call to undeclared function, W147 throw in destructor |
| bodies          | W150 unused parameter, W151 unused local, W152 shadowing, W153 `if (x = y)`, W154 `if (...);`, W155 catch by value, E156 handler after `catch(...)`, W157 unreachable code |
| one definition  | E160 global defined twice, W161 extern never defined, E162 duplicate enumerator, E163 function defined twice, W164 global defined in a header, W165 non-inline function in a header |

The checks are static and declaration-level: macros are not expanded and
`#if` conditions are not evaluated, so code that depends on them can give
false positives. Argument checks compare counts, not types; full type
checking needs an expression parser and is planned for version 3 together
with an AST and a three-address IR. The folder `examples/sample-bad/` contains one
example of every finding and is part of the regression test.

## Symbol table and map file

`<name>-symbols.map` follows the layout of a linker map: a module table
(one line per file), the symbols of each module with a `module:ordinal`
reference, kind, name with signature, line range and the link to the
definition or declaration, then all symbols sorted by name, a cross
reference (every function and global with the places that call or use it),
the functions and globals never referenced anywhere, and the entry point.
`<name>-symbols.json` and `-symbols.txt` hold the same symbols for tools.

## Object map

Whenever x86-64 code is generated, `<name>.map` (`<name>6.map` with `--compile6`) describes the object in
the layout of a Visual Studio linker map (`link /MAP`), built from the COFF writer's own layout. Without `--obj`
the code is assembled in memory for it and no object is written.

```
 Start         Length     Name                   Class
 0001:00000000 00007031H  .text                  CODE
 0002:00000000 00000008H  .data                  DATA
 0004-00a9     000012c4H  .text$mn               CODE  COMDAT, 166 section(s)

 Publics by Value

  Address         Size        Flags  Type      Symbol                                    Name
 0001:00000120   000002dbH   f      function  ??0Matrix@mx@@QEAA@HHN@Z                  mx::Matrix::Matrix(int, int, double)
 00aa:00000000   00000010H          vtable    ??_7overflow_error@std@@6B@               std::overflow_error::`vftable'
```

Addresses are `section:offset` in the object (a linker adds the image base when it links). **Size** is the
number of bytes the encoder produced for the definition, without the alignment padding after it, which a
Visual Studio map does not show. Every function starts on a 16-byte boundary and data at its own alignment
(see *Alignment of functions and data* below). **Flags** are link's: `f` a function, `f i` an inline one, none for data
(see *Link's `f` / `i` flags* below). Types: function, data, vtable, string, constant. The symbol is the name in
the object (MSVC-decorated with `--msvc-mangling`), followed by its readable name. Publics and static
(internal-linkage) symbols are listed separately, as in Visual Studio's map; COMDAT sections (inline functions,
template instances, vtables) are grouped by name. The map starts with a time stamp in link's form
(`Timestamp is 6ac8c311 (Fri Oct  9 15:33:53 2026)`: seconds since 1970 in hex, then the local time; the
object itself keeps a zero time stamp, so it stays the same from run to run) and ends with **Symbols by
Name**: every symbol again, public and static, sorted by its readable name, with a Linkage column. Visual
Studio's map has only the address order. If the assembly cannot be encoded, the map says so and lists
the lines instead of showing guessed numbers.

### Alignment of functions and data

**Functions.** Microsoft's documentation never says that functions are 16-byte aligned: the PE format only
defines the section flags (`IMAGE_SCN_ALIGN_16BYTES`: "Align data on a 16-byte boundary. Valid only for object
files."), `/ALIGN` sets the alignment of whole image sections (default 4 KB), and `/Gy` puts each function in a
COMDAT section of its own without mentioning alignment. The alignment comes from the compiler: cl marks every
function's section (`.text$mn`) with an alignment flag, and the linker starts each section on that boundary,
filling the gap with `int 3` (0xCC). The flag depends on the optimisation option, as measured with cl 14.52
(`dumpbin /headers` of the object, addresses from `link /MAP`):

| cl option | `.text$mn` flag | function addresses |
|---|---|---|
| `/Od`, `/O2`, `/Ot` | 16 byte align | every function on a 16-byte boundary |
| `/O1`, `/Os` | 4 byte align | 4-byte boundaries (offsets 0, 4, 8, 12 seen) |

Exceptions under `/O2`: exception-handling funclets (`__catch$...`) share a section and are not aligned, and
much of the C runtime library is not built this way (in the matrix program 482 of 736 functions are 16-aligned
overall, 139 of 144 in the program's own code, the other 5 being `catch` funclets). No directive changes a
function's alignment: there is no `#pragma align` in MSVC (cl warns `C4068: unknown pragma 'align'` and ignores
it), and `__declspec(align(N))` or `alignas(N)` on a function is rejected (`C2024: 'alignas' attribute applies to
variables, data members and tag types only`).

**Data** is placed at its natural alignment, as the x64 ABI recommends (`char` 1, `short` 2, `int` and `float` 4,
`double`, pointers and `__int64` 8, `__m128` 16; a structure takes its largest member's), never padded to 16 by
default. `__declspec(align(N))` and `alignas(N)` raise a variable's or a type's alignment. `#pragma pack` and
`/Zp` change only the packing of members inside a structure, union or class, not where a variable or a
function is placed. Measured in one object: `char` globals at consecutive bytes, a `double` on an 8-byte
boundary, `__declspec(align(32)) int` on a 32-byte and `alignas(64) int` on a 64-byte boundary; in the matrix
program `double` constants (`__real@...`) on 8-byte and 16-byte SSE constants (`__xmm@...`) on 16-byte
boundaries.

**cppparse** follows cl's speed and debug layout: every function in `.text` starts on a 16-byte boundary with
`int 3` before it, and COMDAT functions have 16-byte aligned sections of their own (cppparse has no size mode,
so there is no 4-byte packing). Data is placed at its type's or declared alignment (`__declspec(align(N))`,
`#pragma pack` for members), at least the natural boundary of its size up to 8 bytes, as cl does. The map's
sizes stay the encoded bytes; the padding shows as the gap before the next function.

**Thread-locals** (row P1 stage 1, `docs/design-selfhost.md` 4.1; `cppparse/target/TargetTls`). `__declspec(thread)`,
a documented extension beside `__declspec(align(N))`, is taken as cl takes it for C++98 code: on a variable of
namespace scope, defined or declared `extern`, of a type with no constructor or destructor to run, with no
initialiser or a constant one (an address constant among them), aligned to 16 bytes at most. Its initial value lies
in the object's `.tls$` (a static one a static symbol there, an external one an external symbol, an address an
ADDR64 relocation), which the linker merges into the image's `.tls`; `_tls_index` and `_tls_used` are the C
runtime's (libcmt's `tlssup.obj`, GRIDE's `grtwin`). An access is cl's five instructions, `mov ecx, dword ptr
[_tls_index]`, `mov r, qword ptr gs:[58h]`, `mov r, qword ptr [r+rcx*8]`, `mov edx, SECTIONREL v`, `add r, rdx`, and the
address is reused within a function (the IR operation `addrtls` is pure). Everything else is the error S164 with its
own words: a variable of block scope (a static local too), a class member, a function, a type, a typedef, a
parameter, a redeclaration that adds or drops the attribute, a constructor, a destructor or an initialiser that
needs code, an alignment over 16, a thread-local's address initialising a variable with static storage. With `-g` a
thread-local is an S_GTHREAD32 or S_LTHREAD32. cl orders the variables in `.tls$` its own way and aligns the section
by its contents; cppparse keeps the declaration order, as in `.data`, and the section's 16. `sandbox\scripts\target.ps1`
(harness check `target`, `examples/sample-target/`) assembles the listing with ml64 against `--obj`, compares `.tls$`
with cl's object symbol by symbol, runs eight threads at once and 64 one after another under both linkers and on
GRIDE's runtime against cl's build, links cl's and cppparse's objects that share thread-locals either way round, and
checks every refusal.

**Intrinsics and the linker pragma** (row P1 stage 2, `docs/design-selfhost.md` 4.2, 4.5; `cppparse/target/TargetIntrinsics`).
A function declared with C linkage and not defined, named `_InterlockedIncrement`, `_InterlockedDecrement`,
`_InterlockedExchange`, `_InterlockedCompareExchange` (on `long volatile*`) or `_AddressOfReturnAddress`, with exactly
the parameters of cl's `<intrin.h>` (`platform/intrin.h` declares them), is emitted inline where it is called by name:
`lock xadd`, `xchg`, `lock cmpxchg`, `lea rax, [rbp+8]`. To the optimiser the interlocked ones are barriers as a call
is; a function that calls `_AddressOfReturnAddress` keeps its frame at every level and is never inlined, so the
value is its own return address's slot. Taking the address of an intrinsic is the error S165.
`#pragma comment(linker, "/alternatename:<a>=<b>")` goes to the object's `.drectve`; any other text of
`comment(linker)` is a warning and is dropped. `target.ps1` checks the layout of `platform/windows.h` against the
SDK's, eight threads incrementing one counter, `_AddressOfReturnAddress` in a frameless candidate and a framed
function, the runtime compiled by cppparse (no message, no model mark, its three `/alternatename` directives under
both linkers on both runtimes) and eight threads throwing at once in the three models with either object.

### Link's `f` / `i` flags

`link /MAP` marks symbols in its *Publics by Value* and *Static symbols* lists, and cppparse's map does the
same:

- **`f`**: a function: its symbol has the function type (`0x20`, which the PE format defines as "function");
- **`f i`**: an *inline* function: one that may legitimately appear in many objects, of which the linker
  keeps one (inline member functions, template instances, implicitly generated members such as copy
  constructors);
- **no flag**: data (variables, constants, vtables, strings).

Microsoft does not document these markers: the `/MAP` page lists the map's contents but never explains `f`
or `i`. Their meaning was established from cl's own objects. With `/O2` cl puts every function in a COMDAT
section of its own (`/Gy`), so `i` is not "in a COMDAT section"; it follows the COMDAT's selection, which
`dumpbin /symbols` shows. In cl's `matrix.obj` of the matrix sample all 31 `f i` functions have selection
`IMAGE_COMDAT_SELECT_ANY` (duplicates allowed, any one kept) and all 22 plain `f` functions have
`IMAGE_COMDAT_SELECT_NODUPLICATES`:

```
f i  ??0Matrix@mx@@QEAA@AEBV01@@Z       Matrix(const Matrix&): implicit copy constructor, "pick any"
f    ??0Matrix@mx@@QEAA@HHN@Z           Matrix(int, int, double): defined in matrix.cpp, "no duplicates"
f    ?identity@Matrix@mx@@SA?AV12@H@Z   Matrix::identity(int): defined in matrix.cpp, "no duplicates"
```

cppparse uses COMDAT sections only for inline functions and template instances, always with "pick any",
and puts every other function in the plain `.text`. Its rule (a function in `.text` is `f`, one in a COMDAT
section of its own is `f i`) therefore gives link's answer for every object cppparse writes.

### What the suite checks in a map

Tests 8 and 13 check every map they produce (`Test-ObjectMap` in `sandbox/build-cppparse.ps1`):

- **addresses**: every symbol's `section:offset` is the one `dumpbin /symbols` reports for the object;
- **sizes**: no definition runs into the next one; every function starts on a 16-byte boundary with less
  than 16 bytes of padding before the next, and the last one ends its section;
- **flags**: a function in the object's own `.text` is `f`, a function in a COMDAT section of its own
  (absent from the section table, listed only in its group) is `f i`, and data has no flags;
- **Symbols by Name**: the list repeats exactly the symbols of the address lists, with the same address,
  size and flags, in ascending order of readable name.

Test 13 also checks, on the matrix sample, that vtables are typed `vtable` and that COMDAT sections are
grouped, and on `examples/sample-align` that `g_align64` sits on a 64-byte boundary.

### Unwind tables

Every function with a frame gets the Windows x64 unwind information that cl gives its functions: an
`UNWIND_INFO` in `.xdata` (`$unwind$f`) and a function table entry in `.pdata` (`$pdata$f`: begin, end and unwind
info as image-relative addresses). With them, Windows can step back from any point in the function to its
caller and restore the caller's callee-saved registers. Debuggers, profilers and crash dumps use this, and so
do exceptions. A frameless leaf function needs none: Windows assumes the return address at `[rsp]` there.

The code generator describes its prologue with the MASM directives (`PROC FRAME`, `.pushreg`, `.allocstack`,
`.savexmm128`, `.endprolog`), and the COFF writer turns them into the tables as ml64 does. A COMDAT function's
tables go into associative COMDAT sections, so the linker keeps or drops them with the function. `rsp` does not
move in a function body, so the tables describe the frame from `rsp` alone. `rbp` is listed as a pushed register,
not as a frame register.

**Table-based exceptions (`--eh=table`, the default since this version).** A try region, or a cleanup region for destructors, costs no code
on the normal path: no frame to push, no `setjmp`, no pop at the exits. The function's unwind info names the
runtime's `cppparse_eh_handler`, followed by cppparse's range table: `CPPX`, a count, then for each range its
begin, end and landing pad. The landing pad is the region's dispatch stub; the code generator marks the ranges
with `;@ehrange` lines, which are comments to ml64. `throw` walks the stack with the unwind tables
(`RtlLookupFunctionEntry`, `RtlVirtualUnwind`). It enters the first landing pad whose range holds a frame's call
site with `RtlRestoreContext`, so that frame gets its callee-saved registers back as they were at the call; the
register allocator therefore treats every call or throw inside a region as a possible jump to the region's
handlers (and those of the regions around it), so what the code after a catch reads stays in its register
across them (X86.cpp computeEhEdges). The
same walk also finds the setjmp frames of version 5's model (`--eh=sjlj`): it longjmps to one once it has passed
the stack frame that holds it. Both models can therefore be mixed in one program. A handler body is a region of
its own: an exception that leaves it has the runtime release the exception the handler held
(`cppparse_catch_unwind`), unless it is that same exception (`throw;`). The design and its steps are in
[docs/design-table-exceptions.md](docs/design-table-exceptions.md).

**Exceptions and cl-compiled frames (row M7).** Neither model can unwind a frame cl compiled, nor cl's
runtime one of theirs: an exception of one side that reaches a frame of the other with objects to destroy or
handlers to try used to pass it by, and the program went on. The runtime now stops there with a message
(`cppparse_rt.cpp` `crossingStop`: the walk reads the frame's state from cl's `__CxxFrameHandler3` or
`__CxxFrameHandler4` tables; `cppparse_eh_handler` sees a cl exception inside a table-model range; a setjmp frame
has no handler, so a cl exception passing one is not seen). `examples/sample-ehx/` with `scripts/ehx.ps1`, run by
`eh.ps1`, checks the seven paths between two sides. The way to make such programs work is cl's own model as a
third one, `--eh=cl`: [docs/design-cl-exceptions.md](docs/design-cl-exceptions.md).
With `--eh=cl` a throw is cl's (`_CxxThrowException` with a ThrowInfo per thrown type, `eh/EhClThrowInfo`), a
frame's cleanups and handlers are funclets and states of a FuncInfo (`eh/EhClFunclets`, `eh/EhClFuncInfo`), and
cl's runtime does the rest: a cl `throw` is caught by a cppparse handler and unwinds cppparse's frames, and the
other way round, with one exception object and cl's counts of copies and destructions. `eh.ps1` runs its probe in
this model too (cl's 106 lines at `-O0`..`-O3`), `ehx.ps1` the cross-compiler sample with side A, side B or both from
cppparse against the all-cl build, and the compiler builds itself in the model (`harness.ps1 -Eh cl` runs every
check with it: the compiler reads its default model from the environment variable `CPPPARSE_EH`). The model needs
`--obj` (ml64 cannot write its tables, `--assemble` is refused) and `--compile6`. Objects of this model and objects
of the table or setjmp model do not go into one program: every object that has a construct of one model (a try
region, a throw or rethrow, a cleanup, a function with a handler) names its family in a `.drectve`
`/FAILIFMISMATCH`, and link stops with LNK2038; an object without one is the same in every model and carries no
mark (row P1 stage 2), as the runtime's own object. `std::terminate`, `std::set_terminate` and
`std::uncaught_exception` are the C runtime's in every model, so a program of both compilers has one of each.
`scripts/failnew.ps1` (about ten minutes, not in the harness) builds the compiler with itself in the table and the
cl model, lets its operator new fail at chosen allocations and expects "cppparse: out of memory" (exit code 4)
from every run. The default model stays `table`: measured against it, cl's model has the same code size (within
1 %) and run time, but more unwind data: the objects' sections sum to 6.2 % more for the matrix sample and 7.5 %
(`-O0`) and 2.5 % (`-O2`) more for the compiler's own sources. A throw costs no more in the table model since rows
G24 and G30 (2026-11-20: 5.54 microseconds through ten frames in the table model, 6.01 in cl's, 6.22 in cl's own code;
out of a frame with 1,000 objects alive 0.013 ms, 0.103 ms and 0.063 ms: the table model took 7.1 microseconds and 3.0 ms
before, a dispatch and a search of the whole range table for every object of a frame; a frame's landing pads now
follow one another by a jump of the generated code, after `cppparse_unwind_destroy_next` of `cppparse_rt.cpp` has
returned, and the runtime writes no return address). Use `--eh=cl` for a program that has cl-compiled C++ code in
it.

Checks: test 8 compares every table with the one ml64 builds from the same assembly text, byte for byte.
`eh.ps1` goes further. An ml64 function sets every callee-saved register (rbx rbp rsi rdi r12-r15, xmm6-xmm15) to
a pattern and calls cppparse code that recurses with values of its own in those registers, through a frame of
more than a page. At the bottom, the runtime's `cppparse_walk_frames` walks back with `RtlVirtualUnwind`. It
must find every cppparse frame, and the registers it restores in the ml64 frame must be the patterns.
`eh.ps1` then runs the exception cases of `probe.cpp`:
- throw and catch by class, base class, `int` and `double`;
- destructors in the frames in between, nested regions, rethrow, a throw from a handler;
- a frame of more than a page, locals kept across a throw, a loop that throws on every other iteration;
- a throw across a second file (`probe-mix.cpp`);
- destructors that throw (C++98 allows it): through `delete` of a base pointer, of a stack object, of a member,
  of an element in `delete[]` and of an array at scope exit, and a constructor that throws in `new T` and `new T[n]`
  (ehDtorThrow, ehArrays);
- `catch (T x)` by value: the handler's copy is copy-constructed and destroyed (ehCatchValue);
- a thrown pointer caught as a pointer to a base (adjusted, also a null one and a rethrown one), with more
  cv-qualifiers, as `void*`, and not as a private or ambiguous base (ehCatchPointer);
- a constructor that throws in a new-expression frees through the replaced global operators (ehGlobalFree);
- a frame with many objects alive, whose landing pads follow one another without a new walk of the stack: the
  order of the destructors, one that throws and catches on its own in between, an inner block (ehManyObjects).
- a handler declared as an array or as a function is the pointer: it takes a thrown `int*`, a thrown pointer to
  function and a function thrown by name (ehAdjustedHandlers).
- the pads of a frame going on at one another by the generated code: chains that end in `catch (...)` and in
  clauses of which none matches, with an array and a temporary built under a condition among them, in the turns of
  a loop (ehPadChain).

These run in four models (setjmp, table, and each mixed with the other in `probe-mix.cpp`) at `-O0` to `-O3`.
Each output must equal the cl build's. That reference is built with `/EHa`, because cl 19.52 (preview)
miscompiles a throw out of a recursion with destructors under `/EHsc` at `/O1` and above, with
`/Zc:implicitNoexcept-`, C++98's destructors that may throw, and with `/Ob0`, so that each call of `probeDeep` keeps
the frame the unwind walk counts (cl 19.44 inlines one at `/O2`, row G274). `terminate.cpp`, a whole program, checks
that an exception leaving a destructor run by the stack unwinding calls terminate (the output and the exit code of cl's
build, table and setjmp models at `-O0` and `-O2`); so does `terminate-catch.cpp` for a copy constructor that
throws while it initializes a by-value catch parameter.

### Debug information

Every object the version 6 pipeline writes carries CodeView line tables in `.debug$S` sections, as cl's objects
do: one section for the functions of `.text` (with the module's file checksum and string tables), and an
associative COMDAT section per COMDAT function, each with an `S_GPROC32` (`S_LPROC32` for internal linkage) and
`S_END` symbol and a `DEBUG_S_LINES` table that maps every code offset where the source line changes to that line
(the function's own line at offset 0, the prologue). The IR carries the source line of every instruction; the
listing shows them as `;@debug "<file>" <name>` after a `PROC` and `;@line N` before the code of a new line
(comments to ml64), which the COFF writer turns into the tables through the classes of `cppparse/cv/` (see
"Source layout"). The name is the one cl's own record shows for the function, character for character
(`Arr<int,4>::sum`, `std::vector<int>::vector<int>`, `Ops::operator __int64`, `` `anonymous namespace'::hg ``),
so that a debugger lists cl's and cppparse's functions of one program alike. Code inlined at `-O1` and up belongs to the
call's line. `link /DEBUG` puts the tables in the PDB, so Visual Studio, WinDbg and dbghelp map an address of
cppparse's code to its file and line; without `/DEBUG` the linker drops the sections, and the map lists them as
`DEBUG`. Test 18 builds `examples\sample-dbg\lines.cpp`, links it with `/DEBUG` and has
`examples\sample-dbg-driver\dbgcheck.cpp` (cl, dbghelp: `SymGetLineFromAddr64`, `SymGetLineNext64`) read the
lines of three functions back. Not provided: inlinee line records, column numbers.

With `-g` (off by default; `-g0` is the default spelled out, and `CPPPARSE_G=1` in the environment sets `-g` for
a run that names neither) an object also carries its types, its variables and the checksums of its sources, as
cl's `/Z7` objects do: row M10, stages 1 to 5 of its plan (docs/design-codeview.md, whose status has what each
costs: objects, PDB, compile and link time). `-g2` (`CPPPARSE_G=2`) is `-g` with the member functions in
the classes, below. At `-O0` a debugger shows every parameter and local with its
value. At `-O1` and up it shows the variables that live in memory (an object, an array, a variable whose address is
taken) and those with one definition (a parameter that is not assigned, a local assigned once), each where its value
is, a register or a frame slot, over the code where it lives; a variable assigned more than once, one whose value
the optimiser folded away, and any variable at an address where its value is in no place the compiler vouches for
is listed as optimised out. A place is never a guess: giving one up is always allowed, a wrong one is an error.

- `.debug$T` holds the type records of every type the unit's functions and variables have: the fundamental types
  by CodeView's own indices, `LF_MODIFIER` (`const`, `volatile`), `LF_POINTER` (pointers, references, pointers to
  members in cl's representation and size), `LF_ARRAY`, `LF_PROCEDURE` and `LF_MFUNCTION` with their
  `LF_ARGLIST`, `LF_ENUM` with its enumerators, and for a class, struct or union a forward reference and, where
  the unit has the class complete, the definition: size, `LF_VTSHAPE`, and an `LF_FIELDLIST` of the bases at
  their offsets, the virtual bases through the vbptr, the vfptr, the data members (a bit-field with width and
  position; the members of an anonymous union or struct as members of the class), the static members and the
  nested types. Every class and enumeration carries cl's display name and the type descriptor's decorated name
  (`.?AVCircle@geom@@`) as its unique name, so that a linker makes one type of cl's record and cppparse's, and
  two units' classes of one name in their unnamed namespaces stay two. A function's type carries cl's
  attributes (a constructor, one of a class with virtual bases, a class result that comes back through the hidden
  pointer the C++ way), a member function's the class and the type of `this`.
- With `-g2` a class's field list also holds the member functions the class declares, in the order of the
  declarations among the data members: `LF_ONEMETHOD` with the access, the kind (static, virtual, introducing a
  vftable slot at its offset, pure) and the function's `LF_MFUNCTION`; the functions of an overloaded name as one
  `LF_METHOD` with an `LF_METHODLIST`; constructors under the class's name, the destructor, operators, and
  conversion functions with their type as cl spells it there (`operator const char *`, `operator struct
  ns::S`). The type a class lists for an override that is entered through a later base's table says by how much
  `this` is moved for it, as cl's does (the function's own procedure says 0: it puts `this` right at entry).
  The classes that the functions' types name are described too. Not listed: what the compiler generates (cl
  lists its own implicit members and `__vecDelDtor`), the instances of a member template, a conversion function
  to a template's instance, a function, an array or a pointer to member. They are an option of their own for
  their size: the compiler's own sources' objects grow by 26 % with `-g` at `-O0` and by 60 % with `-g2`
  (`.debug$T` 4.0 MB and 13.1 MB), sample-lib's by 19 % and 29 %.
- `.debug$S` gets the procedure's type on its `S_GPROC32` / `S_LPROC32`, with `DbgStart` behind the entry
  sequence (the parameters' copies into the frame, and a `this` put right in a function entered with an adjusted
  one) and `DbgEnd` at its epilogue; `S_FRAMEPROC` (the frame's size and saved registers, RBP as the base of the
  locals and parameters, cl's flags: optimised for speed, marked inline, has EH); its parameters and locals in one
  of two forms: where every variable has its frame slot and every block scope that declares one is one piece of
  code, cl's `/Od` form, `S_REGREL32` off RBP for each, `this` first, `__formal` for an unnamed parameter, nothing
  for `...`, inner blocks as `S_BLOCK32` with their variables inside; otherwise cl's `/O2` form, an `S_LOCAL` per
  variable, all in the procedure (dbghelp does not look into the blocks of such a procedure), each with its place:
  the frame slot over the whole function (`S_DEFRANGE_FRAMEPOINTER_REL_FULL_SCOPE`) for the function's own
  variables, the frame slot over its block's pieces of code (`S_DEFRANGE_REGISTER_REL` with the holes as gaps) for
  a block's, none and the flag "optimised out" where there is no place. At `-O1` and up a variable with one
  definition has the place of that value over ranges of the code: `S_DEFRANGE_REGISTER` with the part of the register
  that holds it, as cl names it (`EBX` for an `int`, `SIL` for a `bool`, `XMM6_0` for a `float`, `XMM6L` for a
  `double`), or `S_DEFRANGE_REGISTER_REL` for a spilled value's slot; a range in a register a call does not keep
  ends before every call, so that a frame above the top one never shows what a callee left there; a result built in
  the caller's object is listed as a reference at the hidden result pointer's place. A block scope is the code IrGen generated
  for its statements: every IR instruction carries the number of its block (`;@scope` in the listing), so handlers,
  landing pads and funclets placed behind the function's `ret` are pieces of their block. A class passed by value
  that the calling convention passes by address is listed as a reference to the class, so that every reader shows
  the object. At `-O0` a parameter the function never reads is not stored and is listed without a place, as is
  every variable of a function without a frame. An `S_LDATA32` for each static local; behind the procedures of the
  module's section an `S_GDATA32` (`S_LDATA32` for internal linkage) for every variable of namespace scope and
  every static member the object defines and one for each vftable (``Der::`vftable'``, as cl lists them), an
  `S_CONSTANT` for a constant of integral type that has no storage, and an `S_UDT` for every class and enumeration
  whose definition was written and for the typedef names of namespace scope. A COMDAT variable (a static member of
  a class template's instantiation, a vftable) has its record in an associative `.debug$S` of its own, which goes
  when the COMDAT goes.
- The file table of the module's `.debug$S` (`DEBUG_S_FILECHKSMS`). Without `-g` it names the source files the
  line tables refer to, the unit and every header that has code, and an entry is the name alone (8 bytes: no
  checksum, kind 0). With `-g` it is cl 19.52's table: it names every file the unit read, the unit and each
  header it includes, with code or without, and an entry carries the SHA-256 of the file's bytes as the
  preprocessor read them (a byte order mark and the line ends as they are on disk; a file edited while the unit
  compiles keeps the checksum of what was compiled), in cl's form (40 bytes: the name's offset, length 32, kind
  3, the 32 bytes, two zeros). The linker puts it in the PDB, and a debugger holds the source file it is about to
  show against it (dbghelp's `SymGetSourceFileChecksum`; Visual Studio's "require source files to exactly match
  the original version"). `cppparse --sha256 <file>...` prints the same checksum of any file on disk. A name that
  only a `#line` directive gives, of a file the unit did not read, has an entry without a checksum, as in cl's
  objects.
- `<name>-cv6.txt` is the description the records are written from (`CvModule`): every type, class, variable and
  typedef name by number.

The code is the same bytes with and without `-g`. A section `-g` adds comes behind every section the object has
without it (`.drectve` included) and its section symbol behind every symbol, so no relocation of the code is
renumbered; a debug record names only symbols the object defines, so the symbol table gains no external; the
listing differs by marker lines alone (`;@proc T<n> <frame> <saved> <flags>` after `;@debug`, `;@block`,
`;@local`, `;@gone`, `;@var`, `;@static` for the blocks and variables, `;@prologend`, `;@epilog`, `;@scope` and
`;@loc` among the code), which name types by their number in the description. `CvCheck` checks the records as they are about to be
written (every type index a record holds is a fundamental type's or below the record's own; no record over FF00h
bytes; a unique name on every class; a procedure's parameter records first and as many as its type says, never
`S_REGREL32` and `S_LOCAL` in one procedure, every block inside its parent and apart from its siblings, a frame
range inside the function, ascending, its gaps inside it and none over a prologue, a funclet's entry or an
epilogue; a register of the table and of the variable's size and kind, and inside its range no instruction that
writes it, by the encoder's own record of what each instruction writes; every entry of the file table whole, named
in the string table, without a checksum or with a SHA-256, and every file a line table names an entry), and a
violation is an internal error, not a debugger that shows nothing or something wrong.
Test 20 builds `examples\sample-dbg\types.cpp` and `types2.cpp`, one program whose first unit prints what it
knows of its own types (sizes, member offsets measured in objects, bit-fields found by storing into them, base
offsets, enumerators); `examples\sample-dbg-driver\dbgtypes.cpp` (cl, dbghelp: `SymEnumTypes`,
`SymGetTypeInfo`) prints the same facts from the PDB, and every line of the program must be one of the driver's.
The driver's whole description of those types must be the same text for cl `/Z7`'s build of the source, for the
program mixed of cppparse's object and cl's, and from the PDB of GRIDE's link where GRIDE is found; the objects
with `-g` are compared with those without by cvsame, the two units and all own sources. The same is done with
`-g2`, whose listing must be `-g`'s byte for byte; `examples\sample-dbg-driver\diatypes.cpp` (cl, the DIA SDK)
then lists every member function of the program's classes with its access, kind, vftable slot, type and this
adjustment (namespace `mem` of types.cpp has each kind: overloads, static, virtual introducing and overriding,
pure, const, constructors and a destructor, operators, conversion functions, a class template's members, overrides
entered through a second base and through a virtual base, a covariant one), and the lines must be those of cl
`/Z7`'s build, what cl generates itself apart, from both linkers' PDBs; with `-g` DIA must list none. Test 21 is the value
harness: `examples\sample-dbg\vars.cpp` has functions of every shape the design names (many parameters of every
kind, references, classes by value in a register and by address, a parameter never read, an unnamed one, a
variadic function, `this`, an override reached through a second base, destructors, sibling blocks of one name, a
loop, a static local, a handler's variable, a destructor run while an exception passes, a `catch (...)` that
resumes, floats, a `bool` and a `char`, a named result, values that live across a call in callee-saved integer
and xmm registers and in spill slots, a value whose last use is a call's argument, a variable that is another's
value, one assigned once inside a loop) call `checkpoint` (cl's `varsck.cpp`) with what their variables hold;
`examples\sample-dbg-driver\dbgvars.cpp` (cl, dbghelp and the Win32 debug API) stops at every checkpoint and compares
every variable the PDB gives a place for, in the caller, in the frames above it and at the first address of the
caller's next line, in each exception model, through Microsoft's link and GRIDE's and the link variants
(incremental, `/OPT:REF,ICF`, a static library); `diavars.cpp` (the DIA SDK) must give the same places, and
gride-dbg's `dv` the same lines from both linkers' programs. At `-O0` every variable must have its place; at `-O1`,
`-O2` and `-O3` (`dbgvars -optimized`) a variable may be listed without one, the ones the program marks must have
theirs (what lives in memory, and what has one definition and is needed behind the checkpoint), and no value may
be wrong, in a register (read from the frame's context, the unwound one in the frames above) or in memory; the
test also compiles the program with `-j 1` and `-j 4` and wants the same object. The harness runs the self-host
with `-g` at `-O0` and at `-O2` (`selfhost-g-O0`, `selfhost-g-O2`): generation two identical, and every register
range of the compiler's own code held against its instructions by `CvCheck`; and with `-g2` at `-O0`
(`selfhost-g2-O0`, `selfhost.ps1 -G2`). Test 22 is the check of the checksums: `cppparse --sha256` on the messages
of the standard's examples (FIPS 180-4) and on files of the lengths around the padding's limits against
`Get-FileHash`, one of them with a length in bits beyond 32 bits; `examples\sample-dbg\sums.cpp` and `sums.h` built with
`-g` and `-g2` at `-O0` and `-O2`, every entry of the object's file table the SHA-256 of its file (read from the
object's bytes, and by llvm-readobj), the table naming the files cl `/Z7`'s object names, each entry cl's for
that file; the program linked with
`/DEBUG` by Microsoft's link and by GRIDE's, and `examples\sample-dbg-driver\dbgsum.cpp` (cl, dbghelp:
`SymEnumSourceFiles`, `SymGetSourceFileChecksum`) returning each file's own SHA-256 from either PDB, none for
the build without `-g`; a unit whose `#line` directives name files it does not read, which have no checksum in
cl's table or in cppparse's, and which includes a header under two spellings, one entry in both; the two sources
edited, after which the PDBs' checksums are no longer the files', and
built again, after which they are; and every file table entry of the compiler's own sources' `-g` objects.

The rule that debug information changes no code has its comparator, `sandbox\scripts\cvsame.ps1`: given two objects, or two
folders of objects, it says whether the second is the first but for CodeView (the first one's sections and symbol
table entries come first and are the same bytes outside `.debug$S`; anything added is a `.debug$T` or `.debug$S`
behind them), with `-Listings` also whether the listings are the same lines without the markers of `-g`, with
`-DebugOnly` whether nothing but the contents of `.debug$S` sections differs (`-Recurse` pairs two folder trees,
`-DebugNames` leaves the `;@debug` lines out of the listings). Test 18 runs its `-SelfTest`:
sixteen objects and listings with known answers, made from the object of `lines.cpp`.

## Building and testing

```
powershell -ExecutionPolicy Bypass -File cpp\sandbox\build-cppparse.ps1 [-Config Release|Debug] [-NoTests] [-Exe <compiler>] [-Linker ms|gride]
```

Compiles the `.cpp` files of `driver`, `common`, `frontend`, `middle`, `backend`, `eh`, `cv`, `analyzer` and `analyzer/report` with MSVC at
`/W4 /permissive-` (warnings fail the build). `-Config Release` (default)
builds with `/O2` into `sandbox/cppparse.exe`; `-Config Debug` builds with
`/Od /Zi /RTC1 /D_DEBUG /MTd` and links with `/DEBUG` into
`sandbox/debug/cppparse.exe` next to its `.pdb`, with objects kept apart in
`obj/debug`. `-NoTests` stops after the build. The test groups (22) run
against whichever configuration was built. Test 17 holds the
front-end regressions of `examples/sample-front/`: units that must be
rejected with their diagnostics and no object, and programs whose output
must equal that of cl's build (`front.cpp` and `front2.cpp`; `copies.cpp`, which logs every
construction, copy and destruction of its classes and temporaries, against
cl `/Od` at `-O0` and cl `/O2` at `-O2`; `alttok.cpp`, the alternative
tokens, digraphs and trigraphs of C++98, against cl `/permissive-
/Zc:trigraphs`; `ucn.cpp`, universal character names in identifiers,
linked with cl's object of its other half, and in literals). Test 19 is the self-compile in the suite: the compiler under
test compiles cppparse's own sources and `libcpp/iostream.cpp` with
`--compile6 -O0` (one process per unit, as many at a time as there are
processors) into `sandbox/out/self6`, the objects are linked with the
exception runtime, and the program must compile `sample-opt` to the object
and listings the compiler under test writes; so a change to the front end,
the back end or a header that breaks the self-host fails the suite.
`selfhost.ps1` stays the full check (any level, generation two; with `-G`
both generations compile with `-g`, in folders of their own). Test 20 is
the check of `-g`: the types program of `examples/sample-dbg` read back
through dbghelp, against cl `/Z7`'s build and mixed with it, and cvsame
over its objects and over test 19's; test 21 the parameters and locals,
the value harness; test 22 the SHA-256 checksums of the sources in the
file table, read back through dbghelp from both linkers' PDBs (see
"Debug information").

A Visual Studio 2022 solution does the same build inside the IDE:
`cpp\cppparse.sln` with the project `cppparse\cppparse.vcxproj` (x64,
Debug and Release, `/W4 /permissive-` with warnings as errors, output in
`sandbox\vs\<Configuration>\`). The project compiles only the folders of
`cppparse\`; `include\`, `platform\`, `libcpp\`, `runtime\`, `docs\` and this
README appear in Solution Explorer as non-compiled items, each under a filter
of its folder's name (`cppparse.vcxproj.filters`). Every list is a wildcard,
so a new file is picked up without editing the project. The project names the v143 toolset, the reference
compiler's (below); Visual Studio 2026 builds it as it is where its v143 build tools are installed (the installer's
component `Microsoft.VisualStudio.Component.VC.14.44.17.14.x86.x64`), and without them offers to retarget it, and
MSBuild builds it with `/p:PlatformToolset=<installed toolset>`:

```
msbuild cpp\cppparse.sln /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v145
```

**The reference compiler.** The scripts build cppparse and every cl-built reference with cl 19.44.35230 (toolset
14.44.35207, v143) and the Windows SDK 10.0.26100.0 from release 6.1.53 on, the user's choice of 2026-12-18. The
scripts that choose a toolset (`scripts\toolset.ps1`, `build-cppparse.ps1`, `build.ps1`) name it in three pins at
their top: `$VsVersion`, the range of Visual Studio versions vswhere looks in (`[18.0,19.0)`: Visual Studio 2026
18.13, installed in `C:\Program Files\Microsoft Visual Studio\18\Community`), `$MsvcPin`, the toolset folder (Visual
Studio's own default, 14.52.37025 with cl 19.52.37032, is not used), and `$SdkPin` (10.0.28000.0 is installed too,
unused); with a pin of "" they take Visual Studio's default toolset
(`VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt`) and the newest SDK with the UCRT, and they stop with a
message where what a pin names is missing. Up to 2026-12-11 the reference was cl 19.52.36725, the compiler the rows
of `docs/next-targets.md` up to row G192 were measured against, then cl 19.52.37029 (release 6.1.33, rows G193 to
G271); on 2026-12-18 Visual Studio 18.12 in `D:\Microsoft Visual Studio 2026` was removed. Where cl 19.44 and cl
19.52 differ, the rows say so (row G193: where a trailing empty base class lies, which cppparse takes from cl 19.44
since release 6.1.53, so that its older objects and cl 19.52's differ from it there; rows G272 to G274: a copy a
conditional may elide, the static initialisation of aggregates with reference members, an inlined call).
**The self-host owns its runtime** (row P1 stage 3, level 1 of `docs/design-selfhost.md`). `selfhost.ps1` compiles
`runtime/cppparse_rt.cpp` with the compiler of each generation, at the generation's `-O` and always `--eh=table` (the
object has no construct of a model and so no mark), into the folder beside libcpp's object: every object of
`cppparse-self.exe` is cppparse's, the script runs cl nowhere, and generation two's runtime object and listing must
equal generation one's like every other unit's. cl still compiles the same source for programs that mix cl's
objects (the tests' drivers); `Build-Runtime` (toolset.ps1) builds either. `scripts\ehbench.ps1` reports the throw
path with cppparse's object against cl's (the median of five runs; not a gate).

**Releases.** `cppparse --version` prints the release. Release 6.0 (2026-11-04): the version 6 pipeline compiles
cppparse's own sources and the self-built compiler builds an identical third generation (`selfhost.ps1`), exceptions
use the table model throughout, and the code-size plan of `docs/next-targets.md` is complete. `crc32.txt` at the
repository root lists the CRC32 (IEEE, as zip and PNG use) and size of every tracked file, a text file hashed with
CR LF taken as LF so that a checkout with either line ending matches; `sandbox\scripts\crc32.ps1` verifies a
checkout against it and exits 1 on any difference,
`crc32.ps1 -Write` recomputes it, the last step before a release commit. The git tag `v6.0` marks the release.
From 6.1.8 (2026-12-03) every commit on main is the next 6.1.x release, tagged `v6.1.x`, and
`cppparse --version` prints it from 6.1.10.

**Release gate.** `sandbox\scripts\harness.ps1` runs the release checks in order, each in its own PowerShell
process, prints one `PASS` or `FAIL` line per check with its time (a failure also prints the end of its log; the
logs are in `sandbox/out/harness/`) and exits 0 only when every check that ran passed: `guardcheck.ps1` (the guard,
below), the suite (`build-cppparse.ps1`),
`selfhost.ps1 -Lvl 0` and `-Lvl 2`, each followed by the relink of its objects with GRIDE's link (`selfhost.ps1
-Linker gride -Relink`, below), `selfhost.ps1 -Lvl 0 -G` and `-Lvl 2 -G` (both generations with `-g`, generation two identical), `-Lvl 0 -G2` (with `-g2`),
the suite under the `-O2` self-built compiler as GRIDE's link made it and as
Microsoft's did (`build-cppparse.ps1 -Exe out\selfhost-gride\cppparse-self.exe`, then `-Exe
out\selfhost\cppparse-self.exe`), `mix.ps1`, `maps.ps1`, `cprog.ps1`, `matrix.ps1`, `strict98.ps1`, `lib.ps1` and `life.ps1` at
`-Lvl 0` and `-Lvl 2`, `eh.ps1` (twice: with cl's and with cppparse's object of the runtime), `target.ps1`, `replace.ps1`, `mapcompare.ps1` and `crc32.ps1`; from 6.1.60 `random.ps1` runs after the suite (the random run, below). From 6.1.62 `bench.ps1` runs after the suite under the self-built compiler (the benchmark check, below; not with `-Eh`). When the guard, the suite or a self-host check fails, the
checks after it are reported as not run. `-Quick` runs the guard, the suite and `selfhost.ps1 -Lvl 0` only (about 9
minutes on 12 threads; the whole harness about 21 before the checks under GRIDE's link, which add about five).
`sandbox\scripts\gate.ps1` is the gate before a release commit or tag:
the worktree must be clean (`git status --porcelain` empty) before and after the harness, and the harness must
pass; it exits 0 only then (`-Quick`, `-RequireGride`, `-RequireBench` and `-SelfhostO3` are passed on; `-Quick` leaves the `-O3`
check out). `-SelfhostO3` adds `selfhost.ps1 -Lvl 3` as the last check: both generations at `-O3`, generation two
identical (about 23 minutes). The gate of a release that gets both runs, in the default model and with `-Eh cl`,
uses it in both (from 6.1.58).

```
powershell -ExecutionPolicy Bypass -File cpp\sandbox\scripts\gate.ps1 [-Quick] [-RequireGride] [-RequireBench] [-SelfhostO3]
```

**The guard** (release 6.1.59). A fault in the compiler once made it take 39 GB of memory and brought the machine
down (row G211 is of that kind). Since then no `cppparse.exe` and no program it compiled is started outside a
guard, and from this release the guard is the repository's: `sandbox\scripts\guard.ps1`, which the scripts
dot-source. It has two parts.

- A job. `harness.ps1` puts its own process into a Windows job object before its first check: a group of
  processes with limits that the system itself enforces. Each process of the job may commit 3 GB (`-GuardMB`
  changes it), and all of them together 8 GB (`-GuardTotalMB`), since the suite runs as many compilers at a
  time as there are processors. A process that a process of the job starts is in the job from its first
  instruction, so every compiler and every test program of every check is held, with no change to the checks'
  scripts, and none can be forgotten. The system refuses the allocation that would pass a limit: `malloc`
  returns 0 and `operator new` throws, so the compiler ends with its own message for memory that ran out. Each
  check's process is put into a job of its own inside that one. Its line then tells the highest memory one of
  its processes took and the highest of all its processes together; the check is ended with all it started when
  it passes its time limit (sixty minutes; ninety for `selfhost-O3`); and what it leaves running is ended before
  the next check starts. The time limit is the harness's own wait by the clock: a job's own time limits count
  processor time, which a program that waits never spends. A process of the job that ends by an exception nobody
  handles ends at once, with the exception's code as its exit code: no dialog holds a check whose program faults.
  A program that ends by `abort()` is not covered by that: Windows Error Reporting handles its end first, which
  takes 3 to 7 seconds on this machine and took 20 while it could not reach its server; 64 programs of the `eh`
  check end so on purpose, and the check ran 1,552 s in place of 370 in release 6.1.60's first gate. From that
  release every script sets the error mode "no fault dialog" (`SetErrorMode`; in `toolset.ps1`, which each
  dot-sources) for the programs it starts, and such a program ends at once with the same exit code. The `eh` check
  then takes 140 s.
  A check fails when the system refused one
  of its processes memory at a limit, when a process came within 16 MB of the limit per process, when it passed
  its time limit, when it could not be put into its job, or when what it left running could not be ended. The
  refusals are the job's own messages, counted: so a refusal at the limit for all together shows, and one of a
  process far below its limit that asks for much at once. The system does not promise to deliver every such
  message, so the 16 MB rule stands beside the count. Measured before the
  release, in a run of the whole harness with the limit per process at 4 GB: the largest process is the folder
  scan of the suite's test 2, the old pipeline over the whole `cpp` folder, with 2,160 MB (the same to 2 MB in
  seven runs), which leaves 900 MB; the largest compile of the `-O3` self-host takes 1,515 MB, of the `-O2`
  self-host 750 MB, cl 334 MB, link 290 MB. In the gate of the release all processes of a check together took
  2,697 MB at most (`suite-self-gride`).
  Every run prints its own figures.
  When the harness is ended, everything it started ends with it; so start it as a process of its own, as above.
  Link's `mspdbsrv.exe`, which the suite's `/DEBUG` links start, is ended with its check like every other leftover:
  run no MSBuild and no `/DEBUG` link of your own on the machine while a gate runs, it could lose the server.
- `Invoke-Guarded <program> <arguments>` runs one program and ends it when its private bytes pass a limit (3 GB)
  or after a time (120 s), looking every 250 ms. It gives the output, stdout and stderr also apart, and the exit
  code (-998: ended by the guard) and writes a `RUNAWAY` line to `sandbox\out\runaway.log`. It is for a script
  that starts programs one by one and wants a time limit for each; it sees a program's memory only when it
  looks, where the job refuses it.

The harness's first check, `guard` (`guardcheck.ps1`, also with `-Quick`), shows that both hold, with
`examples\sample-guard\runaway.cpp`, a program that takes memory without end or runs for ever: in a job of
512 MB around a PowerShell that knows no guard, `malloc` is refused below the limit, the job counts the refusal,
`operator new` without a handler ends the program by its unhandled exception, and a write through a null pointer
ends it at once with the fault's code; a limit for the whole job is
kept; a job that is ended, or whose handle is closed, leaves nothing running; `Invoke-Guarded` ends both kinds;
and the check's own job has the harness's limits and flags, and a program it starts is refused memory at the limit
per process. When `guard` fails the harness stops, since it would start everything else under a guard that does
not hold. The check goes to the limit on purpose and is exempt from the two memory rules above; in their place
the harness must itself have counted the refusal the check met at the limit, which shows that it would count a
compiler's. What the check could not try (the last proof needs the limit and 1 GB more of free commit on the
machine) is a note in its log and is named on its line.

`sandbox\scripts\probe.ps1` is the way to try one source file against cl outside the suite: it builds the file
with cl and with cppparse at the levels and in the exception models named, runs the programs, and compares what
they write to stdout, what to stderr and their exit codes, to the letter; every compile by cppparse and every
program runs under `Invoke-Guarded`.

```
powershell -ExecutionPolicy Bypass -File cpp\sandbox\scripts\probe.ps1 -Source x.cpp [-Exe <compiler>] [-Opts "-O0,-O2"] [-Ehs table,sjlj,cl] [-Lib] [-Tables] [-Show] [-Quiet] [-ClOd]
```

**The random run** (release 6.1.60). The harness's check `random` (`sandbox\scripts\random.ps1`, after the suite;
in the default run and in `-Eh cl`, not with `-Quick`) builds programs that generators write, with cl `/Od` and
with cppparse at `-O0`, `-O1`, `-O2` and `-O3`, runs them all, and requires of cppparse's programs what cl's
writes to stdout and to stderr and its exit code, to the letter. The optimiser's faults of rows G295 to G305 were
of a kind that only running programs shows: the code they left was well formed and wrong. The generators are in
`sandbox\random\`: `gen.py` from the review of release 6.1.58 (functions over integers of every width, pointers
and references, a struct, a union, bit-fields, a class iterator, loops with `break` and `continue`, `switch`, `try`
with `throw` and a destructor; each hashes all its variables) and seven of lane wrong-code-12, each written for the
faults it met: `rnd.py` (classes of one word), `rndi.py` (ints, references and pointers to them) and `rndp.py`
(ints alone),
`rnda.py` and `rndt.py` (moving pointers, overlapping members, addresses, handlers), `rndm.py` (guarded divisions,
unions, volatile objects, many loop shapes) and `rndg.py` (`goto`, `switch`, counters that wrap, handlers that
throw again). The programs keep to what C++98 defines but for a few forms, used on purpose, for which cl gives
one result at every level and cppparse promises the same; each generator names its own: a union's member read
after another was written, an object's bytes read and written through `unsigned char` (in `rnda.py` and `rndt.py`
also an int through `short` and `unsigned`, and a pointer moved from one member of a struct to the next), a
conversion to a signed type that cannot hold the value, a right shift of a negative value. The fixed set and 583 programs
beyond it were built with clang's `-fsanitize=undefined` (the clang Visual Studio brings) and run: after six
forms were mended in the generators all 671 are clean, and clang's programs print what cl's print
(`sandbox\random\known.txt` has the record). The sanitiser does not see the forms used on purpose.

There are two sets. The fixed set is the same in every run: seeds 1 to 60 of `gen.py` (ten functions each; also at
`-O2` with `--eh=sjlj`) and seeds 1 to 4 of each of the others (30 to 60 functions each). The new set is 120 seeds
of `gen.py` and two of each of the others, numbered from the commit the tree is built on: the first six hex digits
of `git rev-parse HEAD`; outside a git checkout, of the CRC32 of `crc32.txt`. While a release is being made HEAD
is the release before it, so every run and every gate of one release meets the same programs, also after a seed
that the run found was entered in `known.txt`, and the next release meets new ones. (Numbered from the tree's own
hash, entering a seed would change the number, the next run would meet other programs, and the gate would not
settle.) The log names every seed; `-Commit <hash>` runs a commit's new set again and
`-Seeds gen:17,rndi:11193046001` single programs (a failure's line ends with the `-Seeds` that repeats it). The
script names no exception model, so `harness.ps1 -Eh cl` tests cl's. Before a release's gate `random.ps1` is run
alone on the staged tree, and what it finds is classified and entered; a gate must end with no failure. The whole check is 286 or 287 programs with today's `known.txt` and takes about five minutes in four processes
(measured: 288 to 295 s, and half a minute more where a failure is reduced).

A program fails when cppparse's build at a level writes other output or ends with another exit code (`DIFF`, with
the functions whose lines differ), when cppparse refuses it or the guard ends the compile (`COMPILE`), when the
guard ends its program (`GUARD`), and when cl refuses the program or cl's own program fails (`GENERATOR`: a fault
of the generator). Where cppparse's four levels agree with one another and only cl `/Od` differs, cl `/O2` is
asked as a second oracle. When it sides with cl `/Od` the program fails. When it prints what cppparse prints at
all four levels, cl `/Od` stands alone, and the line says `ORACLE`. `ORACLE` means that the reference is wrong
there, not cppparse: five builds by two compilers print one output and cl `/Od` another. It is not a pass of
something unknown: the program is printed and counted on the check's line (and reduced with `-ReduceOracle`,
outside the gate), each such seed is looked at,
and when it is cl's fault it goes into `known.txt` with what cl does and is named in the release's report (when it
is a form of the generator that the two compilers do not promise alike, the generator is mended). Such a program
does not fail the check. The first runs of the check met four of one kind, and a fifth where cl is wrong at
every level and the line therefore says `DIFF`: in a catch handler cl 19.44.35230 does not truncate a value to
32 bits before it widens it again, `(u64)(u32)(a 64-bit value)`: at `/Od` where the result is shifted, at `/Od`,
`/O1` and `/O2` where it is multiplied (row G321 of `docs/next-targets.md`; `known.txt` has the five seeds). clang
and cppparse at every level agree with one another there, and cl's own program gives the right value when the
expression is taken apart. The first real failure of each generator is reduced
(`sandbox\scripts\reduce.ps1`: it removes lines and brace blocks from the function that differs while the
failure stays, and starts no candidate after 120 s; an aid, not a minimum) and printed; the files of every failure stay in
`sandbox\out\random`. `sandbox\random\known.txt` lists seeds that fail through an open row of
`docs/next-targets.md`, each with the kind of its failure, its levels and where wanted its functions, and seeds
where cl `/Od` stands alone:
they are part of the fixed set; a failure of the kind and at the levels the line names is printed as known and
fails nothing, any other failure of the seed fails, and a known seed that passes is named, so that the list
shrinks. A failure in the fixed set blocks a release: it passed in the release before. A failure in the new
set blocks until it is classified with the release before's compiler: if that fails too the fault is old, gets a
row, its seed goes into `known.txt`, and the row is the next lane's first item; if not, the release caused it.
With the compiler of release 6.1.55 the check fails on every program of `rndi.py` at `-O1` to `-O3`, two of them
ended by the guard: row G295, which every release from 6.0 to 6.1.55 carried through the gate.

```
powershell -ExecutionPolicy Bypass -File cpp\sandbox\scripts\random.ps1 [-Set fixed|new|all] [-Seeds <generator>:<seed>[:<model>[:<levels>]],...] [-Commit <hash>] [-Exe <compiler>] [-Workers 4] [-NoReduce] [-ReduceOracle] [-Keep]
powershell -ExecutionPolicy Bypass -File cpp\sandbox\scripts\reduce.ps1 -Source prog.cpp [-Function 3] [-Opt -O2] [-Eh sjlj] [-Kind diff|compile] [-Seconds 120]
```

**Output is compared to the letter** (release 6.1.60). PowerShell's `-eq` on two strings ignores case, and so does
`Compare-Object`. The suite and the checks compared a program's output with cl's that way, so a program that
printed `a` where cl prints `A` passed. Every such comparison is now `-ceq`, `-cne` or `Compare-Object
-CaseSensitive`, and `-cnotcontains` where a list of decorated names is looked up in cl's (the lists made with
`Sort-Object -Unique -CaseSensitive`, which else takes two names that differ in case for one): in
`build-cppparse.ps1` (the programs against cl, the listings and name lists against cl's), in `eh.ps1`, `ehx.ps1`,
`cprog.ps1`, `matrix.ps1`, `replace.ps1` and `target.ps1`. Nothing differed, in the default model and in cl's.
Patterns (`-match`) still ignore case, and so do the membership tests of file names.

**The benchmark check** (release 6.1.62). The harness's check `bench` (`sandbox\scripts\bench.ps1`, after
`suite-self`; in the default run, not with `-Eh` and not with `-Quick`) says whether a release made the code
cppparse writes slower or larger, or the compiler itself slower. It compares a build with the figures in
`sandbox\bench\baseline.txt`. It makes no program faster: it is the measure the phases after phase 0 are held to.

- *Kernel times.* `examples\bench\` holds the twelve programs of the review of release 6.1.58: 179 small kernels,
  each an `int f(int n)` that returns a checksum. `bench.h` calls a kernel through a volatile pointer and takes the
  least of nine samples of 20 ms. Fifteen kernels out of ten of the programs are the gate set (the table below).
  Each stands for a loss a later phase means to mend, or for something that is good today and must stay so. cl
  `/O2` builds a program once; its kernel runs twelve times. cppparse builds the program at `-O2 --eh=table`, and
  its kernel is timed at sixteen places: the kernel function's body is moved by 0, 4, 8 and 12 bytes
  (`scripts\nops.py` puts nops behind the prologue in the listing, and cppparse's own assembler makes the object),
  and each of the four objects is linked behind a pad of 0, 16, 32 and 48 bytes of code. One run at each place.
  A kernel's figure is r, the least time of cppparse's code over the least time of cl's. Every run's checksum
  must be cl's.
- *Code bytes* of the ten kernel objects cppparse writes (their code sections). These are exact.
- *The compiler as a program.* `sandbox\cppparse.exe`, built by cl `/O2`, and `out\selfhost\cppparse-self.exe`,
  built by itself at `-O2`, compile `sandbox\bench\unit.i` at `-O2` with `--listing=none`, three times in turn. The
  unit is frozen: what `cppparse -E` prints for `middle\Optimizer.cpp` of release 6.1.58 (343 KB; the extension
  `.i` keeps it out of a folder scan). q is the self-built compiler's least time over the cl-built one's; the two
  objects must be the same bytes. Beside it stands the ratio of the two exes' `.text` sections.

| Kernel | r | Stands for | Kernel | r | Stands for |
|---|---|---|---|---|---|
| int.sum_index | 8.81 | array loops (items 1.7, 1.9, vectors) | br.switch_dense | 0.68 | ahead of cl today |
| int.crc32 | 1.52 | plain integer code | virt.mixed | 1.01 | at par today |
| int.divmod | 9.12 | division by constants (1.10) | str.copy_buf | 26.8 | the library's `copy` (1.1) |
| fp.horner | 7.59 | xmm copies (1.2) | str.sort | 1.91 | inlining, iterators |
| fp.matmul_ijk | 2.17 | floating-point loops (1.3) | cont.map_insert | 2.86 | a container; `-O3`'s loss (1.6) |
| call.small_class | 12.4 | class objects in registers (phase 3) | eh.dtor_in_loop | 1.94 | exception regions (phase 2) |
| call.fib | 1.58 | calls, prologues | mix.dm_mul | 1.71 | the matrix product of row G313 |
| struct.copy16 | 6.80 | block copies (1.5) | | | |

r is cppparse `-O2` over cl `/O2` in release 6.1.62, the baseline's figure; the geometric mean of the fifteen is
3.39, the median 2.17. The items are those of the review's scheme.

Two things move a kernel's time while its code stays the same, and the check is built round both.

*The place.* Where a tight loop lies changes its time by itself. The review found 0.55 to 1.5 between two builds
of one kernel; measured for the design of this check, a kernel timed at 64 places differs by 1.09 to 1.55 between
its slowest and its fastest place. A check that compared one build with a baseline would fail by chance at any
margin below a half. The least of sixteen places takes the place out (to 1 % for thirteen kernels of the design's
set, 3 % for `virt.mixed`). The shift moves the kernel's own function. Where a kernel's time is in a function
with a section of its own (the library's templates: the `copy` of `str.copy_buf`, `str.sort`,
`cont.map_insert`), that function lies where the pads and the 16 bytes a shifted object may grow put it: four
places, not sixteen. The script checks what it relies on: the assembler makes the compiler's code again from
the unchanged listing, byte for byte; an object with nops has other code, of the same size or 16 bytes more;
the pads move the kernel by 16, 32 and 48 bytes (read from the link maps).

*The processor's speed.* It does not run at one speed: while another core works it steps down by 3, 6 or 9 %,
for one run or for a minute. On the quiet machine a quarter to a third of the single runs of a kernel program
are a step or more below the full speed (measured: 66 of 240 runs), and after a heavy job the steps come in
stretches: the first baseline, written straight after a self-host, had cl's programs 9 % slow for a minute and
single kernels 6 % off. The least time is the full speed only when some run of cl's program and some run of
cppparse's code had it. So the timing goes in four rounds over the set, one shift a round, and a kernel's runs
are spread over all of it. A visit to a kernel is cl's program three times, then the four pads. cl's program is
the same bytes in every run, so its time tells what the machine did: a visit in which it stayed more than 2.5 %
above its best is made again, at most twice. Every timed program runs alone on one logical processor at high
priority, the last physical core, which the script finds from the machine; a program that could not be put
there is a failure.

The design named `struct.swap` for block copies; the set has `struct.copy16`. cppparse's code swaps through a
temporary on the stack, and whether a store there meets a load of the array depends on where the system puts
the stack of that process: its r was 7.0 or 7.5 from one run of the check to the next, on unchanged code.

Measured for this release, on unchanged code. With the first procedure (kernel by kernel, no visit made again)
three runs in turn had single kernels up to 6 % from a baseline written straight after a self-host, and
`struct.swap` 6 % from itself. With the procedure above three runs in turn had fourteen kernels between 0.992 and
1.007 of their baseline (`struct.swap`, then still in the set, 1.04 to 1.08), and with the set as it is three runs
had every kernel between 0.982 and 1.013 and D between 0.999 and 1.001; q lay between 0.991 and 1.006 in six runs.
Against that stand the margins: 2 % for the set, 12 % for a kernel, 4 % for q. The baseline was written on the
quiet machine; in a gate the check follows ten minutes of the suite on every processor.

The rule. With d(k) = r(k) now / r(k) in the baseline, and D the geometric mean of d over the fifteen:

- A loss fails the check: D above 1.02; one d(k) above 1.12; the code bytes of the ten objects together more
  than 2 % up, or of one object more than 10 %; q more than 4 % up; the `.text` ratio more than 3 % up.
- A gain beyond the same margins fails it too, with "the baseline is stale": a loss could otherwise hide behind an
  earlier gain. `bench.ps1 -Write` then writes the figures that moved, and the baseline goes into the commit that
  brings the gain. So `bench.ps1` is run alone before a release's gate; inside the harness the check only compares.
- A second look comes before either. A kernel outside its margin is timed again at 64 places (its body moved by 0
  to 15 bytes, behind each pad) against 32 runs of cl's program, and counts only when it is still outside the
  baseline's figure for 64 places. The set is timed a second time, and each kernel's least of both counts. q
  gets five more rounds. Code bytes get none.
- Else the check passes and the baseline stays. Small steps add up against one baseline until they cross a margin.
- A differing checksum, a build or a run that fails, a kernel the baseline does not know: a failure, each with its
  line.

A loss of 20 % on one kernel fails, and one of 3 % on all. A loss of 10 % on one kernel alone passes;
`bench.ps1 -All` is the finer measure.

The baseline is written by `bench.ps1 -Write` only. It has a line for each kernel (r at the sixteen places and at
all 64, the two least times, the checksum), for each object (its code bytes), one for q and one for the `.text`
ratio; each line ends with the release that wrote it. `-Write` rewrites only what moved beyond a gain margin: a
kernel that gained (when the set gained, every kernel with d below 0.98 at the sixteen places and at the 64), the
objects that became smaller, q, the `.text` ratio. Every other line keeps its figure, so that a rewrite for one
gain does not accept a small loss elsewhere. `-Write` refuses while there is a loss beyond the rule, and when the
build would still be outside the baseline with the new lines in it; it then writes nothing. A kernel whose
checksum is not the baseline's, and a kernel or an object the baseline has and the set has not, fail the check:
the baseline is then another program's. A loss is accepted only on the user's word: the
line then names the row of `docs\next-targets.md` that records the decision (`-Accept <kernel>,..|set|bytes|q|text
-Row G<n>`). `-Write -Anew` writes every line: the first baseline, another machine, another cl.

The machine. The baseline names the processor it was written on and cl's version. On another processor the check
is `SKIPPED` (`skipped: baseline of ...`, exit code 77, as a check that needs GRIDE where there is none), which is
not a pass; `harness.ps1 -RequireBench` and `gate.ps1 -RequireBench` make a skip a failure, the gate on the
machine the baseline was written on (`-RequireGride` makes every skip a failure, this one too). A baseline
written with another cl is a failure: cl is pinned. While it times, the script holds a mutex of the machine
(`Global\cppparse-bench`, `guard.ps1`); `harness.ps1` waits for it before each check and `random.ps1` before its
run, so that no check of another shell starts beside a timing. It first waits, ten minutes at most, until no
cppparse, cl or link runs and less than one processor is busy; a machine that stays busy makes the check `skipped:
machine busy`. The variables `CPPPARSE_VERIFY`, `CPPPARSE_LIST`, `CPPPARSE_G`, `CPPPARSE_EH` and `CPPPARSE_RT` are
taken out of its environment: it times one build, the same in every run. The log says what the machine did:
how many visits were made again, and cl's times against those in the baseline.

`bench.ps1 -All` times every kernel of the twelve programs, twice behind each of the four pads, against eight
runs of cl's program, and prints the ratio's geometric mean and median for each group and for all
(`out\bench\all.csv` has the kernels). It has no baseline and no verdict; it is the measure for the report at the
end of a phase. The kernels' bodies are not moved there, so a single kernel's figure has its place in it.
In release 6.1.62 (the least of eight runs of each, 10 minutes):

| Group | Kernels | Geometric mean | Median | Least | Most |
|---|---|---|---|---|---|
| int | 19 | 2.12 | 1.51 | 0.78 | 9.06 |
| fp | 14 | 2.40 | 1.95 | 1.51 | 7.62 |
| call | 15 | 2.53 | 2.88 | 1.00 | 12.4 |
| virt | 7 | 1.29 | 1.06 | 1.02 | 4.26 |
| struct | 12 | 3.30 | 2.34 | 1.32 | 13.9 |
| br | 9 | 2.19 | 1.40 | 0.62 | 28.8 |
| str | 31 | 5.20 | 2.50 | 0.24 | 187 |
| cont | 35 | 2.17 | 1.50 | 0.37 | 33.1 |
| mem | 7 | 1.31 | 1.02 | 1.00 | 4.69 |
| eh | 9 | 1.73 | 1.85 | 0.36 | 4.29 |
| mix | 15 | 3.46 | 2.51 | 1.41 | 12.7 |
| io | 6 | 0.50 | 0.64 | 0.17 | 1.05 |
| all | 179 | 2.49 | 1.90 | 0.17 | 187 |

`bench.ps1 -SelfTest` runs the check, then the rule on changed copies of the baseline (a kernel 20 % above and
one 20 % below, the set 3 % above, 1 % and 3 % below, an object's bytes, all bytes, q both ways, the `.text`
ratio, a checksum, a kernel the set has not, another processor) and requires each to be found, and that a
process the script starts sees none of the variables above. It does not cover `-Write` itself, the skips' exit
code and `-RequireBench`. `-Exe` names another compiler, also one of before release 6.1.61, `-Self` its
self-built build, `-Level 3` times the kernels at `-O3`, `-Only` some kernels of the set; these give no verdict.
Tried before the release: the build against its own baseline passes; lane wrong-code-12's compiler of before
release 6.1.58 (row G313 slowed the matrix product by a decision) against it shows `mix.dm_mul` at 0.664 of the
baseline at sixteen places and 0.665 at 64, a gain, the set at 0.974, a gain, and the other fourteen kernels
between 0.991 and 1.008; the self-test's fifteen cases are found.

The check takes about four minutes: 9 s to build the ten programs with both compilers, three minutes for the
kernels, 46 s for the compiler as a program. A second look at one kernel takes 40 to 80 s, one at the set three
minutes. `-Write -Anew` takes 18 minutes, the self-test 10. A commit that changes the optimiser, the back end or the library quotes the check's last line,
`bench: passed (...)`, in its message.

```
powershell -ExecutionPolicy Bypass -File cpp\sandbox\scripts\bench.ps1 [-Write [-Anew] [-Accept <kernel>,..|set|bytes|q|text -Row G<n>]] [-All] [-SelfTest] [-Level 2] [-Only <kernel>,..] [-Exe <compiler>] [-Self <compiler>] [-NoUnit] [-RequireBench] [-Keep]
```

**GRIDE's link** (row P1, `docs/design-selfhost.md`; stage 0a, 2026-11-20). Microsoft's link is the default of
every script. `selfhost.ps1 -Linker gride` links both generations with GRIDE's link and `/timestamp:0`, into
folders that carry the linker's name (`out\selfobj-gride`, `out\selfhost-gride`, `out\selfobj2-gride`,
`out\selfhost2-gride`), so the default's stay as they are. Generation two's objects and listings must equal
generation one's as before, and under GRIDE's link the two exes must be byte-identical as well: an image of
GRIDE's link is a function of its input once the time stamp is given, where Microsoft's link stamps the time into
it. `-Linker gride -Relink` compiles nothing: it takes both generations' objects as the default run of the same
`-Lvl` left them, links each set with GRIDE's link and compares the exes, a matter of seconds, and that is what
the harness runs (`selfhost-gride-O0`, `selfhost-gride-O2`); `suite-self-gride` then runs every test group under
the GRIDE-linked compiler, which is where a linker's fault in the compiler's own binary would show. The scripts
find GRIDE (`toolset.ps1`) through the environment variable `GRIDE_ROOT` (the folder that holds `link.exe` and
`lib\x86_64-windows`, or the checkout of GRIDE3 above it; when it is set nothing else is looked at), else in the
development tree `My Documents\GRIDE3`, else where GRIDE's Setup installed it (`InstallDir` in the registry). A
check that uses GRIDE logs the folder, the SHA-256 of `link.exe` and of the runtime's libraries, and GRIDE3's
commit. Where GRIDE is not found such a check is `SKIPPED`: named in the summary, not a pass, and the harness then
says "every check that ran passed"; `harness.ps1 -RequireGride` makes a skip a failure, which is the gate on a
machine that has GRIDE. What differs under GRIDE's link is printed and counted, not hidden (`not under GRIDE's
link: ...` in a check's log, the count on its line and in the summary). Until 2026-11-24 that was a replaceable
definition; GRIDE's link resolves it as Microsoft's since request G7 (GIT Test\GRIDE 4d4b834), and with a GRIDE of
before then the following still applies. libcpp's eight allocation functions are weak externals of the alias kind, whose default Microsoft's
link takes before it searches a library; GRIDE's link searches the libraries first, so a program linked by it gets
the C runtime's `operator new` wherever it does not define its own, and a failed allocation is then not a
`bad_alloc` cppparse's handlers catch. `replace.ps1` measures it case by case under both linkers
(`examples/sample-replace/`: a default, its caller and a second definition in every order; a program that
allocates and `sample-lib`'s newhandler, replacenew, replacepart and replacearray, with the map of each); under
Microsoft's link every case must hold, and `replace.ps1 -Strict` requires them of GRIDE's link too, which is the
exit test of the request to GRIDE (G7 of the design). The other search kind, "no library", is not a way out:
Microsoft's link honours it only while no other object names the function.

Since stage 0b (2026-11-24) every program the scripts link goes through `Link-Program` of `toolset.ps1` (or
`Build-Program`, which is `cl /c` and then `Link-Program`, where a script had `cl ... /Fe`), and every script takes
`-Linker ms|gride`, default Microsoft's link or the environment variable `CPPPARSE_LINKER`: `build-cppparse.ps1`
(the compiler's own build and every test program and reference), `eh.ps1` with `ehx.ps1`, `mix.ps1`,
`matrix.ps1`, `lib.ps1`, `life.ps1`, `cprog.ps1`, `failnew.ps1`, `maps.ps1`, `mapcompare.ps1`, `replace.ps1` and `target.ps1`
(their references; their cases name both linkers and GRIDE's runtime) and `build.ps1`. Under `-Linker gride` a script prints the GRIDE it uses,
or "skipped: GRIDE not found" with exit code 77, and the links that stay on Microsoft's link print "not under
GRIDE's link: ..." and are counted on the script's last line: ehx.ps1's mixed-family link, which must fail with
LNK2038 and which GRIDE's link does not refuse (request G5), ehx.ps1's `/DEBUG /INCREMENTAL` flavour, `maps.ps1`
and `mapcompare.ps1`, which read link.exe's map format. Tests 20 and 21 link with both linkers by name, as before.
`build-cppparse.ps1 -Linker gride` gives the results Microsoft's link gives, with no known difference.

The scripts in `sandbox\scripts\` run the version 6 pipeline outside the
test suite: `lib.ps1` and `life.ps1` (the library and lifetime samples
with their native drivers), `selfhost.ps1` (compiles cppparse's own
sources with cppparse and links `cppparse-self.exe`), `mix.ps1` (builds a
layout-compatible reference with cl against cppparse's headers and swaps
cppparse's objects in one unit at a time), `cprog.ps1` (builds the multi-file
C sample `examples/sample-c/` with cl as C and as C++ and with each generation
of cppparse, and compares the programs' output), `mapcompare.ps1` (builds the matrix sample with `cl /O2`
and with `--compile6 -O2 --obj`, links both with `/MAP`, checks cppparse's object maps against the linker's map
of the same objects (addresses, 16-byte alignment, `f` / `f i` flags) and every function's map size against
the code bytes `dumpbin /disasm` finds in the object, and lists the functions both compilers emit side by side
with their exact code sizes (cl's counted from its objects the same way, since `link /MAP` has no size column;
cl's functions are the ones `dumpbin /symbols` finds defined in its objects, so an inline method `link /OPT:REF`
dropped, such as `Matrix::rows()`, is listed as removed by link instead of missing), then a per-class summary
(every member function of `mx::Matrix` and `lin::System` either compiler emits, both sizes, the ratio, whether
each linker kept it, class totals); `-Lvl` picks cppparse's optimisation level, exit code 1 on any disagreement
of the object-map checks), `eh.ps1` (exceptions and
unwind tables, `examples/sample-eh/` with its driver and an ml64 entry function, at `-O0`..`-O3`; see
[Unwind tables](#unwind-tables)). The first four: the Visual Studio 2010 solution in
`examples/sample/` with checks on the report, symbols and map, the `cpp` folder
itself as a folder input (cppparse parses and health-checks its own
sources), `Vector.hpp` + `VectorTest.cpp` as plain files, and the broken
folder `examples/sample-bad/`, which must produce every health code. Any C++98 compiler works for the sources themselves, e.g.
`g++ -std=c++98 -pedantic -Wall -Icppparse/driver -Icppparse/common -Icppparse/frontend -Icppparse/middle -Icppparse/backend -Icppparse/eh -Icppparse/cv -Icppparse/analyzer -Icppparse/analyzer/report -o cppparse cppparse/{driver,common,frontend,middle,backend,eh,cv,analyzer,analyzer/report}/*.cpp` (on a host without Windows the worker pool runs the jobs one after another).

## How it works

`Lexer` turns a file into tokens, keeping each preprocessor line as one
token. `Parser` walks the tokens once: it records every directive and keeps
the stack of active `#if` conditions, skips `#if 0` regions, recognises
include guards, and parses namespaces, classes (templates, specializations,
multiple and virtual inheritance, nested classes), functions (declarations,
definitions, constructor initializer lists, function-try-blocks), variables,
typedefs, enums, friends and usings. Function bodies are skipped by brace
matching while counting `try`/`catch`/`throw` and recording local variable
declarations. `CodeBase` loads the project, follows includes and links
out-of-line definitions to their declarations, base names to classes, and
static member definitions to fields. `Diagram`, `Report`, `Html` and `Pdf`
write the outputs.

It is a declaration-level parser, not a compiler: it does not expand macros
or evaluate `#if` conditions (it reports them instead), and constructs it
cannot classify are listed as diagnostics and skipped.

## Limits

* Macros that hide syntax (`BEGIN_MESSAGE_MAP(...)`, `DECLARE_...()`) are
  recognised heuristically as macro invocations and listed as diagnostics.
* `struct X y;` versus `class MACRO Name;` is decided by a heuristic
  (an all-caps first word is treated as an attribute macro).
* Local variable detection is syntactic; `a * b;` at statement start is
  taken as a declaration of `b`, as a compiler would.
* Property sheets (`.props`) referenced by a `.vcxproj` are not evaluated.

## Version 3: AST, type checking, IR, optimisation and lowering

Every function body (templates excepted) goes through a small compiler
back half, all in C++98:

```
tokens -> AST (BodyParser) -> type check (TypeCheck) -> IR (Ir) -> passes (Optimizer) -> VM64 assembly (Lower)
```

Outputs: `<name>-ast.txt` (annotated syntax tree per function),
`<name>-ir.txt` (class layouts with field offsets and vtables, then the IR
before and after optimisation), `<name>-opt.log` (what each pass changed
per function, with instruction counts) and `<name>-asm.txt` (the lowered
assembly). Select the level with `-O0` (default), `-O1`, `-O2` or `-O3`;
`--no-compile` skips version 3 entirely.

**Type checker** findings (T codes, in the health report): T100
undeclared identifier, T101 no such member, T102 no viable overload by
argument types, T103 ambiguous call, T104 bad conversion, T105 invalid
operands, T106 non-const method on const object, T107 assignment to const,
T108 return type mismatch, T109 condition not convertible to bool, T110
member access on non-class, T111 bad subscript, T112 bad dereference, T114
unknown type, T115 signed/unsigned comparison, T116 narrowing, T117 `.`
on pointer or `->` on object, T118 unused expression result, T119 private
member access, T121 lvalue required, T122 break outside loop, T123 to
T125 switch problems, T146 call to an undeclared (library) function, T190
and T191 constructs outside the subset. For bodies the checker handles,
the typed checks replace the count-based E142 to I146 of version 2.

**IR**: temporaries assigned once, locals as memory slots with
`loadlocal`/`storelocal`, `addrfield` with real offsets from the class
layout, `vcall` through vtable slots, `br`/`condbr`/`ret`, `trybegin`,
`throw`, `catchparam`. Objects are handled by address; `__copy`, `__new`
and `__delete` are runtime calls.

**Passes**: `-O1` constant propagation and folding, store-to-load
forwarding, copy propagation, algebraic simplification and strength
reduction (`x * 8` to `x << 3`), local common-subexpression elimination,
dead code and dead store elimination, branch folding, unreachable block
removal, block merging. `-O2` adds loop-invariant code motion (dominators,
natural loops, preheaders) and inlining of small functions. `-O3` inlines
larger functions and fully unrolls loops with a constant trip count of at
most 8. The folder `examples/sample-opt/` shows each transformation; the test
checks, for example, that `constants()` folds to `ret #14` at `-O1`,
`square` is inlined at `-O2` and `unroll()` becomes `ret #6` at `-O3`.

From `-O3` on, loop-invariant code motion takes C++'s type rule (3.10/15) at
its word: a store of a `float` or `double` changes no `int` or pointer
member, so `m.cols()` and a vector's data pointer are read once before a loop
that stores doubles (a matrix product takes about three quarters of the time). It does
so only for members of a class with a constructor, destructor or copy of its
own that is in no union, and not in a function with a cast of another
object's address or reference straight to one of `float` or `double`. A program
that writes a `float` into an `int` member through a pointer cast elsewhere,
or through `void*`, which C++ gives no meaning, can get another result than
from cl at `-O3`: the loop may see the member's old value. Up to `-O2` a store
may change any object, as with cl. Every release from 6.0 to 6.1.57 took the
rule at `-O2` as well, and before 6.1.57 without these limits (rows G302 and
G313): such a program built at `-O2` by one of them can differ from cl's. A
matrix product at `-O2` takes 1.4 times as long now.

**Wrong code in earlier releases**: every release from 6.0 to 6.1.56 can
build wrong code from `-O1` up. Release 6.1.56 fixed seven faults of the
optimiser (rows G295 to G300 and G307 of `docs/next-targets.md`): a variable
that lives through a loop, or a value read through a pointer or a reference,
could keep an older or take a newer value. Release 6.1.57 fixes five more
(rows G301 to G304 and G310): from `-O1` reads of volatile objects and the
negated `long long` constant -2147483648, from `-O2` divisions, reads through
a pointer that is not always set and union members in loops, at `-O3` loops
that were unrolled though they are no plain counted loops; and a crash of the
compiler, not wrong code, on a constant `INT_MIN / -1` or `INT_MIN % -1` from
`-O1` (row G305). `-O0` is not affected by any of these; objects built with
optimisation by those releases should be built again. A cppparse that
release 6.1.55 built from its own sources at `-O3` never ends on a file that
defines a class with a virtual function; one built by cl, or by itself at
`-O0` or `-O2`, is right.

Still open, and at `-O0` too: `volatile` of a member function is lost (row
G309): in `int f() volatile` the members count as not volatile, so that an
overload for `int&` is chosen where one for `volatile int&` is right, and
from `-O2` a loop in it that waits for such a member never ends.

**Lowering** targets a virtual 64-bit machine with eight integer and
eight floating registers: linear-scan register allocation with spilling,
frame layout for locals and spill slots, arguments in R0-R3/F0-F3 then on
the stack, virtual calls through the vptr, `TRY`/`ENDTRY` pseudo
instructions for exception regions.

Subset limits: function-try-blocks, brace initialisers, goto and local
classes are reported and skipped; standard-library types are opaque and
never produce findings; calls through unknown functions are emitted as
opaque calls (the `<cmath>` functions that take and return `double`, such
as `fabs`, `sqrt` and `pow`, are called with `double` arguments and
results). A function that uses a standard-library class by value
(`std::vector<double>`, `std::string`, a stream), or a class whose layout
contains one, is not compiled: its size and field offsets would be
guesses. It is reported as T190 and counted as skipped; `--compile6`
compiles such code with cppparse's own headers.

## Version 4: SSA, template instantiation, x86-64

**SSA** (`Ssa.cpp`): after the version 3 passes every scalar local that
never has its address taken is promoted to SSA temporaries with phi
instructions placed by iterated dominance frontiers; global value
numbering runs over the dominator tree, trivial phis are folded, and the
phis are removed again with parallel copies on split critical edges
before lowering. `-ir.txt` shows the SSA form of every function.

**Template instantiation** (`Instantiate.cpp`): `FixedStack<double, 32>`
or `Buffer<int, 4>` used in a declaration becomes a real class with the
parameters substituted in fields, signatures, bases, typedefs and every
method body (in-class or out-of-line); `maxOf(7, 2)` deduces `T` from the
argument types and instantiates the function template. Instantiated
bodies are parsed, type checked and compiled in extra rounds; integral
arguments such as `R - 1` are folded; dependent uses inside other
templates are left alone; a user-written explicit specialisation wins.
Member templates and partial specialisations are not instantiated.

**x86-64** (`X86.cpp`): `<name>.asm` holds MASM for the Windows x64 ABI:
callee-saved registers allocated by linear scan, frame with shadow space,
arguments in RCX/RDX/R8/R9 and XMM0-XMM3, SSE2 floating point, vtables in
`.data`, strings and float constants in `.const`, the global `operator
new`/`operator delete` (by MSVC's names, since version 6) and `memcpy`
for the runtime helpers, `cppparse_throw` for `throw` (exceptions are not
implemented on this target). `--assemble` runs `ml64 /c` to produce
`<name>.obj`. Symbols use cppparse's own mangling (`square(int x)` is
`square_int_x`); `extern "C"` functions keep their name.

Test 6 assembles the `sample-opt` output with `ml64`, links it with the
MSVC-compiled `examples/sample-opt-driver/driver.cpp` and runs it at `-O0`, `-O2`
and `-O3`: all 19 result checks pass, templates included.

## Version 5: parallel pipeline, many input files

**Worker pool** (`Parallel.cpp`): C++98 has no threads, so the pool uses
`CreateThread` on Windows (a sequential fallback elsewhere). A job is a
`ParallelJob` with `run(index)`; `runParallel(job, count, threads)` hands
the indices to the threads through an interlocked counter.

**Parallel loading** (`CodeBase::loadFiles`): every input list (project,
solution, folder, or the files on the command line) is read, lexed and
parsed on the pool, one file per job, writing only into its own
`SourceFile`. Files are registered in list order, then the `#include`s
they discovered form the next round, until nothing new appears. On the
49 files of cppparse itself parsing takes 32 ms on 12 threads instead
of 125 ms.

**Parallel compiling** (`Compiler.cpp`): the per-function phases run on
the pool: body parse + type check + IR build (and the template
instantiation rounds), the local optimisation passes, the SSA passes, and
VM64 plus x86-64 lowering. Inlining and unrolling read the IR of other
functions, so that phase runs on one thread. The shared structures (type
table, template instantiator, class layouts, the x86 constant pools) are
guarded by one recursive lock; results are merged in function order and
x86 constant labels are derived from their contents (`fconst_<bits>`,
`str_<hash>`), so every output file is byte-identical whatever `-j` is.
The optimisation log ends with the time of each phase.

The compile phases allocate heavily and all threads share the C runtime
heap: on a 12-processor machine they are fastest at 2 to 4 threads and
get slower beyond, which is why the default compile thread count stops
at 4 (`-j` overrides it). Arena allocation for the IR and the generated
text is on the version 6 list.

**Many files**: `src\*.cpp` and `include\*.hpp` are expanded by cppparse
(no shell globbing is needed on Windows), and `@list.txt` reads paths,
patterns and options from a file, one per line, so a command line is
never too long. All plain files are parsed together as one project.

**COFF object writer** (`Coff.cpp`, `--obj`): `<name>.obj` is written by
cppparse itself, so ml64 is no longer needed to get an object file. The
writer is a small assembler for exactly the MASM subset that `X86.cpp`
emits: it parses the text, encodes every PROC on the worker pool (REX,
ModRM, SIB, RIP-relative operands, the SSE2 scalar instructions, and
jump relaxation to the 2-byte form where the target is near), then lays
out `.text`, `.data` and `.rdata`, the relocations (`REL32` for calls,
`lea` and RIP-relative loads, `ADDR64` for vtable entries), the symbol
table (functions, globals, vtables, string and float constants, externs)
and the string table. Lines it cannot encode are reported with their
line number and the file is not written. Test 8 links the object with
the MSVC-compiled driver at `-O0` and `-O3`, runs it (all 19 checks
pass) and compares `dumpbin /disasm` of cppparse's object with ml64's:
the instruction streams are identical.

**Exceptions** (`runtime/cppparse_rt.cpp`, generated by `X86.cpp`):
`throw`, `try`/`catch` by value or reference, `catch (...)`, rethrow with
`throw;`, matching through base classes, and throwing through functions
without handlers all work on the x86-64 target. The mechanism is
setjmp/longjmp: every try region owns a 272-byte frame in the function's
stack frame; entering the region registers it with the runtime and calls
`_setjmp(frame, NULL)`; leaving it (normally, or by `return`, `break` or
`continue`, for which the IR builder emits the pops) unregisters it.
`throw x` copies the object into runtime memory together with a type
descriptor (`"BadIndex;Failure"` lists the class and all its bases, or
the scalar type name) and longjmps to the innermost frame, whose dispatch
stub asks the runtime to match each catch clause in order and otherwise
rethrows to the outer frame. A handler fetches the object address with
`cppparse_catch_begin` and frees it with `cppparse_catch_end`. The try
body always starts a new block, so no value defined inside the region
dominates the handlers: after a longjmp the callee-saved registers hold
the values they had when the region was entered, and locals stay in
memory (functions with try regions are not put into SSA form). Limits:
no destructors run during unwinding, thrown objects are copied bytewise
(no copy constructor), and function-
try-blocks are still skipped. The runtime is linked with the driver in
tests 6 and 8, which check all of the above and that no frame or handler
is left registered.

**MSVC-compatible names** (`Mangle.cpp`, `--msvc-mangling`): the x86-64
output (and so the `.obj`) uses the decorated names cl.exe gives the
same declarations: `?square@@YAHH@Z`, `?sum@Point@@QEBAHXZ`,
`??0Point@@QEAA@HH@Z`, `?add@?$Buffer@H$03@@QEAAXAEBH@Z`,
`??$maxOf@H@@YAHAEBH0@Z`, `?g_shapeVersion@@3HA`, `??_7Circle@geom@@6B@`.
Covered: namespaces and nested classes, access and static/virtual kinds,
const methods, constructors, destructors and operators, the fundamental
types, pointers and references with cv-qualifiers, class/struct/union
and enum types, template instances with type and integer arguments, and
the name and parameter-type back-references. `extern "C"` functions and
`main` keep their names. Test 9 compiles the sample with cl, checks that
every function symbol cl defines is spelled identically in cppparse's
object, then links `examples/sample-opt-driver/driver-native.cpp`, which declares
the functions as plain C++, against cppparse's object and runs it.

## Source layout

`cppparse/` holds only the compiler's own sources. The version 6 sources are grouped by the stage of the
compiler they belong to; every folder is an include directory of the build (`build-cppparse.ps1`,
`cppparse.vcxproj`), so `#include "X.hpp"` works across them.

- `driver/`: `main` (command line and the modes).
- `common/`: `PathUtil` (strings, paths, files), `Parallel` (the worker pool), `Target` (the target
  description, see below), `Literal` (the values of character and string literals as cl gives them, shared by
  the preprocessor, sema, IrGen and the back end).
- `frontend/`: `Pp` (preprocessor), `CxxAst`/`CxxParser` (syntax tree and parser), `Sema`/`SemaExpr`
  (semantic analysis).
- `middle/`: `IrGen` (IR from the analysed tree), `Ir` (the intermediate representation), `Optimizer`, `Ssa`,
  `CvFromSema` (the symbols and types described for CodeView: cl's name of a function, and with `-g` the module's
  types and variables).
- `backend/`: `BackEnd` (the shared driver of the phases below), `Lower` (VM64), `X86` (x86-64 assembly),
  `Coff` (the object writer), `Mangle`/`MangleSema` (MSVC name decoration, part of the target's ABI).
- `eh/`: exception handling, as classes the code generator and the object writer call: `EhModel` (the models of
  `--eh=`), `EhRegions` (the stack of try and cleanup regions at each block, the exception edges), `EhEmitter`
  (the interface the models write assembly through; `X86`'s function emitter implements it), `EhSjlj` (the setjmp
  model's frames), `EhTable` (`EhRanges`, the table model's code ranges, and `EhPads`, the dispatch stubs and a
  handler's begin and end), `EhThrow` (a throw's call of the runtime), `EhUnwindInfo` (the UNWIND_INFO bytes of a
  prologue and `EhRangeTable`, the table model's range table), `EhClThrowInfo` (cl's model: the ThrowInfo and
  CatchableTypes of a thrown type), `EhClFunclets` (cl's model for one function: funclets, states, block order)
  and `EhClFuncInfo` (the FuncInfo tables as bytes, with `EhClCheck`, the check of what cl's runtime takes for
  granted). The regions themselves and what a landing pad
  destroys are the language's semantics and stay in `IrGen`.
- `cv/`: CodeView debug information, as classes the object writer calls: `CvRecord` (`CvBytes`, bytes with their
  relocations: little-endian fields, names, padding, a symbol record), `CvSymbols` (the symbol records:
  `S_OBJNAME`, `S_COMPILE3`, a procedure's `S_GPROC32` or `S_LPROC32` with its `S_END`), `CvLines` (a function's
  `DEBUG_S_LINES` table), `CvFiles` (the module's file table: an entry per source file, with `-g` for every file
  the unit read and with its SHA-256; and the string table), `CvSha256` (the hash of FIPS 180-4, with which the driver takes each source's checksum
  from the bytes the preprocessor read: `PpFileObserver` in `frontend/Pp`) and `CvSection`
  (one `.debug$S`: the signature and its subsections), and `CvNames` (the names the records show, in cl's
  spelling: a type inside a name, a template-id, a scope; cl's cut of a long name). For `-g`: `CvModule` (what
  the module's types and variables are made from, free of the front end's classes: `CvType`, `CvClass`,
  `CvVariable`, `CvTypedef`, `CvSource` (a source file with its checksum), and for `-g2` `CvMethod`, a member
  function as its class lists it; its text is
  `<name>-cv6.txt`), `CvTypes` (the records of `.debug$T`: each once,
  indices in the order of first use, a class by its forward reference inside records), `CvSymbols`' data records
  (`S_GDATA32`, `S_LDATA32`, `S_CONSTANT`, `S_UDT`) and procedure records (`S_FRAMEPROC`, `S_REGREL32`,
  `S_BLOCK32`, `S_LOCAL` and its places), `CvScopes` (a procedure's block scopes from the `;@scope` offsets, one
  piece of code or several, the procedure's form and its variables' records, the ranges between the `;@loc`
  markers), `CvRegisters` (CodeView's number for the part of a register that holds a value of a size and kind, a
  table per register) and `CvCheck` (the invariants of the records, checked on the bytes about to be written, and
  the frame and register ranges against the code: its prologues and epilogues, the registers each instruction
  writes; the file table's entries). Which sections an object has, where the ones `-g` adds go, the code offsets of the `;@line` and position
  markers and the registers an instruction writes are the object writer's and stay in `Coff`. The description itself is filled by
  `middle/CvFromSema`, the one file that sees both the semantic analysis and `cv/`; it only reads Sema.
- `analyzer/`: the version 1 to 5 pipeline: project reading and the old compile path kept until the version 6
  pipeline replaces it: `Lexer`, `Parser`, `Model`, `CodeBase`, `ProjectReader`, `Ast`, `BodyParser`, `TypeCheck`,
  `Types`, `Instantiate`, `IrBuilder` (old IR generation and class layouts) and `Compiler` (the old driver).
  They are exercised by tests 1 to 9.
- `analyzer/report/`: the health checker and the reports, off the compiler's path: `Health`, `Report`,
  `Symbols`, `Diagram`, `Html`, `Pdf`. Only `driver/main` and `CodeBase::checkHealth` call into them.

Everything that is not compiler source sits next to `cppparse/` in the `cpp` folder:

- `include/`: cppparse's C++98 library headers (`<string>`, `<vector>`, `<map>`, `<iostream>`...) and the 18 C
  headers of Annex D.5 (`assert.h`, `ctype.h`, `errno.h`, `float.h`, `iso646.h`, `limits.h`, `locale.h`, `math.h`,
  `setjmp.h`, `signal.h`, `stdarg.h`, `stddef.h`, `stdio.h`, `stdlib.h`, `string.h`, `time.h`, `wchar.h`,
  `wctype.h`, each the `<cxxx>` header's names in the global namespace). Only standard
  headers live here, and the internal ones they share, named with two underscores (`__traits`, `__tree`,
  `__num_facets`...). What the headers need beyond C++98 is in one of these, `<__config>`: `__cppparse_noreturn`
  (abort, exit, terminate, unexpected) and `__cppparse_align(n)` (jmp_buf) are `__declspec` for cppparse and cl,
  the GNU attributes for gcc and clang outside MSVC compatibility, and empty for any other compiler.
- `platform/`: the minimal Windows declarations cppparse's own sources and its runtime use (`windows.h` for the
  worker pool and, written flat with the SDK's offsets, the unwind interface: `CONTEXT`, `EXCEPTION_RECORD`,
  `RUNTIME_FUNCTION`, `DISPATCHER_CONTEXT`, the four `Rtl` functions; `eh.h` for the terminate state; `intrin.h`
  for the five intrinsics; `io.h`, `direct.h`, `sys/stat.h`, `sys/types.h` for the file helpers). They are not a Windows SDK: only the
  self-build passes `-I platform` (`sandbox/scripts/toolset.ps1`), and each stops with `#error` when
  `_WIN32` is not defined.
- `libcpp/` (`cout`, `cerr`, `cin`), `runtime/` (the exception runtime, built by cl or by cppparse for the
  Windows target: one source, one object per compiler, without a model's mark; `Build-Runtime` in toolset.ps1 builds
  it by cppparse where `CPPPARSE_RT=cppparse`, the harness's `eh-rtself` runs eh.ps1 so),
  `examples/` (the test inputs; `sample-guard/` is the guard check's program that takes memory without end), `docs/`.

## Targets, predefined macros and platform code

A target says what cppparse compiles for: its predefined macros, the sizes of `long`, `wchar_t`, `long double`
and pointers, the type of `size_t`, the calling convention, the name mangling and the object format
(`common/Target.cpp`). `--target` selects it:

| target | macros | sizes | ABI, mangling, objects | status |
|---|---|---|---|---|
| `x86_64-windows` (default) | `_WIN32=1`, `_WIN64=1`, `_M_X64=100`, `_MT=1`, `_CPPUNWIND=1` | `long` 4, `wchar_t` 2, `long double` 8, `size_t` = `unsigned long long` | Microsoft x64, MSVC, COFF | complete |
| `x86_64-linux` | `__linux__`, `__unix__`, `__x86_64__`, `__LP64__`, `__ELF__` (and the short spellings) | `long` 8, `wchar_t` 4, `long double` 16 (aligned 16), `size_t` = `unsigned long` | System V, Itanium, ELF | `-E`, `--parse6`, `--sema6`; no back end yet |

Every target also has `__cplusplus=199711L`, `__cppparse__=6` and `__STDC__=1`. `_MT` and `_CPPUNWIND` say what cl says
for the programs cppparse builds (the static multithreaded CRT, as `/MT`, and C++ exceptions, as `/EHsc`; test 17
checks both against cl). `_MSC_VER` and `_DEBUG` are never predefined: code under them is MSVC's alone. The Linux sizes and macros agree with
`clang --target=x86_64-linux-gnu`, which will be the reference for the Linux back end as cl is for Windows.
`--compile6` refuses a target without a back end, and stops at a missing include file instead of compiling
against undeclared names (the analysis modes only warn). A unit with syntax or semantic errors is not compiled
either, as with cl: the errors are listed, the exit code is 1, and no object, `.asm` or map is written (one left
by an earlier run is removed; test 17 checks this on `examples/sample-front/errors.cpp`).

The host is a different matter from the target: cppparse's own sources are strict C++98 (with `long long`, see the
top of this file), and every call outside
the standard library sits behind `#ifdef _WIN32` with a fallback for other hosts: standard C++ where C++98 has the
means, POSIX where it has none. `common/Parallel.cpp` uses Windows threads there and runs the jobs one after another
elsewhere (C++98 has no threads); `common/PathUtil.cpp` uses the MSVC directory functions there and POSIX
`opendir`/`getcwd`/`stat` elsewhere (C++98 has no directory listing, so the fallback is POSIX; each branch includes
its own system headers); the debug-build assertion hook of
`driver/main.cpp` is under `_MSC_VER`. When cppparse compiles itself for the Windows target it defines `_WIN32`
and takes the Windows branches, with the declarations of `platform/`.

Library names the checkers recognise in analysed code are grouped by origin (`libraryNameOrigin` in
`common/PathUtil.cpp`): ISO C90 functions and macros, C99 additions, the C++98 library, later C++, POSIX, the MSVC
runtime, Win32 functions and Win32 macros. `isStandardLibraryName` is true for ISO C90 and C++98 only; this is
data about the analysed program, so none of it depends on the host.

## Version 6: a clean front end (in progress)

Versions 1 to 5 grew a compiler out of a declaration reader. Version 6
rebuilds the front end the way a compiler is built, keeping the back
end (IR, optimiser, SSA, x86-64, COFF, runtime) and the execution tests
as the acceptance bar:

1. **Preprocessor** (`Pp.cpp`, done): translation phases 1 to 4.
2. **Grammar parser** (`CxxAst.*`, `CxxParser.*`, done): one parser for
   declarations and statements, producing a single AST for whole
   translation units.
3. **Semantic analysis** (`Sema.*`, `SemaExpr.*`, first version done):
   real types, scopes, name lookup, overload resolution and template
   instantiation on the AST.
4. **IR generation** (`IrGen.*`, `--compile6`, done): from the analysed
   tree into the shared back end, with object lifetimes (destructors,
   copy constructors, temporaries, unwinding; done).
5. **Library headers** (`include/`, `libcpp/`, done): cppparse's own
   C++98 `std` and C headers, with COMDAT objects and dynamic
   initialisation so that several translation units link.
6. **Reports** rebuilt on the new AST, and the version 4 and 5 gaps.

Every stage works per translation unit and runs on the worker pool.
The long-term target is a complete C++98 compiler that compiles
itself, so every stage is measured against cppparse's own sources.

Version 6 is finished only when every compilation gap left by versions
4 and 5 is closed:

- templates: member templates and partial specialisations, and
  instantiation on the AST instead of by token substitution;
- function-try-blocks and friend functions defined inside a class,
  which the old front end skips;
- real declarations for the standard library (cppparse's own C++98
  headers: `vector`, `string`, `map`, `set`, `cstdio`, ...), which also
  removes the untyped library-call results of the old front end;
- exceptions: destructors run during unwinding and thrown objects
  copied with their copy constructors (both done in the version 6 IR
  generator), a per-thread frame stack (done in the runtime);
- COFF: `.pdata`/`.xdata` unwind tables and line information;
- mangling: function-pointer parameter lists, member pointers (done), varargs;
- the type checker replaced by real semantic analysis (scopes, lookup,
  overload resolution, conversions, templates).

**Parser** (`CxxParser.cpp`, `--parse6`): a recursive-descent parser for
the C++98 grammar over the preprocessor's tokens, producing the
`cxx::TranslationUnit` tree of `CxxAst.hpp`: declarations with
decl-specifiers and declarators (pointers, references, arrays,
functions, member pointers, nested declarators, bit-fields, exception
specifications), classes with bases and access, enums, namespaces,
using declarations and directives, templates (type, non-type and
template template parameters, specialisations, instantiations),
linkage specifications, all statements, and all expressions including
casts, `new`/`delete`, `sizeof`, `typeid` and `throw`. The parser keeps
a scope stack of the type names it has seen (typedefs, classes, enums,
template parameters, injected class names, names brought in by using
directives and anonymous namespaces) and the members of every named
class or namespace, so `T * x` is a declaration only when `T` is a type,
`f < x` starts template arguments only when the innermost scope that
declares `f` declares it as a template (a local variable, a parameter or a
function named `count` hides `std::count` of `<algorithm>`),
constructors are recognised by their name, out-of-line members see
their class's nested types, and reopened namespaces remember their
earlier parts. Unknown qualified names such as `std::vector<int>` are
accepted as types where the syntax demands one, so sources parse without
the standard headers; the C library typedefs (`size_t`, `FILE`, ...) are
assumed. Ambiguous statements, casts, `sizeof` and `new` placements use
tentative parsing. After a syntax error the parser skips to the next
`;` or `}` and continues. `--parse6` prints token and node counts with
the syntax errors and writes `<name>-ast6.txt`. Test 11 parses
`sample-opt`, the VS2010 sample and all 30 of cppparse's own sources
with zero syntax errors, and checks error recovery on `sample-bad`.

**Preprocessor** (`Pp.cpp`, `-E`, `-I`, `-D`, `-U`): trigraphs, line splices,
comments, pp-tokens (the digraphs `<:` `:>` `<%` `%>` `%:` `%:%:` and the
alternative tokens `and`, `or`, `not`, `bitand`... are their primary tokens;
`#` and `-E` keep the spelling written, 2.5/2; a universal character name
`\uXXXX` or `\UXXXXXXXX` is a character of an identifier, one of Annex E's,
kept as written by `#` and `-E` and as UTF-8 in the name, the form cl
decorates; 2.2/2 is checked in identifiers and literals on the lines that
are not skipped; in a narrow literal it is its byte in code page 1252, `?`
for a character the page lacks, in a wide one UTF-16, as cl), `#include` (quoted form searched next to the
including file, then `-I` directories; `#pragma once`; a macro as the
file name), `#define` of object-like and function-like macros with `#`
and `##`, argument prescan, rescanning and hide sets (a macro never
expands inside its own expansion, as in `#define f(x) x + f`),
`#undef`, `#if`/`#ifdef`/`#ifndef`/`#elif`/`#else`/`#endif` with full
constant expressions (`defined`, arithmetic, comparisons, `?:`,
character constants, octal and hex), `#error`, `#warning`, `#line`,
`#pragma pack` as MSVC has it (`pack(n)` with n = 1, 2, 4, 8 or 16,
`pack()`, `push`/`pop` with an optional identifier and value, `show`;
every token carries the packing in force, which applies at the next
class key), and `__FILE__`, `__LINE__`, `__DATE__`, `__TIME__`, `__cplusplus`
(`199711L`). The result is a token stream with file and line positions,
the list of included and missing files, all macro definitions and the
diagnostics. `cppparse -E -I inc pp.cpp` prints the preprocessed text
like `cl /EP`; test 10 compares the two on `examples/sample-pp/` (identical apart
from whitespace) and checks that `#error` and a missing include are
diagnosed.

**Semantic analysis** (`Sema.cpp`, `SemaExpr.cpp`, `--sema6`): types
are interned objects (fundamental, pointer, reference, array, function,
class, enum, member pointer, dependent) with cv-qualifiers; symbols are
the named entities (namespaces, classes, enums, typedefs, variables,
functions, enumerators, template parameters, class and function
templates) in scopes with overload sets and using-directives. The
analysis declares a translation unit in order, analyses member function
bodies once their class is complete, and for every expression records
its type, value category, constant value and the entity it refers to.
Name lookup is unqualified through enclosing scopes and base classes,
qualified through namespaces and classes, and for members with
inheritance; an entity found along two paths (`::printf` directly and
through `std`'s `using ::printf` after `using namespace std`) is one
candidate. Calls, constructors, conversions and operators on class
operands go through overload resolution with the C++98 implicit
conversion sequences (exact, promotion, standard, user-defined through
converting constructors and conversion operators, reference binding,
derived-to-base); an argument matching `...` gets the default argument
promotions (a float is passed as a double, bool, char, short and enums as
int), and `T()`, `new T()` and a mem-initializer `m()` value-initialise as
cl does (zeroed first unless a user-declared constructor builds the
object; front.cpp `varargs::`, `valinit::`). Classes get their layout (bases, vptr, fields,
alignment) and vtable (slots, overrides, abstractness) and implicit
special members. The layout follows MSVC's rules for `#pragma pack(n)`
(a member's alignment is capped at n) and `__declspec(align(N))` on a
class, a member or a variable (a floor that packing cannot lower,
inherited by classes that contain such a member); `alignas` is C++11 and
not accepted. Globals are placed at their alignment (at least the
natural boundary of their size, up to 8 bytes, as cl does), and a data
section is marked with the largest alignment it holds (S129 warns that
`__declspec(align)` on a local variable is ignored). Empty bases follow
MSVC without `__declspec(empty_bases)`: an empty base takes no space
(`struct EB : E { int w; }` is 4 bytes, w at 0), a byte of padding
separates a base ending with a zero-sized subobject from a following base
that leads with one (`EM : E, E2 { int w; }` is 8, w at 4), and an empty
base at the end of a class lies at that end, past the last byte where no
padding follows (`DE : D8, E {}` is 8, E at 8), as cl 19.44 places it.
cl 19.52 and cppparse up to release 6.1.52 place it on the last byte (E at
7): objects compiled by them and by cppparse from 6.1.53 on disagree on
where such a base lies, so compile everything that shares such a class
again (row G193). Bit-fields are laid
out as cl does: a bit-field takes a unit of its declared type's size, the
next one shares it (from the low bit up) when its type has the same size
and its bits fit, and a zero-width bit-field closes the unit when it
follows a bit-field; loads mask and shift the unit (sign-extending a
signed field) and stores merge into it. The members of an anonymous
union or struct in a class are members of the class, placed at the
unnamed member that holds them. The polymorphic bases are placed first: the
first one is at offset 0 and the class shares its vptr and extends its
vtable (`DP : NP, PB` with a virtual PB is 24 bytes, PB at 0, NP at 16).
A class's new virtual functions take their slots in declaration order,
except that the overloads of a name sit together where the name is first
declared in the class (an overrider counts) and the last declared comes
first, as cl orders them (`a, f(int), b, f(double), ~V` gives `a,
f(double), f(int), b, ~V`; layout.hpp OV, OW); a non-virtual declaration
of the name counts too. An override is found among the slots of the
bases' tables, so a function a middle class hides is still overridden.
Every other polymorphic base subobject keeps its own vfptr, and the class
gets a secondary vftable for each (`Symbol::vftables`, named as cl names
them: `??_7SD@@6BSB@@@`), which the constructor stores next to the primary
one. As with MSVC, a virtual function first held by a secondary table
expects `this` at that vfptr (its this adjustor): callers add it, the
function moves `this` back on entry, and an override held by the primary
table as well is reached from the secondary one through an adjustor thunk
(`sub rcx, 16; jmp`, named `?f@SD@@WBA@EBAHXZ`, COMDAT); a destructor always
takes the complete object, so its secondary slots are thunks.
A virtual destructor's slot holds MSVC's vector deleting destructor
(`??_ESD@@UEAAPEAXI@Z`, COMDAT, the name cl's tables use): with bit 1 of
its flags clear it destroys the object and frees it when bit 0 is set;
with bit 1 set it destroys the array whose count is in the 8-byte cookie
in front of it, last element first, and frees it from the cookie when
bit 0 is set. `delete` calls it with flags 1 and `delete[]` with flags 3
(an empty array is freed from its cookie directly), as cl does, so
`delete` through any base frees the complete object, and objects and
arrays allocated by either compiler are deleted by the other (cl's own
tables name `??_E` as a weak external that falls back to its `??_G`;
cppparse emits only `??_E`). It frees through the class's own `operator
delete` (`operator delete[]`, given count * size + 8) when lookup in the
complete class finds one (with the complete object's size for the
two-parameter form), as a non-virtual `delete` does. A new-expression
calls the class's own (or inherited) `operator new` / `operator new[]`
with cl's size (count * size + 8 when the array has a cookie), and
`delete[]` frees through the class's `operator delete[]` (count * size + 8
with a cookie; without one the count is unknown and the two-parameter form
gets one element's size, as from cl); `::new` and `::delete` use the
global ones. The global ones are called by cl's names: `??2@YAPEAX_K@Z`
and `??_U@YAPEAX_K@Z`, the sized `??3@YAXPEAX_K@Z` for every `delete`
(also in the deleting destructors), the sized `??_V@YAXPEAX_K@Z` for
`delete[]` with a cookie and where a constructor throws, and
`??_V@YAXPEAX@Z` without a cookie. The C runtime's library defines them (its sized
forms call the unsized ones), so in a program that does not link
`libcpp/iostream.cpp` a replacement defined in any unit, by
either compiler, is the one called. That library's `operator new` reports
failure by throwing `std::bad_alloc` through cl's exception handling,
which does not pass through cppparse's frames: a failed allocation ends
the program. A program that links libcpp gets libcpp's unsized operators
instead: they call the handler of `std::set_new_handler` for as long as
there is one and throw `std::bad_alloc` through cppparse's runtime
(`sample-lib/newhandler.cpp`). Such a program replaces them too: libcpp
defines its eight with `__declspec(replaceable)`, cppparse's attribute for
a function whose definition is a default. The code is defined as
`<name>$default` and the name as a weak external that stands for it
(`IMAGE_WEAK_EXTERN_SEARCH_ALIAS`), which the linker gives to a definition
in any other object, and otherwise to the default before it searches the C
runtime's libraries (Microsoft's link; GRIDE's link searches the libraries
first, see "GRIDE's link" above and `replace.ps1`). The ones the program
leaves call the ones it defines
(`sample-lib/replacenew.cpp`, `replacepart.cpp`, `replacearray.cpp`; row
G17). A
destructor stores its own class's vptrs on entry, as a constructor does
after its bases, so a virtual call made while a base part is built or
destroyed reaches that base's function. Virtual base classes are laid out
as cl lays them out (Sema::layoutClass): the class shares the vbptr of its
first non-virtual base that has one, or gets its own after the non-virtual
bases, the members moved down past it as cl injects it (`VN : NB, virtual
VB { short n; }`: vbptr at 8, n at 18); every virtual base, direct or
inherited, is placed once after the non-virtual part (nvSize), in cl's
order, and each vbptr has its vbtable (entries and the bases that name it
apart, `??_8VX@@7BVL@@@`); test 17 compares sizes and vbtables with cl's
`/d1reportAllClassLayout` (`examples/sample-front/vbase-layout.cpp`).
`--compile6` compiles the non-polymorphic ones as cl does: the vbtables
are read-only COMDAT data (`??_8D@@7B@`); a conversion to a virtual base
(and member access and calls through it) loads the vbptr and the base's
entry, a null pointer staying null; a constructor takes cl's "most
derived" flag as its last parameter (after `this` when variadic): the
creator passes 1, and the constructor then stores the vbptrs and builds the
virtual bases first, while the non-virtual bases get 0; `~D` (`??1`)
destroys only the non-virtual part and the vbase destructor (`??_D`),
which stack objects, members, arrays and `delete` use, destroys the
virtual bases after it. A virtual base with virtual bases of its own keeps
its vbptr in the virtual part, stored by the most derived constructor, its
table named after the base it comes through as cl names it (test 13,
sample-layout: a diamond, shared and injected vbptrs, nested virtual bases,
copies, arrays and logs, built and destroyed across both compilers).
Polymorphic classes with virtual bases are laid out and generated as cl
does (Sema::layoutClass, completeClass; IrGen storeVptr, registerMetadata;
X86 addVtordispThunk): the vfptr stays inside the virtual base subobject
and a class gets a vfptr of its own only for new virtual functions; each
class holds a copy of every virtual base's vftable at the base's place
(`??_7VL@@6B@`, `??_7VN@@6BV@@@`), whose overriders from outside the base
are reached through adjustor thunks computed from the base's offset; a
class with a user-declared constructor or destructor that overrides a
function of the virtual base gets cl's vtordisp (4 bytes before the base,
inherited by the classes derived from it) and those slots hold cl's `$4`
thunks (`?f@VL@@$4PPPPPPPM@A@EBAHXZ`: `movsxd rax, [rcx-4]; sub rcx, rax;
sub rcx, delta`); a constructor stores the base's vftable through the
vbtable and the vtordisp as the base's distance from its place in the
complete object, a destructor restores them, and the deleting destructors
`??_G`/`??_E` reached from a virtual base's table subtract the base's
static offset; a name declared in a virtual base and again in a class
deriving from it is found in the derived class (dominance). Empty and
over-aligned virtual bases, `#pragma pack` and vbtables named by a path of
several bases (`??_8VPR@@7BVPB@@VPP@@@`) follow cl as well. Test 17
compares the sizes, vtordisps and vbtables of 50 classes with cl's
`/d1reportAllClassLayout` (`vbase-layout.cpp`) and runs front.cpp
`pvbase::` (calls through every base during construction and destruction,
delete, copies, arrays, `.*`/`->*`) against cl at -O0 and -O2; test 13
(sample-layout PV..PVN2) builds, calls and deletes such objects across the
compilers, cl's derived class PVE with cl's vtordisp thunks included.
A class that names a virtual base before the polymorphic base whose
function it overrides (`J2 : virtual VR, P1 { int r(); }`) overrides in
both tables, in P1's at offset 0 with this at the object (row G45):
`examples/sample-front/vbase-first.cpp` (test 17) prints what cl's build
prints at -O0 and -O2 in the three exception models and its 222 vftables
hold cl's slots, and sample-layout FV..FW with cl's derived class FK
(test 13) crosses the compilers;
eh.ps1 ehCatchVbase catches a thrown class with virtual bases as a virtual
base, by value and by reference, and a thrown pointer to one as a pointer
to a virtual base, found through the pointed-to object's vbtable (the
runtime descriptor `EV*+v0:4`). Still refused with S130 (test 17,
`examples/sample-front/vbase.cpp`): a virtual base that overrides a
virtual function of another virtual base of the class (`WL : virtual VL`
with `VL : virtual V`: cl's vtordispex thunk reads the vbtable); `--sema6`
and the reports accept it. S132 (found while generating code, no object
written; `examples/sample-front/vbase-refused.cpp`) refuses a cast from a
virtual base down to a derived class (ill-formed, cl's
C2635). Pointers to members are generated in cl's representations
(IrGen.cpp mpLayout and the mp* functions): a data member pointer is an
int offset with null -1, under virtual inheritance an int offset and the
vbtable offset of the base's entry (null {0, -1}; cl reads `object + vbptr
offset + vbtable[entry] + offset`, entry 0 leading back to the vbptr's
subobject), and in the unspecified model (the class incomplete when the
size was first needed) the offset, the vbptr's offset and the entry (null
{0, 0, -1}); a member function pointer is a code pointer (cl's vcall thunk
`??_9P@@$BA@AA` for a virtual function, `mov rax, [rcx]; jmp [rax+slot]`),
under multiple inheritance with an int this adjustment (`&AB::fb`, first
held by a secondary vftable, is AB's thunk with the adjustment 16), under
virtual inheritance with the vbtable offset as well, and in the
unspecified model with the vbptr's offset before it. Their sizes are cl's
(TypeTable::sizeOf by the inheritance model: data 4, 8 with virtual
bases; functions 8, 16 with multiple or virtual inheritance or a vfptr
added in front of a base; an incomplete class 12 and 24, also after it is
defined when its size was needed while it was incomplete, as cl keeps the
model it chose there; front.cpp `mpsize::`, `review::`, `mplater::`).
Conversions to a derived class add the base's offset (not to a null data
member pointer; through a virtual base the entry and the offset in the
base), `static_cast` back subtracts it or drops the adjustment, `.*` and
`->*` apply them, `(obj.*pmf)(x)` calls through the adjusted this, `==`
compares every field (a function's beyond the code pointer only when it is
not null), and they travel as cl passes them: 4 and 8 bytes in a register
(also the {offset, entry} pair), larger ones by the address of a copy and
through a hidden result pointer that a member function takes before
`this`. `&C::m` and null initialise static storage as data; a
zero-initialised object gets cl's null values where cl writes them (a
pointer to member, an array of them, the pointer-to-member members of a
class without bases; nested classes, arrays of them inside a class and
arrays of classes stay zero), value-initialisation zeroes as cl does, and
a brace list's omitted pointers to members are null. The mangling is cl's
(`PEQP@@H`, `P8P@@EAAHXZ`, `?pm@@3PEQP@@HEQ1@`). Test 17 compares every
word of the representations with cl's (front.cpp `memptr::`) and test 13
passes them between the compilers (sample-layout MP, MQ, MH, VL). Along
non-virtual bases every conversion, up and down, between any two models is
cl's (IrGen::mpConvertPath, rows B11 and G2 of `docs/next-targets.md`;
front2.cpp `mpdown::`). Still refused with S132 (`memptr-refused.cpp`):
conversions through a virtual base between two classes with virtual bases
or two of the unspecified model, which C++98 makes ill-formed (4.11/2) and
cl accepts as an extension; a pointer to member is a template
argument as cl spells it (row B10). A direct base that is also a
base of another direct base is diagnosed as cl does (Sema::declareClass;
`ambiguous-base.cpp`): S141, an error, where cl gives C2584
(`struct F : virtual V, W {}` with `W : V`), S142, a warning, where cl
gives C4584 (`struct G : V, W {}`); ambiguous conversions to a base (cl C2594: S143 for
casts, S105 for implicit conversions) and unqualified access to a member of
a base held more than once (cl C2385: S144) are errors (Sema::baseSubobjects,
`ambiguous.cpp`), as is a virtual function of a virtual base overridden in
two direct bases and not in the class itself (cl C2250: S145,
Sema::completeClass); `d.B::a` and `d.C::f()` go through the named base
(IrGen namingBase: they used the first path; front.cpp `ambig::`).
An override with a covariant return type whose
conversion moves the pointer (`CD* self()` over `SB* self()` with SB at 16
in CD) is laid out as cl lays it out: the overrider gets a slot of its own
at the end of the vftable that holds the overridden function (in the
primary table among the class's new virtual functions, in declaration
order), and every slot it overrides holds cl's return-adjusting thunk,
named as the function, non-virtual, returning the overridden type
(`?self@CD@@QEAAPEAUSB@@XZ`): a frame with the stack arguments staged
again, the call, and a non-null pointer (a reference always) moved by
the base's offset; a further overrider gets thunks in every slot, also
where the move is 0, and a new slot again; an override whose moves are
all 0 stays in place. front.cpp `covariant::` and sample-layout RB/RC
check it against cl, through every base and across the compilers. A
variadic covariant function, which cl refuses (C2688) and no thunk can
serve, gets a second copy of its body that returns the overridden type
(row G7, `covariant-variadic.cpp`; the two bodies share the function's
static locals, row G9); a return conversion through a virtual
base, a slot that also moves this and a slot of a virtual base's vftable get
cl's thunks (row B11), and a slot there whose overrider is held by another
virtual base gets a vtordispex thunk to the return thunk, where cl's own
code leaves the result unadjusted (row G3, `covariant-vbase.cpp`, checked
against the lines the standard requires and against the build of Visual
Studio's clang-cl, which prints them).
Test 13 links
`examples/sample-align/` with a cl-compiled driver that compares every
size and offset with cl's and checks the globals' values and alignment;
`examples/sample-layout/` does the same for MSVC's class layout rules at
-O0 to -O3, with objects written by one compiler and read by the other. Class templates are instantiated from the syntax tree
with the parameters bound in an instantiation scope (defaults, partial
specialisations, out-of-line members); inside an instantiation the
template's name alone is the injected class name, and with arguments
(`Matrix<T, C, R>` inside `Matrix<T, R, C>`) it names that specialisation,
also as a qualifier. Function templates are
instantiated by deduction from the argument types; a function template
declared and later defined is one template (the definition takes the
declaration's default arguments). A member template of a class template
is declared with each instantiation of the class, so it sees the class's
bound parameters: deduction against `Matrix<T, R, K>` matches `T` and `R`
with their values and deduces only `K`. With these, `MatrixTest.cpp`
(`Matrix.hpp`, `Vector.hpp`) compiles and prints what cl's build prints
at `-O0` and `-O2` (test 17). Diagnostics carry
S codes (S100 unknown type, S101 undeclared identifier, S102 no such
member, S103 undeclared function, S104 const assignment, S105
conversion, S106 ambiguity, S107 no matching function, S113 incomplete
type, ...). The handlers of a try block are checked in their order
(row G23): one after `catch (...)` is the error S161, and one that an
earlier handler hides, which C++98 allows and never enters, is the
warning S162 with cl's wording (`'D&': is caught by base class ('B&') on
line 28`; cl's C4286, and its errors C2312, C2313 and C2315 for a second
handler of the same type). An array or a function in a handler is the
pointer to it (15.3/2: `catch (int a[3])` takes a thrown `int*`), and a
handler for an incomplete type, or for a pointer or a reference to one
other than `void*`, is the error S163 (15.3/1, row G29; cl takes the
pointer). `sizeof` follows 5.3.3: `sizeof(T&)` is `sizeof(T)`, and a
class that is only declared, a class inside its own member declarations,
`void` and function types are rejected with S113 as cl rejects them
(C2027, C2070) instead of measuring 8 bytes. The
`--sema6` mode prints the counts and writes `<name>-sym6.txt` with the
symbols, layouts, vtable slots and instantiations. Test 12 checks
`sample-opt` (no errors, every name and call resolved, `Buffer<int,4>`
and `maxOf<int>` instantiated with the right layouts) and the VS2010
sample. On cppparse's own sources every remaining diagnostic names a
type or function from a header that is not available (`std::`, the C
library, the Windows API): the next stage supplies those headers.

**IR generation** (`IrGen.cpp`, `--compile6`): walks every function
with a body, template instantiations and the implicit special members
that are used, and produces the same IR the old builder did, but with
every fact taken from the sema annotations: resolved symbols, field
offsets (with base-class adjustment), vtable slots for virtual calls,
chosen constructors and conversions, class layouts, throw descriptors.
Functions returning a class by value take a hidden result pointer;
reference parameters and results are addresses.
The IR still carries the old front end's `Type` objects through an
adapter, so the optimiser, SSA, lowering, x86-64 and COFF stages run
unchanged. `--compile6` runs the whole version 6 pipeline and writes
`<name>-ir6.txt`, `-opt6.log`, `-asm6.txt`, `<name>6.asm` and, with
`--obj`, `<name>6.obj`; `--msvc-mangling` uses a second mangler
(`MangleSema.cpp`) driven by the sema symbols, so template instances
and nested scopes get their decorated names from structure rather than
text. Test 13 compiles `sample-opt` through the version 6 pipeline at
`-O0` and `-O2`, links the object with the native-declaration driver
and the exception runtime, and runs it: all 19 checks pass, including
templates and exceptions.

**Object lifetimes** (`IrGen.cpp`, `examples/sample-life/`, test 14): every
constructed local, by-value parameter and class temporary is recorded
with a "constructed" flag byte. Block scopes destroy their objects in
reverse order on normal exit; `break`, `continue` and `return` unwind
the scopes they leave; temporaries die at the end of their full
expression (a temporary bound to a reference lives as long as the
reference; one that a `?:` result refers to is destroyed under its
flag). Copies go through the class's own members: the copy constructor
for initialisation, by-value arguments (the callee owns and destroys
its copy, as MSVC does, destroying its by-value parameters left to
right as cl does; the arguments are evaluated in cl's order, those that call
right to left, then those that only read: row A5 of `docs/next-targets.md`) and
return values (constructor calls and calls returning the class build
the result in place; at `-O1` and up, as cl `/O2`, a local of the
result's class declared directly in the function body and named by every
`return` is built in the caller's result object (NRVO, through the
hidden result pointer, not for results returned in `rax`) and destroyed
only when an exception leaves the function; `-O0` copies it as cl `/Od`
does), the copy assignment
operator for `a = b`; implicit copy constructors, assignments and
destructors are generated memberwise (bases first). Arrays of objects
are constructed and destroyed element by element; `new T[n]` keeps the
element count in front of the elements when `T` has a destructor so
`delete[]` can run them. A function that owns objects with destructors
gets a catch-all try region around its body whose handler destroys the
objects whose flag is still set and rethrows, so destructors run while
an exception unwinds through the function; a user `try` destroys the
objects built inside it at a handler entry; a constructor whose body
throws destroys the members and bases it already built. Destructors may
throw, as C++98 allows and cl (with `/Zc:implicitNoexcept-`) does: a
destructor's members and bases are cleanups of its body, so they are
destroyed when it throws, and the exception goes on to the handler (a
flag is cleared before its destructor runs, so a throwing destructor is
not run again); an element destructor that throws in `delete[]` or at
the end of an array's scope leaves the elements before it destroyed,
newest first; a `delete` whose destructor throws does not free, as cl.
An exception leaving a destructor that the unwinding itself runs calls
terminate (each landing pad's destructors are a region whose handler is
`cppparse_terminate`). A new-expression whose constructor (an element's,
for `new T[n]`, after destroying the elements built) throws frees the
memory through the matching operator delete, the class's or the global
one; a placement new frees nothing. A multidimensional array (`new T[n][3]`)
is one array of its innermost elements, as cl allocates it: their number in
the cookie, the class's own `operator new[]` and `operator delete[]`. A
placement new calls the `operator new` or `operator new[]` that lookup and
overload resolution find, the class's own first; only the reserved form of
one address is the address itself. An array's placement `operator new[]`
gets the cookie's 8 bytes as the plain one does, a null result builds
nothing, and the matching placement operator delete frees when a
constructor throws (front2.cpp `newarr::`). `catch (T x)` copy-constructs the
handler's object from the thrown one and destroys it when the handler
ends (a copy constructor that throws there calls terminate); an
exception leaving the handler destroys its objects before the handled
exception is released. A handler for a base class that is not the first
gets that base subobject (the throw descriptor gives each base's
offset); as with cl, only a public base the class holds once is caught.
A thrown pointer is caught (C++98 15.3/3) by a handler for a pointer to
such a base, adjusted to the base subobject unless null, by one with more
cv-qualifiers on the pointee, and by `void*` for any object pointer; a
`throw` of a string literal is caught by `char*`, as with cl. A goto out of a handler is refused (S132). `throw obj`
copy-constructs the exception object into heap storage that the
runtime owns (`cppparse_throw_owned`) and destroys with the class's
destructor when the handler ends. The driver `examples/sample-life-driver/
driver-life.cpp` counts constructions, destructions, copies and live
buffers across 24 checks at `-O0`, `-O2` and `-O3`. Functions with
such objects contain a try region, so the SSA phase skips them; the
block-local passes still run.

**Standard library** (`include/`, `libcpp/iostream.cpp`, `examples/
sample-lib/`, test 15): cppparse's own C++98 headers, written so that
the same files serve semantic analysis of cppparse's sources and real
compilation. `cstddef`, `cstdlib`, `cstdio`, `cstring`, `cctype`,
`cmath`, `ctime` and `cstdarg` declare the C runtime (`extern "C"`, with
`using ::name` in `std`; `size_t` is the 64-bit type of this target);
`exception`, `new`, `stdexcept`, `utility` and `algorithm` (pointer
ranges: `sort`, `stable_sort`, `reverse`, `find`, `lower_bound`, ...)
are implemented in place; `string` and `wstring` are `basic_string<charT,
traits, Allocator>` (with `char_traits<char>` and `<wchar_t>`, named as cl
names them), zero-terminated, up to 15 chars in the object and longer ones on the heap (MSVC's layout); `vector` keeps its elements in storage from `::operator new`, built with
placement new and destroyed explicitly; it copy-constructs them into a new buffer and destroys the old ones, and
`insert` and `erase` assign and destroy as 23.2.4 says (only arithmetic types and pointers are moved with `memcpy`
and `memmove`; `sample-lib/vector.cpp` compares the counts of copies, assignments and destructions with cl's library);
the range constructor, `assign` and `insert` of `vector`, `deque` and `list`, the iterator members of `basic_string`
(the constructor, `assign`, `append`, `insert`, `replace`) and the range constructor and `insert` of the associative
containers are member templates over any input iterator: two arguments of one integral type are a count and a value
(23.1.1/9), pointers to the element type are copied as a pointer range (`memcpy` for the bytewise types), a range of
forward iterators is measured once and placed with one allocation, an input range is read element by element
(`__range_kind` in `<__iterator>` chooses; `sample-lib/ranges.cpp` gives every member every kind of range and
compares the output, the copies and the allocations with cl's library); `map`, `multimap`, `set` and `multiset` share the AVL
tree of `__tree` (parent links, erase unlinks nodes so other iterators
stay valid; a multimap and a multiset keep equal keys in the order they came); the streams of `ios`, `streambuf`, `ostream`, `istream`,
`sstream`, `fstream` and `iostream` are the templates of clause 27
(`basic_ostream<charT, traits>` and the others, with the char and
wchar_t typedefs) over a `basic_streambuf`, with a locale (`<__locale>`:
ctype, numpunct, collate; `<__num_facets>`: num_put and num_get, through
which the streams write and read numbers); they format and parse without the C library's
variadic functions, and `std::cout`, `cerr`, `cin`, `wcout` and the
others are objects defined in `libcpp/iostream.cpp`, which cppparse
compiles and the program links (the global allocation functions and
`std::set_new_handler` are defined there too); `complex`, `valarray`, `strstream` and
`locale` complete the C++98 headers (what they leave out is in
`docs/next-targets.md`, row C3). `std::locale("de-DE")`, and any other name the C runtime's
`_create_locale` takes, is that locale of the C runtime: every facet of 22.2 reads it through the
runtime's functions for a locale object (`_isctype_l`, `_strcoll_l`, `_strftime_l`, the lconv), a locale
can be made of the categories of two, and `locale::global` sets the C library's locale as well
(`sample-lib/namedlocale.cpp` compares four locales facet by facet with cl's library; row G28).
To make that work across translation units, every inline function,
template instantiation and implicit member is emitted in a COMDAT
section of its own (selection "any") by the COFF writer, vtables
likewise, static const members with a constant initialiser are folded
rather than emitted, and globals that need construction are built by a
per-module initialiser registered in `.CRT$XCU`, so the C runtime runs
it before `main` (and registers their destructors with `atexit`). The
library exposed a long list of compiler defects
that are now fixed: per-instantiation copies of template syntax trees,
using-declarations, parameter names that are also type names, base
class type names in derived bodies, qualified lookup from nested classes,
pseudo-destructor calls, placement new, default arguments, conversion
operators and `operator->` as wrapper nodes, reference-returning calls,
`this` adjustment for members of a base, operator templates in the
mangler, string literal concatenation, indirect calls, and live
intervals of values that cross a loop's back edge. Test 15 compiles the
three samples and `libcpp/iostream.cpp` to four objects, links them
with `examples/sample-lib-driver/driver-lib.cpp` and runs 13 checks at
`-O0` and `-O2`. Measured against the self-hosting target: analysing
cppparse's own 39 sources with these headers (`--sema6 -I include`)
reports 78 errors in total, against 1548 without them; the rest are
overloads and conversions the analysis does not resolve yet, plus a few
types the headers still lack.

**Stage 6, first steps (self-hosting)**: with the headers, all 36 own
sources now analyse with zero semantic errors and every one of them
compiles to a COFF object; the 36 objects link with the exception runtime
and `libcpp` into `cppparse-self.exe`, a cppparse built by cppparse (it
works now, see the next paragraph). The steps that got here: forward declarations (`struct X;`) declare in
their own scope instead of resolving to an outer `X`; a function hides
a class of the same name in calls and in what the parser took for a
functional cast (`stat(path, &st)`); a call with too few arguments no
longer instantiates a function template; `vector`, `set` and
`set::insert` have range member templates with an integer-dispatch
trait (`__traits`); `windows.h`, `io.h`, `direct.h`, `sys/stat.h` and
`sys/types.h` declare the platform API the sources use (the interlocked
operations come from the runtime, they are compiler intrinsics in MSVC);
`string::insert(iterator, char)` and `rdbuf()`; a value-initialised
`double` member emits a float constant; static locals are module globals
initialised on the first pass under a guard byte (COMDAT when the
function is inline, named per function so every unit agrees); `goto`
and labels are blocks (a `goto` destroys the objects of the scopes it
leaves, innermost first, and leaves try blocks, as `break` does; one that
jumps past an object with a destructor or into a try block is refused,
S132);
anonymous-namespace symbols carry a per-unit id (`?A0x<hash>@`) so units
do not collide. The version 6 mangler now spells every name cl.exe gives
cppparse's own sources (checked unit by unit with `sandbox/scripts/mix.ps1`,
which links each cppparse object among cl-built ones): class and enum
results carry `?A` (`?B` when const), template instance names start fresh
back-reference tables with the template's own name as entry 0, a function
template name takes no slot, parameter back-references are keyed by type
(so `AEBVstring@std@@` and its later spelling `AEBV12@` share one slot, a
top-level `const` makes a separate one, two-character codes like `_N`
count), `const` template arguments are escaped (`$$CB`), member template
instances keep their access and constructor templates are `??$?0`, and
globals follow cl's variable encoding (`3PEBDEB`, `3PAPEAUItem@1@A`,
`3PAY02HA`). Test 15 compiles `examples/sample-mangle/mangle.cpp` with
both compilers and requires every decorated name cl uses to be spelled
identically. The old front end skips the extensionless standard
headers when it resolves `<...>` includes, since it assumes the `std::`
names as before.

**Stage 6: the self-built compiler works** (`examples/sample-self/`, test 16):
`sandbox/scripts/selfhost.ps1` builds `cppparse-self.exe` from the 36 objects
cppparse makes of its own sources at `-O0`, runs it on `sample-opt` and requires
its object and listings to be byte-identical to those of the MSVC-built
compiler. The self-built compiler also compiles `sample-life`, the three
`sample-lib` units, `libcpp/iostream.cpp`, `sample-self` and all 36 of its own
sources at `-O0` and `-O2` to the same bytes as the reference build (cl with
cppparse's headers). That reference is used rather than the MSVC-built
`sandbox/cppparse.exe` because the latter links MSVC's library, whose
`std::sort` may order equal elements differently from cppparse's and so
could change a register assignment at `-O2`; on `sample-opt` the two give
identical output, so no such difference has been seen yet. The defects
found on the way, each reproduced in
`sample-self` and checked against cl's result by `driver-self.cpp`:
aggregate initialisation (nested and elided braces, arrays of unknown bound
sized from their initializer, zero fill of what is not initialised;
`const char* const k[] = {...}` used to get 8 bytes); a `?:` temporary bound
to a reference lost the flag that says whether its arm ran, the operand of
another type was not converted (`c ? "xmm" + s : kNames[r]` as a string), an
lvalue operand next to a prvalue was not copied, and two class lvalues that
differ in const are an lvalue; default arguments of a declaration were lost
when the out-of-line definition replaced the parameters; indices and pointer
differences were 32-bit (`long` is 32-bit here) and `sizeof` was
`unsigned int`; integer literals above `LONG_MAX` were clamped (types now as
cl: `0xFFFFFFFF` is `unsigned int`, `2166136261` is `unsigned long`; values
up to 64 bits are read whole and typed as cl, `long long` and `unsigned long
long` included; one outside the 32-bit sign-extended range is built at run
time, not a constant expression; only beyond 64 bits S127 warns), `char` is signed and escapes in character and
string literals (octal, `\x`) are decoded; constant folding of unsigned
operations and of casts to narrow types; narrow integer results are
re-extended after every operation, call and same-size signedness change (the
upper bits of a register used to keep carries that division and indexing
read); `a op= b` computes in the common type; constructor templates were not
constructors (no member initialisers ran); `&v[0]` through `operator[]`
loaded the element instead of taking its address; `it++` on a class called
the prefix operator; null pointers stayed null only without a base offset,
and `static_cast` to a derived class did not subtract it; slicing copies and
assignments of polymorphic classes keep their own vptr; a static reference
local had the size of its referent; `float` constants and statics were
doubles; frames of a page or more call `__chkstk`; float constants are
emitted as their exact bits; floating -> integer conversions follow cl's
code (signed and narrow targets through a 32-bit `cvttsd2si`, so out of
range they give 80000000h truncated, `unsigned int` through a 64-bit one,
`unsigned long long` by cl's two-range sequence; `-O2` folded
`(unsigned)3e9` to 2147483648), `unsigned long long` -> floating converts a
value with its top bit set by halves as cl does, the optimiser folds both
the same way (Optimizer.cpp floatToInt), and value numbering compares
floating constants by their bits (it took `1e19` and `1e19f` for one value;
sample-front `conv::`; floating constants converted to integers are folded
modulo 2^N as cl folds them, and float literals are rounded once from their
decimal, front.cpp `cfold`); loop unrolling (`-O3`) renamed the values a
loop uses from before it, such as hoisted invariants. The old type checker
recursed without end on a copy constructor when it looked for a converting
constructor (`c ? T(1) : t`). For linking with MSVC-compiled code,
constructors return `this` and functions with a hidden result pointer return
it in `rax` as cl does, narrow results of calls are extended, the `new[]`
cookie is 8 bytes and the exception runtime's frame chain is per thread.
Floating point follows cl: `long double` is the 8-byte double (converting
between the two is no instruction); `float op float` is a float computed in
single precision (`addss`, constants folded with float rounding), as is
`-f`; comparisons use `ucomiss` for floats and `ucomisd` for doubles and test
the parity flag, so NaN is unequal to everything and true as a condition,
and `-0.0` is false; the optimiser keeps only the identities exact under
IEEE (`x * 1`, `x / 1`, `x - 0.0`, `x + -0.0`) and tells constants apart
by their exact value (test 17, `fp::` in `sample-front/front.cpp`).
Class arguments and results follow cl's x64 rules (IrGen::regParamType,
regReturnType): a class of 1, 2, 4 or 8 bytes without a non-trivial copy
constructor is passed as an integer of that size in its register or stack
slot (floats inside it too), any other by the address of a caller-made copy
that the callee destroys; a C++03 aggregate of those sizes (no user-declared
constructor, destructor or copy assignment, no bases, no virtual functions,
no private or protected or reference members, members alike) is returned in
ax by a non-member or static function, every other class through the
hidden result pointer (after 	his for member functions), also through
pointers to functions. examples/sample-abi with its cl-compiled driver
(Test 13) crosses S1/S2/S4/S8/F2/D1/S3/S12/S16 and classes with
constructors both ways, calls through pointers to functions (`(*fp)(x)`,
pointers returned by calls), variadic class arguments (passed as by-value
parameters would be) and members cl ignores for the result rule (a member
with a constructor or private data still allows `rax`; a const or reference
member, which deletes the copy assignment, does not). The remaining differences from cl's ABI
(docs/next-targets.md) are not
hit between the units of cppparse on `sample-opt`: `sandbox/scripts/mix.ps1`,
which links each cppparse object among cl-built ones, runs every
combination correctly.

**Bootstrap gate and the self-run suite**: after the checks above,
`selfhost.ps1` lets `cppparse-self.exe` compile the same 36 sources and
`libcpp/iostream.cpp` (into `out/selfobj2`), links `cppparse-self2.exe`
from them, runs it on `sample-opt`, and compares every object and `.asm`
listing of the second generation with the first byte for byte; any
difference fails the script, and the summary says how many units the
self-built compiler compiles exactly as the MSVC-built one (all 36). The
stage takes about three minutes (`-SkipBootstrap` leaves it out).
`build-cppparse.ps1 -Exe sandbox/out/selfhost/cppparse-self.exe` skips the
MSVC build and runs all test groups with the self-built compiler. That
exercised the old pipeline (`analyzer/`), folder mode, the reports and the worker
threads in self-built code for the first time and found these defects:
static locals were initialised under a plain guard byte, so two workers
could both run the initializer or use an object not yet built (the guard
is now cl's own protocol: an int guard named as cl names it,
`?$TSS<n>@...`, a COMDAT for an inline function, with the CRT's
`_Init_thread_header`/`_Init_thread_footer`, so an inline function's
static object shared with cl-compiled units is built once whichever side
reaches it first, tested by `examples/sample-statics` in Test 13; the fast
path tests the guard for 0 or -1 where cl compares it with the thread's
epoch, and an initializer that throws hands the guard to
`_Init_thread_abort` from an unwind-only cleanup, as cl does, so a later call
retries it; a static that cl initialises as a constant, `static double d =
1.0/4;`, `static int u = int();`, is static data with the bytes cl folds and no
guard, so the guards after it are numbered as cl numbers them); the
register allocator's linear intervals did not cover loop headers that only
pass a value on when the value's copies sit in edge blocks laid out after
the loop, so the header's comparison could take the value's register
(intervals now span every block where block liveness says the value is
live); equal interval starts were ordered by whatever `std::sort` did, so
the MSVC-built and the self-built compiler assigned registers differently
at `-O2` (ties now go by temporary number, and both produce identical
objects at every level); `IrBuilder::call` read the first operand of a
`new T` without operands; `ostream` rounded fixed and scientific output
through floating-point arithmetic (`132.95` with one decimal gave `133.0`,
where printf gives `132.9`) and now converts the exact binary value; and
constant expressions of 64-bit types were folded in 32 bits by sema and
the IR optimiser (`1ULL << 52` became `1 << 20`), which now fold them only
while the result fits the sign-extended 32-bit immediates and otherwise
leave the operation to run. The register, static-local and 64-bit constant
defects are reproduced in `sample-self` and checked by test 16.
Since then test 16 also checks the items fixed from
[docs/next-targets.md](docs/next-targets.md): a `float` or `double` parameter
passed on the stack is homed in its own size through xmm5, so it neither
overwrites the frame slot next to it nor the first parameter still in xmm0
(`stackFloats`, called by the cl-built driver); globals and static locals
with a destructor are destroyed after `main`, newest first: once one is
built, the module initialiser (or the guarded first pass of a static local)
registers an internal thunk `cppparse_atexit_<n>` that destroys it with
`atexit`, as cl does (the driver's output must end in the order `cba`);
a variadic function keeps its parameters in their 8-byte home slots, which
its prologue fills from `rcx`, `rdx`, `r8` and `r9` (a named `float` or
`double` from its XMM register), so the `va_start`/`va_arg` of
`include/cstdarg` walk the unnamed arguments as MSVC's `vadefs.h` does
(`sumMixed`, called by cppparse code and by the driver, and a list passed
on to `vsprintf`); with `--msvc-mangling` a static local has cl's name
(`?n@?1??counterA@@YAHXZ@4HA`: block 2 is the function's body, a C
function is `?name@@9`) and is internal unless its function is inline,
when every unit's copy is one COMDAT, so a cl-built and a cppparse-built
copy of an inline function count in the same variable (`sharedCounter`;
test 15 compares the names and linkage of `sample-mangle`'s static locals
with cl's). A static in a nested block gets cl's block number: counted
in source order from the body (2), each compound statement, `if` and each
of its branches, and each loop and `switch` takes the next one, so the
static and its guard are shared with cl's inlined copy (`nestedN` in
`sample-statics`). A global or static local whose initializer is
made of constants, string literals and addresses of globals and functions
(an array, a plain aggregate without constructors, bases or bit-fields, a
pointer) is emitted as static data, item by item, with `DQ OFFSET` for the
addresses (relocations in the COFF writer), and in `.rdata` when it is
const, as cl does: such a table is valid before any initializer runs,
whatever the link order (the driver's own initializer reads
`constantTables()` before `self.obj`'s runs).

Library calls and their result types: the version 6 front end compiles
against cppparse's own headers (`include/`), so `strtod` returns `double`
and `std::string::size` returns `size_t` like any other declared
function, and a call to a function without a declaration is error S103,
after which no object is written. All of cppparse's own units compile
this way (`selfhost.ps1`), and test 17 checks such library results
against cl's build. The old pipeline (`analyzer/`, versions 3 to 5) still
has no declarations for library functions: their results carry no type,
which, when it compiled cppparse's own sources, made the register
allocator and the instruction emitter disagree about the register class
(an XMM register with an integer operand, rejected by ml64 and reported by
the COFF writer). It compiles only part of those sources today (templates,
function-try-blocks and `std::` classes by value are skipped) and serves
the reports, not the self-build.
