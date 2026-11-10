/* LogonUser and CreateProcessAsUser for Windows NT 3.1, which has
   neither. LogonUser is a client of \LsaAuthenticationPort, as winlogon
   is. On Windows NT 3.x the user of the token also gets access to the
   window station and the desktop of the caller, so that a service can
   start a program of another user. */
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "nt31_winapi_lookup.h"

typedef LONG NTSTATUS;

#undef STATUS_ACCESS_DENIED
#define STATUS_ACCESS_DENIED ((NTSTATUS)0xC0000022)
#define STATUS_PORT_CONNECTION_REFUSED ((NTSTATUS)0xC0000041)
#undef STATUS_NO_MEMORY
#define STATUS_NO_MEMORY ((NTSTATUS)0xC0000017)
#undef STATUS_NOT_IMPLEMENTED
#define STATUS_NOT_IMPLEMENTED ((NTSTATUS)0xC0000002)
#define SE_ASSIGNPRIMARYTOKEN_PRIVILEGE_NUMBER 3
#define PROCESS_ACCESS_TOKEN_CLASS 9
#define WINDOW_STATION_ALL_ACCESS 0x000F037F
#define DESKTOP_ALL_ACCESS 0x000F01FF

/* --- The messages of the authentication port --- */

#define LSA_PACKAGE_NAME_SIZE 127
#define LSA_API_LOOKUP_PACKAGE 0
#define LSA_API_LOGON_USER 1
#define LSA_API_DEREGISTER 3
#define MSV1_0_INTERACTIVE_LOGON_MESSAGE 2

static const char msv1_0_package[] = "MICROSOFT_AUTHENTICATION_PACKAGE_V1_0";
static const char logon_process_name[] = "nt31_winapi";

struct lsa_string {
    USHORT length, size;
    void *text;
};

struct wide_string {
    USHORT Length, MaximumLength;
    WCHAR *Buffer;
};

struct lsa_quota_limits {
    ULONG paged_pool, nonpaged_pool, minimum_working_set, maximum_working_set, pagefile;
    LARGE_INTEGER time;
};

struct lsa_connect_information {
    NTSTATUS status;
    ULONG security_mode;
    ULONG name_length;
    char name[LSA_PACKAGE_NAME_SIZE + 1];
};

struct lsa_lookup_package {
    ULONG package;
    ULONG name_length;
    char name[LSA_PACKAGE_NAME_SIZE + 1];
};

struct lsa_logon_user {
    struct lsa_string origin;
    ULONG logon_type;
    ULONG package;
    void *authentication;
    ULONG authentication_size;
    ULONG local_group_count;
    void *local_groups;
    TOKEN_SOURCE source;
    NTSTATUS substatus;
    void *profile;
    ULONG profile_size;
    ULONG spacer;
    LUID logon_id;
    HANDLE token;
    struct lsa_quota_limits quotas;
};

struct lsa_message {
    USHORT data_size, total_size;
    ULONG port_header[5];
    ULONG api;
    NTSTATUS status;
    union {
        struct lsa_lookup_package lookup;
        struct lsa_logon_user logon;
    } arguments;
};

typedef char lsa_message_has_the_size_of_the_system[sizeof(struct lsa_message) == 0xA8 ? 1 : -1];

struct interactive_logon {
    ULONG message;
    struct wide_string domain, user, password;
};

typedef NTSTATUS(NTAPI *connect_port_function)(HANDLE *, struct wide_string *, SECURITY_QUALITY_OF_SERVICE *, void *,
                                               void *, ULONG *, void *, ULONG *);
typedef NTSTATUS(NTAPI *request_function)(HANDLE, struct lsa_message *, struct lsa_message *);
typedef NTSTATUS(NTAPI *close_function)(HANDLE);
typedef NTSTATUS(NTAPI *free_memory_function)(HANDLE, void **, ULONG *, ULONG);
typedef ULONG(NTAPI *status_to_error_function)(NTSTATUS);
typedef NTSTATUS(NTAPI *duplicate_token_function)(HANDLE, ACCESS_MASK, void *, BOOLEAN, TOKEN_TYPE, HANDLE *);
typedef NTSTATUS(NTAPI *set_process_function)(HANDLE, ULONG, void *, ULONG);
typedef NTSTATUS(NTAPI *adjust_privilege_function)(ULONG, BOOLEAN, BOOLEAN, BOOLEAN *);

static FARPROC native(const char *name) { return nt31_winapi_lookup("ntdll.dll", name, 0); }

static DWORD error_of_status(NTSTATUS status)
{
    status_to_error_function convert = (status_to_error_function)native("RtlNtStatusToDosError");

    return convert != NULL ? convert(status) : ERROR_GEN_FAILURE;
}

static BOOL fail(DWORD error)
{
    SetLastError(error);
    return FALSE;
}

static NTSTATUS lsa_request(request_function request, HANDLE port, struct lsa_message *message, ULONG api,
                            ULONG argument_size)
{
    NTSTATUS status;

    message->data_size = (USHORT)(2 * sizeof(ULONG) + argument_size);
    message->total_size = sizeof(*message);
    memset(message->port_header, 0, sizeof(message->port_header));
    message->api = api;
    status = request(port, message, message);
    return status < 0 ? status : message->status;
}

static NTSTATUS lsa_register(connect_port_function connect, HANDLE *port)
{
    static WCHAR port_name[] = L"\\LsaAuthenticationPort";
    struct wide_string name;
    SECURITY_QUALITY_OF_SERVICE quality;
    struct lsa_connect_information information;
    ULONG size = sizeof(information);
    NTSTATUS status;

    name.Buffer = port_name;
    name.Length = sizeof(port_name) - sizeof(WCHAR);
    name.MaximumLength = sizeof(port_name);
    quality.Length = sizeof(quality);
    quality.ImpersonationLevel = SecurityImpersonation;
    quality.ContextTrackingMode = SECURITY_DYNAMIC_TRACKING;
    quality.EffectiveOnly = TRUE;
    memset(&information, 0, sizeof(information));
    information.name_length = sizeof(logon_process_name) - 1;
    memcpy(information.name, logon_process_name, sizeof(logon_process_name));
    status = connect(port, &name, &quality, NULL, NULL, NULL, &information, &size);
    return status < 0 ? status : information.status;
}

/* The three strings go behind the structure, as the package expects them. */
static struct interactive_logon *interactive_logon(LPCWSTR domain, LPCWSTR user, LPCWSTR password, ULONG *size)
{
    LPCWSTR texts[3];
    struct interactive_logon *logon;
    struct wide_string *strings;
    BYTE *position;
    int index;

    texts[0] = domain;
    texts[1] = user;
    texts[2] = password;
    *size = sizeof(*logon);
    for (index = 0; index < 3; index++)
        *size += (lstrlenW(texts[index]) + 1) * sizeof(WCHAR);
    logon = malloc(*size);
    if (logon == NULL)
        return NULL;
    logon->message = MSV1_0_INTERACTIVE_LOGON_MESSAGE;
    strings = &logon->domain;
    position = (BYTE *)(logon + 1);
    for (index = 0; index < 3; index++) {
        ULONG bytes = lstrlenW(texts[index]) * sizeof(WCHAR);

        memcpy(position, texts[index], bytes + sizeof(WCHAR));
        strings[index].Buffer = (WCHAR *)position;
        strings[index].Length = (USHORT)bytes;
        strings[index].MaximumLength = (USHORT)(bytes + sizeof(WCHAR));
        position += bytes + sizeof(WCHAR);
    }
    return logon;
}

/* LogonUser without a domain: the domain of the account, as the system
   finds the name; the computer for an unknown name and for ".". */
static void logon_domain(LPCWSTR user, LPCWSTR domain, WCHAR *result, DWORD size)
{
    BYTE sid[128];
    DWORD sid_size = sizeof(sid), domain_size = size;
    SID_NAME_USE use;

    if (domain != NULL && lstrcmpW(domain, L".") != 0) {
        lstrcpynW(result, domain, size);
        return;
    }
    if (domain == NULL && LookupAccountNameW(NULL, user, sid, &sid_size, result, &domain_size, &use))
        return;
    domain_size = size;
    if (!GetComputerNameW(result, &domain_size))
        result[0] = 0;
}

BOOL WINAPI nt31_logon_user_w(LPCWSTR user, LPCWSTR domain, LPCWSTR password, DWORD type, DWORD provider,
                              PHANDLE token)
{
    connect_port_function connect = (connect_port_function)native("NtConnectPort");
    request_function request = (request_function)native("NtRequestWaitReplyPort");
    close_function close_handle = (close_function)native("NtClose");
    free_memory_function free_memory = (free_memory_function)native("NtFreeVirtualMemory");
    static char origin[] = "LogonUser";
    WCHAR account_domain[256];
    struct interactive_logon *logon;
    struct lsa_message message;
    HANDLE port = NULL;
    ULONG logon_size, package;
    NTSTATUS status;

    if (connect == NULL || request == NULL || close_handle == NULL || free_memory == NULL)
        return fail(ERROR_CALL_NOT_IMPLEMENTED);
    if (user == NULL || password == NULL || token == NULL)
        return fail(ERROR_INVALID_PARAMETER);
    if ((type != LOGON32_LOGON_INTERACTIVE && type != LOGON32_LOGON_BATCH && type != LOGON32_LOGON_SERVICE) ||
        (provider != LOGON32_PROVIDER_DEFAULT && provider != LOGON32_PROVIDER_WINNT35))
        return fail(ERROR_NOT_SUPPORTED);
    if (lstrlenW(user) > 256 || lstrlenW(password) > 256)
        return fail(ERROR_INVALID_PARAMETER);

    status = lsa_register(connect, &port);
    /* The authority accepts only a caller with the privilege "Act as part
       of the operating system"; Windows NT 3.1 reports "access denied". */
    if (status == STATUS_ACCESS_DENIED || status == STATUS_PORT_CONNECTION_REFUSED)
        return fail(ERROR_PRIVILEGE_NOT_HELD);
    if (status < 0)
        return fail(error_of_status(status));

    memset(&message, 0, sizeof(message));
    message.arguments.lookup.name_length = sizeof(msv1_0_package) - 1;
    memcpy(message.arguments.lookup.name, msv1_0_package, sizeof(msv1_0_package));
    status = lsa_request(request, port, &message, LSA_API_LOOKUP_PACKAGE, sizeof(message.arguments.lookup));
    package = message.arguments.lookup.package;

    logon_domain(user, domain, account_domain, 256);
    logon = status >= 0 ? interactive_logon(account_domain, user, password, &logon_size) : NULL;
    if (status >= 0 && logon == NULL)
        status = STATUS_NO_MEMORY;
    if (status >= 0) {
        memset(&message, 0, sizeof(message));
        message.arguments.logon.origin.length = sizeof(origin) - 1;
        message.arguments.logon.origin.size = sizeof(origin);
        message.arguments.logon.origin.text = origin;
        message.arguments.logon.logon_type = type;
        message.arguments.logon.package = package;
        message.arguments.logon.authentication = logon;
        message.arguments.logon.authentication_size = logon_size;
        memcpy(message.arguments.logon.source.SourceName, "Advapi  ", TOKEN_SOURCE_LENGTH);
        AllocateLocallyUniqueId(&message.arguments.logon.source.SourceIdentifier);
        status = lsa_request(request, port, &message, LSA_API_LOGON_USER, sizeof(message.arguments.logon));
        if (status >= 0) {
            void *profile = message.arguments.logon.profile;
            ULONG all = 0;

            *token = message.arguments.logon.token;
            if (profile != NULL)
                free_memory(GetCurrentProcess(), &profile, &all, MEM_RELEASE);
        }
    }
    if (logon != NULL) {
        memset(logon, 0, logon_size);
        free(logon);
    }
    lsa_request(request, port, &message, LSA_API_DEREGISTER, 0);
    close_handle(port);
    return status >= 0 ? TRUE : fail(error_of_status(status));
}

BOOL WINAPI nt31_logon_user_a(LPCSTR user, LPCSTR domain, LPCSTR password, DWORD type, DWORD provider,
                              PHANDLE token)
{
    WCHAR wide_user[257], wide_domain[257], wide_password[257];
    BOOL result;

    if (user == NULL || password == NULL)
        return fail(ERROR_INVALID_PARAMETER);
    if (!MultiByteToWideChar(CP_ACP, 0, user, -1, wide_user, 257) ||
        !MultiByteToWideChar(CP_ACP, 0, password, -1, wide_password, 257) ||
        (domain != NULL && !MultiByteToWideChar(CP_ACP, 0, domain, -1, wide_domain, 257)))
        return fail(ERROR_INVALID_PARAMETER);
    result = nt31_logon_user_w(wide_user, domain != NULL ? wide_domain : NULL, wide_password, type, provider,
                               token);
    memset(wide_password, 0, sizeof(wide_password));
    return result;
}

/* --- CreateProcessAsUser --- */

static BOOL is_token_of_process(HANDLE token)
{
    TOKEN_STATISTICS given, own;
    HANDLE process;
    DWORD used;
    BOOL same;

    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &process))
        return FALSE;
    same = GetTokenInformation(token, TokenStatistics, &given, sizeof(given), &used) &&
           GetTokenInformation(process, TokenStatistics, &own, sizeof(own), &used) &&
           given.TokenId.LowPart == own.TokenId.LowPart && given.TokenId.HighPart == own.TokenId.HighPart;
    CloseHandle(process);
    return same;
}

/* Adds access for the user to the access list of a window station or
   desktop, if the user is not in the list. */
static void grant_access(HANDLE object, PSID user, ACCESS_MASK access)
{
    SECURITY_INFORMATION information = DACL_SECURITY_INFORMATION;
    BYTE current[2048], *list_memory;
    SECURITY_DESCRIPTOR changed;
    ACL_SIZE_INFORMATION size;
    ACL *old_list = NULL, *new_list;
    BOOL present = FALSE, defaulted = FALSE;
    DWORD needed, index, new_size;
    void *entry;

    if (!GetUserObjectSecurity(object, &information, current, sizeof(current), &needed) ||
        !GetSecurityDescriptorDacl((PSECURITY_DESCRIPTOR)current, &present, &old_list, &defaulted) ||
        !present || old_list == NULL || !GetAclInformation(old_list, &size, sizeof(size), AclSizeInformation))
        return;
    for (index = 0; index < size.AceCount; index++) {
        if (GetAce(old_list, index, &entry) && ((ACE_HEADER *)entry)->AceType == ACCESS_ALLOWED_ACE_TYPE &&
            EqualSid((PSID) & ((ACCESS_ALLOWED_ACE *)entry)->SidStart, user))
            return;
    }
    new_size = size.AclBytesInUse + sizeof(ACCESS_ALLOWED_ACE) + GetLengthSid(user);
    list_memory = malloc(new_size);
    if (list_memory == NULL)
        return;
    new_list = (ACL *)list_memory;
    if (InitializeAcl(new_list, new_size, ACL_REVISION)) {
        for (index = 0; index < size.AceCount; index++) {
            if (GetAce(old_list, index, &entry))
                AddAce(new_list, ACL_REVISION, MAXDWORD, entry, ((ACE_HEADER *)entry)->AceSize);
        }
        if (AddAccessAllowedAce(new_list, ACL_REVISION, access, user) &&
            InitializeSecurityDescriptor(&changed, SECURITY_DESCRIPTOR_REVISION) &&
            SetSecurityDescriptorDacl(&changed, TRUE, new_list, FALSE))
            SetUserObjectSecurity(object, &information, &changed);
    }
    free(list_memory);
}

/* A console program needs the window station and the desktop of the
   process that starts it. Those of a service are for the system account
   only. */
static void grant_desktop_access(HANDLE token)
{
    typedef HANDLE(WINAPI *station_function)(void);
    typedef HANDLE(WINAPI *desktop_function)(DWORD);
    station_function station = (station_function)nt31_winapi_lookup("user32.dll", "GetProcessWindowStation", 0);
    desktop_function desktop = (desktop_function)nt31_winapi_lookup("user32.dll", "GetThreadDesktop", 0);
    BYTE user[256];
    DWORD used;
    HANDLE object;

    if (station == NULL || desktop == NULL || !GetTokenInformation(token, TokenUser, user, sizeof(user), &used))
        return;
    if ((object = station()) != NULL)
        grant_access(object, ((TOKEN_USER *)user)->User.Sid, WINDOW_STATION_ALL_ACCESS);
    if ((object = desktop(GetCurrentThreadId())) != NULL)
        grant_access(object, ((TOKEN_USER *)user)->User.Sid, DESKTOP_ALL_ACCESS);
}

/* Gives the suspended process a primary token that is a copy of `token`,
   with the access list `security` (the process must be able to open its
   own token). The system accepts a new token only before the first thread
   runs. */
static NTSTATUS assign_token(HANDLE process, HANDLE thread, HANDLE token, SECURITY_DESCRIPTOR *security)
{
    duplicate_token_function duplicate = (duplicate_token_function)native("NtDuplicateToken");
    set_process_function set_process = (set_process_function)native("NtSetInformationProcess");
    adjust_privilege_function adjust = (adjust_privilege_function)native("RtlAdjustPrivilege");
    close_function close_handle = (close_function)native("NtClose");
    struct {
        ULONG size;
        HANDLE root;
        void *name;
        ULONG attributes;
        void *security_descriptor, *quality;
    } attributes;
    struct {
        HANDLE token, thread;
    } access_token;
    HANDLE primary = NULL;
    BOOLEAN was_enabled = FALSE, enabled = FALSE;
    NTSTATUS status;

    if (duplicate == NULL || set_process == NULL || close_handle == NULL)
        return STATUS_NOT_IMPLEMENTED;
    memset(&attributes, 0, sizeof(attributes));
    attributes.size = sizeof(attributes);
    attributes.security_descriptor = security;
    status = duplicate(token, 0, &attributes, FALSE, TokenPrimary, &primary);
    if (status < 0)
        return status;
    if (adjust != NULL)
        enabled = adjust(SE_ASSIGNPRIMARYTOKEN_PRIVILEGE_NUMBER, TRUE, FALSE, &was_enabled) >= 0;
    access_token.token = primary;
    access_token.thread = thread;
    status = set_process(process, PROCESS_ACCESS_TOKEN_CLASS, &access_token, sizeof(access_token));
    if (enabled && !was_enabled)
        adjust(SE_ASSIGNPRIMARYTOKEN_PRIVILEGE_NUMBER, FALSE, FALSE, &was_enabled);
    close_handle(primary);
    return status;
}

/* The access list of the new process, of its thread and of its token: the
   process runs as the user of the token and must be able to open them;
   the list that the system makes from the token of the caller does not
   name that user. Full access for the user, for the caller and for the system. */
static ACL *process_access_list(HANDLE token)
{
    static SID_IDENTIFIER_AUTHORITY nt_authority = SECURITY_NT_AUTHORITY;
    BYTE user[256], caller[256];
    PSID sids[3], system = NULL;
    HANDLE own = NULL;
    ACL *list = NULL;
    DWORD used, size = sizeof(ACL);
    int count = 0, index;

    if (GetTokenInformation(token, TokenUser, user, sizeof(user), &used))
        sids[count++] = ((TOKEN_USER *)user)->User.Sid;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &own)) {
        if (GetTokenInformation(own, TokenUser, caller, sizeof(caller), &used))
            sids[count++] = ((TOKEN_USER *)caller)->User.Sid;
        CloseHandle(own);
    }
    if (AllocateAndInitializeSid(&nt_authority, 1, SECURITY_LOCAL_SYSTEM_RID, 0, 0, 0, 0, 0, 0, 0, &system))
        sids[count++] = system;
    for (index = 0; index < count; index++)
        size += sizeof(ACCESS_ALLOWED_ACE) + GetLengthSid(sids[index]);
    if (count != 0 && (list = malloc(size)) != NULL) {
        BOOL made = InitializeAcl(list, size, ACL_REVISION);

        for (index = 0; made && index < count; index++)
            made = AddAccessAllowedAce(list, ACL_REVISION, GENERIC_ALL, sids[index]);
        if (!made) {
            free(list);
            list = NULL;
        }
    }
    if (system != NULL)
        FreeSid(system);
    return list;
}

typedef BOOL(WINAPI *system_function)(HANDLE, const void *, void *, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES,
                                      BOOL, DWORD, LPVOID, const void *, void *, LPPROCESS_INFORMATION);

static BOOL create_process(BOOL wide, const void *application, void *command, LPSECURITY_ATTRIBUTES process,
                           LPSECURITY_ATTRIBUTES thread, BOOL inherit, DWORD flags, LPVOID environment,
                           const void *directory, void *startup, LPPROCESS_INFORMATION information)
{
    return wide ? CreateProcessW(application, command, process, thread, inherit, flags, environment, directory,
                                 startup, information)
                : CreateProcessA(application, command, process, thread, inherit, flags, environment, directory,
                                 startup, information);
}

static BOOL create_process_as_user(BOOL wide, HANDLE token, const void *application, void *command,
                                   LPSECURITY_ATTRIBUTES process, LPSECURITY_ATTRIBUTES thread, BOOL inherit,
                                   DWORD flags, LPVOID environment, const void *directory, void *startup,
                                   LPPROCESS_INFORMATION information)
{
    system_function of_system = (system_function)nt31_winapi_lookup(
        "advapi32.dll", wide ? "CreateProcessAsUserW" : "CreateProcessAsUserA", 0);
    SECURITY_DESCRIPTOR descriptor;
    SECURITY_ATTRIBUTES attributes;
    ACL *list;
    BOOL created, with_list;
    NTSTATUS status;

    if (is_token_of_process(token))
        return create_process(wide, application, command, process, thread, inherit, flags, environment, directory,
                              startup, information);
    grant_desktop_access(token);
    if (of_system != NULL)
        return of_system(token, application, command, process, thread, inherit, flags, environment, directory,
                         startup, information);
    list = process_access_list(token);
    with_list = list != NULL && InitializeSecurityDescriptor(&descriptor, SECURITY_DESCRIPTOR_REVISION) &&
                SetSecurityDescriptorDacl(&descriptor, TRUE, list, FALSE);
    if (with_list) {
        attributes.nLength = sizeof(attributes);
        attributes.lpSecurityDescriptor = &descriptor;
        attributes.bInheritHandle = FALSE;
        if (process == NULL)
            process = &attributes;
        if (thread == NULL)
            thread = &attributes;
    }
    created = create_process(wide, application, command, process, thread, inherit, flags | CREATE_SUSPENDED,
                             environment, directory, startup, information);
    if (!created) {
        free(list);
        return FALSE;
    }
    status = assign_token(information->hProcess, information->hThread, token, with_list ? &descriptor : NULL);
    free(list);
    if (status < 0) {
        TerminateProcess(information->hProcess, 1);
        CloseHandle(information->hThread);
        CloseHandle(information->hProcess);
        return fail(error_of_status(status));
    }
    if (!(flags & CREATE_SUSPENDED))
        ResumeThread(information->hThread);
    return TRUE;
}

BOOL WINAPI nt31_create_process_as_user_w(HANDLE token, LPCWSTR application, LPWSTR command,
                                          LPSECURITY_ATTRIBUTES process, LPSECURITY_ATTRIBUTES thread, BOOL inherit,
                                          DWORD flags, LPVOID environment, LPCWSTR directory,
                                          LPSTARTUPINFOW startup, LPPROCESS_INFORMATION information)
{
    return create_process_as_user(TRUE, token, application, command, process, thread, inherit, flags, environment,
                                  directory, startup, information);
}

BOOL WINAPI nt31_create_process_as_user_a(HANDLE token, LPCSTR application, LPSTR command,
                                          LPSECURITY_ATTRIBUTES process, LPSECURITY_ATTRIBUTES thread, BOOL inherit,
                                          DWORD flags, LPVOID environment, LPCSTR directory, LPSTARTUPINFOA startup,
                                          LPPROCESS_INFORMATION information)
{
    return create_process_as_user(FALSE, token, application, command, process, thread, inherit, flags, environment,
                                  directory, startup, information);
}
