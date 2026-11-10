/* Locale names of Windows Vista for Windows NT 3.x, which has locale
   identifiers (LCID) only: LCIDToLocaleName, LocaleNameToLCID,
   GetLocaleInfoEx and the default locale names, and the ISO names of
   GetLocaleInfo of Windows NT 4.0. The table has the identifiers and names
   of the language tags (RFC 5646) that Windows uses for them; a name
   without a region ("de") is the neutral identifier of the language.
   Names and identifiers that are not in the table fail with
   ERROR_INVALID_PARAMETER. */
#include <windows.h>

#undef GetLocaleInfoW

struct locale_entry {
    LCID lcid;
    const WCHAR *name;
};

static const struct locale_entry locales[] = {
    {0x0401, L"ar-SA"},      {0x0402, L"bg-BG"},      {0x0403, L"ca-ES"},      {0x0404, L"zh-TW"},
    {0x0405, L"cs-CZ"},      {0x0406, L"da-DK"},      {0x0407, L"de-DE"},      {0x0408, L"el-GR"},
    {0x0409, L"en-US"},      {0x040A, L"es-ES_tradnl"}, {0x040B, L"fi-FI"},    {0x040C, L"fr-FR"},
    {0x040D, L"he-IL"},      {0x040E, L"hu-HU"},      {0x040F, L"is-IS"},      {0x0410, L"it-IT"},
    {0x0411, L"ja-JP"},      {0x0412, L"ko-KR"},      {0x0413, L"nl-NL"},      {0x0414, L"nb-NO"},
    {0x0415, L"pl-PL"},      {0x0416, L"pt-BR"},      {0x0417, L"rm-CH"},      {0x0418, L"ro-RO"},
    {0x0419, L"ru-RU"},      {0x041A, L"hr-HR"},      {0x041B, L"sk-SK"},      {0x041C, L"sq-AL"},
    {0x041D, L"sv-SE"},      {0x041E, L"th-TH"},      {0x041F, L"tr-TR"},      {0x0420, L"ur-PK"},
    {0x0421, L"id-ID"},      {0x0422, L"uk-UA"},      {0x0423, L"be-BY"},      {0x0424, L"sl-SI"},
    {0x0425, L"et-EE"},      {0x0426, L"lv-LV"},      {0x0427, L"lt-LT"},      {0x0429, L"fa-IR"},
    {0x042A, L"vi-VN"},      {0x042B, L"hy-AM"},      {0x042C, L"az-Latn-AZ"}, {0x042D, L"eu-ES"},
    {0x042F, L"mk-MK"},      {0x0436, L"af-ZA"},      {0x0437, L"ka-GE"},      {0x0438, L"fo-FO"},
    {0x0439, L"hi-IN"},      {0x043E, L"ms-MY"},      {0x043F, L"kk-KZ"},      {0x0441, L"sw-KE"},
    {0x0443, L"uz-Latn-UZ"}, {0x0444, L"tt-RU"},      {0x0445, L"bn-IN"},      {0x0446, L"pa-IN"},
    {0x0447, L"gu-IN"},      {0x0449, L"ta-IN"},      {0x044A, L"te-IN"},      {0x044B, L"kn-IN"},
    {0x044E, L"mr-IN"},      {0x0456, L"gl-ES"},      {0x0801, L"ar-IQ"},      {0x0804, L"zh-CN"},
    {0x0807, L"de-CH"},      {0x0809, L"en-GB"},      {0x080A, L"es-MX"},      {0x080C, L"fr-BE"},
    {0x0810, L"it-CH"},      {0x0813, L"nl-BE"},      {0x0814, L"nn-NO"},      {0x0816, L"pt-PT"},
    {0x081A, L"sr-Latn-CS"}, {0x081D, L"sv-FI"},      {0x0C01, L"ar-EG"},      {0x0C04, L"zh-HK"},
    {0x0C07, L"de-AT"},      {0x0C09, L"en-AU"},      {0x0C0A, L"es-ES"},      {0x0C0C, L"fr-CA"},
    {0x0C1A, L"sr-Cyrl-CS"}, {0x1001, L"ar-LY"},      {0x1004, L"zh-SG"},      {0x1007, L"de-LU"},
    {0x1009, L"en-CA"},      {0x100A, L"es-GT"},      {0x100C, L"fr-CH"},      {0x1401, L"ar-DZ"},
    {0x1407, L"de-LI"},      {0x1409, L"en-NZ"},      {0x140A, L"es-CR"},      {0x140C, L"fr-LU"},
    {0x1801, L"ar-MA"},      {0x1809, L"en-IE"},      {0x180A, L"es-PA"},      {0x1C01, L"ar-TN"},
    {0x1C09, L"en-ZA"},      {0x1C0A, L"es-DO"},      {0x2001, L"ar-OM"},      {0x2009, L"en-JM"},
    {0x200A, L"es-VE"},      {0x2401, L"ar-YE"},      {0x240A, L"es-CO"},      {0x2801, L"ar-SY"},
    {0x2809, L"en-BZ"},      {0x280A, L"es-PE"},      {0x2C01, L"ar-JO"},      {0x2C09, L"en-TT"},
    {0x2C0A, L"es-AR"},      {0x3001, L"ar-LB"},      {0x300A, L"es-EC"},      {0x3401, L"ar-KW"},
    {0x340A, L"es-CL"},      {0x3801, L"ar-AE"},      {0x380A, L"es-UY"},      {0x3C01, L"ar-BH"},
    {0x3C0A, L"es-PY"},      {0x4001, L"ar-QA"},      {0x400A, L"es-BO"},      {0x440A, L"es-SV"},
    {0x480A, L"es-HN"},      {0x4C0A, L"es-NI"},      {0x500A, L"es-PR"},
};

#define LOCALE_COUNT (sizeof(locales) / sizeof(locales[0]))
#define INVARIANT_LCID 0x007F

static WCHAR lower(WCHAR c) { return c >= L'A' && c <= L'Z' ? (WCHAR)(c + (L'a' - L'A')) : c; }

/* Equal without case, as far as `length` characters of `name` go (all
   of `name` if length < 0); `entry` must end there or at the hyphen. */
static BOOL same_name(LPCWSTR name, int length, LPCWSTR entry, BOOL to_hyphen)
{
    int i;

    for (i = 0; length < 0 ? name[i] != 0 : i < length; i++)
        if (lower(name[i]) != lower(entry[i]))
            return FALSE;
    return to_hyphen ? entry[i] == L'-' : entry[i] == 0;
}

static LCID default_lcid(LPCWSTR name)
{
    if (name == LOCALE_NAME_USER_DEFAULT)
        return GetUserDefaultLCID();
    if (lstrcmpiW(name, LOCALE_NAME_SYSTEM_DEFAULT) == 0)
        return GetSystemDefaultLCID();
    return 0;
}

static LCID lcid_of_name(LPCWSTR name)
{
    LCID found = default_lcid(name);
    int length = 0;
    size_t i;

    if (found != 0)
        return found;
    if (name[0] == 0)
        return INVARIANT_LCID;
    for (i = 0; i < LOCALE_COUNT; i++)
        if (same_name(name, -1, locales[i].name, FALSE))
            return locales[i].lcid;
    /* A language without a region: the neutral identifier. */
    while (name[length] != 0 && name[length] != L'-')
        length++;
    if (name[length] != 0)
        return 0;
    for (i = 0; i < LOCALE_COUNT; i++)
        if (same_name(name, length, locales[i].name, TRUE))
            return PRIMARYLANGID(locales[i].lcid);
    return 0;
}

/* The name and its length with the zero, or 0 for an unknown identifier;
   a neutral identifier gives the language of the first entry. */
static int name_of_lcid(LCID lcid, LPCWSTR *name)
{
    size_t i;
    int length = 0;

    if (lcid == LOCALE_USER_DEFAULT)
        lcid = GetUserDefaultLCID();
    else if (lcid == LOCALE_SYSTEM_DEFAULT)
        lcid = GetSystemDefaultLCID();
    if (lcid == INVARIANT_LCID) {
        *name = L"";
        return 1;
    }
    for (i = 0; i < LOCALE_COUNT; i++)
        if (locales[i].lcid == lcid) {
            *name = locales[i].name;
            return lstrlenW(*name) + 1;
        }
    if (SUBLANGID(LANGIDFROMLCID(lcid)) == SUBLANG_NEUTRAL && SORTIDFROMLCID(lcid) == 0)
        for (i = 0; i < LOCALE_COUNT; i++)
            if (PRIMARYLANGID(locales[i].lcid) == PRIMARYLANGID(LANGIDFROMLCID(lcid))) {
                *name = locales[i].name;
                while ((*name)[length] != L'-')
                    length++;
                return length + 1;
            }
    return 0;
}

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
    length = name_of_lcid(lcid, &found);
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
    lcid = lcid_of_name(name);
    if (lcid == 0 || (!(flags & LOCALE_ALLOW_NEUTRAL_NAMES) && SUBLANGID(LANGIDFROMLCID(lcid)) == SUBLANG_NEUTRAL &&
                      lcid != INVARIANT_LCID)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    return lcid;
}

int WINAPI nt31_get_locale_info_ex(LPCWSTR name, LCTYPE type, LPWSTR data, int size)
{
    LCID lcid = name == LOCALE_NAME_USER_DEFAULT ? GetUserDefaultLCID() : lcid_of_name(name);
    LPCWSTR found;
    int length;

    if (lcid == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    if ((type & ~(LCTYPE)LOCALE_NOUSEROVERRIDE) == LOCALE_SNAME) {
        length = name_of_lcid(lcid, &found);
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
    length = name_of_lcid(MAKELCID(LANGIDFROMLCID(lcid), SORT_DEFAULT), &name);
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
