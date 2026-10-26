#ifndef NT31_WINAPI_NPAPI_H
#define NT31_WINAPI_NPAPI_H
/* Header of later SDK versions: the interface of the network providers.
   Here: the constants that programs use with the WNet functions. */
#include <windows.h>

#define WNFMT_MULTILINE 0x01
#define WNFMT_ABBREVIATED 0x02
#define WNFMT_INENUM 0x10
#define WNFMT_CONNECTION 0x20

#define WNTYPE_DRIVE 1
#define WNTYPE_FILE 2
#define WNTYPE_PRINTER 3
#define WNTYPE_COMM 4

#define WNPS_FILE 0
#define WNPS_DIR 1
#define WNPS_MULT 2
#endif
/* Other projects have a header with this name too (the plug-in interface of
   web browsers). If the search path has one behind this directory, a source
   that asks for "npapi.h" gets it. */
#if defined(__has_include_next)
#if __has_include_next(<npapi.h>)
#include_next <npapi.h>
#endif
#endif
