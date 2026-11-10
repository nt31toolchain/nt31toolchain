#ifndef NT31_WINAPI_IMAGEHLP_H
#define NT31_WINAPI_IMAGEHLP_H
/* Header of later SDK versions: the types of the debug help library
   (imagehlp.dll, 32-bit forms), for programs that load its functions at
   run time to print a stack trace. Windows NT 3.1 has no such library;
   Windows NT 3.51 has a first version of it. */
#include <windows.h>

typedef enum {
    AddrMode1616,
    AddrMode1632,
    AddrModeReal,
    AddrModeFlat
} ADDRESS_MODE;

typedef struct _tagADDRESS {
    DWORD Offset;
    WORD Segment;
    ADDRESS_MODE Mode;
} ADDRESS, *LPADDRESS;

typedef struct _KDHELP {
    DWORD Thread;
    DWORD ThCallbackStack;
    DWORD NextCallback;
    DWORD FramePointer;
    DWORD KiCallUserMode;
    DWORD KeUserCallbackDispatcher;
    DWORD SystemRangeStart;
    DWORD ThCallbackBStore;
    DWORD KiUserExceptionDispatcher;
    DWORD StackBase;
    DWORD StackLimit;
    DWORD Reserved[5];
} KDHELP, *PKDHELP;

typedef struct _tagSTACKFRAME {
    ADDRESS AddrPC;
    ADDRESS AddrReturn;
    ADDRESS AddrFrame;
    ADDRESS AddrStack;
    PVOID FuncTableEntry;
    DWORD Params[4];
    BOOL Far;
    BOOL Virtual;
    DWORD Reserved[3];
    KDHELP KdHelp;
    ADDRESS AddrBStore;
} STACKFRAME, *LPSTACKFRAME;

typedef enum {
    SymNone,
    SymCoff,
    SymCv,
    SymPdb,
    SymExport,
    SymDeferred,
    SymSym,
    SymDia,
    SymVirtual,
    NumSymTypes
} SYM_TYPE;

typedef struct _IMAGEHLP_SYMBOL {
    DWORD SizeOfStruct;
    DWORD Address;
    DWORD Size;
    DWORD Flags;
    DWORD MaxNameLength;
    CHAR Name[1];
} IMAGEHLP_SYMBOL, *PIMAGEHLP_SYMBOL;

typedef struct _IMAGEHLP_MODULE {
    DWORD SizeOfStruct;
    DWORD BaseOfImage;
    DWORD ImageSize;
    DWORD TimeDateStamp;
    DWORD CheckSum;
    DWORD NumSyms;
    SYM_TYPE SymType;
    CHAR ModuleName[32];
    CHAR ImageName[256];
    CHAR LoadedImageName[256];
} IMAGEHLP_MODULE, *PIMAGEHLP_MODULE;

typedef struct _IMAGEHLP_LINE {
    DWORD SizeOfStruct;
    PVOID Key;
    DWORD LineNumber;
    PCHAR FileName;
    DWORD Address;
} IMAGEHLP_LINE, *PIMAGEHLP_LINE;

typedef BOOL(CALLBACK *PENUMLOADED_MODULES_CALLBACK)(PCSTR module_name, ULONG module_base, ULONG module_size,
                                                     PVOID context);
typedef BOOL(WINAPI *PREAD_PROCESS_MEMORY_ROUTINE)(HANDLE process, DWORD base, PVOID buffer, DWORD size,
                                                   LPDWORD read);
typedef PVOID(WINAPI *PFUNCTION_TABLE_ACCESS_ROUTINE)(HANDLE process, DWORD base);
typedef DWORD(WINAPI *PGET_MODULE_BASE_ROUTINE)(HANDLE process, DWORD address);
typedef DWORD(WINAPI *PTRANSLATE_ADDRESS_ROUTINE)(HANDLE process, HANDLE thread, LPADDRESS address);

#endif
