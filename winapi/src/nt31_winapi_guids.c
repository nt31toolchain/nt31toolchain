/* The interface identifiers that the OLE headers of this port declare
   (include/unknwn.h, objidl.h, oleidl.h, oaidl.h): their definitions. */
#define INITGUID
#include <ole2.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <intshcut.h>
#include <urlmon.h>

const GUID GUID_NULL = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};

/* Later SDK versions have this identifier in uuid.lib. */
const GUID IID_IAsyncOperation = {0x3D8B0590, 0xF691, 0x11d2, {0x8E, 0xA9, 0x00, 0x60, 0x97, 0xDF, 0x5B, 0xD4}};
