/* First: <windows.h> without WIN32_LEAN_AND_MEAN includes the OLE headers. */
#include <windows.h>
#ifndef NT31_WINAPI_WTYPES_H
#define NT31_WINAPI_WTYPES_H
/* Header of later SDK versions: the basic types of OLE; see guiddef.h. */
#include <windows.h>
#include <guiddef.h>

typedef WCHAR OLECHAR;
typedef OLECHAR *LPOLESTR;
typedef const OLECHAR *LPCOLESTR;
#define OLESTR(text) L##text
typedef OLECHAR *BSTR;
typedef BSTR *LPBSTR;
typedef LONG SCODE;
typedef double DATE;
typedef double DOUBLE;
typedef short VARIANT_BOOL;
#define VARIANT_TRUE ((VARIANT_BOOL)-1)
#define VARIANT_FALSE ((VARIANT_BOOL)0)
/* The octet type of the interface definitions (rpcndr.h of later SDKs). */
typedef unsigned char byte;
typedef WORD CLIPFORMAT;
typedef CLIPFORMAT *LPCLIPFORMAT;
typedef DWORD LCID_OLE_UNUSED;
typedef unsigned short VARTYPE;
typedef LONG DISPID;
typedef DISPID MEMBERID;
typedef ULONG PROPID;
typedef void *HMETAFILEPICT;
DECLARE_HANDLE(HTASK);
typedef union tagCY {
    struct {
        unsigned long Lo;
        long Hi;
    };
    LONGLONG int64;
} CY, *LPCY;
typedef struct tagDEC {
    USHORT wReserved;
    BYTE scale;
    BYTE sign;
    ULONG Hi32;
    ULONGLONG Lo64;
} DECIMAL;

typedef struct tagBLOB {
    ULONG cbSize;
    BYTE *pBlobData;
} BLOB, *LPBLOB;

typedef struct _COAUTHINFO COAUTHINFO;
typedef struct _COSERVERINFO {
    DWORD dwReserved1;
    LPWSTR pwszName;
    COAUTHINFO *pAuthInfo;
    DWORD dwReserved2;
} COSERVERINFO;

/* The method and interface macros. */
#define STDMETHODCALLTYPE __stdcall
#define STDMETHODVCALLTYPE __cdecl
#define STDAPICALLTYPE __stdcall
#define STDAPIVCALLTYPE __cdecl
#define STDAPI EXTERN_C HRESULT STDAPICALLTYPE
#define STDAPI_(type) EXTERN_C type STDAPICALLTYPE
#define STDMETHODIMP HRESULT STDMETHODCALLTYPE
#define STDMETHODIMP_(type) type STDMETHODCALLTYPE
#define STDMETHODIMPV HRESULT STDMETHODVCALLTYPE
#define STDMETHODIMPV_(type) type STDMETHODVCALLTYPE
#define WINOLEAPI STDAPI
#define WINOLEAPI_(type) STDAPI_(type)
#ifndef interface
#define interface struct
#endif
#ifdef __cplusplus
#define STDMETHOD(method) virtual HRESULT STDMETHODCALLTYPE method
#define STDMETHOD_(type, method) virtual type STDMETHODCALLTYPE method
#define STDMETHODV(method) virtual HRESULT STDMETHODVCALLTYPE method
#define STDMETHODV_(type, method) virtual type STDMETHODVCALLTYPE method
#define PURE = 0
#define THIS_
#define THIS void
#define DECLARE_INTERFACE(name) interface name
#define DECLARE_INTERFACE_(name, base) interface name : public base
#define MIDL_INTERFACE(id) struct __declspec(uuid(id)) __declspec(novtable)
#define DECLSPEC_UUID(id) __declspec(uuid(id))
#define DECLSPEC_NOVTABLE __declspec(novtable)
#endif
#ifndef CONST_VTBL
#define CONST_VTBL const
#endif
#define BEGIN_INTERFACE
#define END_INTERFACE
#ifndef __RPC_FAR
#define __RPC_FAR
#endif
#ifndef __RPC_USER
#define __RPC_USER __stdcall
#define __RPC_STUB __stdcall
#endif
#ifndef _COM_Outptr_
#define _COM_Outptr_
#endif
#endif
