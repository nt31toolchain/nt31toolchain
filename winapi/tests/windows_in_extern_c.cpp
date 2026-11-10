/* A C++ file that includes <windows.h> inside extern "C", as C headers of
   libraries do (bzlib.h): the C++ parts of the layer have C++ linkage. */
extern "C" {
#include <windows.h>
}

extern "C" int windows_in_extern_c_sizes(void)
{
    return sizeof(GUID) == 16 && sizeof(RECT) == 16;
}
