/* The hook for the declarations of the port: every source file that uses
   the Windows API includes this header. */
#include_next <windows.h>
#include <nt31_utf8.h>
#include "../nt31_openssh_win.h"
