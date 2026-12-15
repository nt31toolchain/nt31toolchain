#ifndef NT31_SDK_H
#define NT31_SDK_H
/* The prefix header that the clang configuration files put into each
   translation unit. _DLL selects crtdll.dll, else the static runtime; the
   libraries are named here so that their order does not depend on the
   object files. nt31_msdk.h of the SDK import tells what the imported SDK
   has for the target. */
#if !defined(__ASSEMBLER__) && !defined(RC_INVOKED)
/* The libc++ library of the C runtime is named below; the one that libc++
   names itself (libc++.lib) is the one of the static runtime. */
#ifndef _LIBCPP_NO_AUTO_LINK
#define _LIBCPP_NO_AUTO_LINK
#endif
#if __has_include(<nt31_msdk.h>)
#include <nt31_msdk.h>
#endif
#if defined(NT31_MSDK_STATIC_CRT) && !NT31_MSDK_STATIC_CRT && !defined(_DLL)
#define _DLL 1
#endif
#ifdef _DLL
#pragma detect_mismatch("nt31_c_runtime", "crtdll")
/* nt31_runtime_dll.lib adds only the C++ level on top of
   nt31_crt_dll.lib (see runtime/CMakeLists.txt); a C++ translation unit
   names both. */
#ifdef __cplusplus
#pragma comment(lib, "nt31_runtime_dll.lib")
#pragma comment(lib, "libc++_dll.lib")
#endif
/* Before crtdll.lib, whose start-up code of DLLs it replaces: a DLL calls
   its atexit functions when it detaches (nt31_crtdll_startup.c). */
#pragma comment(lib, "nt31_dll_startup.lib")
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
/* The start-up code for main is in each program (sdk-import/convert_lib.py):
   its reference to main goes to the fallback of nt31_runtime.c. */
#if defined(_M_IX86)
#pragma comment(linker, "/alternatename:_main=___nt31_main_fallback")
#else
#pragma comment(linker, "/alternatename:main=__nt31_main_fallback")
#endif
#ifdef _M_PPC
#pragma comment(linker, "/alternatename:..main=..__nt31_main_fallback")
#endif
#endif
/* Resources in several languages on Windows NT 3.1, in each program and
   DLL (nt31_resource_languages.c). */
#if defined(_M_IX86)
#pragma comment(linker, "/include:___nt31_resource_languages")
#else
#pragma comment(linker, "/include:__nt31_resource_languages")
#endif
/* Paths with \\?\ on Windows NT 3.1, in each program and DLL
   (nt31_plain_paths.c). */
#if defined(_M_IX86)
#pragma comment(linker, "/include:___nt31_plain_paths")
#else
#pragma comment(linker, "/include:__nt31_plain_paths")
#endif
/* Alpha: IEEE results of masked exceptions on Windows NT 3.1 for code built
   with -mieee (nt31_ieee_alpha.c). */
#if defined(_M_ALPHA)
#pragma comment(linker, "/include:__nt31_ieee_completion")
#endif
#endif
/* The SDK headers select the declarations of the multithread runtime with
   _MT. */
#ifndef _MT
#define _MT
#endif

/* Declares a non-ANSI C runtime name as the function with the underscore
   name; the corrected SDK headers use it (sdk-import/overlay.py). The
   argument is the symbol of that function as C code names it. */
#if defined(_M_IX86)
#define NT31_OLDNAME(name) __asm__("_" #name)
#else
#define NT31_OLDNAME(name) __asm__(#name)
#endif
#endif
