/* Debug information of -g: the program reads the COFF symbols and line
   numbers of its own image file, and looks for one of its functions, a
   source line of that function and the name of this file. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#ifdef _M_IX86
#define MARKER_SYMBOL "_marker"
#elif defined(_M_PPC)
/* The code; "marker" is the function descriptor. */
#define MARKER_SYMBOL "..marker"
#else
#define MARKER_SYMBOL "marker"
#endif

static int marker_line;

__declspec(noinline) int marker(int value)
{
    marker_line = __LINE__; value += 3;
    return value * 2;
}

static int fail(const char *what)
{
    printf("FAIL: %s\n", what);
    return 1;
}

static const char *symbol_name(const IMAGE_SYMBOL *symbol, const char *strings, char *buffer)
{
    if (symbol->N.Name.Short == 0)
        return strings + symbol->N.Name.Long;
    memcpy(buffer, symbol->N.ShortName, 8);
    buffer[8] = 0;
    return buffer;
}

int main(void)
{
    char path[MAX_PATH], buffer[9];
    unsigned char *image;
    long size;
    FILE *file;
    IMAGE_NT_HEADERS *nt;
    IMAGE_SECTION_HEADER *sections;
    IMAGE_DEBUG_DIRECTORY *directory;
    IMAGE_COFF_SYMBOLS_HEADER *coff = NULL;
    IMAGE_SYMBOL *symbols;
    IMAGE_LINENUMBER *lines;
    const char *strings;
    DWORD directory_rva, marker_rva, i;
    int have_symbol = 0, have_line = 0, have_file = 0, result = marker(4);

    GetModuleFileNameA(NULL, path, sizeof(path));
    file = fopen(path, "rb");
    if (!file)
        return fail("cannot open the image file");
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, SEEK_SET);
    image = malloc(size);
    if (fread(image, 1, size, file) != (size_t)size)
        return fail("cannot read the image file");
    fclose(file);

    nt = (IMAGE_NT_HEADERS *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
    sections = IMAGE_FIRST_SECTION(nt);
    directory_rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG].VirtualAddress;
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        DWORD offset = directory_rva - sections[i].VirtualAddress, count, n;
        if (directory_rva < sections[i].VirtualAddress || offset >= sections[i].SizeOfRawData)
            continue;
        directory = (IMAGE_DEBUG_DIRECTORY *)(image + sections[i].PointerToRawData + offset);
        count = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG].Size / sizeof(*directory);
        for (n = 0; n < count; ++n)
            if (directory[n].Type == IMAGE_DEBUG_TYPE_COFF)
                coff = (IMAGE_COFF_SYMBOLS_HEADER *)(image + directory[n].PointerToRawData);
    }
    if (!coff)
        return fail("no COFF entry in the debug directory");
    if (coff->NumberOfSymbols != nt->FileHeader.NumberOfSymbols)
        return fail("symbol counts of the two headers are different");

    symbols = (IMAGE_SYMBOL *)((char *)coff + coff->LvaToFirstSymbol);
    lines = (IMAGE_LINENUMBER *)((char *)coff + coff->LvaToFirstLinenumber);
    strings = (const char *)(symbols + coff->NumberOfSymbols);
#ifdef _M_PPC
    marker_rva = *(DWORD *)(void *)marker - (DWORD)GetModuleHandleA(NULL);
#else
    marker_rva = (DWORD)marker - (DWORD)GetModuleHandleA(NULL);
#endif

    for (i = 0; i < coff->NumberOfSymbols; i += 1 + symbols[i].NumberOfAuxSymbols) {
        const IMAGE_SYMBOL *symbol = &symbols[i];
        if (symbol->StorageClass == IMAGE_SYM_CLASS_FILE) {
            char name[256];
            size_t length = symbol->NumberOfAuxSymbols * sizeof(IMAGE_SYMBOL);
            if (length >= sizeof(name))
                return fail("source file name is too long");
            memcpy(name, symbol + 1, length);
            name[length] = 0;
            if (strstr(name, "debuginfo.c"))
                have_file = 1;
        } else if (symbol->StorageClass == IMAGE_SYM_CLASS_EXTERNAL &&
                   strcmp(symbol_name(symbol, strings, buffer), MARKER_SYMBOL) == 0) {
            if (symbol->Value != marker_rva)
                return fail("address of the function symbol is wrong");
            have_symbol = 1;
        }
    }
    for (i = 0; i < coff->NumberOfLinenumbers; ++i)
        if (lines[i].Linenumber == marker_line &&
            lines[i].Type.VirtualAddress >= marker_rva &&
            lines[i].Type.VirtualAddress < marker_rva + 64)
            have_line = 1;

    if (!have_file)
        return fail("no .file symbol for debuginfo.c");
    if (!have_symbol)
        return fail("no symbol for the function");
    if (!have_line)
        return fail("no line number for the function");
    printf("debuginfo: %lu symbols, %lu line numbers: PASS\n",
           (unsigned long)coff->NumberOfSymbols, (unsigned long)coff->NumberOfLinenumbers);
    return result == 14 ? 42 : 1;
}
