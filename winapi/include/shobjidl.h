#ifndef NT31_WINAPI_SHOBJIDL_H
#define NT31_WINAPI_SHOBJIDL_H
/* Header of later SDK versions: shell interfaces of Windows XP to
   Windows 7 (shell items, libraries, the taskbar). Windows NT 3.x has no
   object of these classes: CoCreateInstance fails, and the callers use
   their other path. The declarations are here for the compiler. */
#include <shlobj.h>
#include <commctrl.h>

DEFINE_GUID(IID_IShellItem, 0x43826d1e, 0xe718, 0x42ee, 0xbc, 0x55, 0xa1, 0xe2, 0x61, 0xc3, 0x7b, 0xfe);
DEFINE_GUID(IID_IShellLibrary, 0x11a66efa, 0x382e, 0x451a, 0x92, 0x34, 0x1e, 0x0e, 0x12, 0xef, 0x30, 0x85);
DEFINE_GUID(CLSID_ShellLibrary, 0xd9b3211d, 0xe57f, 0x4426, 0xaa, 0xef, 0x30, 0xa8, 0x06, 0xad, 0xd3, 0x97);
DEFINE_GUID(IID_ITaskbarList, 0x56FDF342, 0xFD6D, 0x11d0, 0x95, 0x8A, 0x00, 0x60, 0x97, 0xC9, 0xA0, 0x90);
DEFINE_GUID(CLSID_ApplicationAssociationRegistration, 0x591209c7, 0x767b, 0x42b2, 0x9f, 0xba, 0x44, 0xee, 0x46, 0x15, 0xf2, 0xc7);
DEFINE_GUID(IID_IApplicationAssociationRegistration, 0x4e530b0a, 0xe611, 0x4c77, 0xa3, 0xac, 0x90, 0x31, 0xd0, 0x22, 0x28, 0x1b);
DEFINE_GUID(CLSID_TaskbarList, 0x56FDF344, 0xFD6D, 0x11d0, 0x95, 0x8A, 0x00, 0x60, 0x97, 0xC9, 0xA0, 0x90);

typedef enum _SIGDN {
    SIGDN_NORMALDISPLAY = 0,
    SIGDN_PARENTRELATIVEPARSING = (int)0x80018001,
    SIGDN_DESKTOPABSOLUTEPARSING = (int)0x80028000,
    SIGDN_PARENTRELATIVEEDITING = (int)0x80031001,
    SIGDN_DESKTOPABSOLUTEEDITING = (int)0x8004c000,
    SIGDN_FILESYSPATH = (int)0x80058000,
    SIGDN_URL = (int)0x80068000
} SIGDN;
typedef DWORD SICHINTF;
typedef enum LIBRARYFOLDERFILTER { LFF_FORCEFILESYSTEM = 1, LFF_STORAGEITEMS = 2, LFF_ALLITEMS = 3 } LIBRARYFOLDERFILTER;
typedef enum LIBRARYOPTIONFLAGS { LOF_DEFAULT = 0, LOF_PINNEDTONAVPANE = 1, LOF_MASK_ALL = 1 } LIBRARYOPTIONFLAGS;
typedef enum DEFAULTSAVEFOLDERTYPE { DSFT_DETECT = 1, DSFT_PRIVATE = 2, DSFT_PUBLIC = 3 } DEFAULTSAVEFOLDERTYPE;
typedef enum LIBRARYSAVEFLAGS { LSF_FAILIFTHERE = 0, LSF_OVERRIDEEXISTING = 1, LSF_MAKEUNIQUENAME = 2 } LIBRARYSAVEFLAGS;
typedef GUID FOLDERTYPEID;
#define __IShellItem_INTERFACE_DEFINED__
#define __ITaskbarList_INTERFACE_DEFINED__
#define __ITaskbarList2_INTERFACE_DEFINED__
DEFINE_GUID(IID_ITaskbarList2, 0x602D4995, 0xB13A, 0x429b, 0xA6, 0x6E, 0x19, 0x35, 0xE4, 0x4F, 0x43, 0x17);
#ifdef __cplusplus
#define REFFOLDERTYPEID const FOLDERTYPEID &

MIDL_INTERFACE("43826d1e-e718-42ee-bc55-a1e261c37bfe") IShellItem : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE BindToHandler(IBindCtx *pbc, REFGUID bhid, REFIID riid, void **ppv) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetParent(IShellItem **ppsi) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDisplayName(SIGDN sigdnName, LPWSTR *ppszName) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAttributes(SFGAOF sfgaoMask, SFGAOF *psfgaoAttribs) = 0;
    virtual HRESULT STDMETHODCALLTYPE Compare(IShellItem *psi, SICHINTF hint, int *piOrder) = 0;
};

MIDL_INTERFACE("11a66efa-382e-451a-9234-1e0e12ef3085") IShellLibrary : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE LoadLibraryFromItem(IShellItem *psiLibrary, DWORD grfMode) = 0;
    virtual HRESULT STDMETHODCALLTYPE LoadLibraryFromKnownFolder(REFKNOWNFOLDERID kfidLibrary, DWORD grfMode) = 0;
    virtual HRESULT STDMETHODCALLTYPE AddFolder(IShellItem *psiLocation) = 0;
    virtual HRESULT STDMETHODCALLTYPE RemoveFolder(IShellItem *psiLocation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetFolders(LIBRARYFOLDERFILTER lff, REFIID riid, void **ppv) = 0;
    virtual HRESULT STDMETHODCALLTYPE ResolveFolder(IShellItem *psiFolderToResolve, DWORD dwTimeout, REFIID riid,
                                                    void **ppv) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDefaultSaveFolder(DEFAULTSAVEFOLDERTYPE dsft, REFIID riid, void **ppv) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultSaveFolder(DEFAULTSAVEFOLDERTYPE dsft, IShellItem *psi) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetOptions(LIBRARYOPTIONFLAGS *plofOptions) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetOptions(LIBRARYOPTIONFLAGS lofMask, LIBRARYOPTIONFLAGS lofOptions) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetFolderType(FOLDERTYPEID *pftid) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetFolderType(REFFOLDERTYPEID ftid) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetIcon(LPWSTR *ppszIcon) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetIcon(LPCWSTR pszIcon) = 0;
    virtual HRESULT STDMETHODCALLTYPE Commit(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE Save(IShellItem *psiFolderToSaveIn, LPCWSTR pszLibraryName,
                                           LIBRARYSAVEFLAGS lsf, IShellItem **ppsiSavedTo) = 0;
    virtual HRESULT STDMETHODCALLTYPE SaveInKnownFolder(REFKNOWNFOLDERID kfidToSaveIn, LPCWSTR pszLibraryName,
                                                        LIBRARYSAVEFLAGS lsf, IShellItem **ppsiSavedTo) = 0;
};

MIDL_INTERFACE("56FDF342-FD6D-11d0-958A-006097C9A090") ITaskbarList : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE HrInit(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE AddTab(HWND hwnd) = 0;
    virtual HRESULT STDMETHODCALLTYPE DeleteTab(HWND hwnd) = 0;
    virtual HRESULT STDMETHODCALLTYPE ActivateTab(HWND hwnd) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetActiveAlt(HWND hwnd) = 0;
};
MIDL_INTERFACE("602D4995-B13A-429b-A66E-1935E44F4317") ITaskbarList2 : public ITaskbarList {
    virtual HRESULT STDMETHODCALLTYPE MarkFullscreenWindow(HWND hwnd, BOOL fFullscreen) = 0;
};

/* Default programs (Windows Vista). */
typedef enum ASSOCIATIONLEVEL { AL_MACHINE, AL_EFFECTIVE, AL_USER } ASSOCIATIONLEVEL;
typedef enum ASSOCIATIONTYPE { AT_FILEEXTENSION, AT_URLPROTOCOL, AT_STARTMENUCLIENT, AT_MIMETYPE } ASSOCIATIONTYPE;

MIDL_INTERFACE("4e530b0a-e611-4c77-a3ac-9031d022281b") IApplicationAssociationRegistration : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE QueryCurrentDefault(LPCWSTR pszQuery, ASSOCIATIONTYPE atQueryType,
                                                          ASSOCIATIONLEVEL alQueryLevel, LPWSTR *ppszAssociation) = 0;
    virtual HRESULT STDMETHODCALLTYPE QueryAppIsDefault(LPCWSTR pszQuery, ASSOCIATIONTYPE atQueryType,
                                                        ASSOCIATIONLEVEL alQueryLevel, LPCWSTR pszAppRegistryName,
                                                        BOOL *pfDefault) = 0;
    virtual HRESULT STDMETHODCALLTYPE QueryAppIsDefaultAll(ASSOCIATIONLEVEL alQueryLevel, LPCWSTR pszAppRegistryName,
                                                           BOOL *pfDefault) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetAppAsDefault(LPCWSTR pszAppRegistryName, LPCWSTR pszSet,
                                                      ASSOCIATIONTYPE atSetType) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetAppAsDefaultAll(LPCWSTR pszAppRegistryName) = 0;
    virtual HRESULT STDMETHODCALLTYPE ClearUserAssociations(void) = 0;
};
#else
typedef struct IShellItem IShellItem;
typedef struct IShellItemVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IShellItem *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(IShellItem *self);
    ULONG (STDMETHODCALLTYPE *Release)(IShellItem *self);
    HRESULT (STDMETHODCALLTYPE *BindToHandler)(IShellItem *self, IBindCtx *pbc, REFGUID bhid, REFIID riid, void **ppv);
    HRESULT (STDMETHODCALLTYPE *GetParent)(IShellItem *self, IShellItem **ppsi);
    HRESULT (STDMETHODCALLTYPE *GetDisplayName)(IShellItem *self, SIGDN sigdnName, LPWSTR *ppszName);
    HRESULT (STDMETHODCALLTYPE *GetAttributes)(IShellItem *self, SFGAOF sfgaoMask, SFGAOF *psfgaoAttribs);
    HRESULT (STDMETHODCALLTYPE *Compare)(IShellItem *self, IShellItem *psi, SICHINTF hint, int *piOrder);
} IShellItemVtbl;
struct IShellItem { CONST_VTBL IShellItemVtbl *lpVtbl; };
typedef struct IShellLibrary IShellLibrary;
typedef struct ITaskbarList ITaskbarList;
typedef struct ITaskbarList2 ITaskbarList2;
#endif

/* Dialogs and settings pages of later systems for the default programs:
   declarations only, the calls fail on this system. */
DEFINE_GUID(CLSID_ApplicationAssociationRegistrationUI, 0x1968106d, 0xf3b5, 0x44cf, 0x89, 0x0e, 0x11, 0x6f, 0xcb, 0x9e, 0xce, 0xf1);
DEFINE_GUID(IID_IApplicationAssociationRegistrationUI, 0x1f76a169, 0xf994, 0x40ac, 0x8f, 0xc8, 0x09, 0x59, 0xe8, 0x87, 0x47, 0x10);
DEFINE_GUID(CLSID_ApplicationActivationManager, 0x45ba127d, 0x10a8, 0x46ea, 0x8a, 0xb7, 0x56, 0xea, 0x90, 0x78, 0x94, 0x3c);
DEFINE_GUID(IID_IApplicationActivationManager, 0x2e941141, 0x7f97, 0x4756, 0xba, 0x1d, 0x9d, 0xec, 0xde, 0x89, 0x4a, 0x3d);
typedef enum ACTIVATEOPTIONS { AO_NONE = 0, AO_DESIGNMODE = 1, AO_NOERRORUI = 2, AO_NOSPLASHSCREEN = 4 } ACTIVATEOPTIONS;
enum {
    OAIF_ALLOW_REGISTRATION = 0x1, OAIF_REGISTER_EXT = 0x2, OAIF_EXEC = 0x4, OAIF_FORCE_REGISTRATION = 0x8,
    OAIF_HIDE_REGISTRATION = 0x20, OAIF_URL_PROTOCOL = 0x40, OAIF_FILE_IS_URI = 0x80
};
typedef int OPEN_AS_INFO_FLAGS;
typedef struct _openasinfo {
    LPCWSTR pcszFile;
    LPCWSTR pcszClass;
    OPEN_AS_INFO_FLAGS oaifInFlags;
} OPENASINFO, *POPENASINFO;
#ifdef __cplusplus
extern "C"
#endif
HRESULT WINAPI SHOpenWithDialog(HWND parent, const OPENASINFO *information);
/* Taskbar buttons and progress (Windows 7). */
#define __ITaskbarList3_INTERFACE_DEFINED__
DEFINE_GUID(IID_ITaskbarList3, 0xea1afb91, 0x9e28, 0x4b86, 0x90, 0xe9, 0x9e, 0x9f, 0x8a, 0x5e, 0xef, 0xaf);
typedef enum THUMBBUTTONFLAGS {
    THBF_ENABLED = 0, THBF_DISABLED = 0x1, THBF_DISMISSONCLICK = 0x2, THBF_NOBACKGROUND = 0x4, THBF_HIDDEN = 0x8,
    THBF_NONINTERACTIVE = 0x10
} THUMBBUTTONFLAGS;
typedef enum THUMBBUTTONMASK {
    THB_BITMAP = 0x1, THB_ICON = 0x2, THB_TOOLTIP = 0x4, THB_FLAGS = 0x8
} THUMBBUTTONMASK;
typedef struct THUMBBUTTON {
    THUMBBUTTONMASK dwMask;
    UINT iId;
    UINT iBitmap;
    HICON hIcon;
    WCHAR szTip[260];
    THUMBBUTTONFLAGS dwFlags;
} THUMBBUTTON, *LPTHUMBBUTTON;
typedef enum TBPFLAG {
    TBPF_NOPROGRESS = 0, TBPF_INDETERMINATE = 0x1, TBPF_NORMAL = 0x2, TBPF_ERROR = 0x4, TBPF_PAUSED = 0x8
} TBPFLAG;
#ifdef __cplusplus
MIDL_INTERFACE("ea1afb91-9e28-4b86-90e9-9e9f8a5eefaf") ITaskbarList3 : public ITaskbarList2 {
    virtual HRESULT STDMETHODCALLTYPE SetProgressValue(HWND hwnd, ULONGLONG ullCompleted, ULONGLONG ullTotal) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProgressState(HWND hwnd, TBPFLAG tbpFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE RegisterTab(HWND hwndTab, HWND hwndMDI) = 0;
    virtual HRESULT STDMETHODCALLTYPE UnregisterTab(HWND hwndTab) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetTabOrder(HWND hwndTab, HWND hwndInsertBefore) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetTabActive(HWND hwndTab, HWND hwndMDI, DWORD dwReserved) = 0;
    virtual HRESULT STDMETHODCALLTYPE ThumbBarAddButtons(HWND hwnd, UINT cButtons, LPTHUMBBUTTON pButton) = 0;
    virtual HRESULT STDMETHODCALLTYPE ThumbBarUpdateButtons(HWND hwnd, UINT cButtons, LPTHUMBBUTTON pButton) = 0;
    virtual HRESULT STDMETHODCALLTYPE ThumbBarSetImageList(HWND hwnd, HIMAGELIST himl) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetOverlayIcon(HWND hwnd, HICON hIcon, LPCWSTR pszDescription) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetThumbnailTooltip(HWND hwnd, LPCWSTR pszTip) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetThumbnailClip(HWND hwnd, RECT *prcClip) = 0;
};
#else
typedef struct ITaskbarList3 ITaskbarList3;
typedef struct ITaskbarList3Vtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(ITaskbarList3 *self, REFIID riid, void **ppvObject);
    ULONG (STDMETHODCALLTYPE *AddRef)(ITaskbarList3 *self);
    ULONG (STDMETHODCALLTYPE *Release)(ITaskbarList3 *self);
    HRESULT (STDMETHODCALLTYPE *HrInit)(ITaskbarList3 *self);
    HRESULT (STDMETHODCALLTYPE *AddTab)(ITaskbarList3 *self, HWND hwnd);
    HRESULT (STDMETHODCALLTYPE *DeleteTab)(ITaskbarList3 *self, HWND hwnd);
    HRESULT (STDMETHODCALLTYPE *ActivateTab)(ITaskbarList3 *self, HWND hwnd);
    HRESULT (STDMETHODCALLTYPE *SetActiveAlt)(ITaskbarList3 *self, HWND hwnd);
    HRESULT (STDMETHODCALLTYPE *MarkFullscreenWindow)(ITaskbarList3 *self, HWND hwnd, BOOL fFullscreen);
    HRESULT (STDMETHODCALLTYPE *SetProgressValue)(ITaskbarList3 *self, HWND hwnd, ULONGLONG ullCompleted,
                                                  ULONGLONG ullTotal);
    HRESULT (STDMETHODCALLTYPE *SetProgressState)(ITaskbarList3 *self, HWND hwnd, TBPFLAG tbpFlags);
    HRESULT (STDMETHODCALLTYPE *RegisterTab)(ITaskbarList3 *self, HWND hwndTab, HWND hwndMDI);
    HRESULT (STDMETHODCALLTYPE *UnregisterTab)(ITaskbarList3 *self, HWND hwndTab);
    HRESULT (STDMETHODCALLTYPE *SetTabOrder)(ITaskbarList3 *self, HWND hwndTab, HWND hwndInsertBefore);
    HRESULT (STDMETHODCALLTYPE *SetTabActive)(ITaskbarList3 *self, HWND hwndTab, HWND hwndMDI, DWORD dwReserved);
    HRESULT (STDMETHODCALLTYPE *ThumbBarAddButtons)(ITaskbarList3 *self, HWND hwnd, UINT cButtons,
                                                    LPTHUMBBUTTON pButton);
    HRESULT (STDMETHODCALLTYPE *ThumbBarUpdateButtons)(ITaskbarList3 *self, HWND hwnd, UINT cButtons,
                                                       LPTHUMBBUTTON pButton);
    HRESULT (STDMETHODCALLTYPE *ThumbBarSetImageList)(ITaskbarList3 *self, HWND hwnd, HIMAGELIST himl);
    HRESULT (STDMETHODCALLTYPE *SetOverlayIcon)(ITaskbarList3 *self, HWND hwnd, HICON hIcon, LPCWSTR pszDescription);
    HRESULT (STDMETHODCALLTYPE *SetThumbnailTooltip)(ITaskbarList3 *self, HWND hwnd, LPCWSTR pszTip);
    HRESULT (STDMETHODCALLTYPE *SetThumbnailClip)(ITaskbarList3 *self, HWND hwnd, RECT *prcClip);
} ITaskbarList3Vtbl;
struct ITaskbarList3 { CONST_VTBL ITaskbarList3Vtbl *lpVtbl; };
#endif

/* Shell item arrays and the commands of the context menu of Windows 7
   (IExplorerCommand). */
#ifdef __cplusplus
/* C has no vtables of these interfaces here: C sources keep their own. */
#define __IShellItemArray_INTERFACE_DEFINED__
#define __IEnumExplorerCommand_INTERFACE_DEFINED__
#define __IExplorerCommand_INTERFACE_DEFINED__
#ifndef PROPERTYKEY_DEFINED
#define PROPERTYKEY_DEFINED
typedef struct _tagpropertykey {
    GUID fmtid;
    DWORD pid;
} PROPERTYKEY;
#endif
#ifdef __cplusplus
#define REFPROPERTYKEY const PROPERTYKEY &
#else
#define REFPROPERTYKEY const PROPERTYKEY *
#endif
typedef enum GETPROPERTYSTOREFLAGS {
    GPS_DEFAULT = 0, GPS_HANDLERPROPERTIESONLY = 0x1, GPS_READWRITE = 0x2, GPS_TEMPORARY = 0x4,
    GPS_FASTPROPERTIESONLY = 0x8, GPS_OPENSLOWITEM = 0x10, GPS_DELAYCREATION = 0x20, GPS_BESTEFFORT = 0x40,
    GPS_NO_OPLOCK = 0x80, GPS_MASK_VALID = 0xff
} GETPROPERTYSTOREFLAGS;
typedef enum SIATTRIBFLAGS {
    SIATTRIBFLAGS_AND = 0x1, SIATTRIBFLAGS_OR = 0x2, SIATTRIBFLAGS_APPCOMPAT = 0x3, SIATTRIBFLAGS_MASK = 0x3,
    SIATTRIBFLAGS_ALLITEMS = 0x4000
} SIATTRIBFLAGS;
#endif
DEFINE_GUID(IID_IShellItemArray, 0xb63ea76d, 0x1f85, 0x456f, 0xa1, 0x9c, 0x48, 0x15, 0x9e, 0xfa, 0x85, 0x8b);
DEFINE_GUID(IID_IEnumShellItems, 0x70629033, 0xe363, 0x4a28, 0xa5, 0x67, 0x0d, 0xb7, 0x80, 0x06, 0xe6, 0xd7);
DEFINE_GUID(IID_IExplorerCommand, 0xa08ce4d0, 0xfa25, 0x44ab, 0xb5, 0x7c, 0xc7, 0xb1, 0xc3, 0x23, 0xe0, 0xb9);
DEFINE_GUID(IID_IEnumExplorerCommand, 0xa88826f8, 0x186f, 0x4987, 0xaa, 0xde, 0xea, 0x0c, 0xef, 0x8f, 0xbf, 0xe8);
enum _EXPCMDSTATE {
    ECS_ENABLED = 0, ECS_DISABLED = 0x1, ECS_HIDDEN = 0x2, ECS_CHECKBOX = 0x4, ECS_CHECKED = 0x8,
    ECS_RADIOCHECK = 0x10
};
typedef DWORD EXPCMDSTATE;
enum _EXPCMDFLAGS {
    ECF_DEFAULT = 0, ECF_HASSUBCOMMANDS = 0x1, ECF_HASSPLITBUTTON = 0x2, ECF_HIDELABEL = 0x4,
    ECF_ISSEPARATOR = 0x8, ECF_HASLUASHIELD = 0x10, ECF_SEPARATORBEFORE = 0x20, ECF_SEPARATORAFTER = 0x40,
    ECF_ISDROPDOWN = 0x80, ECF_TOGGLEABLE = 0x100, ECF_AUTOMENUICONS = 0x200
};
typedef DWORD EXPCMDFLAGS;
#ifdef __cplusplus
MIDL_INTERFACE("70629033-e363-4a28-a567-0db78006e6d7") IEnumShellItems : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Next(ULONG celt, IShellItem **rgelt, ULONG *pceltFetched) = 0;
    virtual HRESULT STDMETHODCALLTYPE Skip(ULONG celt) = 0;
    virtual HRESULT STDMETHODCALLTYPE Reset(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE Clone(IEnumShellItems **ppenum) = 0;
};
MIDL_INTERFACE("b63ea76d-1f85-456f-a19c-48159efa858b") IShellItemArray : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE BindToHandler(IBindCtx *pbc, REFGUID bhid, REFIID riid, void **ppvOut) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyStore(GETPROPERTYSTOREFLAGS flags, REFIID riid, void **ppv) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyDescriptionList(REFPROPERTYKEY keyType, REFIID riid,
                                                                 void **ppv) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAttributes(SIATTRIBFLAGS AttribFlags, SFGAOF sfgaoMask,
                                                    SFGAOF *psfgaoAttribs) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCount(DWORD *pdwNumItems) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetItemAt(DWORD dwIndex, IShellItem **ppsi) = 0;
    virtual HRESULT STDMETHODCALLTYPE EnumItems(IEnumShellItems **ppenumShellItems) = 0;
};
struct IEnumExplorerCommand;
MIDL_INTERFACE("a08ce4d0-fa25-44ab-b57c-c7b1c323e0b9") IExplorerCommand : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetTitle(IShellItemArray *psiItemArray, LPWSTR *ppszName) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetIcon(IShellItemArray *psiItemArray, LPWSTR *ppszIcon) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetToolTip(IShellItemArray *psiItemArray, LPWSTR *ppszInfotip) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCanonicalName(GUID *pguidCommandName) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetState(IShellItemArray *psiItemArray, BOOL fOkToBeSlow,
                                               EXPCMDSTATE *pCmdState) = 0;
    virtual HRESULT STDMETHODCALLTYPE Invoke(IShellItemArray *psiItemArray, IBindCtx *pbc) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetFlags(EXPCMDFLAGS *pFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE EnumSubCommands(IEnumExplorerCommand **ppEnum) = 0;
};
MIDL_INTERFACE("a88826f8-186f-4987-aade-ea0cef8fbfe8") IEnumExplorerCommand : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Next(ULONG celt, IExplorerCommand **pUICommand, ULONG *pceltFetched) = 0;
    virtual HRESULT STDMETHODCALLTYPE Skip(ULONG celt) = 0;
    virtual HRESULT STDMETHODCALLTYPE Reset(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE Clone(IEnumExplorerCommand **ppenum) = 0;
};
#else
typedef struct IEnumShellItems IEnumShellItems;
typedef struct IShellItemArray IShellItemArray;
typedef struct IExplorerCommand IExplorerCommand;
typedef struct IEnumExplorerCommand IEnumExplorerCommand;
#endif

#ifdef __cplusplus
MIDL_INTERFACE("1f76a169-f994-40ac-8fc8-0959e8874710") IApplicationAssociationRegistrationUI : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE LaunchAdvancedAssociationUI(LPCWSTR pszAppRegistryName) = 0;
};
MIDL_INTERFACE("2e941141-7f97-4756-ba1d-9decde894a3d") IApplicationActivationManager : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE ActivateApplication(LPCWSTR appUserModelId, LPCWSTR arguments,
                                                          ACTIVATEOPTIONS options, DWORD *processId) = 0;
    virtual HRESULT STDMETHODCALLTYPE ActivateForFile(LPCWSTR appUserModelId, IShellItemArray *itemArray,
                                                      LPCWSTR verb, DWORD *processId) = 0;
    virtual HRESULT STDMETHODCALLTYPE ActivateForProtocol(LPCWSTR appUserModelId, IShellItemArray *itemArray,
                                                          DWORD *processId) = 0;
};
#endif

/* The file operations of Windows Vista (copy, move, delete into the recycle
   bin). */
DEFINE_GUID(CLSID_FileOperation, 0x3ad05575, 0x8857, 0x4850, 0x92, 0x77, 0x11, 0xb8, 0x5b, 0xdb, 0x8e, 0x09);
DEFINE_GUID(IID_IFileOperation, 0x947aab5f, 0x0a5c, 0x4c13, 0xb4, 0xd6, 0x4b, 0xf7, 0x83, 0x6f, 0xc9, 0xf8);
#define FOFX_NOSKIPJUNCTIONS 0x00010000
#define FOFX_PREFERHARDLINK 0x00020000
#define FOFX_SHOWELEVATIONPROMPT 0x00040000
#define FOFX_EARLYFAILURE 0x00100000
#define FOFX_PRESERVEFILEEXTENSIONS 0x00200000
#define FOFX_KEEPNEWERFILE 0x00400000
#define FOFX_NOCOPYHOOKS 0x00800000
#define FOFX_NOMINIMIZEBOX 0x01000000
#define FOFX_MOVEACLSACROSSVOLUMES 0x02000000
#define FOFX_DONTDISPLAYSOURCEPATH 0x04000000
#define FOFX_DONTDISPLAYDESTPATH 0x08000000
#ifdef __cplusplus
struct IFileOperationProgressSink;
struct IOperationsProgressDialog;
MIDL_INTERFACE("947aab5f-0a5c-4c13-b4d6-4bf7836fc9f8") IFileOperation : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Advise(IFileOperationProgressSink *sink, DWORD *cookie) = 0;
    virtual HRESULT STDMETHODCALLTYPE Unadvise(DWORD cookie) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetOperationFlags(DWORD flags) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProgressMessage(LPCWSTR message) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProgressDialog(IOperationsProgressDialog *dialog) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProperties(IUnknown *properties) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetOwnerWindow(HWND owner) = 0;
    virtual HRESULT STDMETHODCALLTYPE ApplyPropertiesToItem(IShellItem *item) = 0;
    virtual HRESULT STDMETHODCALLTYPE ApplyPropertiesToItems(IUnknown *items) = 0;
    virtual HRESULT STDMETHODCALLTYPE RenameItem(IShellItem *item, LPCWSTR name, IFileOperationProgressSink *sink) = 0;
    virtual HRESULT STDMETHODCALLTYPE RenameItems(IUnknown *items, LPCWSTR name) = 0;
    virtual HRESULT STDMETHODCALLTYPE MoveItem(IShellItem *item, IShellItem *destination, LPCWSTR name,
                                               IFileOperationProgressSink *sink) = 0;
    virtual HRESULT STDMETHODCALLTYPE MoveItems(IUnknown *items, IShellItem *destination) = 0;
    virtual HRESULT STDMETHODCALLTYPE CopyItem(IShellItem *item, IShellItem *destination, LPCWSTR name,
                                               IFileOperationProgressSink *sink) = 0;
    virtual HRESULT STDMETHODCALLTYPE CopyItems(IUnknown *items, IShellItem *destination) = 0;
    virtual HRESULT STDMETHODCALLTYPE DeleteItem(IShellItem *item, IFileOperationProgressSink *sink) = 0;
    virtual HRESULT STDMETHODCALLTYPE DeleteItems(IUnknown *items) = 0;
    virtual HRESULT STDMETHODCALLTYPE NewItem(IShellItem *folder, DWORD attributes, LPCWSTR name, LPCWSTR templateName,
                                              IFileOperationProgressSink *sink) = 0;
    virtual HRESULT STDMETHODCALLTYPE PerformOperations() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAnyOperationsAborted(BOOL *aborted) = 0;
};
#endif
#endif
