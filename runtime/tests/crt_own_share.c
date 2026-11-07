/* <io.h> with an own share.h of the program in the include path, as in
   the build of curl (own_share/share.h). */
#include <io.h>

int sharing_mode_deny_none(void)
{
    return _SH_DENYNO;
}
