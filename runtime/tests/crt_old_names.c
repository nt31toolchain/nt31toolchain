/* A program that defines a POSIX name of the C runtime as the name with an
   underscore, as programs for Visual C++ do (gumbo-parser), before
   <stdio.h>. */
#define fileno _fileno
#include <stdio.h>

int old_name_fileno(void)
{
    return fileno(stdout);
}
