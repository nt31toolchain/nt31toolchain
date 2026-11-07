/* String functions of later C runtimes: the bounds-checked "_s" family and
   strnlen/wcsnlen; see nt31_runtime.h. A function that finds an
   error returns the error code; no handler is called. */

#include "nt31_runtime.h"

#include <windows.h>

#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <io.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <wchar.h>

size_t strnlen(const char *text, size_t limit)
{
    size_t length = 0;

    while (length < limit && text[length] != 0)
        length++;
    return length;
}

NT31_CRT_WEAK int _heapmin(void)
{
    return 0;
}

size_t wcsnlen(const wchar_t *text, size_t limit)
{
    size_t length = 0;

    while (length < limit && text[length] != 0)
        length++;
    return length;
}

int wcsncpy_s(wchar_t *to, size_t size, const wchar_t *from, size_t count)
{
    size_t length;

    if (to == NULL || size == 0)
        return EINVAL;
    if (from == NULL) {
        to[0] = 0;
        return EINVAL;
    }
    length = wcsnlen(from, count);
    if (length >= size) {
        /* _TRUNCATE: as much as fits. */
        if (count != (size_t)-1) {
            to[0] = 0;
            return ERANGE;
        }
        length = size - 1;
    }
    memcpy(to, from, length * sizeof(wchar_t));
    to[length] = 0;
    return 0;
}

int wcscpy_s(wchar_t *to, size_t size, const wchar_t *from)
{
    return wcsncpy_s(to, size, from, size);
}

int wcscat_s(wchar_t *to, size_t size, const wchar_t *from)
{
    size_t used = wcsnlen(to, size);

    if (used == size)
        return EINVAL;
    return wcscpy_s(to + used, size - used, from);
}

wchar_t *wcstok_s(wchar_t *text, const wchar_t *delimiters, wchar_t **context)
{
    wchar_t *token;

    if (text == NULL)
        text = *context;
    text += wcsspn(text, delimiters);
    if (*text == 0) {
        *context = text;
        return NULL;
    }
    token = text;
    text += wcscspn(text, delimiters);
    if (*text != 0)
        *text++ = 0;
    *context = text;
    return token;
}

int strncpy_s(char *to, size_t size, const char *from, size_t count)
{
    size_t length = 0;

    if (to == NULL || size == 0)
        return EINVAL;
    while (length < count && from[length] != 0)
        length++;
    if (length >= size) {
        if (count != (size_t)-1) {
            to[0] = 0;
            return ERANGE;
        }
        length = size - 1;
    }
    memcpy(to, from, length);
    to[length] = 0;
    return 0;
}

int strcpy_s(char *to, size_t size, const char *from)
{
    return strncpy_s(to, size, from, size);
}

int wcsncat_s(wchar_t *to, size_t size, const wchar_t *from, size_t count)
{
    size_t used = wcsnlen(to, size);

    if (used == size)
        return EINVAL;
    return wcsncpy_s(to + used, size - used, from, count);
}

int strcat_s(char *to, size_t size, const char *from)
{
    size_t used = strnlen(to, size);

    if (used == size)
        return EINVAL;
    return strcpy_s(to + used, size - used, from);
}

int strncat_s(char *to, size_t size, const char *from, size_t count)
{
    size_t used = strnlen(to, size);

    if (used == size)
        return EINVAL;
    return strncpy_s(to + used, size - used, from, count);
}

int memcpy_s(void *to, size_t size, const void *from, size_t count)
{
    if (count == 0)
        return 0;
    if (to == NULL)
        return EINVAL;
    if (from == NULL || count > size) {
        memset(to, 0, size);
        return from == NULL ? EINVAL : ERANGE;
    }
    memcpy(to, from, count);
    return 0;
}

int memmove_s(void *to, size_t size, const void *from, size_t count)
{
    if (count == 0)
        return 0;
    if (to == NULL || from == NULL)
        return EINVAL;
    if (count > size)
        return ERANGE;
    memmove(to, from, count);
    return 0;
}

/* The count is the number of characters without the terminator, or
   _TRUNCATE; the return value is -1 if the text did not fit. */
int _vsnprintf_s(char *buffer, size_t size, size_t count, const char *format, va_list arguments)
{
    size_t limit = count == (size_t)-1 || count >= size ? size : count + 1;
    int length;

    if (buffer == NULL || size == 0)
        return -1;
    length = vsnprintf(buffer, limit, format, arguments);
    if (length < 0 || (size_t)length >= limit) {
        /* Not truncation by request: the buffer was too small. */
        if (count != (size_t)-1 && count >= size)
            buffer[0] = 0;
        return -1;
    }
    return length;
}

int vsnprintf_s(char *buffer, size_t size, size_t count, const char *format, va_list arguments)
{
    return _vsnprintf_s(buffer, size, count, format, arguments);
}

int _snprintf_s(char *buffer, size_t size, size_t count, const char *format, ...)
{
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = _vsnprintf_s(buffer, size, count, format, arguments);
    va_end(arguments);
    return length;
}

int vsprintf_s(char *buffer, size_t size, const char *format, va_list arguments)
{
    return _vsnprintf_s(buffer, size, size - 1, format, arguments);
}

int sprintf_s(char *buffer, size_t size, const char *format, ...)
{
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = _vsnprintf_s(buffer, size, size - 1, format, arguments);
    va_end(arguments);
    return length;
}

int wcstombs_s(size_t *converted, char *to, size_t size, const wchar_t *from, size_t count)
{
    size_t length;

    if (to == NULL) {
        length = wcstombs(NULL, from, 0);
        if (length == (size_t)-1)
            return EILSEQ;
        if (converted != NULL)
            *converted = length + 1;
        return 0;
    }
    if (size == 0)
        return EINVAL;
    length = wcstombs(to, from, count == (size_t)-1 || count >= size ? size - 1 : count);
    if (length == (size_t)-1) {
        to[0] = 0;
        return EILSEQ;
    }
    to[length] = 0;
    if (converted != NULL)
        *converted = length + 1;
    return 0;
}

int mbstowcs_s(size_t *converted, wchar_t *to, size_t size, const char *from, size_t count)
{
    size_t length;

    if (to == NULL) {
        length = mbstowcs(NULL, from, 0);
        if (length == (size_t)-1)
            return EILSEQ;
        if (converted != NULL)
            *converted = length + 1;
        return 0;
    }
    if (size == 0)
        return EINVAL;
    length = mbstowcs(to, from, count == (size_t)-1 || count >= size ? size - 1 : count);
    if (length == (size_t)-1) {
        to[0] = 0;
        return EILSEQ;
    }
    to[length] = 0;
    if (converted != NULL)
        *converted = length + 1;
    return 0;
}

int _dupenv_s(char **value, size_t *size, const char *name)
{
    const char *current = getenv(name);

    *value = NULL;
    if (size != NULL)
        *size = 0;
    if (current == NULL)
        return 0;
    *value = _strdup(current);
    if (*value == NULL)
        return ENOMEM;
    if (size != NULL)
        *size = strlen(current) + 1;
    return 0;
}

int getenv_s(size_t *required, char *buffer, size_t size, const char *name)
{
    const char *current = getenv(name);
    size_t length = current != NULL ? strlen(current) + 1 : 0;

    if (required != NULL)
        *required = length;
    if (length == 0) {
        if (buffer != NULL && size > 0)
            buffer[0] = 0;
        return 0;
    }
    if (buffer == NULL || size < length)
        return ERANGE;
    memcpy(buffer, current, length);
    return 0;
}

/* The count of characters that the format gives, without the end mark. */
int _vscprintf(const char *format, va_list arguments)
{
    return vsnprintf(NULL, 0, format, arguments);
}

/* The wide format function of the C runtime gives no count for a buffer
   that is too small: the buffer grows until the text fits. */
int _vscwprintf(const wchar_t *format, va_list arguments)
{
    size_t size = 256;

    for (;;) {
        wchar_t *buffer = malloc(size * sizeof(wchar_t));
        va_list copy;
        int count;

        if (buffer == NULL)
            return -1;
        va_copy(copy, arguments);
        count = _vsnwprintf(buffer, size, format, copy);
        va_end(copy);
        free(buffer);
        if (count >= 0 && (size_t)count < size)
            return count;
        if (size > 0x1000000)
            return -1;
        size *= 4;
    }
}

__int64 _strtoi64(const char *text, char **end, int base) { return strtoll(text, end, base); }
__int64 _atoi64(const char *text) { return strtoll(text, NULL, 10); }
unsigned __int64 _strtoui64(const char *text, char **end, int base) { return strtoull(text, end, base); }

int _controlfp_s(unsigned int *current, unsigned int value, unsigned int mask)
{
    unsigned int result = _controlfp(value, mask);

    if (current != NULL)
        *current = result;
    return 0;
}

int fopen_s(FILE **file, const char *name, const char *mode)
{
    if (file == NULL || name == NULL || mode == NULL)
        return EINVAL;
    *file = fopen(name, mode);
    return *file != NULL ? 0 : errno;
}

__int64 _wcstoi64(const wchar_t *text, wchar_t **end, int base) { return wcstoll(text, end, base); }
unsigned __int64 _wcstoui64(const wchar_t *text, wchar_t **end, int base) { return wcstoull(text, end, base); }

NT31_CRT_WEAK void _wperror(const wchar_t *text)
{
    const char *message = strerror(errno);

    if (text != NULL && text[0] != 0)
        fprintf(stderr, "%ls: ", text);
    fprintf(stderr, "%s\n", message != NULL ? message : "");
}

/* No block can be larger than the 2 GB address space of a process. The
   heap functions of Windows NT 3.x and the allocators of the C runtime
   round a size near 4 GB up to a small one. */
#define NT31_LARGEST_BLOCK ((size_t)0x7FFFFFFF)

#if defined(_M_IX86)
#define NT31_CRT_NAME(name) __asm__("_" name)
#else
#define NT31_CRT_NAME(name) __asm__(name)
#endif
void *__cdecl nt31_crt_malloc(size_t size) NT31_CRT_NAME("malloc");
void *__cdecl nt31_crt_calloc(size_t count, size_t size) NT31_CRT_NAME("calloc");
void *__cdecl nt31_crt_realloc(void *block, size_t size) NT31_CRT_NAME("realloc");

void *__cdecl malloc(size_t size)
{
    if (size > NT31_LARGEST_BLOCK) {
        errno = ENOMEM;
        return NULL;
    }
    return nt31_crt_malloc(size);
}

void *__cdecl calloc(size_t count, size_t size)
{
    if (size != 0 && count > NT31_LARGEST_BLOCK / size) {
        errno = ENOMEM;
        return NULL;
    }
    return nt31_crt_calloc(count, size);
}

void *__cdecl realloc(void *block, size_t size)
{
    if (size > NT31_LARGEST_BLOCK) {
        errno = ENOMEM;
        return NULL;
    }
    return nt31_crt_realloc(block, size);
}

/* Aligned allocation on the process heap. The block is larger than the
   request; the address and the requested size of the real block are just
   before the returned pointer. */
void *_aligned_malloc(size_t size, size_t alignment)
{
    unsigned char *raw, *aligned;

    if (alignment < sizeof(void *))
        alignment = sizeof(void *);
    if (alignment > NT31_LARGEST_BLOCK || size > NT31_LARGEST_BLOCK - alignment - 2 * sizeof(void *)) {
        errno = ENOMEM;
        return NULL;
    }
    raw = HeapAlloc(GetProcessHeap(), 0, size + alignment + 2 * sizeof(void *));
    if (raw == NULL)
        return NULL;
    aligned = raw + 2 * sizeof(void *);
    aligned += alignment - ((size_t)aligned % alignment);
    ((void **)aligned)[-1] = raw;
    ((size_t *)aligned)[-2] = size;
    return aligned;
}

static void swap_elements(unsigned char *a, unsigned char *b, size_t size)
{
    while (size-- > 0) {
        unsigned char value = *a;
        *a++ = *b;
        *b++ = value;
    }
}

/* qsort with a context for the comparison, in the argument order of the
   Microsoft runtime: quicksort with the middle element as pivot; the smaller
   part first, so that the depth is at most log2(count). */
void qsort_s(void *base, size_t count, size_t size,
             int (__cdecl *compare)(void *, const void *, const void *), void *context)
{
    unsigned char *first = base;

    if (base == NULL || compare == NULL || size == 0)
        return;
    while (count > 1) {
        size_t low = 0, high = count - 1, pivot = count / 2;

        for (;;) {
            while (low < pivot && compare(context, first + low * size, first + pivot * size) <= 0)
                ++low;
            while (high > pivot && compare(context, first + high * size, first + pivot * size) >= 0)
                --high;
            if (low >= high)
                break;
            swap_elements(first + low * size, first + high * size, size);
            if (low == pivot)
                pivot = high;
            else if (high == pivot)
                pivot = low;
        }
        if (pivot < count - pivot - 1) {
            qsort_s(first, pivot, size, compare, context);
            first += (pivot + 1) * size;
            count -= pivot + 1;
        } else {
            qsort_s(first + (pivot + 1) * size, count - pivot - 1, size, compare, context);
            count = pivot;
        }
    }
}

void *bsearch_s(const void *key, const void *base, size_t count, size_t size,
                int (__cdecl *compare)(void *, const void *, const void *), void *context)
{
    const unsigned char *first = base;

    if (base == NULL || compare == NULL || size == 0)
        return NULL;
    while (count > 0) {
        const unsigned char *middle = first + (count / 2) * size;
        int order = compare(context, key, middle);

        if (order == 0)
            return (void *)middle;
        if (order > 0) {
            first = middle + size;
            count -= count / 2 + 1;
        } else {
            count /= 2;
        }
    }
    return NULL;
}

/* A temporary file in the directory for temporary files; the system
   removes it when it is closed. tmpfile() of the C runtime of 1993 makes its
   file in the root directory of the current drive. */
errno_t _mktemp_s(char *name_template, size_t size)
{
    if (name_template == NULL || size == 0 || strlen(name_template) + 1 > size)
        return errno = EINVAL;
    return _mktemp(name_template) != NULL ? 0 : (errno = EINVAL);
}

errno_t _chsize_s(int fd, long long size)
{
    HANDLE file = (HANDLE)_get_osfhandle(fd);
    LONG high = 0, new_high;
    DWORD position;
    BOOL done;

    if (size < 0)
        return errno = EINVAL;
    if (size <= 0x7FFFFFFF)
        return _chsize(fd, (long)size) == 0 ? 0 : errno;
    if (file == INVALID_HANDLE_VALUE)
        return errno = EBADF;
    position = SetFilePointer(file, 0, &high, FILE_CURRENT);
    new_high = (LONG)(size >> 32);
    done = SetFilePointer(file, (LONG)size, &new_high, FILE_BEGIN) != 0xFFFFFFFF || GetLastError() == NO_ERROR;
    done = done && SetEndOfFile(file);
    SetFilePointer(file, (LONG)position, &high, FILE_BEGIN);
    return done ? 0 : (errno = ENOSPC);
}

int tmpfile_s(FILE **file)
{
    char directory[MAX_PATH], name[MAX_PATH];
    DWORD length;
    int descriptor;

    if (file == NULL)
        return EINVAL;
    *file = NULL;
    length = GetTempPathA(sizeof(directory), directory);
    if (length == 0 || length >= sizeof(directory) || GetTempFileNameA(directory, "tmp", 0, name) == 0)
        return ENOENT;
    descriptor = _open(name, _O_CREAT | _O_TRUNC | _O_RDWR | _O_BINARY | _O_TEMPORARY, _S_IREAD | _S_IWRITE);
    if (descriptor < 0) {
        DeleteFileA(name);
        return errno;
    }
    *file = _fdopen(descriptor, "w+b");
    if (*file == NULL) {
        _close(descriptor);
        return EMFILE;
    }
    return 0;
}

#undef tmpfile
#undef tmpnam

FILE *__nt31_tmpfile(void)
{
    FILE *file = NULL;

    return tmpfile_s(&file) == 0 ? file : NULL;
}

/* A file name in the directory for temporary files that no file has. With
   NULL the name is in a buffer of the function, as the standard says. */
char *__nt31_tmpnam(char *buffer)
{
    static char own[MAX_PATH];
    static LONG counter;
    char directory[MAX_PATH];
    DWORD length = GetTempPathA(sizeof(directory), directory);
    int attempt;

    if (buffer == NULL)
        buffer = own;
    if (length == 0 || length > sizeof(directory) - 24)
        return NULL;
    for (attempt = 0; attempt < 1000; ++attempt) {
        sprintf(buffer, "%st%lx%lx.tmp", directory, (unsigned long)GetCurrentProcessId() & 0xffff,
                (unsigned long)InterlockedIncrement(&counter) & 0xffff);
        if (GetFileAttributesA(buffer) == 0xFFFFFFFF)
            return buffer;
    }
    return NULL;
}

/* Without the collation rules of the locale: the comparison without case. */
NT31_CRT_WEAK int _strnicoll(const char *first, const char *second, size_t count)
{
    return _strnicmp(first, second, count);
}

/* The time zone values of the runtime, which later runtimes give with
   functions. The runtime of 1993 has a fixed daylight saving time step. */
int _get_timezone(long *seconds)
{
    if (seconds == NULL)
        return EINVAL;
    _tzset();
    *seconds = _timezone;
    return 0;
}

int _get_daylight(int *hours)
{
    if (hours == NULL)
        return EINVAL;
    _tzset();
    *hours = _daylight;
    return 0;
}

int _get_dstbias(long *seconds)
{
    if (seconds == NULL)
        return EINVAL;
    *seconds = -3600;
    return 0;
}

/* The name of the time zone: index 0 standard time, 1 daylight saving time. */
int _get_tzname(size_t *length, char *buffer, size_t size, int index)
{
    const char *name;

    if (length == NULL || index < 0 || index > 1 || (buffer == NULL) != (size == 0))
        return EINVAL;
    _tzset();
    name = _tzname[index];
    *length = strlen(name) + 1;
    if (buffer == NULL)
        return 0;
    if (*length > size) {
        buffer[0] = 0;
        return ERANGE;
    }
    memcpy(buffer, name, *length);
    return 0;
}

void _aligned_free(void *pointer)
{
    if (pointer != NULL)
        HeapFree(GetProcessHeap(), 0, ((void **)pointer)[-1]);
}

void *_aligned_realloc(void *pointer, size_t size, size_t alignment)
{
    void *moved;
    size_t old_size;

    if (pointer == NULL)
        return _aligned_malloc(size, alignment);
    if (size == 0) {
        _aligned_free(pointer);
        return NULL;
    }
    moved = _aligned_malloc(size, alignment);
    if (moved == NULL)
        return NULL;
    old_size = ((size_t *)pointer)[-2];
    memcpy(moved, pointer, old_size < size ? old_size : size);
    _aligned_free(pointer);
    return moved;
}
