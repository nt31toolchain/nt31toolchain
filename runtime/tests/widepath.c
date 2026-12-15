/* Wide-character path functions that the C runtime of 1993 does not have
   (runtime/nt31_wide.c). */
#include <direct.h>
#include <errno.h>
#include <share.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

static int failures;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (0)

int main(void)
{
    wchar_t drive[_MAX_DRIVE], directory[_MAX_DIR], name[_MAX_FNAME], extension[_MAX_EXT];
    wchar_t current[_MAX_PATH], of_drive[_MAX_PATH], small[4];
    FILE *file;

    _wsplitpath(L"c:\\one\\two.d/file.tar.gz", drive, directory, name, extension);
    CHECK(wcscmp(drive, L"c:") == 0);
    CHECK(wcscmp(directory, L"\\one\\two.d/") == 0);
    CHECK(wcscmp(name, L"file.tar") == 0);
    CHECK(wcscmp(extension, L".gz") == 0);

    _wsplitpath(L"name", drive, directory, name, extension);
    CHECK(drive[0] == 0 && directory[0] == 0 && extension[0] == 0);
    CHECK(wcscmp(name, L"name") == 0);

    CHECK(_wsplitpath_s(L"\\dir.x\\name", NULL, 0, NULL, 0, name, _MAX_FNAME, NULL, 0) == 0);
    CHECK(wcscmp(name, L"name") == 0);
    CHECK(_wsplitpath_s(L"longname.txt", NULL, 0, NULL, 0, small, 4, NULL, 0) == ERANGE);
    CHECK(small[0] == 0);
    CHECK(_wsplitpath_s(NULL, NULL, 0, NULL, 0, name, _MAX_FNAME, NULL, 0) == EINVAL);

    CHECK(_wgetcwd(current, _MAX_PATH) != NULL);
    CHECK(_wgetdcwd(0, of_drive, _MAX_PATH) != NULL);
    CHECK(_wcsicmp(current, of_drive) == 0);
    CHECK(_wgetdcwd(0, small, 2) == NULL);

    file = _wfsopen(L"widepath.tmp", L"w", _SH_DENYWR);
    CHECK(file != NULL);
    if (file) {
        CHECK(_wfsopen(L"widepath.tmp", L"w", _SH_DENYNO) == NULL);
        CHECK(fputs("x", file) >= 0);
        fclose(file);
        CHECK(_wremove(L"widepath.tmp") == 0);
    }

    if (failures == 0)
        printf("widepath: PASS\n");
    return failures == 0 ? 42 : 1;
}
