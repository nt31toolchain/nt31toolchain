/* First: <windows.h> without WIN32_LEAN_AND_MEAN includes the OLE headers. */
#include <windows.h>
#ifndef NT31_WINAPI_OLE2_H
#define NT31_WINAPI_OLE2_H
/* Header of later SDK versions: the OLE functions for the clipboard and for
   drag and drop; see guiddef.h and objbase.h. */
#include <objbase.h>
#include <oleidl.h>
#include <oaidl.h>
#endif
