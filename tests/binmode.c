/* binmode.obj of the SDK: files open in binary mode by default, so "\n"
   stays one byte. */
#include <stdio.h>

int main(void)
{
    FILE *f = fopen("nt31_binmode.tmp", "w");
    long size;

    if (f == NULL)
        return 1;
    fputs("a\nb\n", f);
    fclose(f);
    f = fopen("nt31_binmode.tmp", "rb");
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fclose(f);
    remove("nt31_binmode.tmp");
    printf("size %ld (4: binary mode)\n", size);
    return size == 4 ? 42 : 1;
}
