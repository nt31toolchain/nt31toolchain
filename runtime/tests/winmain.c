/* A program with WinMain that uses the file functions of the C library:
   with the static runtime, the start-up code for WinMain had a second copy
   of a function that they use (sdk-import/convert_lib.py). */
#include <stdio.h>
#include <string.h>
#include <windows.h>

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show)
{
    char text[32] = "";
    FILE *file = fopen("winmain.tmp", "w");

    (void)instance;
    (void)previous;
    (void)command_line;
    (void)show;
    if (file == NULL)
        return 1;
    fprintf(file, "WinMain %d\n", 42);
    fclose(file);
    file = fopen("winmain.tmp", "r");
    if (file == NULL || fgets(text, sizeof text, file) == NULL)
        return 2;
    fclose(file);
    remove("winmain.tmp");
    return strcmp(text, "WinMain 42\n") == 0 ? 42 : 3;
}
