/* The path functions of Windows 8 (<pathcch.h>) for programs that run on
   earlier systems: drive, UNC and \\?\ roots; "." and ".." are removed
   behind the root. */
#include <windows.h>
#include <pathcch.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static int is_separator(WCHAR c)
{
    return c == L'\\' || c == L'/';
}

static int is_drive(const WCHAR *path)
{
    return ((path[0] >= L'A' && path[0] <= L'Z')
            || (path[0] >= L'a' && path[0] <= L'z'))
           && path[1] == L':';
}

/* The length of the root of the path, or 0 if it has none. */
static size_t root_length(const WCHAR *path)
{
    size_t i;
    int parts;

    if (is_drive(path))
        return is_separator(path[2]) ? 3 : 2;
    if (!is_separator(path[0]))
        return 0;
    if (!is_separator(path[1]))
        return 1;
    /* \\?\X:\ and \\.\X:\ */
    if ((path[2] == L'?' || path[2] == L'.') && is_separator(path[3])
        && is_drive(path + 4))
        return is_separator(path[6]) ? 7 : 6;
    /* \\server\share\ */
    i = 2;
    for (parts = 0; parts < 2; parts++) {
        while (path[i] != 0 && !is_separator(path[i]))
            i++;
        if (path[i] == 0)
            return i;
        i++;
    }
    return i;
}

HRESULT WINAPI PathCchSkipRoot(PCWSTR path, PCWSTR *rootEnd)
{
    size_t length = path != NULL ? root_length(path) : 0;

    if (length == 0)
        return E_INVALIDARG;
    *rootEnd = path + length;
    return S_OK;
}

HRESULT WINAPI PathCchRemoveFileSpec(PWSTR path, size_t size)
{
    size_t root = root_length(path);
    size_t end = wcsnlen(path, size);
    size_t cut = end;

    while (cut > root && is_separator(path[cut - 1]))
        cut--;
    while (cut > root && !is_separator(path[cut - 1]))
        cut--;
    while (cut > root && is_separator(path[cut - 1]))
        cut--;
    if (cut == end)
        return S_FALSE;
    path[cut] = 0;
    return S_OK;
}

HRESULT WINAPI PathCchCombineEx(PWSTR out, size_t size, PCWSTR path,
                                PCWSTR more, ULONG flags)
{
    WCHAR *joined;
    size_t pathLength = path != NULL ? wcslen(path) : 0;
    size_t moreLength = more != NULL ? wcslen(more) : 0;
    size_t root, in, used;
    HRESULT result = E_INVALIDARG;

    if (out == NULL || size == 0 || (path == NULL && more == NULL))
        return E_INVALIDARG;
    joined = malloc((pathLength + moreLength + 4) * sizeof(WCHAR));
    if (joined == NULL)
        return (HRESULT)0x8007000EL;

    if (more == NULL || moreLength == 0) {
        wcscpy(joined, path);
    } else if (path == NULL || pathLength == 0 || is_drive(more)
               || (is_separator(more[0]) && is_separator(more[1]))) {
        wcscpy(joined, more);
    } else if (is_separator(more[0])) {
        /* Relative to the root of the first path. */
        size_t pathRoot = root_length(path);

        while (pathRoot > 0 && is_separator(path[pathRoot - 1]))
            pathRoot--;
        memcpy(joined, path, pathRoot * sizeof(WCHAR));
        wcscpy(joined + pathRoot, more);
    } else {
        wcscpy(joined, path);
        if (!is_separator(joined[pathLength - 1]))
            wcscat(joined, L"\\");
        wcscat(joined, more);
    }

    /* Remove "." and ".." components behind the root. */
    root = root_length(joined);
    if (root >= size)
        goto done;
    memcpy(out, joined, root * sizeof(WCHAR));
    used = root;
    in = root;
    while (joined[in] != 0) {
        size_t length = 0;

        while (joined[in + length] != 0 && !is_separator(joined[in + length]))
            length++;
        if (length == 2 && joined[in] == L'.' && joined[in + 1] == L'.') {
            while (used > root && is_separator(out[used - 1]))
                used--;
            while (used > root && !is_separator(out[used - 1]))
                used--;
        } else if (length > 0 && !(length == 1 && joined[in] == L'.')) {
            if (used > root && !is_separator(out[used - 1])) {
                if (used + 1 >= size)
                    goto done;
                out[used++] = L'\\';
            }
            if (used + length >= size)
                goto done;
            memcpy(out + used, joined + in, length * sizeof(WCHAR));
            used += length;
        }
        in += length;
        while (is_separator(joined[in]))
            in++;
    }
    while (used > root && is_separator(out[used - 1]))
        used--;
    if (used == 0) {
        if (size < 2)
            goto done;
        out[used++] = L'\\';
    }
    out[used] = 0;
    result = S_OK;

done:
    if (result != S_OK)
        out[0] = 0;
    free(joined);
    return result;
}

HRESULT WINAPI PathCchCombine(PWSTR out, size_t size, PCWSTR path, PCWSTR more)
{
    return PathCchCombineEx(out, size, path, more, PATHCCH_NONE);
}
