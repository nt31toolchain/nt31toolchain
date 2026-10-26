#ifndef NT31_UTF8_H
#define NT31_UTF8_H
/* The UTF-8 code page for MultiByteToWideChar and WideCharToMultiByte.
   Windows NT 3.x has no such code page. A program that includes this
   header after <windows.h> gets CP_UTF8, and the two functions do that
   conversion themselves (nt31_utf8.c); all other code pages go to the
   system.

   This is not part of <windows.h>: a program that tests for CP_UTF8 takes
   it as a sign of a later system and then uses more of it. */
#ifndef CP_UTF7
#define CP_UTF7 65000
#endif
#ifndef CP_UTF8
#define CP_UTF8 65001
#endif
/* The value of later systems (winbase.h of this directory has 0, because
   the system refuses the flag): the functions here know it for UTF-8 and
   remove it for the code pages of the system. */
#undef MB_ERR_INVALID_CHARS
#define MB_ERR_INVALID_CHARS 0x00000008
#ifndef WC_ERR_INVALID_CHARS
#define WC_ERR_INVALID_CHARS 0x00000080
#endif
#ifndef WC_NO_BEST_FIT_CHARS
#define WC_NO_BEST_FIT_CHARS 0x00000400
#endif

#ifdef __cplusplus
extern "C" {
#endif
int WINAPI __nt31_MultiByteToWideChar(UINT codePage, DWORD flags, LPCSTR from, int fromSize, LPWSTR to,
                                      int toSize);
int WINAPI __nt31_WideCharToMultiByte(UINT codePage, DWORD flags, LPCWSTR from, int fromSize, LPSTR to,
                                      int toSize, LPCSTR defaultChar, LPBOOL usedDefault);
#ifdef __cplusplus
}
#endif
#define MultiByteToWideChar __nt31_MultiByteToWideChar
#define WideCharToMultiByte __nt31_WideCharToMultiByte
#endif
