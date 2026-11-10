/*
 * The functions of this port that the changed places of the Windows layer
 * of OpenSSH call (see nt31_openssh.h), and the telemetry functions, which
 * do nothing here.
 */

#include <windows.h>

#include <fcntl.h>
#include <share.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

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

/*
 * Before Windows 2000 a job is a list of the Windows API layer: the system
 * does not end its processes ("kill on job close") when sshd-session ends.
 * do_exec_windows gives the jobs to nt31_session_job; cleanup_exit, which
 * skips the exit functions, calls nt31_end_session_jobs.
 */

#define MAX_SESSION_JOBS 32

static HANDLE session_jobs[MAX_SESSION_JOBS];
static int session_job_count;

void nt31_end_session_jobs(void)
{
    while (session_job_count > 0)
        TerminateJobObject(session_jobs[--session_job_count], 255);
}

void nt31_session_job(void *job)
{
    static int registered;

    if (!registered) {
        registered = 1;
        atexit(nt31_end_session_jobs);
    }
    if (session_job_count < MAX_SESSION_JOBS)
        session_jobs[session_job_count++] = (HANDLE)job;
}

/* Windows NT 3.1 has one control pipe for all services: a program in
   StartServiceCtrlDispatcher waits 15 seconds for it and takes the
   connection of any service that starts then. Returns 0 for a start that
   the service controller cannot make: with arguments, or not as the system
   account. */
int nt31_can_be_service(int argc)
{
    static SID_IDENTIFIER_AUTHORITY nt_authority = SECURITY_NT_AUTHORITY;
    DWORD version = GetVersion();
    BYTE user[256];
    PSID system = NULL;
    HANDLE token;
    DWORD used;
    int is_system = 0;

    if (LOBYTE(LOWORD(version)) != 3 || HIBYTE(LOWORD(version)) >= 51)
        return 1;
    if (argc > 1 || !OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
        return 0;
    if (GetTokenInformation(token, TokenUser, user, sizeof(user), &used) &&
        AllocateAndInitializeSid(&nt_authority, 1, SECURITY_LOCAL_SYSTEM_RID, 0, 0, 0, 0, 0, 0, 0, &system)) {
        is_system = EqualSid(((TOKEN_USER *)user)->User.Sid, system);
        FreeSid(system);
    }
    CloseHandle(token);
    return is_system;
}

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
int nt31_accept_wait(unsigned int listener, void *event) {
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
