/* A header that names struct stat before <sys/stat.h>, as simsys.h of
   Simutrans does: the same type after the header (Visual C++ has a
   structure stat, no macro). */
struct stat;
int stat_through_pointer(const char *path, struct stat *status);

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utime.h>

int stat_through_pointer(const char *path, struct stat *status)
{
    return stat(path, status);
}

int stat_of_file(const char *path, long *size)
{
    struct stat status;
    /* utime takes a const file name, as in later runtimes. */
    int (__cdecl *set_times)(const char *, struct utimbuf *) = utime;
    if (stat_through_pointer(path, &status) != 0)
        return -1;
    *size = (long)status.st_size;
    return set_times != NULL ? 0 : -1;
}
