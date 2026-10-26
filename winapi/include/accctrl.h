#ifndef NT31_WINAPI_ACCCTRL_H
#define NT31_WINAPI_ACCCTRL_H
/* Header of later SDK versions: the object types of the access control
   functions. */
#include <windows.h>

typedef enum _SE_OBJECT_TYPE {
    SE_UNKNOWN_OBJECT_TYPE = 0,
    SE_FILE_OBJECT,
    SE_SERVICE,
    SE_PRINTER,
    SE_REGISTRY_KEY,
    SE_LMSHARE,
    SE_KERNEL_OBJECT,
    SE_WINDOW_OBJECT
} SE_OBJECT_TYPE;
#endif
