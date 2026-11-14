/*
 * nginx-service.exe: runs nginx.exe as a service of the system, and
 * registers or removes that service. nginx for Windows is no service
 * itself, and Windows NT 3.x has no program to register one (later
 * systems: sc.exe); the installer of the port uses this program.
 *
 *   nginx-service install                 the service runs this program
 *   nginx-service start | stop | remove [<path of nginx-service.exe>]
 *   nginx-service status
 *   nginx-service run                     (the service control manager)
 *
 * The service "nginx" starts "nginx.exe -p <directory>" from the directory
 * of this program; a stop sends "nginx -s quit", after a time limit
 * "nginx -s stop". Exit status: 0 for success, 1 for an error, 2 for a
 * wrong command line.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define SERVICE_NAME "nginx"
#define DISPLAY_NAME "nginx web server"
#define STOP_WAIT_SECONDS 30
#define QUIT_WAIT_MILLISECONDS 20000

static int failure(const char *action)
{
    DWORD code = GetLastError();
    char text[256] = "";

    FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, code, 0, text, sizeof(text),
                   NULL);
    fprintf(stderr, "nginx-service: %s: error %lu: %s\n", action, (unsigned long)code, text);
    return 1;
}

/* The directory of this program, with a backslash at the end. */
static int program_directory(char *path, DWORD size)
{
    char *separator;
    DWORD length = GetModuleFileNameA(NULL, path, size);

    if (length == 0 || length >= size)
        return 0;
    separator = strrchr(path, '\\');
    if (separator == NULL)
        return 0;
    separator[1] = 0;
    return 1;
}

/* The service: nginx.exe as a child process. */

static SERVICE_STATUS_HANDLE status_handle;
static SERVICE_STATUS service_status;
static HANDLE stop_event;

static void report(DWORD state, DWORD exit_code, DWORD wait_hint)
{
    service_status.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    service_status.dwCurrentState = state;
    service_status.dwControlsAccepted = state == SERVICE_RUNNING ? SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN : 0;
    service_status.dwWin32ExitCode = exit_code;
    service_status.dwWaitHint = wait_hint;
    if (state == SERVICE_START_PENDING || state == SERVICE_STOP_PENDING)
        service_status.dwCheckPoint++;
    else
        service_status.dwCheckPoint = 0;
    SetServiceStatus(status_handle, &service_status);
}

/* Starts "nginx.exe -p <directory> <arguments>"; NULL for an error. */
static HANDLE run_nginx(const char *directory, const char *arguments)
{
    char command[3 * MAX_PATH];
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;

    if (strlen(directory) * 2 + strlen(arguments) + 32 > sizeof(command))
        return NULL;
    sprintf(command, "\"%snginx.exe\" -p \"%s.\" %s", directory, directory, arguments);
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    if (!CreateProcessA(NULL, command, NULL, NULL, FALSE, DETACHED_PROCESS, NULL, directory, &startup, &process))
        return NULL;
    CloseHandle(process.hThread);
    return process.hProcess;
}

/* Runs a signal command of nginx ("-s quit") and waits for its end. */
static void signal_nginx(const char *directory, const char *arguments)
{
    HANDLE process = run_nginx(directory, arguments);

    if (process != NULL) {
        WaitForSingleObject(process, 10000);
        CloseHandle(process);
    }
}

/* The SDK of Windows NT 3.1 declares the callbacks without WINAPI. */
static VOID WINAPI control_handler(DWORD control)
{
    if (control == SERVICE_CONTROL_STOP || control == SERVICE_CONTROL_SHUTDOWN) {
        report(SERVICE_STOP_PENDING, NO_ERROR, QUIT_WAIT_MILLISECONDS + 15000);
        SetEvent(stop_event);
    } else {
        SetServiceStatus(status_handle, &service_status);
    }
}

static VOID WINAPI service_main(DWORD argc, LPSTR *argv)
{
    char directory[MAX_PATH];
    HANDLE nginx, handles[2];
    DWORD exit_code = NO_ERROR;

    (void)argc, (void)argv;
    status_handle = RegisterServiceCtrlHandlerA(SERVICE_NAME, (LPHANDLER_FUNCTION)control_handler);
    if (status_handle == 0)
        return;
    report(SERVICE_START_PENDING, NO_ERROR, 10000);
    stop_event = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (stop_event == NULL || !program_directory(directory, sizeof(directory)) ||
        (nginx = run_nginx(directory, "")) == NULL) {
        report(SERVICE_STOPPED, GetLastError() ? GetLastError() : ERROR_FILE_NOT_FOUND, 0);
        return;
    }
    report(SERVICE_RUNNING, NO_ERROR, 0);
    handles[0] = nginx;
    handles[1] = stop_event;
    if (WaitForMultipleObjects(2, handles, FALSE, INFINITE) == WAIT_OBJECT_0) {
        /* nginx ended by itself: an error of its configuration, or a stop
           from outside the service. */
        GetExitCodeProcess(nginx, &exit_code);
        exit_code = exit_code == 0 ? NO_ERROR : ERROR_PROCESS_ABORTED;
    } else {
        signal_nginx(directory, "-s quit");
        if (WaitForSingleObject(nginx, QUIT_WAIT_MILLISECONDS) != WAIT_OBJECT_0) {
            signal_nginx(directory, "-s stop");
            if (WaitForSingleObject(nginx, 5000) != WAIT_OBJECT_0)
                TerminateProcess(nginx, 1);
        }
    }
    CloseHandle(nginx);
    report(SERVICE_STOPPED, exit_code, 0);
}

static int run(void)
{
    SERVICE_TABLE_ENTRYA table[] = {{SERVICE_NAME, (LPSERVICE_MAIN_FUNCTIONA)service_main}, {NULL, NULL}};

    return StartServiceCtrlDispatcherA(table) ? 0 : failure("StartServiceCtrlDispatcher");
}

/* The registration of the service. */

static int install(SC_HANDLE manager)
{
    char directory[MAX_PATH], command[MAX_PATH + 32];
    SC_HANDLE service;

    if (!program_directory(directory, sizeof(directory)))
        return failure("path of nginx-service.exe");
    /* Windows NT 3.1 does not start a service with a quoted program path:
       quotes only for a path with a space. */
    sprintf(command, strchr(directory, ' ') ? "\"%snginx-service.exe\" run" : "%snginx-service.exe run", directory);
    service = CreateServiceA(manager, SERVICE_NAME, DISPLAY_NAME, SERVICE_ALL_ACCESS, SERVICE_WIN32_OWN_PROCESS,
                             SERVICE_AUTO_START, SERVICE_ERROR_NORMAL, command, NULL, NULL, NULL, NULL, NULL);
    if (service == NULL) {
        if (GetLastError() != ERROR_SERVICE_EXISTS)
            return failure("CreateService");
        /* An installation over an older one: the new program path. */
        service = OpenServiceA(manager, SERVICE_NAME, SERVICE_CHANGE_CONFIG);
        if (service == NULL)
            return failure("OpenService");
        if (!ChangeServiceConfigA(service, SERVICE_NO_CHANGE, SERVICE_AUTO_START, SERVICE_NO_CHANGE, command, NULL,
                                  NULL, NULL, NULL, NULL, DISPLAY_NAME)) {
            CloseServiceHandle(service);
            return failure("ChangeServiceConfig");
        }
    }
    CloseServiceHandle(service);
    return 0;
}

/* 1 if the service runs `program` (the path of nginx-service.exe), 0 if it
   runs another program or does not exist, -1 for an error. */
static int service_runs(SC_HANDLE manager, const char *program)
{
    union {
        QUERY_SERVICE_CONFIGA configuration;
        char space[4096];
    } buffer;
    char wanted[MAX_PATH], *name, *configured, *end;
    DWORD needed;
    SC_HANDLE service = OpenServiceA(manager, SERVICE_NAME, SERVICE_QUERY_CONFIG);
    BOOL queried;

    if (service == NULL)
        return GetLastError() == ERROR_SERVICE_DOES_NOT_EXIST ? 0 : -1;
    queried = QueryServiceConfigA(service, &buffer.configuration, sizeof(buffer), &needed);
    CloseServiceHandle(service);
    if (!queried || GetFullPathNameA(program, sizeof(wanted), wanted, &name) == 0)
        return -1;
    /* "<path>" run, or <path> run */
    configured = buffer.configuration.lpBinaryPathName;
    if (configured[0] == '"' && (end = strchr(configured + 1, '"')) != NULL) {
        *end = 0;
        ++configured;
    } else if ((end = strrchr(configured, ' ')) != NULL) {
        *end = 0;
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
    for (seconds = 0; seconds < STOP_WAIT_SECONDS + 20; ++seconds) {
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

/* Waits until no process has nginx.exe open: the installer replaces it. */
static int wait_for_program_file(void)
{
    char path[MAX_PATH + 16];
    int seconds;

    if (!program_directory(path, MAX_PATH))
        return failure("path of nginx.exe");
    strcat(path, "nginx.exe");
    for (seconds = 0; seconds < STOP_WAIT_SECONDS; ++seconds) {
        HANDLE file = CreateFileA(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);

        if (file != INVALID_HANDLE_VALUE) {
            CloseHandle(file);
            return 0;
        }
        if (GetLastError() != ERROR_SHARING_VIOLATION)
            return 0;
        Sleep(1000);
    }
    return failure(path);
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

    if (argc == 2 && strcmp(command, "run") == 0)
        return run();
    if (argc < 2 || argc > 3 || ((is_status || is_install) && argc != 2) ||
        (!is_install && !is_status && strcmp(command, "start") != 0 && strcmp(command, "stop") != 0 &&
         strcmp(command, "remove") != 0)) {
        fputs("usage: nginx-service install | status\n"
              "       nginx-service start | stop | remove [<path of nginx-service.exe>]\n", stderr);
        return 2;
    }
    manager = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (manager == NULL)
        return failure("OpenSCManager");
    if (is_install) {
        result = install(manager);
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
            result = wait_for_program_file();
    }
    CloseServiceHandle(manager);
    return result;
}
