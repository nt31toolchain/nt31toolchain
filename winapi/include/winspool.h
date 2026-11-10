#ifndef NT31_WINAPI_WINSPOOL_H
#define NT31_WINAPI_WINSPOOL_H
/* <winspool.h> for ported programs: the SDK header, then the printer
   information of levels 4 and 5 (Windows NT 3.5 and later). Windows NT
   3.1 fails EnumPrinters for these levels. */
#include_next <winspool.h>

#ifndef PRINTER_INFO_4
typedef struct _PRINTER_INFO_4A {
    LPSTR pPrinterName;
    LPSTR pServerName;
    DWORD Attributes;
} PRINTER_INFO_4A, *PPRINTER_INFO_4A, *LPPRINTER_INFO_4A;
typedef struct _PRINTER_INFO_4W {
    LPWSTR pPrinterName;
    LPWSTR pServerName;
    DWORD Attributes;
} PRINTER_INFO_4W, *PPRINTER_INFO_4W, *LPPRINTER_INFO_4W;
typedef struct _PRINTER_INFO_5A {
    LPSTR pPrinterName;
    LPSTR pPortName;
    DWORD Attributes;
    DWORD DeviceNotSelectedTimeout;
    DWORD TransmissionRetryTimeout;
} PRINTER_INFO_5A, *PPRINTER_INFO_5A, *LPPRINTER_INFO_5A;
typedef struct _PRINTER_INFO_5W {
    LPWSTR pPrinterName;
    LPWSTR pPortName;
    DWORD Attributes;
    DWORD DeviceNotSelectedTimeout;
    DWORD TransmissionRetryTimeout;
} PRINTER_INFO_5W, *PPRINTER_INFO_5W, *LPPRINTER_INFO_5W;
#ifdef UNICODE
#define PRINTER_INFO_4 PRINTER_INFO_4W
#define PPRINTER_INFO_4 PPRINTER_INFO_4W
#define LPPRINTER_INFO_4 LPPRINTER_INFO_4W
#define PRINTER_INFO_5 PRINTER_INFO_5W
#define PPRINTER_INFO_5 PPRINTER_INFO_5W
#define LPPRINTER_INFO_5 LPPRINTER_INFO_5W
#else
#define PRINTER_INFO_4 PRINTER_INFO_4A
#define PPRINTER_INFO_4 PPRINTER_INFO_4A
#define LPPRINTER_INFO_4 LPPRINTER_INFO_4A
#define PRINTER_INFO_5 PRINTER_INFO_5A
#define PPRINTER_INFO_5 PPRINTER_INFO_5A
#define LPPRINTER_INFO_5 LPPRINTER_INFO_5A
#endif
#endif
#endif
