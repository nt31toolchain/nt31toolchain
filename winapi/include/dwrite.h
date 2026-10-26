#ifndef NT31_WINAPI_DWRITE_H
#define NT31_WINAPI_DWRITE_H
/* Header of later SDK versions: DirectWrite (Windows 7). Windows NT 3.x
   has no DirectWrite, and the build of a ported program for it has no
   DirectWrite code. The names are here for declarations that have them
   as pointer types. */
#include <unknwn.h>

struct IDWriteFactory;
struct IDWriteFont;
struct IDWriteFontFace;
struct IDWriteFontFamily;
struct IDWriteFontCollection;
struct IDWriteFontFallback;
struct IDWriteFontFile;
struct IDWriteRenderingParams;
struct IDWriteGdiInterop;
#endif
