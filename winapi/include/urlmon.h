#ifndef NT31_WINAPI_URLMON_H
#define NT31_WINAPI_URLMON_H
/* Header of later SDK versions: URL monikers and security zones. Windows NT
   3.x has no object of these classes: CoCreateInstance fails. */
#include <ole2.h>

DEFINE_GUID(CLSID_InternetSecurityManager, 0x7b8a2d94, 0x0ac9, 0x11d1, 0x89, 0x6c, 0x00, 0xc0, 0x4f, 0xb6, 0xbf, 0xc4);
DEFINE_GUID(IID_IInternetSecurityManager, 0x79eac9ee, 0xbaf9, 0x11ce, 0x8c, 0x82, 0x00, 0xaa, 0x00, 0x4b, 0xa9, 0x0b);

typedef enum tagURLZONE {
    URLZONE_INVALID = -1,
    URLZONE_LOCAL_MACHINE = 0,
    URLZONE_INTRANET,
    URLZONE_TRUSTED,
    URLZONE_INTERNET,
    URLZONE_UNTRUSTED
} URLZONE;

#ifdef __cplusplus
struct IInternetSecurityMgrSite;
struct IEnumString;

MIDL_INTERFACE("79eac9ee-baf9-11ce-8c82-00aa004ba90b") IInternetSecurityManager : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE SetSecuritySite(IInternetSecurityMgrSite *pSite) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetSecuritySite(IInternetSecurityMgrSite **ppSite) = 0;
    virtual HRESULT STDMETHODCALLTYPE MapUrlToZone(LPCWSTR pwszUrl, DWORD *pdwZone, DWORD dwFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetSecurityId(LPCWSTR pwszUrl, BYTE *pbSecurityId, DWORD *pcbSecurityId,
                                                    DWORD_PTR dwReserved) = 0;
    virtual HRESULT STDMETHODCALLTYPE ProcessUrlAction(LPCWSTR pwszUrl, DWORD dwAction, BYTE *pPolicy, DWORD cbPolicy,
                                                       BYTE *pContext, DWORD cbContext, DWORD dwFlags,
                                                       DWORD dwReserved) = 0;
    virtual HRESULT STDMETHODCALLTYPE QueryCustomPolicy(LPCWSTR pwszUrl, REFGUID guidKey, BYTE **ppPolicy,
                                                        DWORD *pcbPolicy, BYTE *pContext, DWORD cbContext,
                                                        DWORD dwReserved) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetZoneMapping(DWORD dwZone, LPCWSTR lpszPattern, DWORD dwFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetZoneMappings(DWORD dwZone, IEnumString **ppenumString, DWORD dwFlags) = 0;
};
#else
typedef struct IInternetSecurityManager IInternetSecurityManager;
#endif
#endif
