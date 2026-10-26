/* Runs test programs on the target system, one after the other.

   Usage: runtests <list file> [<seconds for one program>]

   Each line of the list is: name, program, arguments, input file, working
   directory and options, divided by tab characters (all but name and
   program can be empty; the default working directory is the current one).
   The output of a program (stdout and stderr) goes to <name>.out, with the
   line "exit <code>" at its end, as the test-suite of LLVM writes it; with
   the option "s", stderr goes to <name>.err instead. A program
   that runs longer than the time limit is ended, and the line is
   "exit timeout". progress.txt has one line for each finished program. */
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HANDLE open_inheritable(const char *name, DWORD access, DWORD creation)
{
    SECURITY_ATTRIBUTES attributes;

    attributes.nLength = sizeof(attributes);
    attributes.lpSecurityDescriptor = NULL;
    attributes.bInheritHandle = TRUE;
    return CreateFileA(name, access, FILE_SHARE_READ | FILE_SHARE_WRITE, &attributes, creation,
                       FILE_ATTRIBUTE_NORMAL, NULL);
}

/* Runs one program; the result text is the exit code or "timeout". */
static void run(const char *name, const char *program, const char *arguments, const char *input,
                const char *directory, const char *options, DWORD limit, char *result)
{
    char command[2048], output_name[MAX_PATH], line[64];
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    HANDLE output, errors, standard_input;
    DWORD code, written;

    sprintf(output_name, "%s.out", name);
    sprintf(command, "%s %s", program, arguments);
    output = open_inheritable(output_name, GENERIC_WRITE, CREATE_ALWAYS);
    errors = output;
    if (strchr(options, 's') != NULL) {
        sprintf(output_name, "%s.err", name);
        errors = open_inheritable(output_name, GENERIC_WRITE, CREATE_ALWAYS);
    }
    standard_input = open_inheritable(input[0] != 0 ? input : "NUL", GENERIC_READ, OPEN_EXISTING);
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = standard_input;
    startup.hStdOutput = output;
    startup.hStdError = errors;
    if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, directory[0] != 0 ? directory : NULL,
                        &startup, &process)) {
        sprintf(result, "nostart %lu", GetLastError());
    } else {
        if (WaitForSingleObject(process.hProcess, limit) == WAIT_TIMEOUT) {
            TerminateProcess(process.hProcess, 1);
            WaitForSingleObject(process.hProcess, 10000);
            strcpy(result, "timeout");
        } else {
            GetExitCodeProcess(process.hProcess, &code);
            sprintf(result, "%ld", (long)code);
        }
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    SetFilePointer(output, 0, NULL, FILE_END);
    sprintf(line, "exit %s\r\n", result);
    WriteFile(output, line, (DWORD)strlen(line), &written, NULL);
    CloseHandle(output);
    if (errors != output)
        CloseHandle(errors);
    if (standard_input != INVALID_HANDLE_VALUE)
        CloseHandle(standard_input);
}

int main(int argc, char **argv)
{
    char line[4096];
    FILE *list, *progress;
    DWORD limit = 120000;
    int count = 0;

    if (argc < 2) {
        fprintf(stderr, "usage: runtests <list file> [<seconds for one program>]\n");
        return 2;
    }
    if (argc > 2)
        limit = (DWORD)atol(argv[2]) * 1000;
    list = fopen(argv[1], "r");
    if (list == NULL) {
        fprintf(stderr, "runtests: cannot read %s\n", argv[1]);
        return 2;
    }
    /* No message window of the system for a program that fails. */
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    progress = fopen("progress.txt", "w");
    while (fgets(line, sizeof(line), list) != NULL) {
        char *fields[6], *p = line, result[64];
        int i;

        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == 0)
            continue;
        for (i = 0; i < 6; ++i) {
            fields[i] = p;
            p += strcspn(p, "\t");
            if (*p != 0)
                *p++ = 0;
        }
        run(fields[0], fields[1], fields[2], fields[3], fields[4], fields[5], limit, result);
        if (progress != NULL) {
            fprintf(progress, "%s\t%s\n", fields[0], result);
            fflush(progress);
        }
        ++count;
    }
    if (progress != NULL) {
        fprintf(progress, "finished\t%d\n", count);
        fclose(progress);
    }
    fclose(list);
    printf("%d programs\n", count);
    return 0;
}
