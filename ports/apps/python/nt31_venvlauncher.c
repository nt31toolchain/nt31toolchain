/*
 * Launcher for virtual environments (python.exe and pythonw.exe in the
 * Scripts directory of an environment) on Windows NT 3.x. It does what
 * CPython's PC/venvlauncher.c does, without job objects, which came with
 * Windows 2000: it reads "home" from pyvenv.cfg, starts python.exe of that
 * directory with its own command line, and returns its exit code. The
 * variable __PYVENV_LAUNCHER__ tells the interpreter where the environment
 * is.
 *
 */
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail(const char *message, const char *detail)
{
    fprintf(stderr, "venv launcher: %s%s%s (error %lu)\n", message,
            detail != NULL ? ": " : "", detail != NULL ? detail : "",
            (unsigned long)GetLastError());
    return 1;
}

/* Finds "home = <directory>" in the text of pyvenv.cfg. */
static int read_home(const char *configuration, char *home, size_t size)
{
    char line[1024];
    FILE *file = fopen(configuration, "r");
    int found = 0;

    if (file == NULL)
        return 0;
    while (!found && fgets(line, sizeof(line), file) != NULL) {
        char *value = line + strspn(line, " \t");
        size_t length;

        if (strncmp(value, "home", 4) != 0)
            continue;
        value += 4;
        value += strspn(value, " \t");
        if (*value != '=')
            continue;
        value++;
        value += strspn(value, " \t");
        length = strcspn(value, "\r\n");
        while (length > 0 && (value[length - 1] == ' ' || value[length - 1] == '\t'))
            length--;
        if (length == 0 || length >= size)
            continue;
        memcpy(home, value, length);
        home[length] = 0;
        found = 1;
    }
    fclose(file);
    return found;
}

int main(void)
{
    char self[MAX_PATH], directory[MAX_PATH], configuration[MAX_PATH + 16];
    char home[MAX_PATH], python[MAX_PATH + 16];
    char *separator;
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    DWORD exitCode = 1;
    int level;

    if (GetModuleFileNameA(NULL, self, sizeof(self)) == 0)
        return fail("cannot find the launcher", NULL);

    /* pyvenv.cfg is in the directory of the launcher or one above. */
    strcpy(directory, self);
    home[0] = 0;
    for (level = 0; level < 2 && home[0] == 0; level++) {
        separator = strrchr(directory, '\\');
        if (separator == NULL)
            break;
        *separator = 0;
        sprintf(configuration, "%s\\pyvenv.cfg", directory);
        read_home(configuration, home, sizeof(home));
    }
    if (home[0] == 0)
        return fail("no home in pyvenv.cfg near", self);

    sprintf(python, "%s\\python.exe", home);
    if (!SetEnvironmentVariableA("__PYVENV_LAUNCHER__", self))
        return fail("cannot set __PYVENV_LAUNCHER__", NULL);

    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    if (!CreateProcessA(python, GetCommandLineA(), NULL, NULL, TRUE, 0, NULL,
                        NULL, &startup, &process))
        return fail("cannot start", python);
    CloseHandle(process.hThread);
    /* Ctrl+C goes to the interpreter too; wait until it ends. */
    SetConsoleCtrlHandler(NULL, TRUE);
    WaitForSingleObject(process.hProcess, INFINITE);
    GetExitCodeProcess(process.hProcess, &exitCode);
    CloseHandle(process.hProcess);
    return (int)exitCode;
}
