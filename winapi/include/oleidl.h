/* First: <windows.h> without WIN32_LEAN_AND_MEAN includes the OLE headers. */
#include <windows.h>
#ifndef NT31_WINAPI_OLEIDL_H
#define NT31_WINAPI_OLEIDL_H
/* Header of later SDK versions: drag and drop and the window interfaces of
   OLE; see guiddef.h. */
#include <objidl.h>

DEFINE_GUID(IID_IDropSource, 0x00000121, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IDropTarget, 0x00000122, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IOleWindow, 0x00000114, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);

#define DROPEFFECT_NONE 0
#define DROPEFFECT_COPY 1
#define DROPEFFECT_MOVE 2
#define DROPEFFECT_LINK 4
#define DROPEFFECT_SCROLL 0x80000000
#define MK_ALT 0x20
#define DD_DEFSCROLLINSET 11
#define DD_DEFSCROLLDELAY 50
#define DD_DEFSCROLLINTERVAL 50
#define DD_DEFDRAGDELAY 200
#define DD_DEFDRAGMINDIST 2

#ifdef __cplusplus
MIDL_INTERFACE("00000121-0000-0000-C000-000000000046") IDropSource : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE QueryContinueDrag(BOOL fEscapePressed, DWORD grfKeyState) = 0;
    virtual HRESULT STDMETHODCALLTYPE GiveFeedback(DWORD dwEffect) = 0;
};

MIDL_INTERFACE("00000122-0000-0000-C000-000000000046") IDropTarget : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE DragEnter(IDataObject *pDataObj, DWORD grfKeyState, POINTL pt,
                                                DWORD *pdwEffect) = 0;
    virtual HRESULT STDMETHODCALLTYPE DragOver(DWORD grfKeyState, POINTL pt, DWORD *pdwEffect) = 0;
    virtual HRESULT STDMETHODCALLTYPE DragLeave(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE Drop(IDataObject *pDataObj, DWORD grfKeyState, POINTL pt,
                                           DWORD *pdwEffect) = 0;
};

MIDL_INTERFACE("00000114-0000-0000-C000-000000000046") IOleWindow : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetWindow(HWND *phwnd) = 0;
    virtual HRESULT STDMETHODCALLTYPE ContextSensitiveHelp(BOOL fEnterMode) = 0;
};
#else
typedef struct IDropSource IDropSource;
typedef struct IDropTarget IDropTarget;
typedef struct IOleWindow IOleWindow;
typedef struct IDropSourceVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDropSource *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IDropSource *self);
    ULONG (STDMETHODCALLTYPE *Release)(IDropSource *self);
    HRESULT (STDMETHODCALLTYPE *QueryContinueDrag)(IDropSource *self, BOOL fEscapePressed, DWORD grfKeyState);
    HRESULT (STDMETHODCALLTYPE *GiveFeedback)(IDropSource *self, DWORD dwEffect);
} IDropSourceVtbl;
struct IDropSource { const IDropSourceVtbl *lpVtbl; };
typedef struct IDropTargetVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDropTarget *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IDropTarget *self);
    ULONG (STDMETHODCALLTYPE *Release)(IDropTarget *self);
    HRESULT (STDMETHODCALLTYPE *DragEnter)(IDropTarget *self, IDataObject *pDataObj, DWORD grfKeyState, POINTL pt, DWORD *pdwEffect);
    HRESULT (STDMETHODCALLTYPE *DragOver)(IDropTarget *self, DWORD grfKeyState, POINTL pt, DWORD *pdwEffect);
    HRESULT (STDMETHODCALLTYPE *DragLeave)(IDropTarget *self);
    HRESULT (STDMETHODCALLTYPE *Drop)(IDropTarget *self, IDataObject *pDataObj, DWORD grfKeyState, POINTL pt, DWORD *pdwEffect);
} IDropTargetVtbl;
struct IDropTarget { const IDropTargetVtbl *lpVtbl; };
#endif
typedef IDropSource *LPDROPSOURCE;
typedef IDropTarget *LPDROPTARGET;
#endif
