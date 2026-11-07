/* Security functions of advapi32.dll that came after Windows NT 3.1, built
   from the functions that it has; see sddl.h, aclapi.h and winbase.h of
   this directory.

   The security descriptor strings (SDDL) know owner, group and a
   discretionary ACL with allow and deny entries. The ACL flags (protected,
   auto-inherited) have no meaning on this system and are ignored. "OW"
   (owner rights, a SID of Windows Vista) stands for the user of the
   calling process. */

#include "nt31_runtime.h"

#include <windows.h>

#include <aclapi.h>
#include <sddl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static BOOL fail(DWORD error) {
    SetLastError(error);
    return FALSE;
}

/* Well-known SIDs. */

typedef struct {
    WELL_KNOWN_SID_TYPE Type;
    const WCHAR *Alias; /* the two letters of SDDL, or NULL */
    BYTE Authority;
    BYTE Count;
    DWORD SubAuthority[2];
} KnownSid;

static const KnownSid knownSids[] = {
    {WinNullSid, NULL, 0, 1, {0, 0}},
    {WinWorldSid, L"WD", 1, 1, {0, 0}},
    {WinLocalSid, NULL, 2, 1, {0, 0}},
    {WinCreatorOwnerSid, L"CO", 3, 1, {0, 0}},
    {WinCreatorGroupSid, L"CG", 3, 1, {1, 0}},
    {WinNetworkSid, L"NU", 5, 1, {2, 0}},
    {WinInteractiveSid, L"IU", 5, 1, {4, 0}},
    {WinServiceSid, L"SU", 5, 1, {6, 0}},
    {WinAnonymousSid, L"AN", 5, 1, {7, 0}},
    {WinSelfSid, L"PS", 5, 1, {10, 0}},
    {WinAuthenticatedUserSid, L"AU", 5, 1, {11, 0}},
    {WinLocalSystemSid, L"SY", 5, 1, {18, 0}},
    {WinLocalServiceSid, L"LS", 5, 1, {19, 0}},
    {WinNetworkServiceSid, L"NS", 5, 1, {20, 0}},
    {WinBuiltinAdministratorsSid, L"BA", 5, 2, {32, 544}},
    {WinBuiltinUsersSid, L"BU", 5, 2, {32, 545}},
    {WinBuiltinGuestsSid, L"BG", 5, 2, {32, 546}},
};

static BOOL build_sid(const KnownSid *known, PSID sid, DWORD *size) {
    SID_IDENTIFIER_AUTHORITY authority = {{0, 0, 0, 0, 0, 0}};
    DWORD needed = GetSidLengthRequired(known->Count);
    BYTE i;

    if (*size < needed) {
        *size = needed;
        return fail(ERROR_INSUFFICIENT_BUFFER);
    }
    *size = needed;
    authority.Value[5] = known->Authority;
    if (!InitializeSid(sid, &authority, known->Count))
        return FALSE;
    for (i = 0; i < known->Count; ++i)
        *GetSidSubAuthority(sid, i) = known->SubAuthority[i];
    return TRUE;
}

BOOL WINAPI CreateWellKnownSid(WELL_KNOWN_SID_TYPE type, PSID domain, PSID sid, DWORD *size) {
    size_t i;
    (void)domain;
    for (i = 0; i < sizeof(knownSids) / sizeof(knownSids[0]); ++i)
        if (knownSids[i].Type == type)
            return build_sid(&knownSids[i], sid, size);
    return fail(ERROR_INVALID_PARAMETER);
}

BOOL WINAPI IsWellKnownSid(PSID sid, WELL_KNOWN_SID_TYPE type) {
    BYTE known[SECURITY_MAX_SID_SIZE];
    DWORD size = sizeof(known);
    return CreateWellKnownSid(type, NULL, known, &size) && EqualSid(sid, known);
}

/* TRUE in *member if the token (NULL: of the calling thread or process) has
   the SID as an enabled group or as its user. */
BOOL WINAPI CheckTokenMembership(HANDLE token, PSID sid, PBOOL member) {
    HANDLE opened = NULL;
    TOKEN_GROUPS *groups = NULL;
    union {
        TOKEN_USER User;
        char Space[256];
    } user;
    DWORD length = 0, i;
    BOOL ok = FALSE;

    *member = FALSE;
    if (!token) {
        if (!OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &opened) &&
            !OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &opened))
            return FALSE;
        token = opened;
    }
    if (GetTokenInformation(token, TokenUser, &user, sizeof(user), &length) &&
        EqualSid(user.User.User.Sid, sid))
        *member = TRUE;
    GetTokenInformation(token, TokenGroups, NULL, 0, &length);
    groups = length ? LocalAlloc(LMEM_FIXED, length) : NULL;
    if (groups && GetTokenInformation(token, TokenGroups, groups, length, &length)) {
        ok = TRUE;
        for (i = 0; i < groups->GroupCount; ++i)
            if ((groups->Groups[i].Attributes & SE_GROUP_ENABLED) && EqualSid(groups->Groups[i].Sid, sid))
                *member = TRUE;
    }
    if (groups)
        LocalFree(groups);
    if (opened)
        CloseHandle(opened);
    return ok;
}

/* SIDs as text. */

BOOL WINAPI ConvertSidToStringSidW(PSID sid, LPWSTR *text) {
    SID_IDENTIFIER_AUTHORITY *authority;
    WCHAR buffer[16 + 12 * 15], *end = buffer;
    BYTE count, i;

    if (!IsValidSid(sid))
        return fail(ERROR_INVALID_SID);
    authority = GetSidIdentifierAuthority(sid);
    count = *GetSidSubAuthorityCount(sid);
    end += swprintf(end, L"S-1-%lu",
                    ((DWORD)authority->Value[2] << 24) | ((DWORD)authority->Value[3] << 16) |
                        ((DWORD)authority->Value[4] << 8) | authority->Value[5]);
    for (i = 0; i < count; ++i)
        end += swprintf(end, L"-%lu", *GetSidSubAuthority(sid, i));
    *text = LocalAlloc(LMEM_FIXED, (wcslen(buffer) + 1) * sizeof(WCHAR));
    if (!*text)
        return fail(ERROR_NOT_ENOUGH_MEMORY);
    wcscpy(*text, buffer);
    return TRUE;
}

BOOL WINAPI ConvertSidToStringSidA(PSID sid, LPSTR *text) {
    LPWSTR wide;
    size_t length, i;

    if (!ConvertSidToStringSidW(sid, &wide))
        return FALSE;
    length = wcslen(wide);
    *text = LocalAlloc(LMEM_FIXED, length + 1);
    if (*text)
        for (i = 0; i <= length; ++i)
            (*text)[i] = (char)wide[i];
    LocalFree(wide);
    return *text ? TRUE : fail(ERROR_NOT_ENOUGH_MEMORY);
}

/* Parses "S-1-..." up to the end of the digits; *end is behind it. */
static PSID parse_numeric_sid(const WCHAR *text, const WCHAR **end) {
    SID_IDENTIFIER_AUTHORITY authority = {{0, 0, 0, 0, 0, 0}};
    DWORD subAuthority[15], value;
    BYTE count = 0, i;
    WCHAR *stop;
    PSID sid;

    if ((text[0] != L'S' && text[0] != L's') || text[1] != L'-' || text[2] != L'1' || text[3] != L'-')
        return NULL;
    value = wcstoul(text + 4, &stop, 0);
    if (stop == text + 4)
        return NULL;
    authority.Value[2] = (BYTE)(value >> 24);
    authority.Value[3] = (BYTE)(value >> 16);
    authority.Value[4] = (BYTE)(value >> 8);
    authority.Value[5] = (BYTE)value;
    while (*stop == L'-' && count < 15) {
        const WCHAR *digits = stop + 1;
        subAuthority[count] = wcstoul(digits, &stop, 0);
        if (stop == digits)
            return NULL;
        ++count;
    }
    if (count == 0)
        return NULL;
    sid = LocalAlloc(LMEM_FIXED, GetSidLengthRequired(count));
    if (!sid)
        return NULL;
    InitializeSid(sid, &authority, count);
    for (i = 0; i < count; ++i)
        *GetSidSubAuthority(sid, i) = subAuthority[i];
    *end = stop;
    return sid;
}

BOOL WINAPI ConvertStringSidToSidW(LPCWSTR text, PSID *sid) {
    const WCHAR *end;
    *sid = parse_numeric_sid(text, &end);
    if (!*sid || *end != 0) {
        if (*sid)
            LocalFree(*sid);
        *sid = NULL;
        return fail(ERROR_INVALID_SID);
    }
    return TRUE;
}

BOOL WINAPI ConvertStringSidToSidA(LPCSTR text, PSID *sid) {
    WCHAR wide[256];
    if (!MultiByteToWideChar(CP_ACP, 0, text, -1, wide, 256))
        return fail(ERROR_INVALID_SID);
    return ConvertStringSidToSidW(wide, sid);
}

/* Security descriptor strings. */

static PSID process_user_sid(void) {
    union {
        TOKEN_USER User;
        char Space[256];
    } information;
    HANDLE token;
    DWORD length;
    PSID sid = NULL;

    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
        return NULL;
    if (GetTokenInformation(token, TokenUser, &information, sizeof(information), &length)) {
        length = GetLengthSid(information.User.User.Sid);
        sid = LocalAlloc(LMEM_FIXED, length);
        if (sid)
            CopySid(length, sid, information.User.User.Sid);
    }
    CloseHandle(token);
    return sid;
}

/* A SID of a security descriptor string: numeric or two letters. */
static PSID parse_sddl_sid(const WCHAR **position) {
    const WCHAR *text = *position;
    size_t i;

    if ((text[0] == L'S' || text[0] == L's') && text[1] == L'-')
        return parse_numeric_sid(text, position);
    if (text[0] == 0 || text[1] == 0)
        return NULL;
    *position = text + 2;
    if (text[0] == L'O' && text[1] == L'W')
        return process_user_sid();
    for (i = 0; i < sizeof(knownSids) / sizeof(knownSids[0]); ++i) {
        const KnownSid *known = &knownSids[i];
        if (known->Alias && known->Alias[0] == text[0] && known->Alias[1] == text[1]) {
            DWORD size = SECURITY_MAX_SID_SIZE;
            PSID sid = LocalAlloc(LMEM_FIXED, size);
            if (sid && !build_sid(known, sid, &size)) {
                LocalFree(sid);
                sid = NULL;
            }
            return sid;
        }
    }
    return NULL;
}

static const struct {
    WCHAR Name[3];
    DWORD Mask;
} sddlRights[] = {
    {L"GA", 0x10000000}, {L"GR", 0x80000000}, {L"GW", 0x40000000}, {L"GX", 0x20000000},
    {L"FA", 0x001F01FF}, {L"FR", 0x00120089}, {L"FW", 0x00120116}, {L"FX", 0x001200A0},
    {L"KA", 0x000F003F}, {L"KR", 0x00020019}, {L"KW", 0x00020006}, {L"KX", 0x00020019},
    {L"SD", 0x00010000}, {L"RC", 0x00020000}, {L"WD", 0x00040000}, {L"WO", 0x00080000},
    {L"CC", 0x0001},     {L"DC", 0x0002},     {L"LC", 0x0004},     {L"SW", 0x0008},
    {L"RP", 0x0010},     {L"WP", 0x0020},     {L"DT", 0x0040},     {L"LO", 0x0080},
    {L"CR", 0x0100},
};

static const struct {
    WCHAR Name[3];
    BYTE Flag;
} sddlAceFlags[] = {
    {L"OI", OBJECT_INHERIT_ACE},    {L"CI", CONTAINER_INHERIT_ACE}, {L"NP", NO_PROPAGATE_INHERIT_ACE},
    {L"IO", INHERIT_ONLY_ACE},      {L"ID", 0x10 /* inherited: no meaning here */},
};

typedef struct {
    BOOL Deny;
    BYTE Flags;
    DWORD Mask;
    PSID Sid;
} ParsedAce;

/* One "(type;flags;rights;;;sid)"; *position is behind it. */
static BOOL parse_ace(const WCHAR **position, ParsedAce *ace) {
    const WCHAR *text = *position + 1;
    size_t i;

    memset(ace, 0, sizeof(*ace));
    if (*text == L'D')
        ace->Deny = TRUE;
    else if (*text != L'A')
        return FALSE;
    if (*++text != L';')
        return FALSE;
    for (++text; *text != L';';) {
        for (i = 0; i < sizeof(sddlAceFlags) / sizeof(sddlAceFlags[0]); ++i)
            if (sddlAceFlags[i].Name[0] == text[0] && sddlAceFlags[i].Name[1] == text[1])
                break;
        if (i == sizeof(sddlAceFlags) / sizeof(sddlAceFlags[0]))
            return FALSE;
        ace->Flags |= sddlAceFlags[i].Flag;
        text += 2;
    }
    ++text;
    if (*text >= L'0' && *text <= L'9') {
        WCHAR *stop;
        ace->Mask = wcstoul(text, &stop, 0);
        text = stop;
    } else {
        while (*text != L';') {
            for (i = 0; i < sizeof(sddlRights) / sizeof(sddlRights[0]); ++i)
                if (sddlRights[i].Name[0] == text[0] && sddlRights[i].Name[1] == text[1])
                    break;
            if (i == sizeof(sddlRights) / sizeof(sddlRights[0]))
                return FALSE;
            ace->Mask |= sddlRights[i].Mask;
            text += 2;
        }
    }
    /* No object types. */
    if (text[0] != L';' || text[1] != L';' || text[2] != L';')
        return FALSE;
    text += 3;
    ace->Sid = parse_sddl_sid(&text);
    if (!ace->Sid || *text != L')')
        return FALSE;
    *position = text + 1;
    return TRUE;
}

BOOL WINAPI ConvertStringSecurityDescriptorToSecurityDescriptorW(LPCWSTR text, DWORD revision,
                                                                 PSECURITY_DESCRIPTOR *descriptor,
                                                                 PULONG size) {
    enum { MAX_ACES = 32 };
    ParsedAce aces[MAX_ACES];
    SECURITY_DESCRIPTOR absolute;
    PSID owner = NULL, group = NULL;
    PACL acl = NULL;
    PSECURITY_DESCRIPTOR result = NULL;
    BOOL hasDacl = FALSE, ok = FALSE;
    DWORD aceCount = 0, aclSize, length = 0, i;
    const WCHAR *position = text;

    if (revision != SDDL_REVISION_1 || !text)
        return fail(ERROR_INVALID_PARAMETER);
    while (*position) {
        WCHAR tag = *position;
        if (position[1] != L':')
            goto invalid;
        position += 2;
        if (tag == L'O' && !owner) {
            if (!(owner = parse_sddl_sid(&position)))
                goto invalid;
        } else if (tag == L'G' && !group) {
            if (!(group = parse_sddl_sid(&position)))
                goto invalid;
        } else if (tag == L'D' && !hasDacl) {
            hasDacl = TRUE;
            /* The flags P, AR, AI: skipped. */
            while (*position == L'P' || *position == L'A' || *position == L'R' || *position == L'I')
                ++position;
            while (*position == L'(') {
                if (aceCount == MAX_ACES || !parse_ace(&position, &aces[aceCount])) {
                    if (aceCount < MAX_ACES && aces[aceCount].Sid)
                        LocalFree(aces[aceCount].Sid);
                    goto invalid;
                }
                ++aceCount;
            }
        } else {
            goto invalid;
        }
    }

    if (!InitializeSecurityDescriptor(&absolute, SECURITY_DESCRIPTOR_REVISION))
        goto done;
    if (owner && !SetSecurityDescriptorOwner(&absolute, owner, FALSE))
        goto done;
    if (group && !SetSecurityDescriptorGroup(&absolute, group, FALSE))
        goto done;
    if (hasDacl) {
        aclSize = sizeof(ACL);
        for (i = 0; i < aceCount; ++i)
            aclSize += sizeof(ACCESS_ALLOWED_ACE) - sizeof(DWORD) + GetLengthSid(aces[i].Sid);
        acl = LocalAlloc(LMEM_FIXED, aclSize);
        if (!acl || !InitializeAcl(acl, aclSize, ACL_REVISION))
            goto done;
        for (i = 0; i < aceCount; ++i) {
            ACE_HEADER *header;
            if (!(aces[i].Deny ? AddAccessDeniedAce(acl, ACL_REVISION, aces[i].Mask, aces[i].Sid)
                               : AddAccessAllowedAce(acl, ACL_REVISION, aces[i].Mask, aces[i].Sid)) ||
                !GetAce(acl, i, (LPVOID *)&header))
                goto done;
            header->AceFlags |= aces[i].Flags & 0x0F;
        }
        if (!SetSecurityDescriptorDacl(&absolute, TRUE, acl, FALSE))
            goto done;
    }
    MakeSelfRelativeSD(&absolute, NULL, &length);
    result = LocalAlloc(LMEM_FIXED, length);
    if (!result || !MakeSelfRelativeSD(&absolute, result, &length))
        goto done;
    *descriptor = result;
    result = NULL;
    if (size)
        *size = length;
    ok = TRUE;
    goto done;

invalid:
    SetLastError(ERROR_INVALID_PARAMETER);
done:
    if (result)
        LocalFree(result);
    if (acl)
        LocalFree(acl);
    if (owner)
        LocalFree(owner);
    if (group)
        LocalFree(group);
    for (i = 0; i < aceCount; ++i)
        LocalFree(aces[i].Sid);
    return ok;
}

BOOL WINAPI ConvertStringSecurityDescriptorToSecurityDescriptorA(LPCSTR text, DWORD revision,
                                                                 PSECURITY_DESCRIPTOR *descriptor,
                                                                 PULONG size) {
    WCHAR wide[1024];
    if (!text || !MultiByteToWideChar(CP_ACP, 0, text, -1, wide, 1024))
        return fail(ERROR_INVALID_PARAMETER);
    return ConvertStringSecurityDescriptorToSecurityDescriptorW(wide, revision, descriptor, size);
}

/* Security information of a named object: files only. The caller frees
   *descriptor with LocalFree; the other pointers point into it. */
/* The parts of a self-relative descriptor that the caller asked for; the
   caller gets the descriptor, or it is freed. */
static DWORD give_parts(PSECURITY_DESCRIPTOR buffer, PSID *owner, PSID *group, PACL *dacl, PACL *sacl,
                        PSECURITY_DESCRIPTOR *descriptor) {
    BOOL present, defaulted;
    if (owner)
        GetSecurityDescriptorOwner(buffer, owner, &defaulted);
    if (group)
        GetSecurityDescriptorGroup(buffer, group, &defaulted);
    if (dacl) {
        *dacl = NULL;
        GetSecurityDescriptorDacl(buffer, &present, dacl, &defaulted);
    }
    if (sacl) {
        *sacl = NULL;
        GetSecurityDescriptorSacl(buffer, &present, sacl, &defaulted);
    }
    if (descriptor)
        *descriptor = buffer;
    else
        LocalFree(buffer);
    return ERROR_SUCCESS;
}

/* An absolute descriptor with the parts of `information`; the system knows
   these four parts only, so the flags of later versions are removed. */
static DWORD make_descriptor(SECURITY_DESCRIPTOR *descriptor, SECURITY_INFORMATION *information, PSID owner,
                             PSID group, PACL dacl, PACL sacl) {
    if (!InitializeSecurityDescriptor(descriptor, SECURITY_DESCRIPTOR_REVISION))
        return GetLastError();
    if ((*information & OWNER_SECURITY_INFORMATION) && !SetSecurityDescriptorOwner(descriptor, owner, FALSE))
        return GetLastError();
    if ((*information & GROUP_SECURITY_INFORMATION) && !SetSecurityDescriptorGroup(descriptor, group, FALSE))
        return GetLastError();
    if ((*information & DACL_SECURITY_INFORMATION) && !SetSecurityDescriptorDacl(descriptor, TRUE, dacl, FALSE))
        return GetLastError();
    if ((*information & SACL_SECURITY_INFORMATION) && !SetSecurityDescriptorSacl(descriptor, TRUE, sacl, FALSE))
        return GetLastError();
    *information &= OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION |
                    SACL_SECURITY_INFORMATION;
    return ERROR_SUCCESS;
}

DWORD WINAPI GetNamedSecurityInfoW(LPCWSTR name, SE_OBJECT_TYPE type, SECURITY_INFORMATION information,
                                   PSID *owner, PSID *group, PACL *dacl, PACL *sacl,
                                   PSECURITY_DESCRIPTOR *descriptor) {
    PSECURITY_DESCRIPTOR buffer;
    DWORD needed = 0;

    if (type != SE_FILE_OBJECT)
        return ERROR_NOT_SUPPORTED;
    GetFileSecurityW(name, information, NULL, 0, &needed);
    if (needed == 0)
        return GetLastError();
    buffer = LocalAlloc(LMEM_FIXED, needed);
    if (!buffer)
        return ERROR_NOT_ENOUGH_MEMORY;
    if (!GetFileSecurityW(name, information, buffer, needed, &needed)) {
        DWORD error = GetLastError();
        LocalFree(buffer);
        return error;
    }
    return give_parts(buffer, owner, group, dacl, sacl, descriptor);
}

DWORD WINAPI SetNamedSecurityInfoW(LPWSTR name, SE_OBJECT_TYPE type, SECURITY_INFORMATION information, PSID owner,
                                   PSID group, PACL dacl, PACL sacl) {
    SECURITY_DESCRIPTOR descriptor;
    DWORD error;

    if (type != SE_FILE_OBJECT)
        return ERROR_NOT_SUPPORTED;
    if ((error = make_descriptor(&descriptor, &information, owner, group, dacl, sacl)) != ERROR_SUCCESS)
        return error;
    return SetFileSecurityW(name, information, &descriptor) ? ERROR_SUCCESS : GetLastError();
}

/* The security of an object by its handle: files and the other objects of
   the kernel, window stations and desktops, registry keys, services. */
static BOOL get_object_security(HANDLE handle, SE_OBJECT_TYPE type, SECURITY_INFORMATION information,
                                PSECURITY_DESCRIPTOR buffer, DWORD size, DWORD *needed) {
    LONG error;
    switch (type) {
    case SE_FILE_OBJECT:
    case SE_KERNEL_OBJECT:
        return GetKernelObjectSecurity(handle, information, buffer, size, needed);
    case SE_WINDOW_OBJECT:
        return GetUserObjectSecurity(handle, &information, buffer, size, needed);
    case SE_SERVICE:
        return QueryServiceObjectSecurity((SC_HANDLE)handle, information, buffer, size, needed);
    case SE_REGISTRY_KEY:
        *needed = size;
        error = RegGetKeySecurity((HKEY)handle, information, buffer, needed);
        return error == ERROR_SUCCESS ? TRUE : fail((DWORD)error);
    default:
        return fail(ERROR_NOT_SUPPORTED);
    }
}

DWORD WINAPI GetSecurityInfo(HANDLE handle, SE_OBJECT_TYPE type, SECURITY_INFORMATION information, PSID *owner,
                             PSID *group, PACL *dacl, PACL *sacl, PSECURITY_DESCRIPTOR *descriptor) {
    PSECURITY_DESCRIPTOR buffer;
    DWORD needed = 0;

    information &= OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION |
                   SACL_SECURITY_INFORMATION;
    if (get_object_security(handle, type, information, NULL, 0, &needed) || needed == 0) {
        DWORD error = GetLastError();
        return error == ERROR_SUCCESS ? ERROR_INVALID_PARAMETER : error;
    }
    buffer = LocalAlloc(LMEM_FIXED, needed);
    if (!buffer)
        return ERROR_NOT_ENOUGH_MEMORY;
    if (!get_object_security(handle, type, information, buffer, needed, &needed)) {
        DWORD error = GetLastError();
        LocalFree(buffer);
        return error;
    }
    return give_parts(buffer, owner, group, dacl, sacl, descriptor);
}

DWORD WINAPI SetSecurityInfo(HANDLE handle, SE_OBJECT_TYPE type, SECURITY_INFORMATION information, PSID owner,
                             PSID group, PACL dacl, PACL sacl) {
    SECURITY_DESCRIPTOR descriptor;
    DWORD error;
    BOOL done;

    if ((error = make_descriptor(&descriptor, &information, owner, group, dacl, sacl)) != ERROR_SUCCESS)
        return error;
    switch (type) {
    case SE_FILE_OBJECT:
    case SE_KERNEL_OBJECT:
        done = SetKernelObjectSecurity(handle, information, &descriptor);
        break;
    case SE_WINDOW_OBJECT:
        done = SetUserObjectSecurity(handle, &information, &descriptor);
        break;
    case SE_SERVICE:
        done = SetServiceObjectSecurity((SC_HANDLE)handle, information, &descriptor);
        break;
    case SE_REGISTRY_KEY:
        return (DWORD)RegSetKeySecurity((HKEY)handle, information, &descriptor);
    default:
        return ERROR_NOT_SUPPORTED;
    }
    return done ? ERROR_SUCCESS : GetLastError();
}

/* SetEntriesInAcl: the entries with a SID or an account name as trustee.
   The new ACL has the denying entries first, then the entries of the old
   ACL that the new entries do not replace, then the granting entries. */
typedef struct {
    PSID Sid;
    BOOL Allocated;
} Trustee;

static DWORD trustee_sid(TRUSTEE_FORM form, const void *name, BOOL wide, Trustee *trustee) {
    BYTE sid[SECURITY_MAX_SID_SIZE];
    WCHAR domain[256];
    DWORD sidSize = sizeof(sid), domainSize = 256;
    SID_NAME_USE use;
    BOOL found;

    trustee->Allocated = FALSE;
    if (form == TRUSTEE_IS_SID) {
        trustee->Sid = (PSID)name;
        return IsValidSid(trustee->Sid) ? ERROR_SUCCESS : ERROR_INVALID_SID;
    }
    if (form != TRUSTEE_IS_NAME)
        return ERROR_NOT_SUPPORTED;
    found = wide ? LookupAccountNameW(NULL, (LPCWSTR)name, sid, &sidSize, domain, &domainSize, &use)
                 : LookupAccountNameA(NULL, (LPCSTR)name, sid, &sidSize, (LPSTR)domain, &domainSize, &use);
    if (!found)
        return GetLastError();
    trustee->Sid = LocalAlloc(LMEM_FIXED, GetLengthSid(sid));
    if (!trustee->Sid)
        return ERROR_NOT_ENOUGH_MEMORY;
    CopySid(GetLengthSid(sid), trustee->Sid, sid);
    trustee->Allocated = TRUE;
    return ERROR_SUCCESS;
}

static BOOL add_ace(PACL acl, BYTE type, BYTE flags, DWORD mask, PSID sid) {
    BYTE buffer[sizeof(ACCESS_ALLOWED_ACE) + SECURITY_MAX_SID_SIZE];
    ACCESS_ALLOWED_ACE *ace = (ACCESS_ALLOWED_ACE *)buffer;
    DWORD size = sizeof(ACCESS_ALLOWED_ACE) - sizeof(DWORD) + GetLengthSid(sid);
    ace->Header.AceType = type;
    ace->Header.AceFlags = flags;
    ace->Header.AceSize = (WORD)size;
    ace->Mask = mask;
    CopySid(GetLengthSid(sid), &ace->SidStart, sid);
    return AddAce(acl, ACL_REVISION, MAXDWORD, ace, size);
}

/* The new entries, of either character width. */
typedef struct {
    DWORD Permissions;
    ACCESS_MODE Mode;
    DWORD Inheritance;
    TRUSTEE_FORM Form;
    const void *Name;
} Entry;

static DWORD set_entries(ULONG count, const Entry *entries, BOOL wide, PACL old, PACL *result) {
    Trustee *trustees;
    DWORD error = ERROR_SUCCESS, size = sizeof(ACL);
    ULONG i, j;
    PACL acl;
    WORD index;

    *result = NULL;
    trustees = (Trustee *)LocalAlloc(LMEM_FIXED | LMEM_ZEROINIT, (count ? count : 1) * sizeof(Trustee));
    if (!trustees)
        return ERROR_NOT_ENOUGH_MEMORY;
    for (i = 0; i < count && error == ERROR_SUCCESS; ++i) {
        error = trustee_sid(entries[i].Form, entries[i].Name, wide, &trustees[i]);
        size += sizeof(ACCESS_ALLOWED_ACE) + SECURITY_MAX_SID_SIZE;
    }
    if (old)
        size += old->AclSize;
    acl = error == ERROR_SUCCESS ? (PACL)LocalAlloc(LMEM_FIXED, size) : NULL;
    if (error == ERROR_SUCCESS && !acl)
        error = ERROR_NOT_ENOUGH_MEMORY;
    if (error == ERROR_SUCCESS && !InitializeAcl(acl, size, ACL_REVISION))
        error = GetLastError();
    for (i = 0; i < count && error == ERROR_SUCCESS; ++i)
        if (entries[i].Mode == DENY_ACCESS &&
            !add_ace(acl, ACCESS_DENIED_ACE_TYPE, (BYTE)entries[i].Inheritance, entries[i].Permissions,
                     trustees[i].Sid))
            error = GetLastError();
    for (index = 0; old && error == ERROR_SUCCESS && index < old->AceCount; ++index) {
        ACE_HEADER *header;
        BOOL replaced = FALSE;
        if (!GetAce(old, index, (LPVOID *)&header))
            continue;
        if (header->AceType == ACCESS_ALLOWED_ACE_TYPE || header->AceType == ACCESS_DENIED_ACE_TYPE) {
            PSID sid = &((ACCESS_ALLOWED_ACE *)header)->SidStart;
            for (j = 0; j < count && !replaced; ++j)
                replaced = (entries[j].Mode == REVOKE_ACCESS ||
                            (entries[j].Mode == SET_ACCESS && header->AceType == ACCESS_ALLOWED_ACE_TYPE)) &&
                           EqualSid(sid, trustees[j].Sid);
        }
        if (!replaced && !AddAce(acl, ACL_REVISION, MAXDWORD, header, header->AceSize))
            error = GetLastError();
    }
    for (i = 0; i < count && error == ERROR_SUCCESS; ++i)
        if ((entries[i].Mode == GRANT_ACCESS || entries[i].Mode == SET_ACCESS) &&
            !add_ace(acl, ACCESS_ALLOWED_ACE_TYPE, (BYTE)entries[i].Inheritance, entries[i].Permissions,
                     trustees[i].Sid))
            error = GetLastError();
    for (i = 0; i < count; ++i)
        if (trustees[i].Allocated)
            LocalFree(trustees[i].Sid);
    LocalFree(trustees);
    if (error != ERROR_SUCCESS) {
        if (acl)
            LocalFree(acl);
        return error;
    }
    *result = acl;
    return ERROR_SUCCESS;
}

DWORD WINAPI SetEntriesInAclW(ULONG count, PEXPLICIT_ACCESS_W access, PACL old, PACL *result) {
    Entry *entries = (Entry *)LocalAlloc(LMEM_FIXED, (count ? count : 1) * sizeof(Entry));
    DWORD error;
    ULONG i;
    if (!entries)
        return ERROR_NOT_ENOUGH_MEMORY;
    for (i = 0; i < count; ++i) {
        entries[i].Permissions = access[i].grfAccessPermissions;
        entries[i].Mode = access[i].grfAccessMode;
        entries[i].Inheritance = access[i].grfInheritance;
        entries[i].Form = access[i].Trustee.TrusteeForm;
        entries[i].Name = access[i].Trustee.ptstrName;
    }
    error = set_entries(count, entries, TRUE, old, result);
    LocalFree(entries);
    return error;
}

DWORD WINAPI SetEntriesInAclA(ULONG count, PEXPLICIT_ACCESS_A access, PACL old, PACL *result) {
    Entry *entries = (Entry *)LocalAlloc(LMEM_FIXED, (count ? count : 1) * sizeof(Entry));
    DWORD error;
    ULONG i;
    if (!entries)
        return ERROR_NOT_ENOUGH_MEMORY;
    for (i = 0; i < count; ++i) {
        entries[i].Permissions = access[i].grfAccessPermissions;
        entries[i].Mode = access[i].grfAccessMode;
        entries[i].Inheritance = access[i].grfInheritance;
        entries[i].Form = access[i].Trustee.TrusteeForm;
        entries[i].Name = access[i].Trustee.ptstrName;
    }
    error = set_entries(count, entries, FALSE, old, result);
    LocalFree(entries);
    return error;
}
