#ifndef NT31_WINAPI_POWRPROF_H
#define NT31_WINAPI_POWRPROF_H
/* Header of later SDK versions: power profiles and power information
   (powrprof.dll, Windows 2000). Windows NT 3.x has none: the system does not
   know the kind of computer (a desktop), and the functions of
   api/powrprof.txt fail. */
#include <windows.h>

typedef enum {
    SystemPowerPolicyAc = 0,
    SystemPowerPolicyDc = 1,
    SystemPowerCapabilities = 4,
    SystemBatteryState = 5,
    ProcessorInformation = 11,
    SystemPowerInformation = 12
} POWER_INFORMATION_LEVEL;

#define PowerDeterminePlatformRole() PlatformRoleDesktop

#include <nt31_winapi_shims_powrprof.h>
#endif
