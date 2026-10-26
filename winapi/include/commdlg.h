#ifndef NT31_WINAPI_COMMDLG_H
#define NT31_WINAPI_COMMDLG_H
/* <commdlg.h> with the flags of later SDK versions. Windows NT 3.x does
   not know them and gives the dialogs of its own layout. */
#include_next <commdlg.h>
#include <cderr.h>

#ifndef OFN_EXPLORER
#define OFN_EXPLORER 0x00080000
#define OFN_NODEREFERENCELINKS 0x00100000
#define OFN_LONGNAMES 0x00200000
#define OFN_ENABLESIZING 0x00800000
#endif

/* The structure of this SDK has the size of Windows NT 4.0. */
#ifndef OPENFILENAME_SIZE_VERSION_400
typedef OPENFILENAMEA OPENFILENAME_NT4A, *LPOPENFILENAME_NT4A;
typedef OPENFILENAMEW OPENFILENAME_NT4W, *LPOPENFILENAME_NT4W;
#define OPENFILENAME_SIZE_VERSION_400A sizeof(OPENFILENAMEA)
#define OPENFILENAME_SIZE_VERSION_400W sizeof(OPENFILENAMEW)
#ifdef UNICODE
typedef OPENFILENAME_NT4W OPENFILENAME_NT4, *LPOPENFILENAME_NT4;
#define OPENFILENAME_SIZE_VERSION_400 OPENFILENAME_SIZE_VERSION_400W
#else
typedef OPENFILENAME_NT4A OPENFILENAME_NT4, *LPOPENFILENAME_NT4;
#define OPENFILENAME_SIZE_VERSION_400 OPENFILENAME_SIZE_VERSION_400A
#endif
#endif

/* After <windows.h> in a file that asked for it without this header. */
#ifdef NT31_WINAPI_NMHDR
#include <nt31_winapi_commdlg.h>
#endif
#endif
