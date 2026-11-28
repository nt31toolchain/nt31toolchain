/* Locale names of Windows Vista for Windows NT 3.x, which has locale
   identifiers (LCID) only: LCIDToLocaleName, LocaleNameToLCID,
   GetLocaleInfoEx and the default locale names, and the ISO names of
   GetLocaleInfo of Windows NT 4.0, with the table of the run-time library
   (nt31_locale_names.c). Names and identifiers that are not in the table
   fail with ERROR_INVALID_PARAMETER. */
#include <windows.h>

#undef GetLocaleInfoW

#define INVARIANT_LCID 0x007F

static int copy_name(LPCWSTR name, int length, LPWSTR target, int size)
{
    if (size == 0)
        return length;
    if (target == NULL || size < length) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return 0;
    }
    memcpy(target, name, (length - 1) * sizeof(WCHAR));
    target[length - 1] = 0;
    return length;
}

int WINAPI nt31_lcid_to_locale_name(LCID lcid, LPWSTR name, int size, DWORD flags)
{
    LPCWSTR found;
    int length;

    if (flags & ~(DWORD)LOCALE_ALLOW_NEUTRAL_NAMES || size < 0) {
        SetLastError(ERROR_INVALID_FLAGS);
        return 0;
    }
    length = __nt31_locale_name_of_lcid(lcid, &found);
    if (length == 0 ||
        (!(flags & LOCALE_ALLOW_NEUTRAL_NAMES) && SUBLANGID(LANGIDFROMLCID(lcid)) == SUBLANG_NEUTRAL &&
         lcid != INVARIANT_LCID)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    return copy_name(found, length, name, size);
}

LCID WINAPI nt31_locale_name_to_lcid(LPCWSTR name, DWORD flags)
{
    LCID lcid;

    if (flags & ~(DWORD)LOCALE_ALLOW_NEUTRAL_NAMES) {
        SetLastError(ERROR_INVALID_FLAGS);
        return 0;
    }
    lcid = __nt31_lcid_of_locale_name(name);
    if (lcid == 0 || (!(flags & LOCALE_ALLOW_NEUTRAL_NAMES) && SUBLANGID(LANGIDFROMLCID(lcid)) == SUBLANG_NEUTRAL &&
                      lcid != INVARIANT_LCID)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    return lcid;
}

int WINAPI nt31_get_locale_info_ex(LPCWSTR name, LCTYPE type, LPWSTR data, int size)
{
    LCID lcid = name == LOCALE_NAME_USER_DEFAULT ? GetUserDefaultLCID() : __nt31_lcid_of_locale_name(name);
    LPCWSTR found;
    int length;

    if (lcid == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    if ((type & ~(LCTYPE)LOCALE_NOUSEROVERRIDE) == LOCALE_SNAME) {
        length = __nt31_locale_name_of_lcid(lcid, &found);
        if (length == 0) {
            SetLastError(ERROR_INVALID_PARAMETER);
            return 0;
        }
        return copy_name(found, length, data, size);
    }
    return nt31_get_locale_info_w(lcid, type, data, size);
}

/* The language (ISO 639) or the region (ISO 3166) of the first `count`
   characters of a name, and its length with the zero; 0 if the name has
   no such part. The region is the last part before a sort name:
   "es-ES_tradnl" gives "ES". */
static int iso_part(LPCWSTR name, int count, BOOL region, LPCWSTR *part)
{
    int start = 0, end = 0;

    while (end < count && name[end] != L'_' && (region || name[end] != L'-')) {
        if (name[end] == L'-')
            start = end + 1;
        end++;
    }
    if (end == start || (region && start == 0))
        return 0;
    *part = name + start;
    return end - start + 1;
}

int WINAPI nt31_get_locale_info_w(LCID lcid, LCTYPE type, LPWSTR data, int size)
{
    LCTYPE kind = type & ~(LCTYPE)LOCALE_NOUSEROVERRIDE;
    int length = GetLocaleInfoW(lcid, type, data, size);
    DWORD error;
    LPCWSTR name, part;

    if (length != 0 || (kind != LOCALE_SISO639LANGNAME && kind != LOCALE_SISO3166CTRYNAME))
        return length;
    error = GetLastError();
    length = __nt31_locale_name_of_lcid(MAKELCID(LANGIDFROMLCID(lcid), SORT_DEFAULT), &name);
    if (length == 0 || (length = iso_part(name, length - 1, kind == LOCALE_SISO3166CTRYNAME, &part)) == 0) {
        SetLastError(error);
        return 0;
    }
    return copy_name(part, length, data, size);
}

int WINAPI nt31_user_default_locale_name(LPWSTR name, int size)
{
    return nt31_lcid_to_locale_name(GetUserDefaultLCID(), name, size, 0);
}

int WINAPI nt31_system_default_locale_name(LPWSTR name, int size)
{
    return nt31_lcid_to_locale_name(GetSystemDefaultLCID(), name, size, 0);
}
