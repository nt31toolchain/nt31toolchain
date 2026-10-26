#ifndef NT31_WINAPI_INTSHCUT_H
#define NT31_WINAPI_INTSHCUT_H
/* Header of later SDK versions: Internet shortcut files (.url). Windows NT
   3.x has no object of this class: CoCreateInstance fails. */
#include <ole2.h>

DEFINE_GUID(CLSID_InternetShortcut, 0xFBF23B40, 0xE3F0, 0x101B, 0x84, 0x88, 0x00, 0xAA, 0x00, 0x3E, 0x56, 0xF8);
DEFINE_GUID(IID_IUniformResourceLocatorW, 0xCABB0DA0, 0xDA57, 0x11CF, 0x99, 0x74, 0x00, 0x20, 0xAF, 0xD7, 0x97, 0x62);

#ifdef __cplusplus
MIDL_INTERFACE("CABB0DA0-DA57-11CF-9974-0020AFD79762") IUniformResourceLocatorW : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE SetURL(LPCWSTR pcszURL, DWORD dwInFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetURL(LPWSTR *ppszURL) = 0;
    virtual HRESULT STDMETHODCALLTYPE InvokeCommand(void *purlici) = 0;
};
#else
typedef struct IUniformResourceLocatorW IUniformResourceLocatorW;
#endif
#endif
