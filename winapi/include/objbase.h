/* First: <windows.h> without WIN32_LEAN_AND_MEAN includes the OLE headers. */
#include <windows.h>
#ifndef NT31_WINAPI_OBJBASE_H
#define NT31_WINAPI_OBJBASE_H
/* Header of later SDK versions: the component object functions of OLE
   (ole32.dll); see guiddef.h. The functions are looked up in ole32.dll at
   run time (api/base.txt): on a system without the 32-bit OLE, they
   fail with E_NOTIMPL. */
/* As in later SDK versions: sources expect the C runtime declarations. */
#include <stdlib.h>
#include <objidl.h>
#include <oleidl.h>
#include <oaidl.h>
#include <propidl.h>

typedef enum tagCOINIT {
    COINIT_APARTMENTTHREADED = 0x2,
    COINIT_MULTITHREADED = 0x0,
    COINIT_DISABLE_OLE1DDE = 0x4,
    COINIT_SPEED_OVER_MEMORY = 0x8
} COINIT;

typedef enum tagCLSCTX {
    CLSCTX_INPROC_SERVER = 0x1,
    CLSCTX_INPROC_HANDLER = 0x2,
    CLSCTX_LOCAL_SERVER = 0x4,
    CLSCTX_REMOTE_SERVER = 0x10
} CLSCTX;
#define CLSCTX_INPROC (CLSCTX_INPROC_SERVER | CLSCTX_INPROC_HANDLER)
#define CLSCTX_ALL (CLSCTX_INPROC_SERVER | CLSCTX_INPROC_HANDLER | CLSCTX_LOCAL_SERVER | CLSCTX_REMOTE_SERVER)
#define CLSCTX_SERVER (CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER | CLSCTX_REMOTE_SERVER)

typedef enum tagREGCLS {
    REGCLS_SINGLEUSE = 0,
    REGCLS_MULTIPLEUSE = 1,
    REGCLS_MULTI_SEPARATE = 2,
    REGCLS_SUSPENDED = 4
} REGCLS;

typedef enum tagMSHLFLAGS { MSHLFLAGS_NORMAL = 0, MSHLFLAGS_TABLESTRONG = 1, MSHLFLAGS_TABLEWEAK = 2 } MSHLFLAGS;
typedef enum tagMSHCTX { MSHCTX_LOCAL = 0, MSHCTX_NOSHAREDMEM = 1, MSHCTX_DIFFERENTMACHINE = 2, MSHCTX_INPROC = 3 } MSHCTX;

/* For the generated functions: src/nt31_winapi_bstr.c. */
#ifdef __cplusplus
extern "C" {
#endif
BSTR nt31_bstr_alloc(const OLECHAR *text);
BSTR nt31_bstr_alloc_bytes(const char *data, UINT bytes);
UINT nt31_bstr_bytes(BSTR text);
void nt31_bstr_free(BSTR text);
int nt31_bstr_reallocate(BSTR *text, const OLECHAR *from, UINT length);
HRESULT nt31_variant_clear(VARIANTARG *variant);
HRESULT nt31_variant_copy(VARIANTARG *to, const VARIANTARG *from);
HRESULT nt31_variant_change_type(VARIANTARG *to, VARIANTARG *from, USHORT flags, VARTYPE type);
#ifdef __cplusplus
}
#endif

/* The declarations and macros of the functions: generated header. */
#include <nt31_winapi_shims_ole.h>

/* A new GUID: from the system, or made from random bytes (version 4) on
   a system without the 32-bit OLE. */
#ifdef __cplusplus
extern "C" {
#endif
HRESULT WINAPI nt31_CoCreateGuid(GUID *guid);
#ifdef __cplusplus
}
#endif
#define CoCreateGuid nt31_CoCreateGuid

#ifdef __cplusplus
extern "C++" {
template <typename T> void **IID_PPV_ARGS_Helper(T **pointer) {
    static_cast<IUnknown *>(*pointer);
    return reinterpret_cast<void **>(pointer);
}
}
#define IID_PPV_ARGS(pointer) __uuidof(**(pointer)), IID_PPV_ARGS_Helper(pointer)
#endif
#endif
