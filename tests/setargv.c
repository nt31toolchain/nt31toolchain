/* setargv.obj of the SDK: the start-up code expands the wildcards of the
   arguments. The program makes three files and starts itself with a
   pattern for them; the child counts the names that it gets. */
#include <windows.h>
#include <process.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    char module[MAX_PATH], quoted[MAX_PATH + 2], name[32];
    int i, found = 0, result;

    if (argc > 1 && strcmp(argv[1], "child") == 0) {
        for (i = 2; i < argc; i++)
            if (_strnicmp(argv[i], "setarg_", 7) == 0) /* FAT: capital letters */
                ++found;
        printf("child: %d arguments, %d names\n", argc - 2, found);
        return found == 3 ? 42 : 1;
    }
    for (i = 1; i <= 3; i++) {
        sprintf(name, "setarg_%d.tmp", i);
        CloseHandle(CreateFileA(name, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL));
    }
    GetModuleFileNameA(NULL, module, sizeof module);
    sprintf(quoted, "\"%s\"", module);
    result = _spawnl(_P_WAIT, module, quoted, "child", "setarg_*.tmp", NULL);
    for (i = 1; i <= 3; i++) {
        sprintf(name, "setarg_%d.tmp", i);
        DeleteFileA(name);
    }
    printf("child exit code %d\n", result);
    return result == 42 ? 42 : 1;
}
