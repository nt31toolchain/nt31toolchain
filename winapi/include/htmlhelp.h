#ifndef NT31_WINAPI_HTMLHELP_H
#define NT31_WINAPI_HTMLHELP_H
/* Header of later SDK versions: the HTML Help viewer (hhctrl.ocx of
   Internet Explorer). Windows NT 3.x has no such viewer; programs load
   the function at run time and work without help where it is missing. */
#include <windows.h>

#define HH_DISPLAY_TOPIC 0x0000
#define HH_DISPLAY_TOC 0x0001
#define HH_DISPLAY_INDEX 0x0002
#define HH_DISPLAY_SEARCH 0x0003
#define HH_HELP_CONTEXT 0x000F
#define HH_CLOSE_ALL 0x0012

#ifdef __cplusplus
extern "C" {
#endif
HWND WINAPI HtmlHelpA(HWND caller, LPCSTR file, UINT command, DWORD_PTR data);
HWND WINAPI HtmlHelpW(HWND caller, LPCWSTR file, UINT command, DWORD_PTR data);
#ifdef __cplusplus
}
#endif
#ifdef UNICODE
#define HtmlHelp HtmlHelpW
#else
#define HtmlHelp HtmlHelpA
#endif
#endif
