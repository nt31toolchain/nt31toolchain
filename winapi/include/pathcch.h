/* <pathcch.h>: path functions of Windows 8 (nt31_winapi_pathcch.c). */
#ifndef NT31_WINAPI_PATHCCH_H
#define NT31_WINAPI_PATHCCH_H
#include <windows.h>

#define PATHCCH_NONE 0x00
#define PATHCCH_ALLOW_LONG_PATHS 0x01
#define PATHCCH_MAX_CCH 0x8000

#ifdef __cplusplus
extern "C" {
#endif
HRESULT WINAPI PathCchCombineEx(PWSTR out, size_t size, PCWSTR path, PCWSTR more, ULONG flags);
HRESULT WINAPI PathCchCombine(PWSTR out, size_t size, PCWSTR path, PCWSTR more);
HRESULT WINAPI PathCchSkipRoot(PCWSTR path, PCWSTR *rootEnd);
HRESULT WINAPI PathCchRemoveFileSpec(PWSTR path, size_t size);
#ifdef __cplusplus
}
#endif
#endif
