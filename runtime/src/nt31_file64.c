/* 64-bit file positions and sizes of later C runtimes on the runtime of
   1993, which has 32-bit ones only; see nt31_runtime.h and sys/stat.h
   of this directory. */

#include "nt31_runtime.h"

#include <windows.h>

#include <errno.h>
#include <io.h>
#include <limits.h>
#include <stdio.h>
#include <sys/stat.h>

NT31_CRT_WEAK __int64 _lseeki64(int fd, __int64 offset, int origin) {
    HANDLE file = (HANDLE)_get_osfhandle(fd);
    LONG high = (LONG)(offset >> 32);
    DWORD low;
    if (file == INVALID_HANDLE_VALUE) {
        errno = EBADF;
        return -1;
    }
    SetLastError(NO_ERROR);
    /* SEEK_SET, SEEK_CUR and SEEK_END have the values of FILE_BEGIN,
       FILE_CURRENT and FILE_END. */
    low = SetFilePointer(file, (LONG)offset, &high, (DWORD)origin);
    if (low == 0xFFFFFFFF && GetLastError() != NO_ERROR) {
        errno = EINVAL;
        return -1;
    }
    return ((__int64)high << 32) | low;
}

NT31_CRT_WEAK __int64 _telli64(int fd) { return _lseeki64(fd, 0, SEEK_CUR); }

/* fseek and ftell of the runtime take the position from _lseek, which
   fails past 4 GB on Windows NT. */
NT31_CRT_WEAK int _fseeki64(FILE *stream, __int64 offset, int origin) {
    if (origin == SEEK_CUR) {
        __int64 position = _ftelli64(stream);
        if (position < 0)
            return -1;
        offset += position;
        origin = SEEK_SET;
    }
    if (origin == SEEK_SET && offset >= 0 && offset <= LONG_MAX)
        return fseek(stream, (long)offset, SEEK_SET);
    if (fflush(stream) != 0)
        return -1;
    if (stream->_flag & _IORW)
        stream->_flag &= ~(_IOREAD | _IOWRT);
    stream->_flag &= ~_IOEOF;
    return _lseeki64(_fileno(stream), offset, origin) < 0 ? -1 : 0;
}

/* Past 2 GB the position is the one of the handle and the buffer, which
   is correct for streams in binary mode. */
NT31_CRT_WEAK __int64 _ftelli64(FILE *stream) {
    __int64 position = _telli64(_fileno(stream));
    long narrow;
    if (position < 0)
        return -1;
    if (position <= LONG_MAX && (narrow = ftell(stream)) >= 0)
        return narrow;
    if ((stream->_flag & _IOREAD) && stream->_cnt > 0)
        return position - stream->_cnt;
    if ((stream->_flag & _IOWRT) && stream->_base != NULL)
        return position + (stream->_ptr - stream->_base);
    return position;
}

static void copy_status(struct _stati64 *to, const struct _stat *from) {
    to->st_dev = from->st_dev;
    to->st_ino = from->st_ino;
    to->st_mode = from->st_mode;
    to->st_nlink = from->st_nlink;
    to->st_uid = from->st_uid;
    to->st_gid = from->st_gid;
    to->st_rdev = from->st_rdev;
    to->st_size = from->st_size;
    to->st_atime = from->st_atime;
    to->st_mtime = from->st_mtime;
    to->st_ctime = from->st_ctime;
}

NT31_CRT_WEAK int _fstati64(int fd, struct _stati64 *status) {
    struct _stat narrow;
    HANDLE file = (HANDLE)_get_osfhandle(fd);
    DWORD high = 0, low;
    if (_fstat(fd, &narrow) != 0)
        return -1;
    copy_status(status, &narrow);
    if ((narrow.st_mode & _S_IFMT) == _S_IFREG) {
        SetLastError(NO_ERROR);
        low = GetFileSize(file, &high);
        if (low != 0xFFFFFFFF || GetLastError() == NO_ERROR)
            status->st_size = ((__int64)high << 32) | low;
    }
    return 0;
}

NT31_CRT_WEAK int _stati64(const char *path, struct _stati64 *status) {
    struct _stat narrow;
    WIN32_FIND_DATAA found;
    HANDLE search;
    if (_stat(path, &narrow) != 0)
        return -1;
    copy_status(status, &narrow);
    if ((narrow.st_mode & _S_IFMT) == _S_IFREG) {
        search = FindFirstFileA(path, &found);
        if (search != INVALID_HANDLE_VALUE) {
            status->st_size = ((__int64)found.nFileSizeHigh << 32) | found.nFileSizeLow;
            FindClose(search);
        }
    }
    return 0;
}
