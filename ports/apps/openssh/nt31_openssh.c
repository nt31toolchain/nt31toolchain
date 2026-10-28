/*
 * The functions of this port that the changed places of the Windows layer
 * of OpenSSH call (see nt31_openssh.h), and the telemetry functions, which
 * do nothing here.
 *
 */

#include <windows.h>

#include <fcntl.h>
#include <share.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* --- telemetry: none --- */

void send_auth_telemetry(const int status, const char *auth_type) {}
void send_auth_method_telemetry(const char *auth_methods) {}
void send_encryption_telemetry(const char *direction, const char *cipher, const char *kex,
                               const char *mac, const char *comp, const char *host_key,
                               const char **cproposal, const char **sproposal) {}
void send_kex_exch_exit_code_telemetry(const int exit_code) {}
void send_pubkey_telemetry(const char *pubKeyStatus) {}
void send_shell_telemetry(const int pty, const int shell_type) {}
void send_pubkey_sign_telemetry(const char *pubKeySignStatus) {}
void send_ssh_connection_telemetry(const char *conn, const char *port) {}
void send_sshd_connection_telemetry(const char *conn) {}
void send_ssh_version_telemetry(const char *ssh_version, const char *peer_version,
                                const char *remote_protocol_error) {}

/* --- C runtime --- */

/* struct _stati64 of the run-time library (sys/stat.h of the toolchain). */
struct nt31_runtime_stati64 {
    unsigned int st_dev;
    unsigned short st_ino;
    unsigned short st_mode;
    short st_nlink;
    short st_uid;
    short st_gid;
    unsigned int st_rdev;
    __int64 st_size;
    long st_atime;
    long st_mtime;
    long st_ctime;
};
int _fstati64(int fd, struct nt31_runtime_stati64 *status);

int nt31_openssh_fstat64(int fd, struct _stat64 *status)
{
    struct nt31_runtime_stati64 found;

    if (_fstati64(fd, &found) != 0)
        return -1;
    memset(status, 0, sizeof(*status));
    status->st_dev = (short)found.st_dev;
    status->st_ino = found.st_ino;
    status->st_mode = found.st_mode;
    status->st_nlink = found.st_nlink;
    status->st_uid = found.st_uid;
    status->st_gid = found.st_gid;
    status->st_rdev = (short)found.st_rdev;
    status->st_size = found.st_size;
    status->st_atime = found.st_atime;
    status->st_mtime = found.st_mtime;
    status->st_ctime = found.st_ctime;
    return 0;
}

int __ascii_iswalpha(int c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

int _get_wpgmptr(wchar_t **program)
{
    static wchar_t path[MAX_PATH];

    if (path[0] == 0 && GetModuleFileNameW(NULL, path, MAX_PATH) == 0)
        return EINVAL;
    *program = path;
    return 0;
}

int _wsopen_s(int *fd, const wchar_t *path, int flags, int share, int mode)
{
    char narrow[MAX_PATH * 2];
    BOOL lost = FALSE;

    *fd = -1;
    if (!WideCharToMultiByte(CP_ACP, 0, path, -1, narrow, sizeof(narrow), NULL, &lost) || lost)
        return ENOENT;
    *fd = _sopen(narrow, flags, share, mode);
    return *fd == -1 ? errno : 0;
}

/* --- console --- */

HWND WINAPI GetConsoleWindow(void)
{
    return NULL;
}

BOOL WINAPI GetConsoleScreenBufferInfoEx(HANDLE console, PCONSOLE_SCREEN_BUFFER_INFOEX info)
{
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return FALSE;
}

BOOL WINAPI AttachConsole(DWORD process)
{
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return FALSE;
}

/* --- job objects --- */

/*
 * OpenSSH puts the command of a session into a job with "kill on job
 * close", so that all its processes end with the session. Before Windows
 * 2000 a job is a list of the Windows API layer (winapi/): the system does
 * not end it when sshd-session ends. sshd-session keeps the jobs of its
 * sessions (nt31_session_job, called in do_exec_windows) and ends them
 * when it ends (nt31_end_session_jobs: an exit function, and called in
 * cleanup_exit, which ends the process without the exit functions).
 */

#define MAX_JOB_PROCESSES 32
#define MAX_TREE 256

static struct {
    DWORD id;
    FILETIME created;
} job_processes[MAX_JOB_PROCESSES];
static int job_process_count;

HANDLE WINAPI CreateJobObjectW(LPSECURITY_ATTRIBUTES security, LPCWSTR name)
{
    return CreateEventW(security, TRUE, FALSE, name);
}

BOOL WINAPI SetInformationJobObject(HANDLE job, int informationClass, LPVOID information, DWORD size)
{
    return TRUE;
}

void nt31_job_add(HANDLE process)
{
    typedef LONG(WINAPI *query_function)(HANDLE, int, void *, ULONG, ULONG *);
    query_function query =
        (query_function)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationProcess");
    struct {
        LONG ExitStatus;
        void *PebBaseAddress;
        ULONG AffinityMask;
        LONG BasePriority;
        ULONG UniqueProcessId;
        ULONG InheritedFromUniqueProcessId;
    } basic;
    FILETIME exited, kernel, user;
    int index;

    /* ProcessBasicInformation */
    if (query == NULL || job_process_count == MAX_JOB_PROCESSES ||
        query(process, 0, &basic, sizeof(basic), NULL) < 0)
        return;
    for (index = 0; index < job_process_count; index++)
        if (job_processes[index].id == basic.UniqueProcessId)
            return;
    job_processes[job_process_count].id = basic.UniqueProcessId;
    GetProcessTimes(process, &job_processes[job_process_count].created, &exited, &kernel, &user);
    job_process_count++;
}

/* sshd-session ends with exit and with _exit: nt31_end_jobs is an exit
   function and is called in cleanup_exit. */
void nt31_end_jobs(void);

void nt31_end_jobs_at_exit(void)
{
    static int registered;

    if (!registered) {
        registered = 1;
        atexit(nt31_end_jobs);
    }
}

BOOL WINAPI AssignProcessToJobObject(HANDLE job, HANDLE process)
{
    nt31_job_add(process);
    return TRUE;
}

/* Ends the listed processes and all processes that they started. A process identifier can be in use again for another process:
   a process is in the tree only if it is not older than its parent. */
void nt31_end_jobs(void)
{
    typedef LONG(WINAPI *query_function)(int, void *, ULONG, ULONG *);
    query_function query =
        (query_function)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQuerySystemInformation");
    static struct {
        DWORD id;
        FILETIME created;
    } tree[MAX_TREE];
    int count = 0, index, added = 1, job_process_count_at_end;
    ULONG size = 256 * 1024;
    BYTE *list, *entry;

    if (job_process_count == 0 || query == NULL || (list = malloc(size)) == NULL)
        return;
    job_process_count_at_end = job_process_count;
    job_process_count = 0;
    /* SystemProcessInformation */
    if (query(5, list, size, NULL) < 0) {
        free(list);
        return;
    }
    for (index = 0; index < job_process_count_at_end; index++) {
        tree[count].id = job_processes[index].id;
        tree[count++].created = job_processes[index].created;
    }
    while (added) {
        added = 0;
        for (entry = list;; entry += *(ULONG *)entry) {
            DWORD id = *(DWORD *)(entry + 0x44), parent = *(DWORD *)(entry + 0x48);
            FILETIME created = *(FILETIME *)(entry + 0x20);
            int known = 0, child = 0;

            for (index = 0; index < count; index++) {
                if (tree[index].id == id)
                    known = 1;
                if (tree[index].id == parent && CompareFileTime(&created, &tree[index].created) >= 0)
                    child = 1;
            }
            if (child && !known && count < MAX_TREE && id != GetCurrentProcessId()) {
                tree[count].id = id;
                tree[count++].created = created;
                added = 1;
            }
            if (*(ULONG *)entry == 0)
                break;
        }
    }
    for (entry = list;; entry += *(ULONG *)entry) {
        DWORD id = *(DWORD *)(entry + 0x44);
        FILETIME created = *(FILETIME *)(entry + 0x20);

        for (index = 0; index < count; index++) {
            if (tree[index].id == id && CompareFileTime(&created, &tree[index].created) == 0) {
                HANDLE process = OpenProcess(PROCESS_TERMINATE, FALSE, id);

                if (process != NULL) {
                    TerminateProcess(process, 255);
                    CloseHandle(process);
                }
            }
        }
        if (*(ULONG *)entry == 0)
            break;
    }
    free(list);
}

/* --- strsafe.h --- */

HRESULT __cdecl StringCbPrintfExA(char *buffer, size_t size, char **end, size_t *remaining, DWORD flags,
                                  const char *format, ...)
{
    va_list arguments;
    int length;

    if (size == 0)
        return (HRESULT)0x8007007AL; /* STRSAFE_E_INSUFFICIENT_BUFFER */
    va_start(arguments, format);
    length = _vsnprintf(buffer, size - 1, format, arguments);
    va_end(arguments);
    if (length < 0) {
        length = (int)size - 1;
        buffer[length] = 0;
        if (end != NULL)
            *end = buffer + length;
        if (remaining != NULL)
            *remaining = 1;
        return (HRESULT)0x8007007AL;
    }
    buffer[length] = 0;
    if (end != NULL)
        *end = buffer + length;
    if (remaining != NULL)
        *remaining = size - length;
    return 0;
}

/* --- shell and process helpers --- */

/* The wildcards * and ?, without regard to case, as PathMatchSpecW. */
BOOL WINAPI PathMatchSpecW(LPCWSTR file, LPCWSTR pattern)
{
    while (*pattern != 0) {
        if (*pattern == L'*') {
            while (*pattern == L'*')
                pattern++;
            if (*pattern == 0)
                return TRUE;
            for (; *file != 0; file++)
                if (PathMatchSpecW(file, pattern))
                    return TRUE;
            return FALSE;
        }
        if (*file == 0)
            return FALSE;
        if (*pattern != L'?' && towupper(*pattern) != towupper(*file))
            return FALSE;
        pattern++;
        file++;
    }
    return *file == 0;
}

static BOOL token_user(HANDLE token, BYTE *buffer, DWORD size)
{
    DWORD used;

    return GetTokenInformation(token, TokenUser, buffer, size, &used);
}

static BOOL is_user_of_process(HANDLE token)
{
    BYTE given[256], own[256];
    HANDLE process;
    BOOL same;

    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &process))
        return FALSE;
    same = token_user(token, given, sizeof(given)) && token_user(process, own, sizeof(own)) &&
           EqualSid(((TOKEN_USER *)given)->User.Sid, ((TOKEN_USER *)own)->User.Sid);
    CloseHandle(process);
    return same;
}

/* Adds full access for the user to the access list of a window station or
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
        !present || old_list == NULL ||
        !GetAclInformation(old_list, &size, sizeof(size), AclSizeInformation))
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
    HMODULE user32 = GetModuleHandleA("user32.dll");
    station_function station =
        user32 != NULL ? (station_function)GetProcAddress(user32, "GetProcessWindowStation") : NULL;
    desktop_function desktop =
        user32 != NULL ? (desktop_function)GetProcAddress(user32, "GetThreadDesktop") : NULL;
    BYTE user[256];
    HANDLE object;

    if (station == NULL || desktop == NULL || !token_user(token, user, sizeof(user)))
        return;
    if ((object = station()) != NULL)
        grant_access(object, ((TOKEN_USER *)user)->User.Sid, 0x000F037F);
    if ((object = desktop(GetCurrentThreadId())) != NULL)
        grant_access(object, ((TOKEN_USER *)user)->User.Sid, 0x000F01FF);
}

/* CreateProcessAsUserW is in the system since Windows NT 3.51 and is found
   at run time. A process for the user of this process needs no token (and
   no privilege to assign one). */
BOOL WINAPI CreateProcessAsUserW(HANDLE token, LPCWSTR application, LPWSTR commandLine,
                                 LPSECURITY_ATTRIBUTES processSecurity,
                                 LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles,
                                 DWORD flags, LPVOID environment, LPCWSTR directory,
                                 LPSTARTUPINFOW startup, LPPROCESS_INFORMATION information)
{
    typedef BOOL(WINAPI *function_type)(HANDLE, LPCWSTR, LPWSTR, LPSECURITY_ATTRIBUTES,
                                        LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID, LPCWSTR,
                                        LPSTARTUPINFOW, LPPROCESS_INFORMATION);
    HMODULE advapi = GetModuleHandleA("advapi32.dll");
    function_type function =
        advapi != NULL ? (function_type)GetProcAddress(advapi, "CreateProcessAsUserW") : NULL;

    if (is_user_of_process(token))
        return CreateProcessW(application, commandLine, processSecurity, threadSecurity,
                              inheritHandles, flags, environment, directory, startup, information);
    if (function == NULL) {
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        return FALSE;
    }
    grant_desktop_access(token);
    return function(token, application, commandLine, processSecurity, threadSecurity,
                    inheritHandles, flags, environment, directory, startup, information);
}

/* --- Base64, as CryptBinaryToStringA and CryptStringToBinaryA with
       CRYPT_STRING_BASE64 --- */

static const char base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

BOOL WINAPI CryptBinaryToStringA(const BYTE *binary, DWORD size, DWORD flags, LPSTR text, DWORD *textSize)
{
    DWORD needed = (size + 2) / 3 * 4 + 1, in, out = 0;

    if ((flags & 0xFF) != CRYPT_STRING_BASE64 || !(flags & CRYPT_STRING_NOCRLF)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (text == NULL) {
        *textSize = needed;
        return TRUE;
    }
    if (*textSize < needed) {
        *textSize = needed;
        SetLastError(ERROR_MORE_DATA);
        return FALSE;
    }
    for (in = 0; in < size; in += 3) {
        DWORD group = (DWORD)binary[in] << 16;

        if (in + 1 < size)
            group |= (DWORD)binary[in + 1] << 8;
        if (in + 2 < size)
            group |= binary[in + 2];
        text[out++] = base64[(group >> 18) & 63];
        text[out++] = base64[(group >> 12) & 63];
        text[out++] = in + 1 < size ? base64[(group >> 6) & 63] : '=';
        text[out++] = in + 2 < size ? base64[group & 63] : '=';
    }
    text[out] = 0;
    *textSize = out;
    return TRUE;
}

BOOL WINAPI CryptStringToBinaryA(LPCSTR text, DWORD textSize, DWORD flags, BYTE *binary, DWORD *size,
                                 DWORD *skipped, DWORD *usedFlags)
{
    DWORD group = 0, bits = 0, out = 0, i;

    if ((flags & 0xFF) != CRYPT_STRING_BASE64) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (textSize == 0)
        textSize = (DWORD)strlen(text);
    for (i = 0; i < textSize && text[i] != '='; i++) {
        const char *digit = strchr(base64, text[i]);

        if (digit == NULL || text[i] == 0) {
            SetLastError(ERROR_INVALID_DATA);
            return FALSE;
        }
        group = (group << 6) | (DWORD)(digit - base64);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            if (binary != NULL) {
                if (out >= *size) {
                    SetLastError(ERROR_MORE_DATA);
                    return FALSE;
                }
                binary[out] = (BYTE)(group >> bits);
            }
            out++;
        }
    }
    *size = out;
    if (skipped != NULL)
        *skipped = 0;
    if (usedFlags != NULL)
        *usedFlags = CRYPT_STRING_BASE64;
    return TRUE;
}

/* --- accept without AcceptEx --- */

struct accept_wait {
    SOCKET listener;
    HANDLE event;
};

static DWORD WINAPI accept_wait_thread(LPVOID parameter) {
    struct accept_wait *wait = (struct accept_wait *)parameter;
    fd_set readable;

    FD_ZERO(&readable);
    FD_SET(wait->listener, &readable);
    select(0, &readable, NULL, NULL, NULL);
    SetEvent(wait->event);
    CloseHandle(wait->event);
    free(wait);
    return 0;
}

/* Sets the event when the listener has a connection or is closed. */
int nt31_accept_wait(unsigned int listener, HANDLE event) {
    struct accept_wait *wait = malloc(sizeof(*wait));
    HANDLE thread;
    DWORD id;

    if (wait == NULL)
        return -1;
    wait->listener = listener;
    if (!DuplicateHandle(GetCurrentProcess(), event, GetCurrentProcess(), &wait->event, 0, FALSE,
                         DUPLICATE_SAME_ACCESS)) {
        free(wait);
        return -1;
    }
    thread = CreateThread(NULL, 0x10000, accept_wait_thread, wait, 0, &id);
    if (thread == NULL) {
        CloseHandle(wait->event);
        free(wait);
        return -1;
    }
    CloseHandle(thread);
    return 0;
}

/* --- PATH of a session --- */

void nt31_prepend_path(const wchar_t *directory) {
    DWORD size = GetEnvironmentVariableW(L"PATH", NULL, 0);
    size_t length = wcslen(directory) + size + 2;
    wchar_t *path = malloc(length * sizeof(wchar_t));

    if (path == NULL)
        return;
    wcscpy(path, directory);
    if (size != 0) {
        wcscat(path, L";");
        GetEnvironmentVariableW(L"PATH", path + wcslen(path), size);
    }
    SetEnvironmentVariableW(L"PATH", path);
    free(path);
}
