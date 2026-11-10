/* Manual test of LogonUser and CreateProcessAsUser as a service of the
   system account, which has the privileges that the functions need (the
   automatic tests run as a normal user). See README.md in the directory
   above for the procedure.

   logon_service install                          registers the test service
   logon_service start <user> <password> <log>    runs the test, writes <log>
   logon_service remove                           removes the test service

   The service logs the user on (also with a wrong password and with
   the logon types that the account has no right for) and starts this
   program as that user; the child writes its user name behind <log>
   (file <log>.child). */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define SERVICE "nt31_logon_test"
#define CHILD_EXIT_CODE 7

static SERVICE_STATUS_HANDLE status_handle;
static FILE *log_file;

static void report(DWORD state)
{
    SERVICE_STATUS status;

    memset(&status, 0, sizeof(status));
    status.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    status.dwCurrentState = state;
    SetServiceStatus(status_handle, &status);
}

static void run_as(HANDLE token, const char *log)
{
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    char command[2 * MAX_PATH + 32], self[MAX_PATH];
    DWORD wait, code = 0;

    GetModuleFileNameA(NULL, self, MAX_PATH);
    sprintf(command, "\"%s\" child %s.child", self, log);
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    SetLastError(0);
    if (!CreateProcessAsUserA(token, NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process)) {
        fprintf(log_file, "  CreateProcessAsUser failed, error %lu\n", GetLastError());
        return;
    }
    wait = WaitForSingleObject(process.hProcess, 30000);
    GetExitCodeProcess(process.hProcess, &code);
    if (wait != WAIT_OBJECT_0)
        TerminateProcess(process.hProcess, 1);
    fprintf(log_file, "  CreateProcessAsUser: child %s, exit code %lu (expected %d)\n",
            wait == WAIT_OBJECT_0 ? "ended" : "did not end", code, CHILD_EXIT_CODE);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
}

static void logon(const char *user, const char *domain, const char *password, DWORD type, const char *log)
{
    HANDLE token = NULL;

    SetLastError(0);
    if (LogonUserA(user, domain, password, type, LOGON32_PROVIDER_DEFAULT, &token)) {
        fprintf(log_file, "LogonUser(%s, %s, type %lu): token\n", user, domain != NULL ? domain : "NULL", type);
        if (log != NULL)
            run_as(token, log);
        CloseHandle(token);
    } else {
        fprintf(log_file, "LogonUser(%s, %s, type %lu): error %lu\n", user, domain != NULL ? domain : "NULL", type,
                GetLastError());
    }
    fflush(log_file);
}

static void test(const char *user, const char *password, const char *log)
{
    log_file = fopen(log, "w");
    if (log_file == NULL)
        return;
    fprintf(log_file, "system version %08lx\n", GetVersion());
    logon(user, NULL, password, LOGON32_LOGON_INTERACTIVE, log);
    logon(user, ".", password, LOGON32_LOGON_INTERACTIVE, NULL);
    logon(user, NULL, "a-wrong-password", LOGON32_LOGON_INTERACTIVE, NULL);
    logon("nt31-no-such-user", NULL, password, LOGON32_LOGON_INTERACTIVE, NULL);
    logon(user, NULL, password, LOGON32_LOGON_BATCH, NULL);
    logon(user, NULL, password, LOGON32_LOGON_SERVICE, NULL);
    logon(user, NULL, password, LOGON32_LOGON_NETWORK, NULL);
    fclose(log_file);
}

static void WINAPI control(DWORD code)
{
    (void)code;
    report(SERVICE_RUNNING);
}

static void WINAPI service_main(DWORD argc, LPSTR *argv)
{
    /* The header of the Windows NT 3.1 SDK declares the handler without
       the calling convention of the system. */
    status_handle = RegisterServiceCtrlHandlerA(SERVICE, (LPHANDLER_FUNCTION)control);
    report(SERVICE_RUNNING);
    if (argc >= 4)
        test(argv[argc - 3], argv[argc - 2], argv[argc - 1]);
    report(SERVICE_STOPPED);
}

static int child(const char *file)
{
    char name[256] = "";
    DWORD size = sizeof(name);
    FILE *output = fopen(file, "w");

    if (output == NULL)
        return 1;
    if (!GetUserNameA(name, &size))
        fprintf(output, "GetUserName failed, error %lu\n", GetLastError());
    else
        fprintf(output, "%s\n", name);
    fclose(output);
    return CHILD_EXIT_CODE;
}

int main(int argc, char **argv)
{
    SC_HANDLE manager, service;
    char path[MAX_PATH];
    int result = 1;

    if (argc == 3 && strcmp(argv[1], "child") == 0)
        return child(argv[2]);
    if (argc < 2) {
        SERVICE_TABLE_ENTRYA table[] = {{SERVICE, (LPSERVICE_MAIN_FUNCTIONA)service_main}, {NULL, NULL}};

        return StartServiceCtrlDispatcherA(table) ? 0 : 1;
    }
    manager = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (manager == NULL) {
        fprintf(stderr, "OpenSCManager: error %lu\n", GetLastError());
        return 1;
    }
    if (strcmp(argv[1], "install") == 0) {
        GetModuleFileNameA(NULL, path, MAX_PATH);
        service = CreateServiceA(manager, SERVICE, SERVICE, SERVICE_ALL_ACCESS, SERVICE_WIN32_OWN_PROCESS,
                                 SERVICE_DEMAND_START, SERVICE_ERROR_IGNORE, path, NULL, NULL, NULL, NULL, NULL);
        result = service != NULL ? 0 : 1;
    } else if ((service = OpenServiceA(manager, SERVICE, SERVICE_ALL_ACCESS)) != NULL) {
        if (strcmp(argv[1], "remove") == 0)
            result = DeleteService(service) ? 0 : 1;
        else if (strcmp(argv[1], "start") == 0 && argc == 5)
            result = StartServiceA(service, 3, (LPCSTR *)&argv[2]) ? 0 : 1;
        else
            fprintf(stderr, "usage: logon_service install | start <user> <password> <log> | remove\n");
    }
    if (result != 0)
        fprintf(stderr, "logon_service %s: error %lu\n", argv[1], GetLastError());
    return result;
}
