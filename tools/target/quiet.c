/* Runs a program without the error boxes of the system: an unhandled
   exception ends the program, and no box waits for a key on the console of
   the test system. The error mode is inherited by the child processes.
   Usage: quiet <command line>
   The exit code is that of the program (the exception code after a fault). */
#include <stdio.h>
#include <string.h>
#include <windows.h>

int main(void)
{
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    DWORD code = 1;
    char *command = GetCommandLineA();

    /* Skip the name of this program. */
    if (*command == '"') {
        command = strchr(command + 1, '"');
        command = command ? command + 1 : "";
    } else {
        while (*command && *command != ' ')
            ++command;
    }
    while (*command == ' ')
        ++command;
    if (!*command) {
        fprintf(stderr, "usage: quiet <command line>\n");
        return 2;
    }

    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &process)) {
        fprintf(stderr, "quiet: cannot start the program (error %lu)\n", GetLastError());
        return 2;
    }
    WaitForSingleObject(process.hProcess, INFINITE);
    GetExitCodeProcess(process.hProcess, &code);
    if (code >= 0x80000000)
        fprintf(stderr, "quiet: the program ended with exception 0x%08lX\n", code);
    return (int)code;
}
