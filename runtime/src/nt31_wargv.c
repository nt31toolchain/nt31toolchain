/* The arguments of the program as wide characters (__wargv of later
   runtimes): the C runtime of 1993 has the arguments in the ANSI code page
   only. Used by the start-up code for wmain (nt31_wmain.c) and by programs
   with wWinMain that read __wargv. */

#include "nt31_runtime.h"

#include <windows.h>

#include <stdlib.h>

/* Splits the command line with the rules of the Microsoft C runtime. With
   argv == NULL it only counts. Returns the number of arguments; *used is
   the number of characters for the strings. */
static int split(const wchar_t *line, wchar_t **argv, wchar_t *strings, size_t *used)
{
    int argc = 0, quoted = 0;
    size_t count = 0;
    const wchar_t *p = line;

    /* The program name: no backslash rules, quotes only group. */
    if (argv != NULL)
        argv[argc] = strings + count;
    ++argc;
    while (*p != 0 && (quoted || (*p != L' ' && *p != L'\t'))) {
        if (*p == L'"') {
            quoted = !quoted;
        } else {
            if (argv != NULL)
                strings[count] = *p;
            ++count;
        }
        ++p;
    }
    if (argv != NULL)
        strings[count] = 0;
    ++count;

    quoted = 0;
    for (;;) {
        while (*p == L' ' || *p == L'\t')
            ++p;
        if (*p == 0)
            break;
        if (argv != NULL)
            argv[argc] = strings + count;
        ++argc;
        while (*p != 0 && (quoted || (*p != L' ' && *p != L'\t'))) {
            size_t backslashes = 0;
            int literal_quote = 0;

            while (*p == L'\\') {
                ++backslashes;
                ++p;
            }
            if (*p == L'"') {
                if (backslashes % 2 != 0) {
                    literal_quote = 1;
                } else if (quoted && p[1] == L'"') {
                    literal_quote = 1;
                    ++p;
                } else {
                    quoted = !quoted;
                }
                backslashes /= 2;
            }
            while (backslashes-- != 0) {
                if (argv != NULL)
                    strings[count] = L'\\';
                ++count;
            }
            if (*p == 0)
                break;
            if (*p != L'"' || literal_quote) {
                if (argv != NULL)
                    strings[count] = *p;
                ++count;
            }
            ++p;
        }
        if (argv != NULL)
            strings[count] = 0;
        ++count;
    }
    *used = count;
    return argc;
}

/* The argument table, made at the first call. With count != NULL it gives
   the number of arguments. NULL if there is no memory. */
wchar_t **__nt31_wargv(int *count)
{
    static wchar_t **table;
    static int table_count;

    if (table == NULL) {
        const wchar_t *line = GetCommandLineW();
        size_t characters;
        int argc = split(line, NULL, NULL, &characters);
        wchar_t **argv = malloc((argc + 1) * sizeof(wchar_t *) + characters * sizeof(wchar_t));

        if (argv == NULL)
            return NULL;
        split(line, argv, (wchar_t *)(argv + argc + 1), &characters);
        argv[argc] = NULL;
        table_count = argc;
        table = argv;
    }
    if (count != NULL)
        *count = table_count;
    return table;
}
