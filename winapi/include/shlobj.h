#ifndef NT31_WINAPI_SHLOBJ_H
#define NT31_WINAPI_SHLOBJ_H
/* Header of later SDK versions: the shell folders and shell links. The
   functions that shell32.dll of Windows NT 3.51 has are looked up at run
   time (api/shlobj.txt); the others have replacements in
   nt31_winapi.c or fail. */
#include <ole2.h>
#include <shellapi.h>

typedef ULONG SFGAOF;

#pragma pack(push, 1)
typedef struct _SHITEMID {
    USHORT cb;
    BYTE abID[1];
} SHITEMID, *LPSHITEMID;
typedef struct _ITEMIDLIST {
    SHITEMID mkid;
} ITEMIDLIST, *LPITEMIDLIST;
#pragma pack(pop)
typedef const ITEMIDLIST *LPCITEMIDLIST;
typedef LPITEMIDLIST PIDLIST_ABSOLUTE, PIDLIST_RELATIVE, PITEMID_CHILD;
typedef LPCITEMIDLIST PCIDLIST_ABSOLUTE, PCUIDLIST_RELATIVE, PCUITEMID_CHILD;
typedef LPCITEMIDLIST *PCUITEMID_CHILD_ARRAY;

#define CSIDL_DESKTOP 0x0000
#define CSIDL_INTERNET 0x0001
#define CSIDL_PROGRAMS 0x0002
#define CSIDL_CONTROLS 0x0003
#define CSIDL_PRINTERS 0x0004
#define CSIDL_PERSONAL 0x0005
#define CSIDL_MYDOCUMENTS CSIDL_PERSONAL
#define CSIDL_FAVORITES 0x0006
#define CSIDL_STARTUP 0x0007
#define CSIDL_RECENT 0x0008
#define CSIDL_SENDTO 0x0009
#define CSIDL_BITBUCKET 0x000a
#define CSIDL_STARTMENU 0x000b
#define CSIDL_MYMUSIC 0x000d
#define CSIDL_MYVIDEO 0x000e
#define CSIDL_DESKTOPDIRECTORY 0x0010
#define CSIDL_DRIVES 0x0011
#define CSIDL_NETWORK 0x0012
#define CSIDL_NETHOOD 0x0013
#define CSIDL_FONTS 0x0014
#define CSIDL_TEMPLATES 0x0015
#define CSIDL_COMMON_STARTMENU 0x0016
#define CSIDL_COMMON_PROGRAMS 0x0017
#define CSIDL_COMMON_STARTUP 0x0018
#define CSIDL_COMMON_DESKTOPDIRECTORY 0x0019
#define CSIDL_APPDATA 0x001a
#define CSIDL_PRINTHOOD 0x001b
#define CSIDL_LOCAL_APPDATA 0x001c
#define CSIDL_ALTSTARTUP 0x001d
#define CSIDL_COMMON_ALTSTARTUP 0x001e
#define CSIDL_COMMON_FAVORITES 0x001f
#define CSIDL_INTERNET_CACHE 0x0020
#define CSIDL_COOKIES 0x0021
#define CSIDL_HISTORY 0x0022
#define CSIDL_COMMON_APPDATA 0x0023
#define CSIDL_WINDOWS 0x0024
#define CSIDL_SYSTEM 0x0025
#define CSIDL_PROGRAM_FILES 0x0026
#define CSIDL_MYPICTURES 0x0027
#define CSIDL_PROFILE 0x0028
#define CSIDL_PROGRAM_FILES_COMMON 0x002b
#define CSIDL_COMMON_DOCUMENTS 0x002e
#define CSIDL_FLAG_CREATE 0x8000
#define CSIDL_FLAG_MASK 0xFF00

#define SHGFP_TYPE_CURRENT 0
#define SHGFP_TYPE_DEFAULT 1

typedef int(CALLBACK *BFFCALLBACK)(HWND window, UINT message, LPARAM parameter, LPARAM data);
typedef struct _browseinfoA {
    HWND hwndOwner;
    LPCITEMIDLIST pidlRoot;
    LPSTR pszDisplayName;
    LPCSTR lpszTitle;
    UINT ulFlags;
    BFFCALLBACK lpfn;
    LPARAM lParam;
    int iImage;
} BROWSEINFOA, *PBROWSEINFOA, *LPBROWSEINFOA;
typedef struct _browseinfoW {
    HWND hwndOwner;
    LPCITEMIDLIST pidlRoot;
    LPWSTR pszDisplayName;
    LPCWSTR lpszTitle;
    UINT ulFlags;
    BFFCALLBACK lpfn;
    LPARAM lParam;
    int iImage;
} BROWSEINFOW, *PBROWSEINFOW, *LPBROWSEINFOW;
#define BIF_RETURNONLYFSDIRS 0x0001
#define BIF_DONTGOBELOWDOMAIN 0x0002
#define BIF_STATUSTEXT 0x0004
#define BIF_RETURNFSANCESTORS 0x0008
#define BIF_EDITBOX 0x0010
#define BIF_NEWDIALOGSTYLE 0x0040
#define BIF_USENEWUI (BIF_NEWDIALOGSTYLE | BIF_EDITBOX)
#define BFFM_INITIALIZED 1
#define BFFM_SELCHANGED 2
#define BFFM_SETSTATUSTEXTA (WM_USER + 100)
#define BFFM_ENABLEOK (WM_USER + 101)
#define BFFM_SETSELECTIONA (WM_USER + 102)
#define BFFM_SETSELECTIONW (WM_USER + 103)
#define BFFM_SETSTATUSTEXTW (WM_USER + 104)

#define SHARD_PIDL 0x00000001L
#define SHARD_PATHA 0x00000002L
#define SHARD_PATHW 0x00000003L
#define SHCNE_ASSOCCHANGED 0x08000000L
#define SHCNE_UPDATEITEM 0x00002000L
#define SHCNF_IDLIST 0x0000
#define SHCNF_PATHW 0x0005
#define SHCNF_FLUSH 0x1000

/* Known folders of Windows Vista and later: not known here. */
typedef GUID KNOWNFOLDERID;
#ifdef __cplusplus
#define REFKNOWNFOLDERID const KNOWNFOLDERID &
#else
#define REFKNOWNFOLDERID const KNOWNFOLDERID *
#endif
typedef enum KNOWN_FOLDER_FLAG {
    KF_FLAG_DEFAULT = 0x00000000,
    KF_FLAG_NO_APPCONTAINER_REDIRECTION = 0x00010000,
    KF_FLAG_CREATE = 0x00008000,
    KF_FLAG_DONT_VERIFY = 0x00004000,
    KF_FLAG_DONT_UNEXPAND = 0x00002000,
    KF_FLAG_NO_ALIAS = 0x00001000,
    KF_FLAG_INIT = 0x00000800,
    KF_FLAG_DEFAULT_PATH = 0x00000400,
    KF_FLAG_NOT_PARENT_RELATIVE = 0x00000200,
    KF_FLAG_SIMPLE_IDLIST = 0x00000100,
    KF_FLAG_ALIAS_ONLY = 0x80000000
} KNOWN_FOLDER_FLAG;
DEFINE_GUID(FOLDERID_DocumentsLibrary, 0x7B0DB17D, 0x9CD2, 0x4A93, 0x97, 0x33, 0x46, 0xCC, 0x89, 0x02, 0x2E, 0x7C);
DEFINE_GUID(FOLDERID_MusicLibrary, 0x2112AB0A, 0xC86A, 0x4FFE, 0xA3, 0x68, 0x0D, 0xE9, 0x6E, 0x47, 0x01, 0x2E);
DEFINE_GUID(FOLDERID_PicturesLibrary, 0xA990AE9F, 0xA03B, 0x4E80, 0x94, 0xBC, 0x99, 0x12, 0xD7, 0x50, 0x41, 0x04);
DEFINE_GUID(FOLDERID_VideosLibrary, 0x491E922F, 0x5643, 0x4AF4, 0xA7, 0xEB, 0x4E, 0x7A, 0x13, 0x8D, 0x81, 0x74);
DEFINE_GUID(FOLDERID_Downloads, 0x374DE290, 0x123F, 0x4565, 0x91, 0x64, 0x39, 0xC4, 0x92, 0x5E, 0x46, 0x7B);
DEFINE_GUID(FOLDERID_LocalAppDataLow, 0xA520A1A4, 0x1780, 0x4FF6, 0xBD, 0x18, 0x16, 0x73, 0x43, 0xC5, 0xAF, 0x16);
DEFINE_GUID(FOLDERID_RoamingAppData, 0x3EB685DB, 0x65F9, 0x4CF6, 0xA0, 0x3A, 0xE3, 0xEF, 0x65, 0x72, 0x9F, 0x3D);
DEFINE_GUID(FOLDERID_LocalAppData, 0xF1B32785, 0x6FBA, 0x4FCF, 0x9D, 0x55, 0x7B, 0x8E, 0x7F, 0x15, 0x70, 0x91);
DEFINE_GUID(FOLDERID_Profile, 0x5E6C858F, 0x0E22, 0x4760, 0x9A, 0xFE, 0xEA, 0x33, 0x17, 0xB6, 0x71, 0x73);

/* Shell links. */
DEFINE_GUID(CLSID_ShellLink, 0x00021401, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IShellLinkA, 0x000214EE, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IShellLinkW, 0x000214F9, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
#define SLR_NO_UI 0x0001
#define SLR_ANY_MATCH 0x0002
#define SLR_UPDATE 0x0004
#define SLR_NOUPDATE 0x0008
#define SLR_NOSEARCH 0x0010
#define SLR_NOTRACK 0x0020
#define SLR_NOLINKINFO 0x0040
#define SLGP_SHORTPATH 0x0001
#define SLGP_UNCPRIORITY 0x0002
#define SLGP_RAWPATH 0x0004

#ifdef __cplusplus
MIDL_INTERFACE("000214F9-0000-0000-C000-000000000046") IShellLinkW : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetPath(LPWSTR pszFile, int cch, WIN32_FIND_DATAW *pfd, DWORD fFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetIDList(LPITEMIDLIST *ppidl) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetIDList(LPCITEMIDLIST pidl) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDescription(LPWSTR pszName, int cch) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDescription(LPCWSTR pszName) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetWorkingDirectory(LPWSTR pszDir, int cch) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetWorkingDirectory(LPCWSTR pszDir) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetArguments(LPWSTR pszArgs, int cch) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetArguments(LPCWSTR pszArgs) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetHotkey(WORD *pwHotkey) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetHotkey(WORD wHotkey) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetShowCmd(int *piShowCmd) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetShowCmd(int iShowCmd) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetIconLocation(LPWSTR pszIconPath, int cch, int *piIcon) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetIconLocation(LPCWSTR pszIconPath, int iIcon) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetRelativePath(LPCWSTR pszPathRel, DWORD dwReserved) = 0;
    virtual HRESULT STDMETHODCALLTYPE Resolve(HWND hwnd, DWORD fFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPath(LPCWSTR pszFile) = 0;
};
#else
typedef struct IShellLinkW IShellLinkW;
typedef struct IShellLinkWVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IShellLinkW *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IShellLinkW *self);
    ULONG (STDMETHODCALLTYPE *Release)(IShellLinkW *self);
    HRESULT (STDMETHODCALLTYPE *GetPath)(IShellLinkW *self, LPWSTR pszFile, int cch, WIN32_FIND_DATAW *pfd, DWORD fFlags);
    HRESULT (STDMETHODCALLTYPE *GetIDList)(IShellLinkW *self, LPITEMIDLIST *ppidl);
    HRESULT (STDMETHODCALLTYPE *SetIDList)(IShellLinkW *self, LPCITEMIDLIST pidl);
    HRESULT (STDMETHODCALLTYPE *GetDescription)(IShellLinkW *self, LPWSTR pszName, int cch);
    HRESULT (STDMETHODCALLTYPE *SetDescription)(IShellLinkW *self, LPCWSTR pszName);
    HRESULT (STDMETHODCALLTYPE *GetWorkingDirectory)(IShellLinkW *self, LPWSTR pszDir, int cch);
    HRESULT (STDMETHODCALLTYPE *SetWorkingDirectory)(IShellLinkW *self, LPCWSTR pszDir);
    HRESULT (STDMETHODCALLTYPE *GetArguments)(IShellLinkW *self, LPWSTR pszArgs, int cch);
    HRESULT (STDMETHODCALLTYPE *SetArguments)(IShellLinkW *self, LPCWSTR pszArgs);
    HRESULT (STDMETHODCALLTYPE *GetHotkey)(IShellLinkW *self, WORD *pwHotkey);
    HRESULT (STDMETHODCALLTYPE *SetHotkey)(IShellLinkW *self, WORD wHotkey);
    HRESULT (STDMETHODCALLTYPE *GetShowCmd)(IShellLinkW *self, int *piShowCmd);
    HRESULT (STDMETHODCALLTYPE *SetShowCmd)(IShellLinkW *self, int iShowCmd);
    HRESULT (STDMETHODCALLTYPE *GetIconLocation)(IShellLinkW *self, LPWSTR pszIconPath, int cch, int *piIcon);
    HRESULT (STDMETHODCALLTYPE *SetIconLocation)(IShellLinkW *self, LPCWSTR pszIconPath, int iIcon);
    HRESULT (STDMETHODCALLTYPE *SetRelativePath)(IShellLinkW *self, LPCWSTR pszPathRel, DWORD dwReserved);
    HRESULT (STDMETHODCALLTYPE *Resolve)(IShellLinkW *self, HWND hwnd, DWORD fFlags);
    HRESULT (STDMETHODCALLTYPE *SetPath)(IShellLinkW *self, LPCWSTR pszFile);
} IShellLinkWVtbl;
struct IShellLinkW { const IShellLinkWVtbl *lpVtbl; };
#endif
#define SLR_NO_UI 0x0001
#define SLR_ANY_MATCH 0x0002
#define SLR_UPDATE 0x0004
#define SLR_NOUPDATE 0x0008
#define SLR_NOSEARCH 0x0010
#define SLR_NOTRACK 0x0020
#define SLR_NOLINKINFO 0x0040
#define SLGP_SHORTPATH 0x0001
#define SLGP_UNCPRIORITY 0x0002
#define SLGP_RAWPATH 0x0004

#ifdef __cplusplus
MIDL_INTERFACE("000214EE-0000-0000-C000-000000000046") IShellLinkA : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetPath(LPSTR pszFile, int cch, WIN32_FIND_DATAA *pfd, DWORD fFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetIDList(LPITEMIDLIST *ppidl) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetIDList(LPCITEMIDLIST pidl) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDescription(LPSTR pszName, int cch) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDescription(LPCSTR pszName) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetWorkingDirectory(LPSTR pszDir, int cch) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetWorkingDirectory(LPCSTR pszDir) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetArguments(LPSTR pszArgs, int cch) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetArguments(LPCSTR pszArgs) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetHotkey(WORD *pwHotkey) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetHotkey(WORD wHotkey) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetShowCmd(int *piShowCmd) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetShowCmd(int iShowCmd) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetIconLocation(LPSTR pszIconPath, int cch, int *piIcon) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetIconLocation(LPCSTR pszIconPath, int iIcon) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetRelativePath(LPCSTR pszPathRel, DWORD dwReserved) = 0;
    virtual HRESULT STDMETHODCALLTYPE Resolve(HWND hwnd, DWORD fFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPath(LPCSTR pszFile) = 0;
};
#else
typedef struct IShellLinkA IShellLinkA;
typedef struct IShellLinkAVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IShellLinkA *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IShellLinkA *self);
    ULONG (STDMETHODCALLTYPE *Release)(IShellLinkA *self);
    HRESULT (STDMETHODCALLTYPE *GetPath)(IShellLinkA *self, LPSTR pszFile, int cch, WIN32_FIND_DATAA *pfd, DWORD fFlags);
    HRESULT (STDMETHODCALLTYPE *GetIDList)(IShellLinkA *self, LPITEMIDLIST *ppidl);
    HRESULT (STDMETHODCALLTYPE *SetIDList)(IShellLinkA *self, LPCITEMIDLIST pidl);
    HRESULT (STDMETHODCALLTYPE *GetDescription)(IShellLinkA *self, LPSTR pszName, int cch);
    HRESULT (STDMETHODCALLTYPE *SetDescription)(IShellLinkA *self, LPCSTR pszName);
    HRESULT (STDMETHODCALLTYPE *GetWorkingDirectory)(IShellLinkA *self, LPSTR pszDir, int cch);
    HRESULT (STDMETHODCALLTYPE *SetWorkingDirectory)(IShellLinkA *self, LPCSTR pszDir);
    HRESULT (STDMETHODCALLTYPE *GetArguments)(IShellLinkA *self, LPSTR pszArgs, int cch);
    HRESULT (STDMETHODCALLTYPE *SetArguments)(IShellLinkA *self, LPCSTR pszArgs);
    HRESULT (STDMETHODCALLTYPE *GetHotkey)(IShellLinkA *self, WORD *pwHotkey);
    HRESULT (STDMETHODCALLTYPE *SetHotkey)(IShellLinkA *self, WORD wHotkey);
    HRESULT (STDMETHODCALLTYPE *GetShowCmd)(IShellLinkA *self, int *piShowCmd);
    HRESULT (STDMETHODCALLTYPE *SetShowCmd)(IShellLinkA *self, int iShowCmd);
    HRESULT (STDMETHODCALLTYPE *GetIconLocation)(IShellLinkA *self, LPSTR pszIconPath, int cch, int *piIcon);
    HRESULT (STDMETHODCALLTYPE *SetIconLocation)(IShellLinkA *self, LPCSTR pszIconPath, int iIcon);
    HRESULT (STDMETHODCALLTYPE *SetRelativePath)(IShellLinkA *self, LPCSTR pszPathRel, DWORD dwReserved);
    HRESULT (STDMETHODCALLTYPE *Resolve)(IShellLinkA *self, HWND hwnd, DWORD fFlags);
    HRESULT (STDMETHODCALLTYPE *SetPath)(IShellLinkA *self, LPCSTR pszFile);
} IShellLinkAVtbl;
struct IShellLinkA { const IShellLinkAVtbl *lpVtbl; };
#endif
#ifdef UNICODE
#define IShellLink IShellLinkW
#define IID_IShellLink IID_IShellLinkW
#else
#define IShellLink IShellLinkA
#define IID_IShellLink IID_IShellLinkA
#endif
#ifdef UNICODE
#define IShellLink IShellLinkW
#define IID_IShellLink IID_IShellLinkW
#endif

/* The folder interface of the shell of Windows 95: for C only; the
   function that gives the desktop folder fails on Windows NT 3.x. */
DEFINE_GUID(IID_IShellFolder, 0x000214E6, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
#ifndef STRRET_WSTR
#define STRRET_WSTR 0
#define STRRET_OFFSET 1
#define STRRET_CSTR 2
typedef struct _STRRET {
    UINT uType;
    union {
        LPWSTR pOleStr;
        UINT uOffset;
        char cStr[MAX_PATH];
    } DUMMYUNIONNAME;
} STRRET, *LPSTRRET;
#endif
#define SHGDN_NORMAL 0x0000
#define SHGDN_INFOLDER 0x0001
#define SHGDN_FOREDITING 0x1000
#define SHGDN_FORADDRESSBAR 0x4000
#define SHGDN_FORPARSING 0x8000
#define SHCONTF_FOLDERS 0x0020
#define SHCONTF_NONFOLDERS 0x0040
#define SHCONTF_INCLUDEHIDDEN 0x0080
#define SFGAO_CANCOPY 0x00000001L
#define SFGAO_CANMOVE 0x00000002L
#define SFGAO_CANLINK 0x00000004L
#define SFGAO_CANRENAME 0x00000010L
#define SFGAO_CANDELETE 0x00000020L
#define SFGAO_HASPROPSHEET 0x00000040L
#define SFGAO_LINK 0x00010000L
#define SFGAO_SHARE 0x00020000L
#define SFGAO_READONLY 0x00040000L
#define SFGAO_HIDDEN 0x00080000L
#define SFGAO_FILESYSANCESTOR 0x10000000L
#define SFGAO_FOLDER 0x20000000L
#define SFGAO_FILESYSTEM 0x40000000L
#define SFGAO_HASSUBFOLDER 0x80000000L
DEFINE_GUID(IID_IEnumIDList, 0x000214F2, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
#ifdef __cplusplus
MIDL_INTERFACE("000214F2-0000-0000-C000-000000000046") IEnumIDList : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Next(ULONG celt, LPITEMIDLIST *rgelt, ULONG *pceltFetched) = 0;
    virtual HRESULT STDMETHODCALLTYPE Skip(ULONG celt) = 0;
    virtual HRESULT STDMETHODCALLTYPE Reset(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE Clone(IEnumIDList **ppenum) = 0;
};
MIDL_INTERFACE("000214E6-0000-0000-C000-000000000046") IShellFolder : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE ParseDisplayName(HWND hwnd, IBindCtx *pbc, LPWSTR pszDisplayName,
                                                       ULONG *pchEaten, LPITEMIDLIST *ppidl,
                                                       ULONG *pdwAttributes) = 0;
    virtual HRESULT STDMETHODCALLTYPE EnumObjects(HWND hwnd, DWORD grfFlags, IEnumIDList **ppenumIDList) = 0;
    virtual HRESULT STDMETHODCALLTYPE BindToObject(LPCITEMIDLIST pidl, IBindCtx *pbc, REFIID riid, void **ppv) = 0;
    virtual HRESULT STDMETHODCALLTYPE BindToStorage(LPCITEMIDLIST pidl, IBindCtx *pbc, REFIID riid, void **ppv) = 0;
    virtual HRESULT STDMETHODCALLTYPE CompareIDs(LPARAM lParam, LPCITEMIDLIST pidl1, LPCITEMIDLIST pidl2) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateViewObject(HWND hwndOwner, REFIID riid, void **ppv) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAttributesOf(UINT cidl, LPCITEMIDLIST *apidl, ULONG *rgfInOut) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUIObjectOf(HWND hwndOwner, UINT cidl, LPCITEMIDLIST *apidl, REFIID riid,
                                                    UINT *rgfReserved, void **ppv) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDisplayNameOf(LPCITEMIDLIST pidl, DWORD uFlags, STRRET *pName) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetNameOf(HWND hwnd, LPCITEMIDLIST pidl, LPCWSTR pszName, DWORD uFlags,
                                                LPITEMIDLIST *ppidlOut) = 0;
};
#else
typedef struct IShellFolder IShellFolder;
typedef struct IEnumIDList IEnumIDList;
typedef struct IShellFolderVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IShellFolder *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IShellFolder *self);
    ULONG (STDMETHODCALLTYPE *Release)(IShellFolder *self);
    HRESULT (STDMETHODCALLTYPE *ParseDisplayName)(IShellFolder *self, HWND hwnd, IBindCtx *pbc, LPWSTR pszDisplayName, ULONG *pchEaten, LPITEMIDLIST *ppidl, ULONG *pdwAttributes);
    HRESULT (STDMETHODCALLTYPE *EnumObjects)(IShellFolder *self, HWND hwnd, DWORD grfFlags, IEnumIDList **ppenumIDList);
    HRESULT (STDMETHODCALLTYPE *BindToObject)(IShellFolder *self, LPCITEMIDLIST pidl, IBindCtx *pbc, REFIID riid, void **ppv);
    HRESULT (STDMETHODCALLTYPE *BindToStorage)(IShellFolder *self, LPCITEMIDLIST pidl, IBindCtx *pbc, REFIID riid, void **ppv);
    HRESULT (STDMETHODCALLTYPE *CompareIDs)(IShellFolder *self, LPARAM lParam, LPCITEMIDLIST pidl1, LPCITEMIDLIST pidl2);
    HRESULT (STDMETHODCALLTYPE *CreateViewObject)(IShellFolder *self, HWND hwndOwner, REFIID riid, void **ppv);
    HRESULT (STDMETHODCALLTYPE *GetAttributesOf)(IShellFolder *self, UINT cidl, LPCITEMIDLIST *apidl, ULONG *rgfInOut);
    HRESULT (STDMETHODCALLTYPE *GetUIObjectOf)(IShellFolder *self, HWND hwndOwner, UINT cidl, LPCITEMIDLIST *apidl, REFIID riid, UINT *rgfReserved, void **ppv);
    HRESULT (STDMETHODCALLTYPE *GetDisplayNameOf)(IShellFolder *self, LPCITEMIDLIST pidl, DWORD uFlags, STRRET *pName);
    HRESULT (STDMETHODCALLTYPE *SetNameOf)(IShellFolder *self, HWND hwnd, LPCITEMIDLIST pidl, LPCWSTR pszName, DWORD uFlags, LPITEMIDLIST *ppidlOut);
} IShellFolderVtbl;
struct IShellFolder { CONST_VTBL IShellFolderVtbl *lpVtbl; };
#endif
typedef IShellFolder *LPSHELLFOLDER;

/* Context menus and shell extensions of Windows 95. */
DEFINE_GUID(IID_IContextMenu, 0x000214E4, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IContextMenu2, 0x000214F4, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
DEFINE_GUID(IID_IShellExtInit, 0x000214E8, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
#define CMF_NORMAL 0x00000000
#define CMF_DEFAULTONLY 0x00000001
#define CMF_VERBSONLY 0x00000002
#define CMF_EXPLORE 0x00000004
#define CMF_NOVERBS 0x00000008
#define CMF_CANRENAME 0x00000010
#define CMF_NODEFAULT 0x00000020
#define CMF_INCLUDESTATIC 0x00000040
#define CMF_EXTENDEDVERBS 0x00000100
#define CMF_RESERVED 0xffff0000
#define GCS_VERBA 0x00000000
#define GCS_HELPTEXTA 0x00000001
#define GCS_VALIDATEA 0x00000002
#define GCS_VERBW 0x00000004
#define GCS_HELPTEXTW 0x00000005
#define GCS_VALIDATEW 0x00000006
#define GCS_UNICODE 0x00000004
#define CMIC_MASK_HOTKEY 0x00000020
#define CMIC_MASK_ICON 0x00000010
#define CMIC_MASK_FLAG_NO_UI 0x00000400
#define CMIC_MASK_UNICODE 0x00004000
#define CMIC_MASK_NO_CONSOLE 0x00008000
#define CMIC_MASK_ASYNCOK 0x00100000
#define CMIC_MASK_SHIFT_DOWN 0x10000000
#define CMIC_MASK_CONTROL_DOWN 0x40000000
#define CMIC_MASK_PTINVOKE 0x20000000
typedef struct _CMINVOKECOMMANDINFO {
    DWORD cbSize;
    DWORD fMask;
    HWND hwnd;
    LPCSTR lpVerb;
    LPCSTR lpParameters;
    LPCSTR lpDirectory;
    int nShow;
    DWORD dwHotKey;
    HANDLE hIcon;
} CMINVOKECOMMANDINFO, *LPCMINVOKECOMMANDINFO;
typedef const CMINVOKECOMMANDINFO *PCCMINVOKECOMMANDINFO;
typedef struct _CMInvokeCommandInfoEx {
    DWORD cbSize;
    DWORD fMask;
    HWND hwnd;
    LPCSTR lpVerb;
    LPCSTR lpParameters;
    LPCSTR lpDirectory;
    int nShow;
    DWORD dwHotKey;
    HANDLE hIcon;
    LPCSTR lpTitle;
    LPCWSTR lpVerbW;
    LPCWSTR lpParametersW;
    LPCWSTR lpDirectoryW;
    LPCWSTR lpTitleW;
    POINT ptInvoke;
} CMINVOKECOMMANDINFOEX, *LPCMINVOKECOMMANDINFOEX;
#ifdef __cplusplus
MIDL_INTERFACE("000214E4-0000-0000-C000-000000000046") IContextMenu : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE QueryContextMenu(HMENU hmenu, UINT indexMenu, UINT idCmdFirst, UINT idCmdLast,
                                                       UINT uFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE InvokeCommand(LPCMINVOKECOMMANDINFO pici) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCommandString(UINT_PTR idCmd, UINT uType, UINT *pReserved, LPSTR pszName,
                                                       UINT cchMax) = 0;
};
MIDL_INTERFACE("000214F4-0000-0000-C000-000000000046") IContextMenu2 : public IContextMenu {
    virtual HRESULT STDMETHODCALLTYPE HandleMenuMsg(UINT uMsg, WPARAM wParam, LPARAM lParam) = 0;
};
MIDL_INTERFACE("000214E8-0000-0000-C000-000000000046") IShellExtInit : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Initialize(LPCITEMIDLIST pidlFolder, IDataObject *pdtobj, HKEY hkeyProgID) = 0;
};
#else
typedef struct IContextMenu IContextMenu;
typedef struct IContextMenu2 IContextMenu2;
typedef struct IShellExtInit IShellExtInit;
#endif
typedef IContextMenu *LPCONTEXTMENU;
typedef IShellExtInit *LPSHELLEXTINIT;

#ifdef __cplusplus
extern "C" {
#endif
BOOL WINAPI nt31_SHGetSpecialFolderPathW(HWND owner, LPWSTR path, int folder, BOOL create);
BOOL WINAPI nt31_SHGetSpecialFolderPathA(HWND owner, LPSTR path, int folder, BOOL create);
HRESULT WINAPI nt31_folder_path_w(HWND owner, int folder, HANDLE token, DWORD flags, LPWSTR path);
HRESULT WINAPI nt31_folder_path_a(HWND owner, int folder, HANDLE token, DWORD flags, LPSTR path);
/* The folder dialog for a system without SHBrowseForFolder. */
LPITEMIDLIST WINAPI nt31_browse_for_folder_w(LPBROWSEINFOW info);
LPITEMIDLIST WINAPI nt31_browse_for_folder_a(LPBROWSEINFOA info);
BOOL WINAPI nt31_path_from_id_list_w(LPCITEMIDLIST list, LPWSTR path);
BOOL WINAPI nt31_path_from_id_list_a(LPCITEMIDLIST list, LPSTR path);
#ifdef __cplusplus
}
#endif
#define SHGetSpecialFolderPathW nt31_SHGetSpecialFolderPathW
#define SHGetSpecialFolderPathA nt31_SHGetSpecialFolderPathA
#include <nt31_winapi_shims_shlobj.h>
#ifdef UNICODE
#define SHGetSpecialFolderPath nt31_SHGetSpecialFolderPathW
#define BROWSEINFO BROWSEINFOW
#define PBROWSEINFO PBROWSEINFOW
#define LPBROWSEINFO LPBROWSEINFOW
#define BFFM_SETSELECTION BFFM_SETSELECTIONW
#define BFFM_SETSTATUSTEXT BFFM_SETSTATUSTEXTW
#else
#define SHGetSpecialFolderPath nt31_SHGetSpecialFolderPathA
#define BROWSEINFO BROWSEINFOA
#define PBROWSEINFO PBROWSEINFOA
#define LPBROWSEINFO LPBROWSEINFOA
#define BFFM_SETSELECTION BFFM_SETSELECTIONA
#define BFFM_SETSTATUSTEXT BFFM_SETSTATUSTEXTA
#endif

/* Functions of Windows 2000 and later without a counterpart here: they
   fail. */
#define SHParseDisplayName(name, context, list, attributes, result) ((void)(name), *(list) = NULL, (HRESULT)0x80004001L)
#define SHOpenFolderAndSelectItems(folder, count, items, flags) ((void)(folder), (HRESULT)0x80004001L)
#define ILCreateFromPathW(path) ((void)(path), (LPITEMIDLIST)NULL)
/* Clipboard formats and data structures of the shell (Windows 95). */
#define CFSTR_SHELLIDLIST TEXT("Shell IDList Array")
#define CFSTR_FILEDESCRIPTORA TEXT("FileGroupDescriptor")
#define CFSTR_FILEDESCRIPTORW TEXT("FileGroupDescriptorW")
#define CFSTR_FILECONTENTS TEXT("FileContents")
#define CFSTR_FILENAMEA TEXT("FileName")
#define CFSTR_FILENAMEW TEXT("FileNameW")
#define CFSTR_INETURLA TEXT("UniformResourceLocator")
#define CFSTR_INETURLW TEXT("UniformResourceLocatorW")
#define CFSTR_SHELLURL CFSTR_INETURLA
#define CFSTR_PREFERREDDROPEFFECT TEXT("Preferred DropEffect")
#define CFSTR_PERFORMEDDROPEFFECT TEXT("Performed DropEffect")
#ifdef UNICODE
#define CFSTR_FILEDESCRIPTOR CFSTR_FILEDESCRIPTORW
#define CFSTR_INETURL CFSTR_INETURLW
#else
#define CFSTR_FILEDESCRIPTOR CFSTR_FILEDESCRIPTORA
#define CFSTR_INETURL CFSTR_INETURLA
#endif
#define FD_CLSID 0x00000001
#define FD_SIZEPOINT 0x00000002
#define FD_ATTRIBUTES 0x00000004
#define FD_CREATETIME 0x00000008
#define FD_ACCESSTIME 0x00000010
#define FD_WRITESTIME 0x00000020
#define FD_FILESIZE 0x00000040
#define FD_PROGRESSUI 0x00004000
#define FD_LINKUI 0x00008000
#pragma pack(push, 1)
typedef struct _FILEDESCRIPTORA {
    DWORD dwFlags;
    CLSID clsid;
    SIZEL sizel;
    POINTL pointl;
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    CHAR cFileName[MAX_PATH];
} FILEDESCRIPTORA, *LPFILEDESCRIPTORA;
typedef struct _FILEDESCRIPTORW {
    DWORD dwFlags;
    CLSID clsid;
    SIZEL sizel;
    POINTL pointl;
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    WCHAR cFileName[MAX_PATH];
} FILEDESCRIPTORW, *LPFILEDESCRIPTORW;
typedef struct _FILEGROUPDESCRIPTORA {
    UINT cItems;
    FILEDESCRIPTORA fgd[1];
} FILEGROUPDESCRIPTORA, *LPFILEGROUPDESCRIPTORA;
typedef struct _FILEGROUPDESCRIPTORW {
    UINT cItems;
    FILEDESCRIPTORW fgd[1];
} FILEGROUPDESCRIPTORW, *LPFILEGROUPDESCRIPTORW;
typedef struct _DROPFILES {
    DWORD pFiles;
    POINT pt;
    BOOL fNC;
    BOOL fWide;
} DROPFILES, *LPDROPFILES;
#pragma pack(pop)
#ifdef UNICODE
typedef FILEDESCRIPTORW FILEDESCRIPTOR, *LPFILEDESCRIPTOR;
typedef FILEGROUPDESCRIPTORW FILEGROUPDESCRIPTOR, *LPFILEGROUPDESCRIPTOR;
#else
typedef FILEDESCRIPTORA FILEDESCRIPTOR, *LPFILEDESCRIPTOR;
typedef FILEGROUPDESCRIPTORA FILEGROUPDESCRIPTOR, *LPFILEGROUPDESCRIPTOR;
#endif

/* Drag images of the shell (Windows 2000): CoCreateInstance fails on
   Windows NT 3.x. */
DEFINE_GUID(CLSID_DragDropHelper, 0x4657278a, 0x411b, 0x11d2, 0x83, 0x9a, 0x00, 0xc0, 0x4f, 0xd9, 0x18, 0xd0);
DEFINE_GUID(IID_IDropTargetHelper, 0x4657278b, 0x411b, 0x11d2, 0x83, 0x9a, 0x00, 0xc0, 0x4f, 0xd9, 0x18, 0xd0);
DEFINE_GUID(IID_IDragSourceHelper, 0xde5bf786, 0x477a, 0x11d2, 0x83, 0x9d, 0x00, 0xc0, 0x4f, 0xd9, 0x18, 0xd0);
typedef struct {
    SIZE sizeDragImage;
    POINT ptOffset;
    HBITMAP hbmpDragImage;
    COLORREF crColorKey;
} SHDRAGIMAGE, *LPSHDRAGIMAGE;
#ifdef __cplusplus
MIDL_INTERFACE("4657278B-411B-11d2-839A-00C04FD918D0") IDropTargetHelper : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE DragEnter(HWND hwndTarget, IDataObject *pDataObject, POINT *ppt,
                                                DWORD dwEffect) = 0;
    virtual HRESULT STDMETHODCALLTYPE DragLeave(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE DragOver(POINT *ppt, DWORD dwEffect) = 0;
    virtual HRESULT STDMETHODCALLTYPE Drop(IDataObject *pDataObject, POINT *ppt, DWORD dwEffect) = 0;
    virtual HRESULT STDMETHODCALLTYPE Show(BOOL fShow) = 0;
};
MIDL_INTERFACE("DE5BF786-477A-11d2-839D-00C04FD918D0") IDragSourceHelper : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE InitializeFromBitmap(LPSHDRAGIMAGE pshdi, IDataObject *pDataObject) = 0;
    virtual HRESULT STDMETHODCALLTYPE InitializeFromWindow(HWND hwnd, POINT *ppt, IDataObject *pDataObject) = 0;
};
#endif

#define ILFree(list) ((void)(list))
#ifdef __cplusplus
extern "C"
#endif
int WINAPI nt31_SHCreateDirectoryExW(HWND owner, LPCWSTR path, const SECURITY_ATTRIBUTES *security);
#ifdef __cplusplus
extern "C"
#endif
int WINAPI nt31_SHCreateDirectory(HWND owner, LPCWSTR path);
#define SHCreateDirectoryExW nt31_SHCreateDirectoryExW
#define SHCreateDirectory nt31_SHCreateDirectory
#ifdef UNICODE
#define SHCreateDirectoryEx nt31_SHCreateDirectoryExW
#endif
#endif
#include <shobjidl.h>
