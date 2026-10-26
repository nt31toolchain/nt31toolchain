/* Runs a list of commands on the test system and prints, for each one, a
   marker line, the output of the command and its exit code. No error box
   of the system waits for a key, and a command that does not end is
   stopped.
   Usage: runlist <list file> [seconds for each command, default 300]
   A line of the list file: <name> <TAB> <command line>
   Output: "##TEST <name>", the output of the command, "##RC <exit code>"
   ("##RC timeout" for a stopped command). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

int main(int argc, char **argv)
{
    static char line[8192];
    FILE *list;
    DWORD limit = argc > 2 ? (DWORD)atoi(argv[2]) * 1000 : 300000;

    if (argc < 2 || !(list = fopen(argv[1], "r"))) {
        fprintf(stderr, "usage: runlist <list file> [seconds]\n");
        return 2;
    }
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    while (fgets(line, sizeof(line), list)) {
        STARTUPINFOA startup;
        PROCESS_INFORMATION process;
        DWORD code;
        char *command = strchr(line, '\t');

        line[strcspn(line, "\r\n")] = 0;
        if (!command)
            continue;
        *command++ = 0;
        printf("##TEST %s\n", line);
        fflush(stdout);
        memset(&startup, 0, sizeof(startup));
        startup.cb = sizeof(startup);
        if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &process)) {
            printf("##RC start-error-%lu\n", GetLastError());
            continue;
        }
        if (WaitForSingleObject(process.hProcess, limit) == WAIT_TIMEOUT) {
            TerminateProcess(process.hProcess, 1);
            WaitForSingleObject(process.hProcess, 10000);
            printf("\n##RC timeout\n");
        } else {
            GetExitCodeProcess(process.hProcess, &code);
            printf("\n##RC %ld\n", (long)code);
        }
        fflush(stdout);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    return 0;
}
