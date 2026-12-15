# How the toolchain works

This document explains the parts of the toolchain that are not visible in
its use. For the use see [using.md](using.md); for the build see
[building.md](building.md).

| Part | Directory | Subject |
| --- | --- | --- |
| Compiler and linker | `llvm-project` (submodule) | clang, lld and the LLVM tools with the changes for Windows NT 3.x on i386, MIPS, PowerPC and Alpha |
| SDK import | `sdk-import/` | Makes `<prefix>/msdk` from the Microsoft SDK |
| Run-time library | `runtime/` | What the C runtime and the system of 1993 do not have; C++ exceptions and RTTI |
| C++ library | libc++ of `llvm-project` | Built for each target and C runtime |
| Windows API layer | `winapi/` | Headers and functions of later Windows versions (optional) |
| Configuration | `sdk/` | clang configuration files, CMake and Meson files |

## SDK import

The Microsoft SDKs stay as they are. `nt31-sdk-import` reads one or more
directories and writes converted copies to `<prefix>/msdk`:

| Result | Source | Program |
| --- | --- | --- |
| `include/sdk` | `MSTOOLS/h` of the Windows NT 3.1 SDK, names in small letters | `nt31_sdk_import.py` |
| `include/overlay` | corrected copies of some headers; `nt31_msdk.h` | `overlay.py`, `nt31_sdk_import.py` |
| `lib/<arch>` | the libraries, converted | `convert_lib.py` |
| `lib/<arch>/alias` | library names of later SDK versions | `nt31_sdk_import.py` |
| `IMPORTED` | the report | `nt31_sdk_import.py` |

The import finds out the kind of each directory from its contents: the
Windows NT 3.1 SDK (`h`, `lib/i386`, `lib/mips`), the Win32 SDK for
Windows NT 3.51 (`include`, `include/crt`, `lib/<arch>`, `lib/crt/ppc`) or
Visual C++ (`include`, `lib/libcmt.lib`; the processor comes from the
machine type of `libcmt.lib`). The Windows NT 3.1 SDK is necessary: its
headers and import libraries give the API of all targets. For each target
and each part (import libraries, start-up code of `crtdll.lib`, static C
runtime, other libraries with code), the first source in the order NT 3.1
SDK, NT 3.51 SDK, Visual C++ that has the part gives it. The report shows
the result.

`nt31_msdk.h` tells the prefix header `nt31_sdk.h` for each target if the
import has the static C runtime (`NT31_MSDK_STATIC_CRT`; without it the
DLL runtime is selected) and the start-up code in `crtdll.lib`
(`NT31_MSDK_CRTDLL_STARTUP`; without it `nt31_crtdll_startup.lib` of the
toolchain is linked).

`sdk_download.py` reads CD-ROM images (ISO 9660), local or on archive.org
(HTTP range requests): it takes the files of the list of known files of
the product, compares each one with its check sum, and writes them to a
directory that the import then reads as a source. archive.org has the
CD-ROM of Windows NT 3.1 for Alpha AXP only in a ZIP archive with a
compressed image: that archive is transferred whole (109 MB), checked and
extracted.

`mstools.sha256`, `mstools-alpha.sha256`, `nt351sdk.sha256` and
`vc40risc-ppc.sha256` have the
check sums of the files that the import reads from the tested versions. A
missing file or a file with another check sum gives a warning that the
version is not tested, and the import continues (`--no-verify` skips the
check). The Windows NT 3.1 SDK of the MSDN CD-ROM of October 1994 differs
in 8 headers (support for the DEC Alpha) and lacks `h/listing.inc`.

### PowerPC

The Windows NT 3.1 SDK has no PowerPC files. The import makes them, so
that PowerPC has the same API as the other targets:

- `lib/ppc`: an import library for each import library of `lib/mips`,
  with the same functions and data (`llvm-dlltool -m ppc`). Windows NT
  3.51 for PowerPC exports them, except some internal names that NT 3.51
  removed on all processors (`user32`: `Cs*` and WOW functions, `gdi32`:
  `Gdi*` internals, dialog procedures of `comdlg32` and `comctl32`).
- The overlay gets the PowerPC parts that the 1993 headers do not have:
  `CONTEXT` and `STACK_FRAME_HEADER` (`winnt.h`), the jump buffer
  (`setjmp.h`), and the MIPS parts that apply to PowerPC as well
  (`UNALIGNED`, `excpt.h`, `float.h`).
- From the Win32 SDK for Windows NT 3.51 or from Visual C++ for PowerPC
  (optional): the start-up objects of `crtdll.lib` (NT 3.51 SDK), added to
  the made `crtdll.lib`, and the libraries with code that the SDK has for
  MIPS (`libc`, `libcmt`, `largeint`, `rpcndr`, `scrnsave`, `snmp`) and
  `int64.lib` (the 64-bit helpers of the Microsoft compiler for PowerPC).
  `libcmt.lib` gives the static C runtime. These libraries call some
  functions of Windows NT 3.51 that the 1993 import libraries do not have
  (`FreeEnvironmentStringsA`, `HeapWalk`, `__dllonexit`, ...): these, and
  only these, are added from the import libraries of the same source.
  `.debug$S` sections of these objects are removed at link time (their
  CodeView version is older than the one that `lld` reads), and linker
  options that `lld` does not accept in a directive section
  (`-ignore:`) are removed.

### Alpha

The Windows NT 3.1 SDK has no Alpha libraries (only the headers have the
Alpha parts). The SDK for Alpha AXP of 1993 is on the CD-ROM of Windows NT
3.1 for Alpha AXP (`MSTOOLS`, the same layout with `lib/alpha`). With it,
the import takes the libraries for Alpha from it, as for i386 and MIPS:
the import libraries, `crtdll.lib` with its start-up code, `libcmt.lib`
and `libc.lib`, and the object files. Its objects (from the GEM back end
of DEC) use `INLINE_REFLONG` with `MATCH`, `LITUSE` and `HINT`; in `MATCH`
and `PAIR` the symbol field is a displacement. Without it, the import
makes them as for PowerPC:

- `lib/alpha`: an import library for each one of `lib/mips` (`llvm-dlltool
  -m alpha`). Windows NT 3.1 for Alpha exports all these names except
  `_dtoul` of `crtdll.dll`. Alpha has some names more (`crtdll`: `_Ots*`,
  `__2div*`, `strtoq`, `strtouq`; `kernel32`: `RtlUnwindReturn`,
  `RtlUnwindRfp`): the import adds them.
- No start-up objects and no static C runtime: the toolchain's start-up
  code for `crtdll.dll` (`nt31_crtdll_startup.lib`) and its `binmode.obj`,
  `commode.obj` and `setargv.obj` take their place.
- The overlay declares the `va_list` of the SDK headers for Alpha
  (`{char *a0; int offset;}`) as the built-in type of clang, which has the
  same layout.
- `setjmp.h` of the SDK declares a `jmp_buf` of 16 bytes for Alpha, but
  `setjmp` of the C runtime stores 152 bytes. The overlay declares 24
  doubles (192 bytes), as the later SDKs do (`tests/setjmp.c` checks the
  bytes after the buffer).

### Why the libraries are converted

The `.lib` files are COFF archives of the Microsoft tools of 1993. `lld`
cannot use them as they are:

- **Member names.** All members of an import library have the same name
  (for example `obj/i386/kernel32.def`). `convert_lib.py` reads the
  members by position.
- **Offsets and section flags.** An object member has section and
  relocation offsets that count from the start of the object, and its code
  sections have no flags for "execute" and "read". The conversion writes
  section-relative offsets and the flags.
- **Import data.** The import libraries use the section scheme
  `.idata$2` to `.idata$6` without COMDAT data. `lld` cannot assign such
  sections to their DLL when a link has many of them. The conversion
  drops these members, collects the function names of each DLL, and makes
  a new import library with `llvm-dlltool` (`-k`: the name for the
  look-up in the DLL has no `@N`, the symbol for the linker has it).
- **Data exports of `crtdll.lib`** (`_iob`, `_ctype`, `_fmode_dll`, ...)
  become `CONSTANT` imports: the plain name is the slot of the import
  table, as in the original library.

Repairs for MIPS only:

- Some members of `libc.lib` (the `.CRT$X*` tables, `_cflush`) have the
  machine type R3000. LLVM ignores such a member without a message; they
  get the type R4000.
- The objects have no alignment flags, and `lld` then puts their sections
  at each byte address. A word access to an odd address is a fault on
  MIPS. The sections `.text`, `.data`, `.rdata` and `.bss` get an
  alignment of 16 bytes, the table sections (`.pdata`, `.xdata`,
  `.CRT$X*`, ...) one of 4 bytes. Symptom of a missing alignment: a
  failure that depends on the size of data that has no relation to it.
- The call thunks of the old import libraries jump through `$t0`; the
  called function needs its address in `$t9`. The new import libraries
  have correct thunks.

Limit: the conversion makes each import name in the same way (without
`__imp_`, without one leading underscore). That is correct for the
`__stdcall` functions of the Windows API. Some `__cdecl` symbols of the C
runtime internals (`_mcount`, `_penter`, C++ names in `crtdll.lib`) can
get a look-up name that the DLL does not export.

### Header overlay

The SDK compiler had no 64-bit integer type: `LONGLONG` and `DWORDLONG`
are `double` in `winnt.h`. The overlay has a copy of `winnt.h` with
`long long` (same size and alignment) and the member `u` of
`LARGE_INTEGER`, and copies of other headers with corrections for a
compiler of today (casts in resource numbers, non-ANSI names, pointers to
const data in `WriteProcessMemory` and `WNetAddConnection2`). The
overlay directory is ahead of the SDK headers in the search order.

## Compiler and linker

LLVM has no support for Windows on MIPS, PowerPC and Alpha. The
submodule `llvm-project` has changes that add it, and changes for all
targets.

For `mipsel-windows-msvc`:

- COFF object output of the MIPS backend (`IMAGE_FILE_MACHINE_R4000`),
  and the type sizes of the Microsoft ABI (`size_t`, `ptrdiff_t` and
  `intptr_t` are `int` types; `wchar_t` has 16 bits).
- `lld-link /machine:mips`: relocations, import thunks, and base
  relocations (`HIGHLOW`, `MIPS_JMPADDR`, `HIGHADJ` with its second word,
  `LOW`), so that the system can load a DLL at another address.
- `__declspec(dllimport)`, static thread-local storage (the compiler
  reads the block of the thread through the TEB pointer at `0x7ffff4a8`),
  stack probes (`_RtlCheckStack` for frames of 4096 bytes or more and for
  `alloca`; a function with such a frame saves `$ra` also if it has no
  calls of its own, because the probe call in the prologue overwrites it).
- A function table entry (`.pdata`) for each function, sorted by the
  linker, and a prologue that the unwinder of the system can read.
  Windows NT for MIPS needs this for each stack walk. A register move in
  the prologue is `or rd, rs, zero` (Microsoft: `or rd, zero, rs`); the
  unwinder of Windows NT 3.51 reads both (`tests/alloca.c` unwinds through
  `move $fp, $sp`).
- Code for the R4000 as the default: processor `mips32` without the
  conditional moves of MIPS IV. The default of LLVM (`mips32r2`) has
  instructions that the R4000 does not have. `-march` or `-mcpu` changes
  it.
- `_MIPS_=1` is predefined, as the build files of the SDK do. `_M_MRX000`
  is not: with it `winbase.h` declares the `_Interlocked*` functions as
  intrinsics of the Microsoft compiler.
- The Microsoft C++ ABI (class layout, name mangling, RTTI data) and C++
  exception handling with funclets.
- Debug information: CodeView output of the MIPS backend.
- `__attribute__((aligned))` without a value has the alignment of the
  stack and of `alloca` (8 bytes), as with GCC for o32.
- `llvm-dlltool -m mips`, `llvm-rc` and `llvm-windres` for MIPS.

For all targets:

- The attributes of the Microsoft C++ ABI (`__declspec(empty_bases)`,
  `novtable`, `layout_version`, `[[msvc::no_unique_address]]`); upstream
  clang has them only for x86 and ARM.
- `lld-link /debugtype:coff`: the COFF symbol table and line numbers that
  the debuggers of Windows NT 3.x read.
- `lld-link` aligns the export tables on MIPS and PowerPC (the loaders
  read them with instructions for aligned data).
- `lld-link` gives images for Intel 386, MIPS and PowerPC the subsystem
  and OS version 3.10 if the command line does not give a version; other
  machines keep 6.0. This default is not for upstream LLVM: it changes
  all 32-bit x86 images.
- `lld-link` finds a library or object file whose name differs only in
  letter case (on a host with case-sensitive file names), as the linker
  of Windows does.
- `lld-link` asks for the default entry point of a DLL ahead of the
  symbols of the input files. The C runtime of the SDK defines some
  symbols in the start-up object of a program and in that of a DLL;
  without this change both objects come into the link of a DLL.
- `llvm-rc` reports a name that it does not know in a `MENUEX` statement
  (a missing header) as an error.
- An assembler name (`__asm__("...")`) of a library function also applies
  to its `__builtin_` form, as with GCC. The run-time library gives
  `atan2`, `hypot`, `fopen`, `malloc`, `calloc`, `realloc` and `_putenv`
  other symbols this way; libc++ calls `__builtin_atan2` in templates.
- libc++: `std::this_thread::sleep_for` sleeps again for the rest of the
  time: `Sleep` of Windows NT 3.x can end up to one clock tick before the
  time of `steady_clock`.
- libc++: `__thread/support/windows.h` knows the size of a critical
  section on MIPS, and `__config` does not declare the exception
  functions of the runtime as imports with `_LIBCPP_NO_VCRUNTIME`.

For `powerpcle-windows-msvc` (Windows NT 3.5 and later for PowerPC,
little-endian; tested on Windows NT 3.51):

- The PowerPC backend uses the code paths of the AIX ABI, which has the
  same parts: function descriptors, a table of contents (TOC) in `r2`,
  and a linkage area of 24 bytes. The objects agree with those of
  Visual C++ 4.0 for PowerPC: the code symbol of `f` is `..f`, the symbol
  `f` is its descriptor `{..f, .toc}`, and a function pointer is the
  address of a descriptor. A call is `bl ..f` and a `nop` that the linker
  replaces with `lwz r2,4(r1)` when the target is an import thunk. For a
  weak function that no object defines, `..f` and `f` are both weak
  externals, so that its address is 0.
- COFF object output (`IMAGE_FILE_MACHINE_POWERPC`) with the relocation
  types of the Microsoft tools (`REL24`, `TOCREL16`, `REFHI` with its
  `PAIR` record, `IFGLUE`, `SECREL`, ...).
- Arguments: 8-byte values (`double`, `__int64`, structures of 8 bytes
  or more) are at a multiple of 8 bytes in the argument list, as with
  the Microsoft compiler. `r13` is the TEB and is not allocated.
  Saved registers: `r14`-`r31`, `f14`-`f31`; `cr2`-`cr4` are not
  allocated.
- Stack probe: a frame of 4096 bytes or more calls `_RtlCheckStack.12`
  with `r12` = -size before the stack update; `alloca` probes each page.
- `lld-link /machine:ppc`: the linker makes the TOC with a slot for each
  symbol that a `TOCREL16` relocation names. It is in `.idata` in front
  of the import address table; `.toc` is its start + 0x8000, so the
  maximum size is 64 KB. For each imported function it makes the glue
  code, the descriptor and a function table entry for the glue. A tail
  branch (`b` without link) enters a second glue code without the store
  of `r2` to `4(r1)`: that slot belongs to the caller of the branching
  function. The
  entry point of the image is a descriptor.
- `__declspec(dllimport)`, static thread-local storage (TEB in `r13`),
  a function table entry for each function, CodeView output, and
  `llvm-dlltool -m ppc`, `llvm-rc` and `llvm-windres` for PowerPC.
- `_PPC_=1` and `_M_PPC=601` are predefined; the default processor is
  the 601. `long double` is `double`, and there is no `__ibm128`.
- The Microsoft C++ ABI and C++ exception handling with funclets, with
  the tables of Visual C++ for RISC processors (see C++ exceptions).
- The unwinder of the system reverses the prologue from the `r1` of the
  frame and does not take `r1` from the frame pointer. A function with a
  frame pointer (`alloca`, variable-length arrays) therefore stores LR
  and the saved registers before the stack update, relative to the
  incoming `r1`, as the Microsoft compiler does, and sets the frame
  pointer with `ori r31,r1,0`. The store of the TOC pointer for the
  funclets is after the end of the prologue.
- Little endian, where the code of the AIX ABI assumes big endian: a
  `double` in two GPRs (variable arguments) has its low word in the
  first register; the rest of a structure passed by value is in the
  low bytes of its register; the result of `fctiwz` is the low word of
  the stored `double`.
- The loop passes of PowerPC that run after `WinEHPrepare` can put phi
  nodes into EH pads; a second `WinEHPrepare` removes them. A TOC save
  of the parent does not count for a funclet, which has a stack frame
  of its own.

For `alpha-windows-msvc` (Windows NT 3.1 and later for Alpha):

- The backend (`llvm/lib/Target/Alpha`) is the one of LLVM 2.9, which the
  fork [dfyz/llvm-project](https://github.com/dfyz/llvm-project) kept for
  LLVM 13; its files keep the licence of LLVM 2.9 (University of
  Illinois/NCSA, in `llvm/LICENSE.TXT`). It is brought to LLVM 23 and
  changed for Windows NT: COFF objects, 32-bit pointers that
  are sign-extended in the 64-bit registers (`isPointerSignExtended`),
  `long` of 32 bits, `long double` = `double`. `_M_ALPHA`, `_ALPHA_`,
  `__ALPHA`, `__Alpha_AXP` and `__alpha__` are predefined (not `__alpha`:
  libc++ uses that name). The default processor is the 21064 (`ev4`), which
  has no byte and word loads and stores: `ldq_u` with `ext`, `ins` and
  `msk`. Such a store is not atomic: it writes the whole quadword back.
- Calls: arguments in 64-bit slots, the first six in `a0`-`a5` or
  `f16`-`f21`; 32-bit integers sign-extended, also unsigned ones;
  structures of up to 8 bytes return in `v0`. `va_list` is
  `{char *a0; int offset;}`; the callee stores the floating-point argument
  registers 48 bytes below the integer ones.
- The prologue has the form that the unwinder reads (`lda sp`, the saves
  at the bottom of the frame, `bis sp,sp,fp`), with stack probes for
  frames over 4 KB (8 KB pages; over 32 KB through `t10`); `alloca` probes
  in a loop. Each function with a frame has an entry in `.pdata` (5 words;
  the section must not be padded, `IMAGE_SCN_TYPE_NO_PAD`); a COMDAT
  function has it in an associative section.
- `at` (`$28`) and `gp` (`$29`) are reserved: `at` is the scratch register
  of the prologue, of frame offsets over 32 KB and of the branch
  trampolines of a linker.
- Addresses are absolute (`ldah`/`lda` with REFHI, PAIR and REFLO); a call
  is `bsr` (BRADDR, ±4 MB); `dllimport` loads from the `__imp_` slot.
  Thread-local variables: `call_pal rdteb`, the TLS array of the TEB,
  `_tls_index`, and the offset in `.tls` (SECRELHI with PAIR, SECRELLO).
- Structured exception handling as on MIPS (`__nt31_C_specific_handler`
  of the runtime; `__finally` blocks are funclets).
- The attributes of the Microsoft C++ ABI, as on MIPS and PowerPC
  (`__declspec(empty_bases)`, `novtable`, ...).
- `llvm-objdump -d`: a disassembler from the encodings of the instruction
  definitions; of two instructions with one encoding (`cpys` for single
  and double precision, ...) it shows one.
- `lld-link`: range extension thunks for `bsr` and `br` to a target more
  than 4 MB away (`ldah`/`lda` of the target into `at`, `jmp`).
- C++ exceptions in the layout of Visual C++ 4.0 for Alpha (`_CxxFrameHandler`
  in `.pdata`): the tables have no map from addresses to states. A function
  keeps its state in a record `{state, frame pointer}` in its frame and
  stores it before each call (`AlphaWinEHState.cpp`); the frame handler
  reads it there. Funclets get the frame pointer of the function in `$1`;
  a catch funclet returns the continuation in `v0`. The FuncInfo has one
  word more than that of Visual C++ (the frame size), and catch funclets
  name `__nt31_CxxFuncletHandler` of the runtime for the try blocks in
  them (`nt31_cxxeh_mips.c`).
- Atomic operations: `ldx_l`/`stx_c` loops, made after register allocation
  so that no spill comes between the two instructions; operations on
  bytes and words through the longword around them.
- Floating point: the backend by default without trap qualifiers, as the
  compiler of the Windows NT 3.1 SDK: Windows NT 3.1 for Alpha stops a
  program at a masked IEEE exception of the hardware (division by zero,
  overflow, a denormal operand) in all forms. The target feature `ieee`
  (`-mieee`, `/QAieee`) gives `/su` qualifiers, destinations that differ
  from the sources, and a `trapb` after each such operation. The
  operations that round use the dynamic rounding mode of the FPCR (`/d`),
  which `fesetround` sets; the assembler also takes the forms with the
  rounding mode "normal" of other compilers. Windows NT 3.1 reports
  the address of the instruction before the operation:
  `nt31_ieee_alpha.c` finds the operation, computes its result with the
  soft-float functions of compiler-rt (integer instructions only), sets
  the status flag of the exception in the software FPCR of the system
  (offset 200 of the TEB, which `_statusfp` reads) and continues after the
  `trapb`. Later versions of Windows NT complete the
  exceptions themselves (not tested; Visual C++ 4.0 marks such functions in
  the low bits of the handler field of `.pdata`; the backend does not set
  these bits). The clang configuration of the toolchain sets `-mieee`, and the
  run-time library for Alpha is built with it.
- An assembler (`AsmParser`): registers `$0`-`$31`, `$f0`-`$f31` and the
  names of the software convention with `$`, `%hi`, `%lo`, `%secrel_hi`,
  `%secrel_lo`; the assembly output of the compiler is its input.

### Configuration files

clang reads `<triple>.cfg` from the directory of its program. The files
of `sdk/cfg` give the header search order, the prefix headers, the
library directories, the linker settings and the predefined macros
`WIN32` and `__NT31_SDK__`. All paths are relative to
`<CFGDIR>`: an installation can be moved.

Header search order: clang's own headers, `include/nt31/runtime`,
`msdk/include/overlay`, `msdk/include/sdk`.

Each C and C++ file gets two prefix headers:

- `nt31_sdk.h` selects the C runtime (`libcmt.lib`, or `crtdll.lib` with
  `-fms-runtime-lib=dll`) and names the libraries of the toolchain.
- `nt31_runtime.h` declares what the C runtime of 1993 does not have, and
  sets `_WIN32_WINNT` to `0x0310`. Without a value, a test such as
  `_WIN32_WINNT >= _WIN32_WINNT_WIN8` is true.

## Run-time library

`runtime/` makes two libraries for each target and each C runtime:

| Library | Contents | Used for |
| --- | --- | --- |
| `nt31_crt[_dll].lib` | C level, start-up additions, structured exception handling, OpenLibm functions | C programs |
| `nt31_runtime[_dll].lib` | C level, C++ exceptions and RTTI, `operator new`, support of libc++ | C++ programs |

`runtime/README.md` lists the source files. The principle: a function is
built on a function of the SDK where there is one.

| Subject | File | Method |
| --- | --- | --- |
| C99 library functions | `nt31_runtime.c`, `nt31_math.c` | `isnan` from `_fpclass`, `strtof` from `strtod` (with `ERANGE` for the range of `float`), `strtoull` with the 32-bit function as the fast path, ... |
| Floating-point numbers in `printf` | Ryu (`third_party/ryu`) for the decimal digits, `nt31_printf.c` for the rest | Exact value, correct rounding, `inf` and `nan`, two exponent digits; about 100 KB of tables in a program that uses the `printf` family |
| C99 math functions | OpenLibm (`third_party/openlibm`) | Only the functions that the runtime does not have, and `atan2` (an assembler name in `nt31_runtime.h`: the runtime has the symbol `atan2` in the same member as other functions); `sin`, `exp`, `pow`, ... stay with the runtime. On MIPS, `pow` of `crtdll.dll` gives 0 for a subnormal result: there `pow` of the DLL runtime is `__nt31_pow`, which uses the function of OpenLibm for these results. The OpenLibm sources use the `fabs` of the compiler: `fabs` of the MIPS runtime keeps the sign of -0 |
| `snprintf` | `nt31_printf.c` | Correct result value and the C99 length modifiers; 64-bit integers are converted here |
| 64-bit integer arithmetic, i386 | `nt31_crt_i386.c`, `.s` | `_alldiv`, `_aulldiv`, `_allrem`, `_aullrem`, `_allmul`: clang calls these names |
| 64-bit integer arithmetic, MIPS and PowerPC; complex numbers, all targets | compiler-rt builtins | clang calls the generic names (`__udivdi3`, `__muldc3`, ...) |
| 64-bit atomic operations | `nt31_atomic.c` | A lock: the R4000 in 32-bit mode and the 486 have no instruction |
| Locales | `nt31_locale.c` | `_locale_t` and the `_xxx_l` functions: select the locale, call the function, restore |
| Wide-character file functions | `nt31_wide.c` | Through the narrow functions and the ANSI code page |
| 64-bit file positions | `nt31_file64.c` | `_lseeki64`, `_fstat64`, ... |
| File API of later systems | `nt31_win32_compat.c` | Native calls of `ntdll.dll` for the queries by handle |
| Threads | `nt31_threads.c`, `nt31_apc.c` | Slim locks, condition variables, one-time initialization, fiber-local storage, waitable timers, `QueueUserAPC`. `TryEnterCriticalSection` uses the function of the system where it exists: later versions changed the meaning of `LockCount`. A DLL that starts a thread of these files loads itself once more (`__nt31_pin_module`), so that `FreeLibrary` does not unload the code of the thread |
| `thread_local`, static variables in functions | `nt31_tls.c` | The entry points of the Microsoft ABI (`_Init_thread_header`, `__dyn_tls_on_demand_init`, `__tlregdtor`) |
| Windows Sockets 2 | `nt31_winsock2.c` | A part of it on version 1.1 (`getaddrinfo`, events, `WSAPoll`) |
| UTF-8 | `nt31_utf8.c` | `MultiByteToWideChar` and `WideCharToMultiByte` with `CP_UTF8` |
| Security | `nt31_security.c` | Security descriptor strings, well-known SIDs |
| `wmain`, `wWinMain` | `nt31_wmain.c`, `nt31_wwinmain.c` | Entry points that call the start-up code of `main` and `WinMain` |
| Structured exception handling | `nt31_seh_i386.c`, `nt31_seh_mips.c` (also PowerPC) | The handlers that clang names for `__try` |
| `signal` | `nt31_signal.c` | One more entry in the table of exception actions of each thread; see below |

### signal

The C runtime of 1993 (`crtdll.dll` and `libcmt.lib` on all processors,
also `libcmt.lib` of Visual C++ 4.0) keeps a table of 10 exception
actions (`_XcptActTab`, 120 bytes). The first call of `signal` for
`SIGSEGV`, `SIGILL` or `SIGFPE` in a thread copies the table into a
block of `_XcptActTabSize` bytes on the heap. `signal` then sets the
action in all entries of the signal, in a loop that ends at the first
entry of another signal, without a check for the end of the table. The
seven `SIGFPE` entries are the last ones, so for `SIGFPE` the loop reads
the word at offset 124 of the copy. The global table is followed by
`_XcptActTabSize` and `_XcptActTabCount`, which end the loop; the copy is
not. On the heap of Windows NT 3.51 the header of the next block follows
the 120 bytes directly, and the read faults if the copy is the last block
of the committed memory (Python calls `signal(SIGFPE, ...)` at its
start). The heap of Windows NT 3.1 has 8 bytes after each block of this
size, and the loop ends there.

The first call of `signal` of the run-time library sets
`_XcptActTabSize` to 132 bytes: each copy then has the two variables
after the table as an eleventh entry, whose signal field is not a signal
of the table. `raise` and `_XcptFilter` use `_XcptActTabCount` and do
not see the entry. `crtdll.dll` does not export the variable: the
function finds the table by its contents in the writable sections of the
DLL, and changes nothing if the contents or the two variables are not
there. The static runtime has the symbol `_XcptActTab`.

### compiler-rt

The builtins library of compiler-rt is built for each target. For MIPS
(`clang_rt.builtins-mipsel.lib`) it is built without
`gcc_personality_v0.c` and `__clear_cache` (its code uses `rdhwr`, which
the R4000 does not have); PowerPC uses it in the same way
(`clang_rt.builtins-powerpcle.lib`). On i386
(`clang_rt.builtins-i386.lib`) and Alpha (`clang_rt.builtins-alpha.lib`)
clang calls only its complex multiplication and division (`__muldc3`,
...): the SDK has the stack probe (`_chkstk`), and the run-time library
has the 64-bit helpers with the Visual C++ names. The builtins use the
complex type of C for these functions also in the Microsoft environment
(`int_types.h`): on MIPS and PowerPC clang returns this type in
registers, but a structure in memory.

On PowerPC, the C runtimes of 1995 (`libcmt.lib` of Visual C++ 4.0 and of
the NT 3.51 SDK) already have some functions of the run-time library
(`_wopen`, `_beginthreadex`, `GetVersionExW`, `wmainCRTStartup`, ...).
There these functions are weak symbols (`NT31_CRT_WEAK`): the one of the
C runtime is used if it has one.

`nt31_crtdll_startup.lib` (PowerPC, Alpha) is for an import without the
start-up code of `crtdll.lib` (no NT 3.51 SDK): `nt31_crtdll_startup.c`
has what `crtdll.lib` of the SDK has for the other targets
(`mainCRTStartup`, `WinMainCRTStartup`, the C++ initializer table, the TLS
directory), and `nt31_chkstk_ppc.s` the stack probe `_RtlCheckStack.12`.
The prefix header names the library only then (`nt31_msdk.h`).

`nt31_dll_startup.lib` (all processors, `crtdll.dll`) has the start-up
code of DLLs from the same file (`_DllMainCRTStartup`, `_CRT_INIT`, a
default `DllMain`) and `atexit` and `_onexit`. The prefix header names it
before `crtdll.lib`, so that the linker takes these symbols from it. In a
DLL (`_CRT_INIT` has run), `_onexit` keeps the functions in a list of the
DLL, which `_CRT_INIT` calls at the last detach; in a program it passes
them to `_onexit` of `crtdll.dll`. The `_CRT_INIT` of the Windows NT 3.1
SDK (i386, MIPS) does only the same count of attaches and `_initterm`.

## libc++

The complete library is built for each target and C runtime: containers,
strings, algorithms, `<chrono>`, `<iostream>`, `<locale>`, `<regex>`,
`<filesystem>`, `<fstream>`, `<thread>`, `<mutex>`, `<future>`, `<print>`
and `std::random_device`. `cmake/NT31Runtime.cmake` has the settings.

`_LIBCPP_NO_VCRUNTIME` keeps the class layout and the name mangling of
the Microsoft ABI and tells libc++ not to expect `std::exception` from a
C++ runtime of Microsoft. `LIBCXX_CXX_ABI=none`: the exception support is
in `runtime/`.

Limits:

- A program with threads needs a multithread C runtime. `libcmt.lib` and
  `crtdll.dll` are such runtimes; the configuration selects one of them.
- The slim lock of `std::mutex` spins and yields. A long critical section
  with contention costs processor time.
- A locale is one that `setlocale()` of the C runtime accepts. A locale
  change is for the whole process during one library call.
- `<fstream>` gives file names to the C runtime in the ANSI code page;
  `<filesystem>` uses the wide functions of the system.
- No symbolic links and no hard links. `std::random_device` is not for
  cryptography.

## C++ exceptions

The compiler emits the structures of the Microsoft C++ ABI
(`runtime/src/nt31_eh_abi.h`). Catch handlers and cleanups are funclets.

Common to all targets (`nt31_cxxeh.c`):

- `_CxxThrowException` records the object with a reference count and
  calls `RaiseException`. The catch handlers run before the stack of the
  throw is cut back, so they get the thrown object itself. On MIPS the
  frame handler of the catching frame calls the catch funclet at the end
  of the unwind, on top of the stack; then `RtlUnwind` continues at the
  continuation address. An exception from the catch funclet passes the
  frames of the interrupted unwind: the dispatcher marks them as a nested
  call and the handler does not search them, and its unwind collides
  with the interrupted one.
- `std::current_exception()` keeps a copy that its copy constructor
  makes.
  `std::rethrow_exception()` throws a copy that the copy constructor
  makes, as the runtime of Microsoft does.
- A record for each catch handler that runs keeps the exception for
  `throw;` and `std::current_exception()`.
- The state is one block for each thread.
- An exception that leaves a `noexcept` function, or a destructor during
  unwinding, calls the handler of `std::set_terminate`. An exception
  that no handler catches calls `std::terminate`.

### i386

Each function with a handler has a registration in the chain at
`fs:[0]`. Its field `TryLevel` is the state of the function.

1. The frame handler `__CxxFrameHandler3` (search pass) looks for a catch
   handler that matches, innermost try block first. It reads only the
   fields of the FuncInfo of Visual C++ 4.0 (`0x19930520`); that compiler
   names it `__CxxFrameHandler`, which is the same function. So code of
   both compilers can be mixed.
2. On a match it calls `RtlUnwind`: the frames between the throw and the
   catch run their cleanups.
3. It runs the cleanups of its own frame down to the try block, builds
   the catch object and calls the catch funclet.
4. The funclet returns the address where the function continues. The
   handler sets the stack pointer of the function and jumps there.

### MIPS

Windows NT for MIPS has no handler chain. The system finds the function
of a frame in the function table, unwinds the frame from its prologue,
and calls the handler that the table entry names. The compiler emits the
tables of Visual C++ 4.0 for MIPS (found in its `libcmt.lib` and in code
of its compiler), so objects and libraries of both compilers can be
mixed:

- **Units.** The function and each catch funclet are units, each with a
  function table entry with the handler `__CxxFrameHandler` and its own
  FuncInfo: `0x19930520`, number of states, unwind map, number of try
  blocks, try block map, number of IP-to-state entries, IP-to-state map,
  offset of the unwind help, base state, nesting level (1 function, 2
  catch funclet, 3 catch funclet in a catch funclet). Each unit numbers
  its states from 0 (LLVM numbers them over the function;
  `MipsWinEH.cpp` assigns them to the units). Cleanup funclets have a
  function table entry without a handler. A handler entry has five
  words: adjectives, type, catch object offset, nesting level of the
  unit, catch funclet. The IP-to-state map is that of PowerPC.
- **Funclets.** The runtime calls a funclet with the establisher frame of
  its unit in `$v0` (`_CallSettingFrame` of Visual C++,
  `__nt31_CallFunclet` of the run-time library). The funclet keeps it in
  the last word of its frame, follows these words (nesting level - 1
  times) to the frame of the function, sets `$fp` and returns with
  `jr $ra`; a catch funclet returns the continuation address in `$v0`.
  The catch objects and the unwind help are relative to the
  establisher frame of the function. A `__finally` funclet gets the
  establisher frame of the function in `$a0` and keeps it in the same
  word.
- **Unwind help.** A byte for each state of each unit, in the frame of
  the function. The runtime runs the cleanup of a state only while its
  byte is 0 and sets it to 1 first. The code of clang clears the bytes of
  all units on entry, those of a catch funclet on entry of the funclet,
  and those of a unit at the continuation of a catch funclet. The code
  of Visual C++ clears the byte of a state when the state begins, and
  also calls the cleanup funclets for the normal end of a state.
- **Runtime** (`nt31_cxxeh_mips.c`). The handler takes the state of the
  unit from the address, looks for a catch handler in the try blocks of
  the unit and calls `RtlUnwind` with the frame of the unit as the
  target.
- **Trampoline** (`nt31_cxxeh_mips_asm.s`). `RtlUnwind` continues at
  `__nt31_CatchTrampoline` with the stack of the frame that catches. The
  frame handler has called the catch funclet; the trampoline jumps to the
  address that it returned. A catch funclet of Visual C++ can return an
  address in an outer unit (a `return` in a catch handler in a catch
  handler): then the trampoline first unwinds to the frame of that unit
  (`RtlLookupFunctionEntry` finds the unit). The function table entry of
  the trampoline makes it a function that the try block called: an
  exception in the catch handler unwinds correctly.

Tested on Windows NT 3.51 with objects of Visual C++ 4.x for MIPS (`/O2`
and `/Od`): exceptions in both directions and through frames of the
other compiler, a catch handler in a catch handler, `catch (...)`, class
objects.

### PowerPC

The same protocol as on MIPS (`nt31_cxxeh_mips.c`), with the tables and
the funclets of Visual C++ 4.0 for PowerPC (found in its MFC 4.0
libraries and in `libcmt.lib`). There the function is the only unit:

- `.pdata` of the function: handler `__CxxFrameHandler`, handler data
  the FuncInfo: `0x19930520`, maxState, unwind map, number of try blocks,
  try block map, number of IP-to-state entries, IP-to-state map, 0. The
  unwind, try block and handler entries are those of i386; the catch
  object offset is relative to the establisher frame. The IP-to-state
  map has `{address, state}` pairs in the order of the addresses (the
  state of an address is that of the last pair at or before it, -1
  before the first one). Funclet addresses are code addresses; the copy
  constructors and destructors of the throw information are function
  descriptors.
- A funclet gets the establisher frame of its function in `r2`
  (`_CallSettingFrame` of the Microsoft runtime, `__nt31_CallFunclet` of
  the run-time library), sets `r31` to the frame pointer of the function
  and loads its TOC pointer itself: from `8(establisher)` in the code of
  Visual C++, from a slot of the function frame in that of this
  toolchain. A catch funclet returns the continuation address in `r3`.
  The last two words of a funclet frame hold `r31` and the establisher
  frame, so that the runtime finds the frame of the function when an
  exception passes through the funclet.
- Funclets of this toolchain have the handler `__nt31_CxxFuncletHandler`
  (for an exception in a catch handler). Catch funclets of Visual C++
  have `__CxxFrameHandler` with the table of their function, and keep
  the establisher frame of the function at `8(establisher)`; cleanup
  funclets have no handler. A catch funclet of Visual C++ in a catch
  funclet can return an address in the outer catch funclet; that code
  then returns from the outer funclet.
- Code of Visual C++ calls the register save and restore routines
  `..__savegpr_<n>`, `..__restgpr_<n>`, `..__savefpr_<n>` and
  `..__restfpr_<n>` (`runtime/src/nt31_millicode_ppc.s`, with the
  function table entries that the unwinder of the system recognizes).
- A function descriptor of an inline function is a COMDAT of its own,
  as Visual C++ makes it, so that the linker takes one descriptor when
  objects of both compilers have the function.

So `__CxxFrameHandler` of the run-time library also handles the functions
of objects and libraries of Visual C++ 4.0 for PowerPC, and an exception
can pass between modules of both compilers (the exception record of
`_CxxThrowException` is the Microsoft one on all targets). The `__try`
funclets keep the convention of the run-time library (`r3`). The
establisher frame is the stack pointer at the entry of a function
(`tests/unwind_walk_ppc.c` checks the unwinder of the system). The
run-time library calls a code address of the tables with
`__nt31_CallFunclet` (C++) or `__nt31_CallCode` (`__try`): a function
descriptor on the stack does not work, because the compiler may load a
descriptor for a call before the stores to it.

### Alpha

- The function has one table (`NT31AlphaFuncInfo`, as in `frame.obj` of
  `libcmt.lib` of the Windows NT 3.1 SDK for Alpha AXP), without a map
  from addresses to states: before each call the code stores its state
  in a record {state, frame pointer} in the frame of the function
  (`AlphaWinEHState.cpp`).
- A funclet gets the frame pointer of the function in `$1` and keeps it
  in the last quadword of its frame; a catch funclet returns the
  continuation address in `$0`. clang names `__nt31_CxxFuncletHandler`
  for its catch funclets.
- `nt31_cxxeh_alpha_asm.s` has `__nt31_CallFunclet` and the trampoline.

### All three RISC processors

`RtlUnwind` cuts the stack back before the catch handler runs; on i386
the catch handler runs below the unwound frames, and the stack is cut
back when the handler ends. An exception from a catch funclet passes the
frames of the unwind that the funclet interrupts: the dispatcher marks
them as a nested call, so they take no part in the search, and the
second unwind continues from the frame that catches.

### Run-time type information

`nt31_rtti.c` has `__RTDynamicCast`, `__RTtypeid` and `__RTCastToVoid`.
`dynamic_cast<T&>` and `typeid` of a null pointer throw `std::bad_cast`
and `std::bad_typeid`. Two type descriptors are one type if their
decorated names are equal, so a type works across DLLs.

## Known limits

- i386 code is for a 486 or later processor (`-march=i486`): LLVM uses
  instructions that the 386 does not have also for `-march=i386`.
- Under Wine the test `sigsegv` fails with the DLL C runtime (the handler
  of `signal(SIGSEGV, ...)` is not called); it passes on Windows NT 3.1
  and Windows 11.
- Windows NT 3.1 gives a program no stack overflow exception: the stack
  grows to its last page, and the access violation there ends the
  program. `_resetstkoflw` and a `__try` block for
  `EXCEPTION_STACK_OVERFLOW` work from Windows NT 3.51 on.
- MIPS: no delay-load imports, no range-extension thunks for very large
  images. A funclet frame must be smaller than 32 KB.
- PowerPC: tested in QEMU only, not on real hardware (see
  [using-details.md](using-details.md#state-of-the-tests)). The TOC of
  an image is at most 64 KB (about 16000 global symbols); a larger
  program needs `-mcmodel=large`. A function with a
  `[[clang::musttail]]` call to a function of another DLL must be
  called through a pointer: after a direct call to it, `r2` holds the
  TOC of the other DLL. Code of Visual C++ 4.0 throws the exceptions
  of its runtime in the global namespace (`::bad_cast`, ...), not those
  of `std`; if a program links its `rtti.obj` (from `libcmt.lib`), a
  failed `dynamic_cast` to a reference throws `::bad_cast`. A frame has at least 56 bytes,
  so deep recursion needs more stack than on MIPS (the default is 1 MB).
  The C runtime of the system gives +0.0 for `sin(-0.0)`.
- Alpha: tested in QEMU only, not on real hardware. Windows NT 3.1 for
  Alpha stops a program at an IEEE floating-point exception also when it
  is masked (overflow, division by
  zero, a denormal operand); code built with `-mno-ieee` stops there. The
  completion of the run-time library rounds to nearest also when
  `fesetround` has set another rounding mode.
- Debug information has no local variables and no types.
- With the static C runtime, each DLL and the program have their own
  copy of it: do not pass a `FILE *` or a file descriptor to another
  module, and do not release memory of another module. With the DLL C
  runtime there is no such limit.
- Structured exception handling: a hardware fault in a `__try` block
  without a function call needs `-fasync-exceptions` (C only). On MIPS a
  `longjmp` out of a `__try` block does not run its `__finally` block.
- MIPS: Windows NT 3.51 calls the entry point of the first thread without
  an exception handler of the system. In a program with its own entry
  point, an exception that nothing handles ends the process without a
  call of the filter of `SetUnhandledExceptionFilter`. The start-up code
  of the C runtime has such a handler.
- The wide `scanf` functions (`swscanf`, `vswscanf`, ...) are those of
  the C runtime of 1993: they have no length modifiers for 8-bit and
  64-bit numbers.
