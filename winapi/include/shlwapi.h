#ifndef NT31_WINAPI_SHLWAPI_H
#define NT31_WINAPI_SHLWAPI_H
/* Header of later SDK versions: the path functions of shlwapi.dll.
   Windows NT 3.x has no such DLL; nt31_winapi_shell.c has these functions. */
#include <windows.h>
/* As in later SDK versions: the OLE declarations come with this header. */
#include <ole2.h>

#ifdef __cplusplus
extern "C" {
#endif
BOOL WINAPI nt31_PathRemoveFileSpecW(LPWSTR path);
BOOL WINAPI nt31_PathAppendW(LPWSTR path, LPCWSTR more);
LPWSTR WINAPI nt31_PathCombineW(LPWSTR result, LPCWSTR directory, LPCWSTR file);
BOOL WINAPI nt31_PathCanonicalizeW(LPWSTR result, LPCWSTR path);
BOOL WINAPI nt31_PathStripToRootW(LPWSTR path);
int WINAPI nt31_PathCommonPrefixW(LPCWSTR first, LPCWSTR second, LPWSTR prefix);
void WINAPI nt31_PathUnquoteSpacesW(LPWSTR path);
void WINAPI nt31_PathQuoteSpacesW(LPWSTR path);
BOOL WINAPI nt31_PathIsUNCW(LPCWSTR path);
BOOL WINAPI nt31_PathIsUNCServerShareW(LPCWSTR path);
BOOL WINAPI nt31_PathIsRelativeW(LPCWSTR path);
BOOL WINAPI nt31_PathFileExistsW(LPCWSTR path);
int WINAPI nt31_PathGetDriveNumberW(LPCWSTR path);
LPWSTR WINAPI nt31_PathFindFileNameW(LPCWSTR path);
LPWSTR WINAPI nt31_PathFindExtensionW(LPCWSTR path);
LPWSTR WINAPI nt31_StrStrIW(LPCWSTR text, LPCWSTR part);
BOOL WINAPI nt31_PathMatchSpecW(LPCWSTR file, LPCWSTR specification);
BOOL WINAPI nt31_PathMatchSpecA(LPCSTR file, LPCSTR specification);
#ifdef __cplusplus
}
#endif
#define PathRemoveFileSpecW nt31_PathRemoveFileSpecW
#define PathAppendW nt31_PathAppendW
#define PathCombineW nt31_PathCombineW
#define PathCanonicalizeW nt31_PathCanonicalizeW
#define PathStripToRootW nt31_PathStripToRootW
#define PathCommonPrefixW nt31_PathCommonPrefixW
#define PathUnquoteSpacesW nt31_PathUnquoteSpacesW
#define PathQuoteSpacesW nt31_PathQuoteSpacesW
#define PathIsUNCW nt31_PathIsUNCW
#define PathIsUNCServerShareW nt31_PathIsUNCServerShareW
#define PathIsRelativeW nt31_PathIsRelativeW
#define PathFileExistsW nt31_PathFileExistsW
#define PathGetDriveNumberW nt31_PathGetDriveNumberW
#define PathFindFileNameW nt31_PathFindFileNameW
#define PathFindExtensionW nt31_PathFindExtensionW
#define StrStrIW nt31_StrStrIW
#define PathMatchSpecW nt31_PathMatchSpecW
#define PathMatchSpecA nt31_PathMatchSpecA
#ifdef UNICODE
#define PathMatchSpec nt31_PathMatchSpecW
#define PathRemoveFileSpec nt31_PathRemoveFileSpecW
#define PathAppend nt31_PathAppendW
#define PathCombine nt31_PathCombineW
#define PathCanonicalize nt31_PathCanonicalizeW
#define PathFileExists nt31_PathFileExistsW
#define PathFindFileName nt31_PathFindFileNameW
#define PathFindExtension nt31_PathFindExtensionW
#define StrStrI nt31_StrStrIW
#else
#define PathMatchSpec nt31_PathMatchSpecA
#endif
#ifdef __cplusplus
extern "C"
#endif
LONG WINAPI nt31_SHDeleteKeyW(HKEY key, LPCWSTR subkey);
#define SHDeleteKeyW nt31_SHDeleteKeyW
#ifdef UNICODE
#define SHDeleteKey nt31_SHDeleteKeyW
#endif
/* The system has no association database of the shell. */
typedef enum { ASSOCSTR_COMMAND = 1, ASSOCSTR_EXECUTABLE, ASSOCSTR_FRIENDLYDOCNAME, ASSOCSTR_FRIENDLYAPPNAME } ASSOCSTR;
typedef DWORD ASSOCF;
#define AssocQueryStringW(flags, string, association, extra, out, size) ((void)(out), (HRESULT)0x80004001L)
#define AssocQueryString AssocQueryStringW
#ifdef __cplusplus
extern "C"
#endif
void WINAPI nt31_PathStripPathW(LPWSTR path);
#define PathStripPathW nt31_PathStripPathW
#define PathStripPath nt31_PathStripPathW
/* No replacement of directories by environment variables. */
#define PathUnExpandEnvStringsW(path, result, size) ((void)(result), FALSE)
#ifdef __cplusplus
extern "C" {
#endif
LPWSTR WINAPI nt31_StrChrW(LPCWSTR text, WCHAR character);
LPWSTR WINAPI nt31_StrRChrW(LPCWSTR text, LPCWSTR end, WCHAR character);
BOOL WINAPI nt31_PathIsDirectoryW(LPCWSTR path);
#ifdef __cplusplus
}
#endif
#define StrChrW nt31_StrChrW
#define StrRChrW nt31_StrRChrW
#define StrCpyNW lstrcpynW
#define PathIsDirectoryW nt31_PathIsDirectoryW
#ifdef UNICODE
#define StrChr nt31_StrChrW
#define StrRChr nt31_StrRChrW
#define StrCpyN lstrcpynW
#define StrNCpy lstrcpynW
#define PathIsDirectory nt31_PathIsDirectoryW
#endif
#endif
