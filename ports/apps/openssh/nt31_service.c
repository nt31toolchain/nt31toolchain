/*
 * sshd-service.exe: registers sshd.exe as a service of the system, and
 * removes it. Windows NT 3.x has no program for this (later systems:
 * sc.exe); the installer of the port uses this program.
 *
 *   sshd-service install [<path of sshd.exe>]   default: beside this program
 *   sshd-service start | stop | remove [<path of sshd.exe>]
 *   sshd-service status
 *
 * The service has the name "sshd", starts with the system and runs with
 * the system account. With a path, start, stop and remove do nothing if
 * the service is that of another installation. Exit status: 0 for
 * success, 1 for an error, 2 for a wrong command line.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#ifndef SERVICE_NAME
#define SERVICE_NAME "sshd"
#endif
#define DISPLAY_NAME "OpenSSH Server"
#define STOP_WAIT_SECONDS 30

static int failure(const char *action)
{
    DWORD code = GetLastError();
    char text[256] = "";

    FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, code, 0, text, sizeof(text),
                   NULL);
    fprintf(stderr, "sshd-service: %s: error %lu: %s\n", action, (unsigned long)code, text);
    return 1;
}

static int default_program(char *path, DWORD size)
{
    char *separator;
    DWORD length = GetModuleFileNameA(NULL, path, size);

    if (length == 0 || length >= size)
        return 0;
    separator = strrchr(path, '\\');
    if (separator == NULL || (size_t)(separator - path) + sizeof("\\sshd.exe") > size)
        return 0;
    strcpy(separator, "\\sshd.exe");
    return 1;
}

static int install(SC_HANDLE manager, const char *program)
{
    char path[MAX_PATH];
    SC_HANDLE service;

    if (program == NULL) {
        if (!default_program(path, sizeof(path)))
            return failure("path of sshd.exe");
        program = path;
    }
    if (GetFileAttributesA(program) == 0xFFFFFFFF)
        return failure(program);
    service = CreateServiceA(manager, SERVICE_NAME, DISPLAY_NAME, SERVICE_ALL_ACCESS, SERVICE_WIN32_OWN_PROCESS,
                             SERVICE_AUTO_START, SERVICE_ERROR_NORMAL, program, NULL, NULL, NULL, NULL, NULL);
    if (service == NULL) {
        if (GetLastError() != ERROR_SERVICE_EXISTS)
            return failure("CreateService");
        /* An installation over an older one: the new program path. */
        service = OpenServiceA(manager, SERVICE_NAME, SERVICE_CHANGE_CONFIG);
        if (service == NULL)
            return failure("OpenService");
        if (!ChangeServiceConfigA(service, SERVICE_NO_CHANGE, SERVICE_AUTO_START, SERVICE_NO_CHANGE, program, NULL,
                                  NULL, NULL, NULL, NULL, DISPLAY_NAME)) {
            CloseServiceHandle(service);
            return failure("ChangeServiceConfig");
        }
    }
    CloseServiceHandle(service);
    return 0;
}

/* 1 if the service runs `program`, 0 if it runs another program or does not
   exist, -1 for an error. */
static int service_runs(SC_HANDLE manager, const char *program)
{
    union {
        QUERY_SERVICE_CONFIGA configuration;
        char space[4096];
    } buffer;
    char wanted[MAX_PATH], *name, *configured;
    DWORD needed;
    size_t length;
    SC_HANDLE service = OpenServiceA(manager, SERVICE_NAME, SERVICE_QUERY_CONFIG);
    BOOL queried;

    if (service == NULL)
        return GetLastError() == ERROR_SERVICE_DOES_NOT_EXIST ? 0 : -1;
    queried = QueryServiceConfigA(service, &buffer.configuration, sizeof(buffer), &needed);
    CloseServiceHandle(service);
    if (!queried || GetFullPathNameA(program, sizeof(wanted), wanted, &name) == 0)
        return -1;
    configured = buffer.configuration.lpBinaryPathName;
    length = strlen(configured);
    if (length >= 2 && configured[0] == '"' && configured[length - 1] == '"') {
        configured[length - 1] = 0;
        ++configured;
    }
    return lstrcmpiA(configured, wanted) == 0;
}

static int start(SC_HANDLE manager)
{
    SC_HANDLE service = OpenServiceA(manager, SERVICE_NAME, SERVICE_START);
    int result = 0;

    if (service == NULL)
        return failure("OpenService");
    if (!StartServiceA(service, 0, NULL) && GetLastError() != ERROR_SERVICE_ALREADY_RUNNING)
        result = failure("StartService");
    CloseServiceHandle(service);
    return result;
}

/* Stops the service and waits until it has stopped. Windows NT 3.1 can
   report an error (ERROR_BAD_PIPE) for a service that stops: the state
   decides. */
static int stop_service(SC_HANDLE service)
{
    SERVICE_STATUS status;
    DWORD control_error = 0;
    int seconds;

    if (!ControlService(service, SERVICE_CONTROL_STOP, &status)) {
        control_error = GetLastError();
        if (control_error == ERROR_SERVICE_NOT_ACTIVE)
            return 0;
    }
    for (seconds = 0; seconds < STOP_WAIT_SECONDS; ++seconds) {
        if (!QueryServiceStatus(service, &status))
            return failure("QueryServiceStatus");
        if (status.dwCurrentState == SERVICE_STOPPED)
            return 0;
        if (control_error != 0 && status.dwCurrentState == SERVICE_RUNNING && seconds >= 2) {
            SetLastError(control_error);
            return failure("ControlService");
        }
        Sleep(1000);
    }
    SetLastError(ERROR_SERVICE_REQUEST_TIMEOUT);
    return failure("stop");
}

/* Waits until no process has the program file open: the service reports
   that it stopped before its process has ended, and a copy of the file
   (the installer) fails while the process runs. */
static int wait_for_program_file(const char *program)
{
    char path[MAX_PATH];
    int seconds;

    if (program == NULL) {
        if (!default_program(path, sizeof(path)))
            return failure("path of sshd.exe");
        program = path;
    }
    for (seconds = 0; seconds < STOP_WAIT_SECONDS; ++seconds) {
        HANDLE file = CreateFileA(program, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);

        if (file != INVALID_HANDLE_VALUE) {
            CloseHandle(file);
            return 0;
        }
        if (GetLastError() != ERROR_SHARING_VIOLATION)
            return 0;
        Sleep(1000);
    }
    return failure(program);
}

static int stop(SC_HANDLE manager)
{
    SC_HANDLE service = OpenServiceA(manager, SERVICE_NAME, SERVICE_STOP | SERVICE_QUERY_STATUS);
    int result;

    if (service == NULL)
        return failure("OpenService");
    result = stop_service(service);
    CloseServiceHandle(service);
    return result;
}

static int remove_service(SC_HANDLE manager)
{
    SC_HANDLE service = OpenServiceA(manager, SERVICE_NAME, SERVICE_STOP | SERVICE_QUERY_STATUS | DELETE);
    int result = 0;

    if (service == NULL)
        return GetLastError() == ERROR_SERVICE_DOES_NOT_EXIST ? 0 : failure("OpenService");
    stop_service(service);
    if (!DeleteService(service) && GetLastError() != ERROR_SERVICE_MARKED_FOR_DELETE)
        result = failure("DeleteService");
    CloseServiceHandle(service);
    return result;
}

static int status(SC_HANDLE manager)
{
    SC_HANDLE service = OpenServiceA(manager, SERVICE_NAME, SERVICE_QUERY_STATUS);
    SERVICE_STATUS state;

    if (service == NULL) {
        if (GetLastError() != ERROR_SERVICE_DOES_NOT_EXIST)
            return failure("OpenService");
        puts("not installed");
        return 0;
    }
    if (!QueryServiceStatus(service, &state)) {
        CloseServiceHandle(service);
        return failure("QueryServiceStatus");
    }
    puts(state.dwCurrentState == SERVICE_RUNNING ? "running"
         : state.dwCurrentState == SERVICE_STOPPED ? "stopped" : "changing");
    CloseServiceHandle(service);
    return 0;
}

int main(int argc, char **argv)
{
    SC_HANDLE manager;
    const char *command = argc > 1 ? argv[1] : "";
    const char *program = argc > 2 ? argv[2] : NULL;
    int is_install = strcmp(command, "install") == 0, is_status = strcmp(command, "status") == 0;
    int result;

    if (argc < 2 || argc > 3 || (is_status && argc != 2) ||
        (!is_install && !is_status && strcmp(command, "start") != 0 && strcmp(command, "stop") != 0 &&
         strcmp(command, "remove") != 0)) {
        fputs("usage: sshd-service install [<path of sshd.exe>]\n"
              "       sshd-service start | stop | remove [<path of sshd.exe>]\n"
              "       sshd-service status\n", stderr);
        return 2;
    }
    manager = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (manager == NULL)
        return failure("OpenSCManager");
    if (is_install) {
        result = install(manager, program);
    } else if (is_status) {
        result = status(manager);
    } else {
        int runs = program != NULL ? service_runs(manager, program) : 1;
        if (runs < 0)
            result = failure("service configuration");
        else if (runs == 0)
            result = 0;
        else if (strcmp(command, "start") == 0)
            result = start(manager);
        else if (strcmp(command, "stop") == 0)
            result = stop(manager);
        else
            result = remove_service(manager);
        if (result == 0 && runs > 0 && strcmp(command, "start") != 0)
            result = wait_for_program_file(program);
    }
    CloseServiceHandle(manager);
    return result;
}
