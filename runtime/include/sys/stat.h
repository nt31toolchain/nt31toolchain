#include_next <sys/stat.h>

#ifndef NT31_SYS_STAT_COMPAT_H
#define NT31_SYS_STAT_COMPAT_H
/* File status with a 64-bit size, as later C runtimes have it: the same
   members at the same places (the device numbers have 32 bits there, 16
   bits in struct _stat of the runtime of 1993). Implemented in
   nt31_file64.c. */
struct _stati64 {
    unsigned int st_dev;
    _ino_t st_ino;
    unsigned short st_mode;
    short st_nlink;
    short st_uid;
    short st_gid;
    unsigned int st_rdev;
    __int64 st_size;
    time_t st_atime;
    time_t st_mtime;
    time_t st_ctime;
};
/* The name of later runtimes for this layout: times of 32 bits, a size of
   64 bits. */
#define _stat32i64 _stati64
#define _fstat32i64 _fstati64

/* With 64-bit times too; see nt31_wide.c. */
#ifndef _STAT64_DEFINED
#define _STAT64_DEFINED
struct _stat64 {
    unsigned int st_dev;
    _ino_t st_ino;
    unsigned short st_mode;
    short st_nlink;
    short st_uid;
    short st_gid;
    unsigned int st_rdev;
    __int64 st_size;
    __int64 st_atime;
    __int64 st_mtime;
    __int64 st_ctime;
};
#define __stat64 _stat64
#endif

#ifdef __cplusplus
extern "C" {
#endif
int _fstati64(int fd, struct _stati64 *status);
int _stati64(const char *path, struct _stati64 *status);
int _stat64(const char *path, struct _stat64 *status);
int _fstat64(int fd, struct _stat64 *status);
int _wstat64(const wchar_t *path, struct _stat64 *status);
#ifdef __cplusplus
}
#endif
#endif
