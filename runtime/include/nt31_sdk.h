#ifndef NT31_SDK_H
#define NT31_SDK_H
/* The prefix header of the NT 3.1 SDK toolchain: the clang configuration
   files put it into every translation unit.

   The C runtime of a translation unit is selected as with current
   Microsoft tools: _DLL (from -fms-runtime-lib=dll, or from a build system
   that asks for the DLL runtime, as CMake does by default) gives the DLL C
   runtime of the system, crtdll.dll; without it the static runtime is
   used. The SDK headers declare the runtime data differently for each, so
   all objects of a program or DLL must agree: the linker refuses a mix
   (detect_mismatch).

   The libraries are named here and not by the compiler driver, in an order
   that does not depend on the order of the object files. The runtime names
   that the compiler puts into an object file (libcmt.lib, msvcrt.lib) are
   empty libraries; see sdk-import/nt31_sdk_import.py.

   nt31_msdk.h of the SDK import tells what the imported SDK has for the
   target: without a static runtime, the DLL runtime is selected; without
   the start-up code in crtdll.lib, the one of the toolchain is linked. */
#if !defined(__ASSEMBLER__) && !defined(RC_INVOKED)
#if __has_include(<nt31_msdk.h>)
#include <nt31_msdk.h>
#endif
#if defined(NT31_MSDK_STATIC_CRT) && !NT31_MSDK_STATIC_CRT && !defined(_DLL)
#define _DLL 1
#endif
#ifdef _DLL
#pragma detect_mismatch("nt31_c_runtime", "crtdll")
#ifdef __cplusplus
#pragma comment(lib, "nt31_runtime_dll.lib")
#pragma comment(lib, "libc++_dll.lib")
#endif
#pragma comment(lib, "nt31_crtdll.lib")
#pragma comment(lib, "nt31_crt_dll.lib")
#if defined(NT31_MSDK_CRTDLL_STARTUP) && !NT31_MSDK_CRTDLL_STARTUP
#pragma comment(lib, "nt31_crtdll_startup.lib")
#endif
/* The SDK headers give MB_CUR_MAX as (*__mb_cur_max_dll), an lvalue;
   decltype(MB_CUR_MAX) in libc++ then is a reference type. */
extern unsigned short *__mb_cur_max_dll;
#define __mb_cur_max (*__mb_cur_max_dll)
#define MB_CUR_MAX (+*__mb_cur_max_dll)
#define _MB_CUR_MAX_DEFINED
#else
#pragma detect_mismatch("nt31_c_runtime", "static")
#ifdef __cplusplus
#pragma comment(lib, "nt31_runtime.lib")
#pragma comment(lib, "libc++.lib")
#endif
#pragma comment(lib, "nt31_libcmt.lib")
#pragma comment(lib, "nt31_crt.lib")
#endif
#endif
/* The SDK headers select the declarations of the multithread runtime with
   _MT. */
#ifndef _MT
#define _MT
#endif

/* Declares a non-ANSI C runtime name as the function with the underscore
   name; the corrected SDK headers use it (sdk-import/overlay.py). The
   argument is the symbol of that
   function as C code names it. */
#if defined(_M_IX86)
#define NT31_OLDNAME(name) __asm__("_" #name)
#else
#define NT31_OLDNAME(name) __asm__(#name)
#endif
#endif
