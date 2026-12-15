/* Wide-character functions of later C runtimes on the runtime of 1993,
   which has only the narrow ones; see nt31_runtime.h and sys/stat.h
   of this directory.

   A file name goes to the narrow function in the ANSI code page: a name
   with a character outside that code page gives ENOENT. */

#include "nt31_runtime.h"

#include <windows.h>

#include <conio.h>
#include <process.h>
#include <direct.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <wchar.h>

static int to_ansi(const wchar_t *wide, char *narrow, int size)
{
    BOOL lost = FALSE;
    wchar_t buffer[MAX_PATH];

    wide = __nt31_plain_path(wide, buffer);
    if (WideCharToMultiByte(CP_ACP, 0, wide, -1, narrow, size, NULL, &lost) == 0
        || lost) {
        errno = ENOENT;
        return 0;
    }
    return 1;
}

NT31_CRT_WEAK int _sopen_s(int *fd, const char *path, int flags, int share, int mode)
{
    if (fd == NULL)
        return EINVAL;
    *fd = -1;
    if (path == NULL)
        return EINVAL;
    *fd = _sopen(path, flags, share, mode);
    return *fd == -1 ? errno : 0;
}

NT31_CRT_WEAK int _wsopen_s(int *fd, const wchar_t *path, int flags, int share, int mode)
{
    char narrow[MAX_PATH * 2];

    if (fd == NULL)
        return EINVAL;
    *fd = -1;
    if (path == NULL)
        return EINVAL;
    if (!to_ansi(path, narrow, sizeof(narrow)))
        return errno;
    *fd = _sopen(narrow, flags, share, mode);
    return *fd == -1 ? errno : 0;
}

/* The default mode of new files, as the functions of later runtimes; with
   the DLL runtime _fmode is the variable of crtdll.dll. */
NT31_CRT_WEAK int _set_fmode(int mode)
{
    if (mode != _O_TEXT && mode != _O_BINARY)
        return EINVAL;
    _fmode = mode;
    return 0;
}

NT31_CRT_WEAK int _get_fmode(int *mode)
{
    if (mode == NULL)
        return EINVAL;
    /* 0 is the text mode of the runtime of 1993. */
    *mode = _fmode == 0 ? _O_TEXT : _fmode;
    return 0;
}

NT31_CRT_WEAK int _get_wpgmptr(wchar_t **program)
{
    static wchar_t path[MAX_PATH];

    if (program == NULL)
        return EINVAL;
    if (path[0] == 0 && GetModuleFileNameW(NULL, path, MAX_PATH) == 0)
        return EINVAL;
    *program = path;
    return 0;
}

NT31_CRT_WEAK int _wstat(const wchar_t *path, struct _stat *status)
{
    char narrow[MAX_PATH * 2];

    return to_ansi(path, narrow, sizeof(narrow)) ? _stat(narrow, status) : -1;
}

NT31_CRT_WEAK wchar_t *_wgetcwd(wchar_t *buffer, int size)
{
    DWORD length = GetCurrentDirectoryW(0, NULL);

    if (length == 0) {
        errno = ENOENT;
        return NULL;
    }
    if (buffer == NULL) {
        if (size < (int)length)
            size = (int)length;
        buffer = malloc(size * sizeof(wchar_t));
        if (buffer == NULL) {
            errno = ENOMEM;
            return NULL;
        }
    } else if (size < (int)length) {
        errno = ERANGE;
        return NULL;
    }
    GetCurrentDirectoryW(size, buffer);
    return buffer;
}

NT31_CRT_WEAK int _wchdir(const wchar_t *path)
{
    char narrow[MAX_PATH * 2];

    return to_ansi(path, narrow, sizeof(narrow)) ? _chdir(narrow) : -1;
}

NT31_CRT_WEAK int _wmkdir(const wchar_t *path)
{
    char narrow[MAX_PATH * 2];

    return to_ansi(path, narrow, sizeof(narrow)) ? _mkdir(narrow) : -1;
}

NT31_CRT_WEAK int _wrmdir(const wchar_t *path)
{
    char narrow[MAX_PATH * 2];

    return to_ansi(path, narrow, sizeof(narrow)) ? _rmdir(narrow) : -1;
}

NT31_CRT_WEAK int _wunlink(const wchar_t *path)
{
    char narrow[MAX_PATH * 2];

    return to_ansi(path, narrow, sizeof(narrow)) ? _unlink(narrow) : -1;
}

NT31_CRT_WEAK int _wremove(const wchar_t *path)
{
    return _wunlink(path);
}

NT31_CRT_WEAK int _wrename(const wchar_t *from, const wchar_t *to)
{
    char narrowFrom[MAX_PATH * 2], narrowTo[MAX_PATH * 2];

    if (!to_ansi(from, narrowFrom, sizeof(narrowFrom))
        || !to_ansi(to, narrowTo, sizeof(narrowTo)))
        return -1;
    return rename(narrowFrom, narrowTo);
}

NT31_CRT_WEAK int _wsystem(const wchar_t *command)
{
    char narrow[2048];

    if (command == NULL)
        return system(NULL);
    return to_ansi(command, narrow, sizeof(narrow)) ? system(narrow) : -1;
}

/* _putenv of the C runtime of 1993 puts the string of the caller into the
   environment (it makes no copy): the string must stay. An assignment
   without a value removes the variable, and its string is not kept.
   nt31_runtime.h gives the name _putenv to the function below. */
#if defined(_M_IX86)
int __cdecl nt31_crt_putenv(const char *assignment) __asm__("__putenv");
#else
int __cdecl nt31_crt_putenv(const char *assignment) __asm__("_putenv");
#endif

static int put_environment(const char *assignment)
{
    char *copy = _strdup(assignment);
    size_t length = strlen(assignment);
    int result;

    if (copy == NULL)
        return -1;
    result = nt31_crt_putenv(copy);
    if (result != 0 || (length > 0 && assignment[length - 1] == '='))
        free(copy);
    return result;
}

int __cdecl _putenv(const char *assignment)
{
    return put_environment(assignment);
}

#undef _wenviron
wchar_t ***__nt31_wenviron(void)
{
    static wchar_t **table;
    /* Windows NT 3.1 has only the ANSI form of the environment block. */
    const char *block = (const char *)GetEnvironmentStrings(), *entry;
    wchar_t **fresh, *strings;
    int count = 0, characters = 0, i = 0;

    if (block == NULL)
        return &table;
    /* As the C runtime does: without the entries of the system that begin
       with "=" (the current directory of each drive). */
    for (entry = block; *entry != 0; entry += strlen(entry) + 1) {
        if (*entry == '=')
            continue;
        ++count;
        characters += MultiByteToWideChar(CP_ACP, 0, entry, -1, NULL, 0);
    }
    fresh = malloc((count + 1) * sizeof(wchar_t *) + characters * sizeof(wchar_t));
    if (fresh == NULL)
        return &table;
    strings = (wchar_t *)(fresh + count + 1);
    for (entry = block; *entry != 0; entry += strlen(entry) + 1) {
        if (*entry == '=')
            continue;
        fresh[i++] = strings;
        strings += MultiByteToWideChar(CP_ACP, 0, entry, -1, strings, characters);
    }
    fresh[i] = NULL;
    free(table);
    table = fresh;
    return &table;
}

NT31_CRT_WEAK wchar_t *_wgetenv(const wchar_t *name)
{
    /* One buffer for all calls; CPython copies the result at once. */
    static wchar_t *value;
    DWORD size = GetEnvironmentVariableW(name, NULL, 0);

    if (size == 0)
        return NULL;
    free(value);
    value = malloc(size * sizeof(wchar_t));
    if (value == NULL)
        return NULL;
    GetEnvironmentVariableW(name, value, size);
    return value;
}

NT31_CRT_WEAK int _wputenv(const wchar_t *assignment)
{
    char narrow[4096];
    wchar_t name[512];
    const wchar_t *equals = wcschr(assignment, L'=');
    size_t length;

    if (equals == NULL || equals == assignment) {
        errno = EINVAL;
        return -1;
    }
    length = equals - assignment;
    if (length >= sizeof(name) / sizeof(name[0])) {
        errno = EINVAL;
        return -1;
    }
    memcpy(name, assignment, length * sizeof(wchar_t));
    name[length] = 0;
    if (!SetEnvironmentVariableW(name, equals[1] != 0 ? equals + 1 : NULL)) {
        errno = EINVAL;
        return -1;
    }
    /* The narrow environment of the C runtime, for system() and getenv(). */
    if (to_ansi(assignment, narrow, sizeof(narrow)))
        put_environment(narrow);
    return 0;
}

int _wputenv_s(const wchar_t *name, const wchar_t *value)
{
    char narrow[4096];
    wchar_t *assignment;
    size_t size = wcslen(name) + wcslen(value) + 2;

    if (!SetEnvironmentVariableW(name, value[0] != 0 ? value : NULL))
        return EINVAL;
    assignment = malloc(size * sizeof(wchar_t));
    if (assignment == NULL)
        return ENOMEM;
    wcscpy(assignment, name);
    wcscat(assignment, L"=");
    wcscat(assignment, value);
    if (to_ansi(assignment, narrow, sizeof(narrow)))
        put_environment(narrow);
    free(assignment);
    return 0;
}

int _putenv_s(const char *name, const char *value)
{
    char *assignment = malloc(strlen(name) + strlen(value) + 2);
    int result;

    if (assignment == NULL)
        return ENOMEM;
    sprintf(assignment, "%s=%s", name, value);
    result = put_environment(assignment) == 0 ? 0 : EINVAL;
    free(assignment);
    return result;
}

int _wdupenv_s(wchar_t **value, size_t *size, const wchar_t *name)
{
    const wchar_t *current = _wgetenv(name);

    *value = NULL;
    if (size != NULL)
        *size = 0;
    if (current == NULL)
        return 0;
    *value = _wcsdup(current);
    if (*value == NULL)
        return ENOMEM;
    if (size != NULL)
        *size = wcslen(current) + 1;
    return 0;
}

NT31_CRT_WEAK wchar_t *_wfullpath(wchar_t *buffer, const wchar_t *path, size_t size)
{
    wchar_t *filePart;
    DWORD length = GetFullPathNameW(path, 0, NULL, &filePart);

    if (length == 0) {
        errno = ENOENT;
        return NULL;
    }
    if (buffer == NULL) {
        size = length + 1;
        buffer = malloc(size * sizeof(wchar_t));
        if (buffer == NULL) {
            errno = ENOMEM;
            return NULL;
        }
    } else if (size < length + 1) {
        errno = ERANGE;
        return NULL;
    }
    GetFullPathNameW(path, (DWORD)size, buffer, &filePart);
    return buffer;
}

int _wfopen_s(FILE **file, const wchar_t *name, const wchar_t *mode)
{
    *file = _wfopen(name, mode);
    return *file != NULL ? 0 : errno;
}

FILE *_wfreopen(const wchar_t *name, const wchar_t *mode, FILE *stream)
{
    char narrow_name[MAX_PATH * 2], narrow_mode[16];

    if (!to_ansi(name, narrow_name, sizeof(narrow_name)) || !to_ansi(mode, narrow_mode, sizeof(narrow_mode)))
        return NULL;
    return freopen(narrow_name, narrow_mode, stream);
}

int _wfreopen_s(FILE **file, const wchar_t *name, const wchar_t *mode, FILE *stream)
{
    *file = _wfreopen(name, mode, stream);
    return *file != NULL ? 0 : errno;
}

NT31_CRT_WEAK int _wchmod(const wchar_t *path, int mode)
{
    char narrow[MAX_PATH * 2];

    return to_ansi(path, narrow, sizeof(narrow)) ? _chmod(narrow, mode) : -1;
}

NT31_CRT_WEAK int _waccess(const wchar_t *path, int mode)
{
    char narrow[MAX_PATH * 2];

    return to_ansi(path, narrow, sizeof(narrow)) ? _access(narrow, mode) : -1;
}

int _umask_s(int mode, int *old)
{
    *old = _umask(mode);
    return 0;
}

int _wcslwr_s(wchar_t *text, size_t size)
{
    if (text == NULL || wcsnlen(text, size) == size)
        return EINVAL;
    _wcslwr(text);
    return 0;
}

int _wcsupr_s(wchar_t *text, size_t size)
{
    if (text == NULL || wcsnlen(text, size) == size)
        return EINVAL;
    _wcsupr(text);
    return 0;
}

int _vsnwprintf_s(wchar_t *buffer, size_t size, size_t count, const wchar_t *format, va_list arguments)
{
    size_t limit = count == (size_t)-1 || count >= size ? size : count + 1;
    int length;

    if (buffer == NULL || size == 0)
        return -1;
    length = _vsnwprintf(buffer, limit, format, arguments);
    if (length < 0 || (size_t)length >= limit) {
        buffer[count == (size_t)-1 || count < size ? limit - 1 : 0] = 0;
        return -1;
    }
    buffer[length] = 0;
    return length;
}

int _snwprintf_s(wchar_t *buffer, size_t size, size_t count, const wchar_t *format, ...)
{
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = _vsnwprintf_s(buffer, size, count, format, arguments);
    va_end(arguments);
    return length;
}

int __nt31_vswprintf(wchar_t *buffer, size_t size, const wchar_t *format, va_list arguments)
{
    int length;

    if (size == 0)
        return -1;
    length = _vsnwprintf(buffer, size, format, arguments);
    if (length < 0 || (size_t)length >= size) {
        buffer[size - 1] = 0;
        return -1;
    }
    return length;
}

int __nt31_swprintf(wchar_t *buffer, size_t size, const wchar_t *format, ...)
{
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = __nt31_vswprintf(buffer, size, format, arguments);
    va_end(arguments);
    return length;
}

int swprintf_s(wchar_t *buffer, size_t size, const wchar_t *format, ...)
{
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = _vsnwprintf_s(buffer, size, size - 1, format, arguments);
    va_end(arguments);
    return length;
}

int wprintf_s(const wchar_t *format, ...)
{
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = vwprintf(format, arguments);
    va_end(arguments);
    return length;
}

int printf_s(const char *format, ...)
{
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = vprintf(format, arguments);
    va_end(arguments);
    return length;
}

int fprintf_s(FILE *file, const char *format, ...)
{
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = vfprintf(file, format, arguments);
    va_end(arguments);
    return length;
}

NT31_CRT_WEAK wchar_t *fgetws(wchar_t *buffer, int size, FILE *file)
{
    int i = 0;

    if (size <= 0)
        return NULL;
    while (i < size - 1) {
        wint_t c = fgetwc(file);

        if (c == WEOF)
            break;
        buffer[i++] = (wchar_t)c;
        if (c == L'\n')
            break;
    }
    if (i == 0)
        return NULL;
    buffer[i] = 0;
    return buffer;
}

int ctime_s(char *buffer, size_t size, const time_t *time)
{
    const char *text = ctime(time);

    if (buffer == NULL || size < 26 || text == NULL) {
        if (buffer != NULL && size > 0)
            buffer[0] = 0;
        return EINVAL;
    }
    strcpy(buffer, text);
    return 0;
}

NT31_CRT_WEAK int _wtoi(const wchar_t *text)
{
    return (int)wcstol(text, NULL, 10);
}

int _cputws(const wchar_t *text)
{
    DWORD written;
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);

    return WriteConsoleW(console, text, (DWORD)wcslen(text), &written, NULL) ? 0 : -1;
}

wint_t _getwch(void)
{
    return (wint_t)_getch();
}

/* The console functions of the runtime of 1993 for one character, in the
   code page of the console. */
wint_t _getwche(void)
{
    char narrow = (char)_getche();
    wchar_t wide;

    if (MultiByteToWideChar(GetConsoleCP(), 0, &narrow, 1, &wide, 1) != 1)
        wide = (wchar_t)(unsigned char)narrow;
    return wide;
}

wint_t _putwch(wchar_t character)
{
    char narrow[8];
    int length = WideCharToMultiByte(GetConsoleOutputCP(), 0, &character, 1, narrow, sizeof(narrow), NULL, NULL), i;

    for (i = 0; i < length; ++i)
        if (_putch((unsigned char)narrow[i]) == EOF)
            return WEOF;
    return length > 0 ? character : WEOF;
}

wint_t _ungetwch(wint_t character)
{
    char narrow[8];
    wchar_t wide = (wchar_t)character;

    if (WideCharToMultiByte(GetConsoleCP(), 0, &wide, 1, narrow, sizeof(narrow), NULL, NULL) != 1)
        return WEOF;
    return _ungetch((unsigned char)narrow[0]) == EOF ? WEOF : character;
}

/* The process functions for wide characters, on those of the runtime of
   1993 with the names in the ANSI code page. */
static char *narrowed(const wchar_t *text)
{
    int size = WideCharToMultiByte(CP_ACP, 0, text, -1, NULL, 0, NULL, NULL);
    char *result = size > 0 ? malloc((size_t)size) : NULL;

    if (result != NULL)
        WideCharToMultiByte(CP_ACP, 0, text, -1, result, size, NULL, NULL);
    return result;
}

static char **narrowed_list(const wchar_t *const *list)
{
    size_t count = 0, i;
    char **result;

    if (list == NULL)
        return NULL;
    while (list[count] != NULL)
        ++count;
    result = calloc(count + 1, sizeof(char *));
    for (i = 0; result != NULL && i < count; ++i)
        result[i] = narrowed(list[i]);
    return result;
}

static void free_list(char **list)
{
    size_t i;

    for (i = 0; list != NULL && list[i] != NULL; ++i)
        free(list[i]);
    free(list);
}

static intptr_t spawn_narrowed(int mode, const wchar_t *path, const wchar_t *const *argv,
                               const wchar_t *const *env, int execute)
{
    char *name = narrowed(path), **arguments = narrowed_list(argv), **environment = narrowed_list(env);
    intptr_t result = -1;

    if (name == NULL || arguments == NULL || (env != NULL && environment == NULL))
        errno = ENOMEM;
    else if (execute)
        result = env != NULL ? _execve(name, (const char *const *)arguments, (const char *const *)environment)
                             : _execv(name, (const char *const *)arguments);
    else
        result = env != NULL ? _spawnve(mode, name, (const char *const *)arguments, (const char *const *)environment)
                             : _spawnv(mode, name, (const char *const *)arguments);
    free(name);
    free_list(arguments);
    free_list(environment);
    return result;
}

NT31_CRT_WEAK intptr_t _wspawnv(int mode, const wchar_t *path, const wchar_t *const *argv)
{
    return spawn_narrowed(mode, path, argv, NULL, 0);
}

NT31_CRT_WEAK intptr_t _wspawnve(int mode, const wchar_t *path, const wchar_t *const *argv, const wchar_t *const *env)
{
    return spawn_narrowed(mode, path, argv, env, 0);
}

NT31_CRT_WEAK intptr_t _wexecv(const wchar_t *path, const wchar_t *const *argv)
{
    return spawn_narrowed(0, path, argv, NULL, 1);
}

NT31_CRT_WEAK intptr_t _wexecve(const wchar_t *path, const wchar_t *const *argv, const wchar_t *const *env)
{
    return spawn_narrowed(0, path, argv, env, 1);
}

/* File status with 64-bit times and sizes. */

static void widen_status(struct _stat64 *to, const struct _stati64 *from)
{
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

int _stat64(const char *path, struct _stat64 *status)
{
    struct _stati64 narrow;

    if (_stati64(path, &narrow) != 0)
        return -1;
    widen_status(status, &narrow);
    return 0;
}

int _fstat64(int fd, struct _stat64 *status)
{
    struct _stati64 narrow;

    if (_fstati64(fd, &narrow) != 0)
        return -1;
    widen_status(status, &narrow);
    return 0;
}

int _wstat64(const wchar_t *path, struct _stat64 *status)
{
    char narrow[MAX_PATH * 2];

    return to_ansi(path, narrow, sizeof(narrow)) ? _stat64(narrow, status) : -1;
}

/* Directory search. */

static void copy_found(struct _wfinddata_t *data, const WIN32_FIND_DATAW *found)
{
    data->attrib = found->dwFileAttributes;
    data->time_create = -1;
    data->time_access = -1;
    data->time_write = -1;
    data->size = found->nFileSizeLow;
    wcsncpy_s(data->name, sizeof(data->name) / sizeof(data->name[0]), found->cFileName, _TRUNCATE);
}

NT31_CRT_WEAK intptr_t _wfindfirst(const wchar_t *pattern, struct _wfinddata_t *data)
{
    WIN32_FIND_DATAW found;
    HANDLE search = FindFirstFileW(pattern, &found);

    if (search == INVALID_HANDLE_VALUE) {
        errno = ENOENT;
        return -1;
    }
    copy_found(data, &found);
    return (intptr_t)search;
}

NT31_CRT_WEAK int _wfindnext(intptr_t handle, struct _wfinddata_t *data)
{
    WIN32_FIND_DATAW found;

    if (!FindNextFileW((HANDLE)handle, &found)) {
        errno = ENOENT;
        return -1;
    }
    copy_found(data, &found);
    return 0;
}

NT31_CRT_WEAK wchar_t *_wgetdcwd(int drive, wchar_t *buffer, int size)
{
    char narrow[MAX_PATH];
    int length;

    if (_getdcwd(drive, narrow, sizeof(narrow)) == NULL)
        return NULL;
    length = MultiByteToWideChar(CP_ACP, 0, narrow, -1, NULL, 0);
    if (buffer == NULL) {
        if (size < length)
            size = length;
        buffer = malloc(size * sizeof(wchar_t));
        if (buffer == NULL) {
            errno = ENOMEM;
            return NULL;
        }
    } else if (size < length) {
        errno = ERANGE;
        return NULL;
    }
    MultiByteToWideChar(CP_ACP, 0, narrow, -1, buffer, size);
    return buffer;
}

static int copy_part(wchar_t *target, size_t size, const wchar_t *begin, const wchar_t *end)
{
    size_t length = end - begin;

    if (target == NULL)
        return 1;
    if (length >= size) {
        if (size != 0)
            target[0] = 0;
        return 0;
    }
    memcpy(target, begin, length * sizeof(wchar_t));
    target[length] = 0;
    return 1;
}

int _wsplitpath_s(const wchar_t *path, wchar_t *drive, size_t drive_size, wchar_t *directory,
                  size_t directory_size, wchar_t *name, size_t name_size, wchar_t *extension,
                  size_t extension_size)
{
    const wchar_t *after_drive = path, *base, *dot = NULL, *end, *p;

    if (path == NULL)
        return errno = EINVAL;
    if (path[0] != 0 && path[1] == L':')
        after_drive = path + 2;
    base = after_drive;
    for (p = after_drive; *p != 0; ++p) {
        if (*p == L'\\' || *p == L'/') {
            base = p + 1;
            dot = NULL;
        } else if (*p == L'.') {
            dot = p;
        }
    }
    end = p;
    if (dot == NULL)
        dot = end;
    if (!copy_part(drive, drive_size, path, after_drive)
        || !copy_part(directory, directory_size, after_drive, base)
        || !copy_part(name, name_size, base, dot)
        || !copy_part(extension, extension_size, dot, end))
        return errno = ERANGE;
    return 0;
}

NT31_CRT_WEAK void _wsplitpath(const wchar_t *path, wchar_t *drive, wchar_t *directory, wchar_t *name, wchar_t *extension)
{
    _wsplitpath_s(path, drive, _MAX_DRIVE, directory, _MAX_DIR, name, _MAX_FNAME, extension, _MAX_EXT);
}

NT31_CRT_WEAK int fputws(const wchar_t *text, FILE *file)
{
    for (; *text != 0; ++text)
        if (fputwc(*text, file) == WEOF)
            return EOF;
    return 0;
}

int fwide(FILE *file, int mode)
{
    (void)file;
    (void)mode;
    return 0;
}
