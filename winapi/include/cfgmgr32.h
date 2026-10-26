#ifndef NT31_WINAPI_CFGMGR32_H
#define NT31_WINAPI_CFGMGR32_H
/* Header of later SDK versions: the configuration manager (Windows 2000).
   Windows NT 3.x has no device tree: the calls fail. */
#include <windows.h>

typedef DWORD CONFIGRET;
typedef DWORD DEVINST;
#define CR_SUCCESS 0x00000000
#define CR_FAILURE 0x00000013
#define MAX_DEVICE_ID_LEN 200
#define CM_Get_Device_IDW(device, buffer, size, flags) ((void)(buffer), (CONFIGRET)CR_FAILURE)
#define CM_Get_Device_ID CM_Get_Device_IDW
#endif
