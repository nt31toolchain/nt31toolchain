/* First: <windows.h> without WIN32_LEAN_AND_MEAN includes the OLE headers. */
#include <windows.h>
#ifndef NT31_WINAPI_UNKNWN_H
#define NT31_WINAPI_UNKNWN_H
/* Header of later SDK versions: IUnknown and IClassFactory; see guiddef.h. */
#include <wtypes.h>

DEFINE_GUID(IID_IUnknown, 0x00000000, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IClassFactory, 0x00000001, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);

#ifdef __cplusplus
/* extern "C++": a source can include this header in an extern "C" block. */
extern "C++" {
MIDL_INTERFACE("00000000-0000-0000-C000-000000000046") IUnknown {
    virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObject) = 0;
    virtual ULONG STDMETHODCALLTYPE AddRef(void) = 0;
    virtual ULONG STDMETHODCALLTYPE Release(void) = 0;
    template <class Q> HRESULT STDMETHODCALLTYPE QueryInterface(Q **pp) {
        return QueryInterface(__uuidof(Q), (void **)pp);
    }
};
}

MIDL_INTERFACE("00000001-0000-0000-C000-000000000046") IClassFactory : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown *pUnkOuter, REFIID riid, void **ppvObject) = 0;
    virtual HRESULT STDMETHODCALLTYPE LockServer(BOOL fLock) = 0;
};
#else
/* For C: the interface is a pointer to a table of functions. */
typedef struct IUnknown IUnknown;
typedef struct IUnknownVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IUnknown *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IUnknown *self);
    ULONG (STDMETHODCALLTYPE *Release)(IUnknown *self);
} IUnknownVtbl;
struct IUnknown { const IUnknownVtbl *lpVtbl; };
typedef struct IClassFactory IClassFactory;
#endif
typedef IUnknown *LPUNKNOWN;
typedef IClassFactory *LPCLASSFACTORY;
/* As in later SDK versions: a source that includes this header first gets
   the OLE declarations with it (not if an OLE header includes it). */
#if !defined(COM_NO_WINDOWS_H) && !defined(NT31_WINAPI_OLE2_H) && !defined(NT31_WINAPI_OBJBASE_H) && \
    !defined(NT31_WINAPI_OBJIDL_H)
#include <ole2.h>
#include <oleauto.h>
#endif
#endif
