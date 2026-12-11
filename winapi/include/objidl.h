/* First: <windows.h> without WIN32_LEAN_AND_MEAN includes the OLE headers. */
#include <windows.h>
#ifndef NT31_WINAPI_OBJIDL_H
#define NT31_WINAPI_OBJIDL_H
/* Header of later SDK versions: the object interfaces of OLE (memory,
   streams, storage, data transfer); see guiddef.h. */
#include <unknwn.h>

DEFINE_GUID(IID_IMalloc, 0x00000002, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IMarshal, 0x00000003, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_ISequentialStream, 0x0c733a30, 0x2a1c, 0x11ce, 0xad, 0xe5, 0x00, 0xaa, 0x00, 0x44, 0x77, 0x3d);
DEFINE_GUID(IID_IStream, 0x0000000c, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IStorage, 0x0000000b, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IPersist, 0x0000010c, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IPersistFile, 0x0000010b, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IPersistStream, 0x00000109, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IEnumFORMATETC, 0x00000103, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IEnumSTATDATA, 0x00000105, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IAdviseSink, 0x0000010f, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IDataObject, 0x0000010e, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IMessageFilter, 0x00000016, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IEnumUnknown, 0x00000100, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IEnumString, 0x00000101, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);

typedef enum tagSTREAM_SEEK { STREAM_SEEK_SET = 0, STREAM_SEEK_CUR = 1, STREAM_SEEK_END = 2 } STREAM_SEEK;
typedef enum tagSTGC {
    STGC_DEFAULT = 0,
    STGC_OVERWRITE = 1,
    STGC_ONLYIFCURRENT = 2,
    STGC_DANGEROUSLYCOMMITMERELYTODISKCACHE = 4
} STGC;
typedef enum tagSTGTY { STGTY_STORAGE = 1, STGTY_STREAM = 2, STGTY_LOCKBYTES = 3, STGTY_PROPERTY = 4 } STGTY;
typedef enum tagSTATFLAG { STATFLAG_DEFAULT = 0, STATFLAG_NONAME = 1 } STATFLAG;
typedef enum tagLOCKTYPE { LOCK_WRITE = 1, LOCK_EXCLUSIVE = 2, LOCK_ONLYONCE = 4 } LOCKTYPE;

typedef struct tagSTATSTG {
    LPOLESTR pwcsName;
    DWORD type;
    ULARGE_INTEGER cbSize;
    FILETIME mtime;
    FILETIME ctime;
    FILETIME atime;
    DWORD grfMode;
    DWORD grfLocksSupported;
    CLSID clsid;
    DWORD grfStateBits;
    DWORD reserved;
} STATSTG;

#define STGM_DIRECT 0x00000000L
#define STGM_TRANSACTED 0x00010000L
#define STGM_SIMPLE 0x08000000L
#define STGM_READ 0x00000000L
#define STGM_WRITE 0x00000001L
#define STGM_READWRITE 0x00000002L
#define STGM_SHARE_DENY_NONE 0x00000040L
#define STGM_SHARE_DENY_READ 0x00000030L
#define STGM_SHARE_DENY_WRITE 0x00000020L
#define STGM_SHARE_EXCLUSIVE 0x00000010L
#define STGM_PRIORITY 0x00040000L
#define STGM_DELETEONRELEASE 0x04000000L
#define STGM_CREATE 0x00001000L
#define STGM_CONVERT 0x00020000L
#define STGM_FAILIFTHERE 0x00000000L

typedef enum tagTYMED {
    TYMED_HGLOBAL = 1,
    TYMED_FILE = 2,
    TYMED_ISTREAM = 4,
    TYMED_ISTORAGE = 8,
    TYMED_GDI = 16,
    TYMED_MFPICT = 32,
    TYMED_ENHMF = 64,
    TYMED_NULL = 0
} TYMED;
typedef enum tagDVASPECT {
    DVASPECT_CONTENT = 1,
    DVASPECT_THUMBNAIL = 2,
    DVASPECT_ICON = 4,
    DVASPECT_DOCPRINT = 8
} DVASPECT;
typedef enum tagDATADIR { DATADIR_GET = 1, DATADIR_SET = 2 } DATADIR;
typedef enum tagADVF {
    ADVF_NODATA = 1,
    ADVF_PRIMEFIRST = 2,
    ADVF_ONLYONCE = 4,
    ADVF_DATAONSTOP = 64,
    ADVFCACHE_NOHANDLER = 8,
    ADVFCACHE_FORCEBUILTIN = 16,
    ADVFCACHE_ONSAVE = 32
} ADVF;

typedef struct tagDVTARGETDEVICE {
    DWORD tdSize;
    WORD tdDriverNameOffset;
    WORD tdDeviceNameOffset;
    WORD tdPortNameOffset;
    WORD tdExtDevmodeOffset;
    BYTE tdData[1];
} DVTARGETDEVICE;

typedef struct tagFORMATETC {
    CLIPFORMAT cfFormat;
    DVTARGETDEVICE *ptd;
    DWORD dwAspect;
    LONG lindex;
    DWORD tymed;
} FORMATETC, *LPFORMATETC;

#ifdef __cplusplus
struct IStream;
struct IStorage;
struct IAdviseSink;
struct IEnumSTATDATA;
struct IMoniker;
struct IBindCtx;
struct IEnumSTATSTG;
#else
typedef struct IStream IStream;
typedef struct IStorage IStorage;
typedef struct IAdviseSink IAdviseSink;
typedef struct IEnumSTATDATA IEnumSTATDATA;
typedef struct IMoniker IMoniker;
typedef struct IBindCtx IBindCtx;
typedef struct IEnumSTATSTG IEnumSTATSTG;
typedef struct IMalloc IMalloc;
typedef struct IMallocVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IMalloc *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IMalloc *self);
    ULONG (STDMETHODCALLTYPE *Release)(IMalloc *self);
    void * (STDMETHODCALLTYPE *Alloc)(IMalloc *self, SIZE_T cb);
    void * (STDMETHODCALLTYPE *Realloc)(IMalloc *self, void *pv, SIZE_T cb);
    void (STDMETHODCALLTYPE *Free)(IMalloc *self, void *pv);
    SIZE_T (STDMETHODCALLTYPE *GetSize)(IMalloc *self, void *pv);
    int (STDMETHODCALLTYPE *DidAlloc)(IMalloc *self, void *pv);
    void (STDMETHODCALLTYPE *HeapMinimize)(IMalloc *self);
} IMallocVtbl;
struct IMalloc { CONST_VTBL IMallocVtbl *lpVtbl; };
typedef struct IDataObject IDataObject;
typedef struct IEnumFORMATETC IEnumFORMATETC;
typedef struct ISequentialStream ISequentialStream;
typedef struct IPersist IPersist;
typedef struct IPersistFile IPersistFile;
typedef struct IPersistFileVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IPersistFile *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IPersistFile *self);
    ULONG (STDMETHODCALLTYPE *Release)(IPersistFile *self);
    HRESULT (STDMETHODCALLTYPE *GetClassID)(IPersistFile *self, CLSID *pClassID);
    HRESULT (STDMETHODCALLTYPE *IsDirty)(IPersistFile *self);
    HRESULT (STDMETHODCALLTYPE *Load)(IPersistFile *self, LPCOLESTR pszFileName, DWORD dwMode);
    HRESULT (STDMETHODCALLTYPE *Save)(IPersistFile *self, LPCOLESTR pszFileName, BOOL fRemember);
    HRESULT (STDMETHODCALLTYPE *SaveCompleted)(IPersistFile *self, LPCOLESTR pszFileName);
    HRESULT (STDMETHODCALLTYPE *GetCurFile)(IPersistFile *self, LPOLESTR *ppszFileName);
} IPersistFileVtbl;
struct IPersistFile { const IPersistFileVtbl *lpVtbl; };
typedef struct IPersistStream IPersistStream;
typedef struct IMessageFilter IMessageFilter;
typedef struct IEnumUnknown IEnumUnknown;
typedef struct IEnumString IEnumString;
#endif

typedef struct tagSTGMEDIUM {
    DWORD tymed;
    union {
        HBITMAP hBitmap;
        HMETAFILEPICT hMetaFilePict;
        HENHMETAFILE hEnhMetaFile;
        HGLOBAL hGlobal;
        LPOLESTR lpszFileName;
        IStream *pstm;
        IStorage *pstg;
    };
    IUnknown *pUnkForRelease;
} STGMEDIUM, *LPSTGMEDIUM;

typedef struct tagSTATDATA {
    FORMATETC formatetc;
    DWORD advf;
    IAdviseSink *pAdvSink;
    DWORD dwConnection;
} STATDATA;

typedef struct tagINTERFACEINFO {
    IUnknown *pUnk;
    IID iid;
    WORD wMethod;
} INTERFACEINFO, *LPINTERFACEINFO;

#ifdef __cplusplus
MIDL_INTERFACE("00000002-0000-0000-C000-000000000046") IMalloc : public IUnknown {
    virtual void *STDMETHODCALLTYPE Alloc(SIZE_T cb) = 0;
    virtual void *STDMETHODCALLTYPE Realloc(void *pv, SIZE_T cb) = 0;
    virtual void STDMETHODCALLTYPE Free(void *pv) = 0;
    virtual SIZE_T STDMETHODCALLTYPE GetSize(void *pv) = 0;
    virtual int STDMETHODCALLTYPE DidAlloc(void *pv) = 0;
    virtual void STDMETHODCALLTYPE HeapMinimize(void) = 0;
};

MIDL_INTERFACE("0c733a30-2a1c-11ce-ade5-00aa0044773d") ISequentialStream : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Read(void *pv, ULONG cb, ULONG *pcbRead) = 0;
    virtual HRESULT STDMETHODCALLTYPE Write(const void *pv, ULONG cb, ULONG *pcbWritten) = 0;
};

MIDL_INTERFACE("0000000c-0000-0000-C000-000000000046") IStream : public ISequentialStream {
    virtual HRESULT STDMETHODCALLTYPE Seek(LARGE_INTEGER dlibMove, DWORD dwOrigin,
                                           ULARGE_INTEGER *plibNewPosition) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetSize(ULARGE_INTEGER libNewSize) = 0;
    virtual HRESULT STDMETHODCALLTYPE CopyTo(IStream *pstm, ULARGE_INTEGER cb, ULARGE_INTEGER *pcbRead,
                                             ULARGE_INTEGER *pcbWritten) = 0;
    virtual HRESULT STDMETHODCALLTYPE Commit(DWORD grfCommitFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE Revert(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE LockRegion(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType) = 0;
    virtual HRESULT STDMETHODCALLTYPE UnlockRegion(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb,
                                                   DWORD dwLockType) = 0;
    virtual HRESULT STDMETHODCALLTYPE Stat(STATSTG *pstatstg, DWORD grfStatFlag) = 0;
    virtual HRESULT STDMETHODCALLTYPE Clone(IStream **ppstm) = 0;
};

MIDL_INTERFACE("0000000b-0000-0000-C000-000000000046") IStorage : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE CreateStream(const OLECHAR *pwcsName, DWORD grfMode, DWORD reserved1,
                                                   DWORD reserved2, IStream **ppstm) = 0;
    virtual HRESULT STDMETHODCALLTYPE OpenStream(const OLECHAR *pwcsName, void *reserved1, DWORD grfMode,
                                                 DWORD reserved2, IStream **ppstm) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateStorage(const OLECHAR *pwcsName, DWORD grfMode, DWORD reserved1,
                                                    DWORD reserved2, IStorage **ppstg) = 0;
    virtual HRESULT STDMETHODCALLTYPE OpenStorage(const OLECHAR *pwcsName, IStorage *pstgPriority, DWORD grfMode,
                                                  LPOLESTR *snbExclude, DWORD reserved, IStorage **ppstg) = 0;
    virtual HRESULT STDMETHODCALLTYPE CopyTo(DWORD ciidExclude, const IID *rgiidExclude, LPOLESTR *snbExclude,
                                             IStorage *pstgDest) = 0;
    virtual HRESULT STDMETHODCALLTYPE MoveElementTo(const OLECHAR *pwcsName, IStorage *pstgDest,
                                                    const OLECHAR *pwcsNewName, DWORD grfFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE Commit(DWORD grfCommitFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE Revert(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE EnumElements(DWORD reserved1, void *reserved2, DWORD reserved3,
                                                   IEnumSTATSTG **ppenum) = 0;
    virtual HRESULT STDMETHODCALLTYPE DestroyElement(const OLECHAR *pwcsName) = 0;
    virtual HRESULT STDMETHODCALLTYPE RenameElement(const OLECHAR *pwcsOldName, const OLECHAR *pwcsNewName) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetElementTimes(const OLECHAR *pwcsName, const FILETIME *pctime,
                                                      const FILETIME *patime, const FILETIME *pmtime) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetClass(REFCLSID clsid) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetStateBits(DWORD grfStateBits, DWORD grfMask) = 0;
    virtual HRESULT STDMETHODCALLTYPE Stat(STATSTG *pstatstg, DWORD grfStatFlag) = 0;
};

MIDL_INTERFACE("0000010c-0000-0000-C000-000000000046") IPersist : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetClassID(CLSID *pClassID) = 0;
};

MIDL_INTERFACE("00000109-0000-0000-C000-000000000046") IPersistStream : public IPersist {
    virtual HRESULT STDMETHODCALLTYPE IsDirty(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE Load(IStream *pStm) = 0;
    virtual HRESULT STDMETHODCALLTYPE Save(IStream *pStm, BOOL fClearDirty) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetSizeMax(ULARGE_INTEGER *pcbSize) = 0;
};

MIDL_INTERFACE("0000010b-0000-0000-C000-000000000046") IPersistFile : public IPersist {
    virtual HRESULT STDMETHODCALLTYPE IsDirty(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE Load(LPCOLESTR pszFileName, DWORD dwMode) = 0;
    virtual HRESULT STDMETHODCALLTYPE Save(LPCOLESTR pszFileName, BOOL fRemember) = 0;
    virtual HRESULT STDMETHODCALLTYPE SaveCompleted(LPCOLESTR pszFileName) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCurFile(LPOLESTR *ppszFileName) = 0;
};

MIDL_INTERFACE("00000103-0000-0000-C000-000000000046") IEnumFORMATETC : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Next(ULONG celt, FORMATETC *rgelt, ULONG *pceltFetched) = 0;
    virtual HRESULT STDMETHODCALLTYPE Skip(ULONG celt) = 0;
    virtual HRESULT STDMETHODCALLTYPE Reset(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE Clone(IEnumFORMATETC **ppenum) = 0;
};

MIDL_INTERFACE("00000100-0000-0000-C000-000000000046") IEnumUnknown : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Next(ULONG celt, IUnknown **rgelt, ULONG *pceltFetched) = 0;
    virtual HRESULT STDMETHODCALLTYPE Skip(ULONG celt) = 0;
    virtual HRESULT STDMETHODCALLTYPE Reset(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE Clone(IEnumUnknown **ppenum) = 0;
};

MIDL_INTERFACE("00000101-0000-0000-C000-000000000046") IEnumString : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Next(ULONG celt, LPOLESTR *rgelt, ULONG *pceltFetched) = 0;
    virtual HRESULT STDMETHODCALLTYPE Skip(ULONG celt) = 0;
    virtual HRESULT STDMETHODCALLTYPE Reset(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE Clone(IEnumString **ppenum) = 0;
};

MIDL_INTERFACE("0000010f-0000-0000-C000-000000000046") IAdviseSink : public IUnknown {
    virtual void STDMETHODCALLTYPE OnDataChange(FORMATETC *pFormatetc, STGMEDIUM *pStgmed) = 0;
    virtual void STDMETHODCALLTYPE OnViewChange(DWORD dwAspect, LONG lindex) = 0;
    virtual void STDMETHODCALLTYPE OnRename(IMoniker *pmk) = 0;
    virtual void STDMETHODCALLTYPE OnSave(void) = 0;
    virtual void STDMETHODCALLTYPE OnClose(void) = 0;
};

MIDL_INTERFACE("0000010e-0000-0000-C000-000000000046") IDataObject : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetData(FORMATETC *pformatetcIn, STGMEDIUM *pmedium) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDataHere(FORMATETC *pformatetc, STGMEDIUM *pmedium) = 0;
    virtual HRESULT STDMETHODCALLTYPE QueryGetData(FORMATETC *pformatetc) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCanonicalFormatEtc(FORMATETC *pformatectIn, FORMATETC *pformatetcOut) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetData(FORMATETC *pformatetc, STGMEDIUM *pmedium, BOOL fRelease) = 0;
    virtual HRESULT STDMETHODCALLTYPE EnumFormatEtc(DWORD dwDirection, IEnumFORMATETC **ppenumFormatEtc) = 0;
    virtual HRESULT STDMETHODCALLTYPE DAdvise(FORMATETC *pformatetc, DWORD advf, IAdviseSink *pAdvSink,
                                              DWORD *pdwConnection) = 0;
    virtual HRESULT STDMETHODCALLTYPE DUnadvise(DWORD dwConnection) = 0;
    virtual HRESULT STDMETHODCALLTYPE EnumDAdvise(IEnumSTATDATA **ppenumAdvise) = 0;
};

MIDL_INTERFACE("00000016-0000-0000-C000-000000000046") IMessageFilter : public IUnknown {
    virtual DWORD STDMETHODCALLTYPE HandleInComingCall(DWORD dwCallType, HTASK htaskCaller, DWORD dwTickCount,
                                                       LPINTERFACEINFO lpInterfaceInfo) = 0;
    virtual DWORD STDMETHODCALLTYPE RetryRejectedCall(HTASK htaskCallee, DWORD dwTickCount,
                                                      DWORD dwRejectType) = 0;
    virtual DWORD STDMETHODCALLTYPE MessagePending(HTASK htaskCallee, DWORD dwTickCount, DWORD dwPendingType) = 0;
};
#endif


/* Monikers and the table of running objects: for C only; no C++ source of
   the ports uses them. */
DEFINE_GUID(IID_IMoniker, 0x0000000f, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IBindCtx, 0x0000000e, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IRunningObjectTable, 0x00000010, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IEnumMoniker, 0x00000102, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
#ifdef __cplusplus
struct IRunningObjectTable;
struct IEnumMoniker;
#else
typedef struct IRunningObjectTable IRunningObjectTable;
typedef struct IEnumMoniker IEnumMoniker;
typedef struct IMonikerVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IMoniker *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IMoniker *self);
    ULONG (STDMETHODCALLTYPE *Release)(IMoniker *self);
    HRESULT (STDMETHODCALLTYPE *GetClassID)(IMoniker *self, CLSID *pClassID);
    HRESULT (STDMETHODCALLTYPE *IsDirty)(IMoniker *self);
    HRESULT (STDMETHODCALLTYPE *Load)(IMoniker *self, IStream *pStm);
    HRESULT (STDMETHODCALLTYPE *Save)(IMoniker *self, IStream *pStm, BOOL fClearDirty);
    HRESULT (STDMETHODCALLTYPE *GetSizeMax)(IMoniker *self, ULARGE_INTEGER *pcbSize);
    HRESULT (STDMETHODCALLTYPE *BindToObject)(IMoniker *self, IBindCtx *pbc, IMoniker *pmkToLeft, REFIID riidResult, void **ppvResult);
    HRESULT (STDMETHODCALLTYPE *BindToStorage)(IMoniker *self, IBindCtx *pbc, IMoniker *pmkToLeft, REFIID riid, void **ppvObj);
    HRESULT (STDMETHODCALLTYPE *Reduce)(IMoniker *self, IBindCtx *pbc, DWORD dwReduceHowFar, IMoniker **ppmkToLeft, IMoniker **ppmkReduced);
    HRESULT (STDMETHODCALLTYPE *ComposeWith)(IMoniker *self, IMoniker *pmkRight, BOOL fOnlyIfNotGeneric, IMoniker **ppmkComposite);
    HRESULT (STDMETHODCALLTYPE *Enum)(IMoniker *self, BOOL fForward, IEnumMoniker **ppenumMoniker);
    HRESULT (STDMETHODCALLTYPE *IsEqual)(IMoniker *self, IMoniker *pmkOtherMoniker);
    HRESULT (STDMETHODCALLTYPE *Hash)(IMoniker *self, DWORD *pdwHash);
    HRESULT (STDMETHODCALLTYPE *IsRunning)(IMoniker *self, IBindCtx *pbc, IMoniker *pmkToLeft, IMoniker *pmkNewlyRunning);
    HRESULT (STDMETHODCALLTYPE *GetTimeOfLastChange)(IMoniker *self, IBindCtx *pbc, IMoniker *pmkToLeft, FILETIME *pFileTime);
    HRESULT (STDMETHODCALLTYPE *Inverse)(IMoniker *self, IMoniker **ppmk);
    HRESULT (STDMETHODCALLTYPE *CommonPrefixWith)(IMoniker *self, IMoniker *pmkOther, IMoniker **ppmkPrefix);
    HRESULT (STDMETHODCALLTYPE *RelativePathTo)(IMoniker *self, IMoniker *pmkOther, IMoniker **ppmkRelPath);
    HRESULT (STDMETHODCALLTYPE *GetDisplayName)(IMoniker *self, IBindCtx *pbc, IMoniker *pmkToLeft, LPOLESTR *ppszDisplayName);
    HRESULT (STDMETHODCALLTYPE *ParseDisplayName)(IMoniker *self, IBindCtx *pbc, IMoniker *pmkToLeft, LPOLESTR pszDisplayName, ULONG *pchEaten, IMoniker **ppmkOut);
    HRESULT (STDMETHODCALLTYPE *IsSystemMoniker)(IMoniker *self, DWORD *pdwMksys);
} IMonikerVtbl;
struct IMoniker { CONST_VTBL IMonikerVtbl *lpVtbl; };
typedef struct IBindCtxVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IBindCtx *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IBindCtx *self);
    ULONG (STDMETHODCALLTYPE *Release)(IBindCtx *self);
    HRESULT (STDMETHODCALLTYPE *RegisterObjectBound)(IBindCtx *self, IUnknown *punk);
    HRESULT (STDMETHODCALLTYPE *RevokeObjectBound)(IBindCtx *self, IUnknown *punk);
    HRESULT (STDMETHODCALLTYPE *ReleaseBoundObjects)(IBindCtx *self);
    HRESULT (STDMETHODCALLTYPE *SetBindOptions)(IBindCtx *self, void *pbindopts);
    HRESULT (STDMETHODCALLTYPE *GetBindOptions)(IBindCtx *self, void *pbindopts);
    HRESULT (STDMETHODCALLTYPE *GetRunningObjectTable)(IBindCtx *self, IRunningObjectTable **pprot);
    HRESULT (STDMETHODCALLTYPE *RegisterObjectParam)(IBindCtx *self, LPOLESTR pszKey, IUnknown *punk);
    HRESULT (STDMETHODCALLTYPE *GetObjectParam)(IBindCtx *self, LPOLESTR pszKey, IUnknown **ppunk);
    HRESULT (STDMETHODCALLTYPE *EnumObjectParam)(IBindCtx *self, IEnumString **ppenum);
    HRESULT (STDMETHODCALLTYPE *RevokeObjectParam)(IBindCtx *self, LPOLESTR pszKey);
} IBindCtxVtbl;
struct IBindCtx { CONST_VTBL IBindCtxVtbl *lpVtbl; };
typedef struct IRunningObjectTableVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IRunningObjectTable *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IRunningObjectTable *self);
    ULONG (STDMETHODCALLTYPE *Release)(IRunningObjectTable *self);
    HRESULT (STDMETHODCALLTYPE *Register)(IRunningObjectTable *self, DWORD grfFlags, IUnknown *punkObject, IMoniker *pmkObjectName, DWORD *pdwRegister);
    HRESULT (STDMETHODCALLTYPE *Revoke)(IRunningObjectTable *self, DWORD dwRegister);
    HRESULT (STDMETHODCALLTYPE *IsRunning)(IRunningObjectTable *self, IMoniker *pmkObjectName);
    HRESULT (STDMETHODCALLTYPE *GetObject)(IRunningObjectTable *self, IMoniker *pmkObjectName, IUnknown **ppunkObject);
    HRESULT (STDMETHODCALLTYPE *NoteChangeTime)(IRunningObjectTable *self, DWORD dwRegister, FILETIME *pfiletime);
    HRESULT (STDMETHODCALLTYPE *GetTimeOfLastChange)(IRunningObjectTable *self, IMoniker *pmkObjectName, FILETIME *pfiletime);
    HRESULT (STDMETHODCALLTYPE *EnumRunning)(IRunningObjectTable *self, IEnumMoniker **ppenumMoniker);
} IRunningObjectTableVtbl;
struct IRunningObjectTable { CONST_VTBL IRunningObjectTableVtbl *lpVtbl; };
typedef struct IEnumMonikerVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IEnumMoniker *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IEnumMoniker *self);
    ULONG (STDMETHODCALLTYPE *Release)(IEnumMoniker *self);
    HRESULT (STDMETHODCALLTYPE *Next)(IEnumMoniker *self, ULONG celt, IMoniker **rgelt, ULONG *pceltFetched);
    HRESULT (STDMETHODCALLTYPE *Skip)(IEnumMoniker *self, ULONG celt);
    HRESULT (STDMETHODCALLTYPE *Reset)(IEnumMoniker *self);
    HRESULT (STDMETHODCALLTYPE *Clone)(IEnumMoniker *self, IEnumMoniker **ppenum);
} IEnumMonikerVtbl;
struct IEnumMoniker { CONST_VTBL IEnumMonikerVtbl *lpVtbl; };
#endif
typedef IMoniker *LPMONIKER;
typedef IBindCtx *LPBINDCTX, *LPBC;
typedef IRunningObjectTable *LPRUNNINGOBJECTTABLE;
typedef IEnumMoniker *LPENUMMONIKER;
#define ROTFLAGS_REGISTRATIONKEEPSALIVE 0x1
#define ROTFLAGS_ALLOWANYCLIENT 0x2

typedef IMalloc *LPMALLOC;
typedef IStream *LPSTREAM;
typedef IStorage *LPSTORAGE;
typedef IDataObject *LPDATAOBJECT;
typedef IEnumFORMATETC *LPENUMFORMATETC;
typedef IEnumSTATDATA *LPENUMSTATDATA;
typedef IPersistFile *LPPERSISTFILE;
typedef IAdviseSink *LPADVISESINK;
/* For C: the interfaces that C programs implement or call. */
#ifndef __cplusplus
typedef struct IStreamVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IStream *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IStream *self);
    ULONG (STDMETHODCALLTYPE *Release)(IStream *self);
    HRESULT (STDMETHODCALLTYPE *Read)(IStream *self, void *pv, ULONG cb, ULONG *pcbRead);
    HRESULT (STDMETHODCALLTYPE *Write)(IStream *self, const void *pv, ULONG cb, ULONG *pcbWritten);
    HRESULT (STDMETHODCALLTYPE *Seek)(IStream *self, LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER *plibNewPosition);
    HRESULT (STDMETHODCALLTYPE *SetSize)(IStream *self, ULARGE_INTEGER libNewSize);
    HRESULT (STDMETHODCALLTYPE *CopyTo)(IStream *self, IStream *pstm, ULARGE_INTEGER cb, ULARGE_INTEGER *pcbRead, ULARGE_INTEGER *pcbWritten);
    HRESULT (STDMETHODCALLTYPE *Commit)(IStream *self, DWORD grfCommitFlags);
    HRESULT (STDMETHODCALLTYPE *Revert)(IStream *self);
    HRESULT (STDMETHODCALLTYPE *LockRegion)(IStream *self, ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType);
    HRESULT (STDMETHODCALLTYPE *UnlockRegion)(IStream *self, ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType);
    HRESULT (STDMETHODCALLTYPE *Stat)(IStream *self, STATSTG *pstatstg, DWORD grfStatFlag);
    HRESULT (STDMETHODCALLTYPE *Clone)(IStream *self, IStream **ppstm);
} IStreamVtbl;
struct IStream { const IStreamVtbl *lpVtbl; };
typedef struct IEnumFORMATETCVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IEnumFORMATETC *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IEnumFORMATETC *self);
    ULONG (STDMETHODCALLTYPE *Release)(IEnumFORMATETC *self);
    HRESULT (STDMETHODCALLTYPE *Next)(IEnumFORMATETC *self, ULONG celt, FORMATETC *rgelt, ULONG *pceltFetched);
    HRESULT (STDMETHODCALLTYPE *Skip)(IEnumFORMATETC *self, ULONG celt);
    HRESULT (STDMETHODCALLTYPE *Reset)(IEnumFORMATETC *self);
    HRESULT (STDMETHODCALLTYPE *Clone)(IEnumFORMATETC *self, IEnumFORMATETC **ppenum);
} IEnumFORMATETCVtbl;
struct IEnumFORMATETC { const IEnumFORMATETCVtbl *lpVtbl; };
typedef struct IDataObjectVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDataObject *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IDataObject *self);
    ULONG (STDMETHODCALLTYPE *Release)(IDataObject *self);
    HRESULT (STDMETHODCALLTYPE *GetData)(IDataObject *self, FORMATETC *pformatetcIn, STGMEDIUM *pmedium);
    HRESULT (STDMETHODCALLTYPE *GetDataHere)(IDataObject *self, FORMATETC *pformatetc, STGMEDIUM *pmedium);
    HRESULT (STDMETHODCALLTYPE *QueryGetData)(IDataObject *self, FORMATETC *pformatetc);
    HRESULT (STDMETHODCALLTYPE *GetCanonicalFormatEtc)(IDataObject *self, FORMATETC *pformatectIn, FORMATETC *pformatetcOut);
    HRESULT (STDMETHODCALLTYPE *SetData)(IDataObject *self, FORMATETC *pformatetc, STGMEDIUM *pmedium, BOOL fRelease);
    HRESULT (STDMETHODCALLTYPE *EnumFormatEtc)(IDataObject *self, DWORD dwDirection, IEnumFORMATETC **ppenumFormatEtc);
    HRESULT (STDMETHODCALLTYPE *DAdvise)(IDataObject *self, FORMATETC *pformatetc, DWORD advf, IAdviseSink *pAdvSink, DWORD *pdwConnection);
    HRESULT (STDMETHODCALLTYPE *DUnadvise)(IDataObject *self, DWORD dwConnection);
    HRESULT (STDMETHODCALLTYPE *EnumDAdvise)(IDataObject *self, IEnumSTATDATA **ppenumAdvise);
} IDataObjectVtbl;
struct IDataObject { const IDataObjectVtbl *lpVtbl; };
#endif
#endif
