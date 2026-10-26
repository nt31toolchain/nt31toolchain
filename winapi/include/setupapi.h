#ifndef NT31_WINAPI_SETUPAPI_H
#define NT31_WINAPI_SETUPAPI_H
/* Header of later SDK versions: device installation (setupapi.dll, Windows
   NT 4.0). The functions are looked up at run time; Windows NT 3.x has no
   device information sets. */
#include <windows.h>
#include <guiddef.h>

typedef PVOID HDEVINFO;
typedef struct _SP_DEVINFO_DATA {
    DWORD cbSize;
    GUID ClassGuid;
    DWORD DevInst;
    ULONG_PTR Reserved;
} SP_DEVINFO_DATA, *PSP_DEVINFO_DATA;
#define DIGCF_DEFAULT 0x00000001
#define DIGCF_PRESENT 0x00000002
#define DIGCF_ALLCLASSES 0x00000004
#define DIGCF_PROFILE 0x00000008
#define DIGCF_DEVICEINTERFACE 0x00000010
#define DIGCF_INTERFACEDEVICE DIGCF_DEVICEINTERFACE
#define SPDRP_DEVICEDESC 0x00000000
#define SPDRP_HARDWAREID 0x00000001
#define SPDRP_DRIVER 0x00000009

#include <nt31_winapi_shims_setupapi.h>
#ifdef UNICODE
#define SetupDiGetClassDevs SetupDiGetClassDevsW
#define SetupDiGetDeviceRegistryProperty SetupDiGetDeviceRegistryPropertyW
#endif
#endif
