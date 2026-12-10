/* signal() on the C runtime of 1993, which copies its table of exception
   actions for each thread and then sets the SIGFPE entries in a loop
   without an end check (see docs/internals.md, "signal"). Here the copy
   gets one entry more: the words after the table end the loop. */

#include "nt31_runtime.h"

#include <windows.h>

#include <signal.h>

typedef void(__cdecl *nt31_signal_handler)(int);

#if defined(_M_IX86)
#define NT31_CRT_NAME(name) __asm__("_" name)
#else
#define NT31_CRT_NAME(name) __asm__(name)
#endif
nt31_signal_handler __cdecl nt31_crt_signal(int sig, nt31_signal_handler handler) NT31_CRT_NAME("signal");
#ifndef _DLL
extern unsigned long _XcptActTab[];
#endif

#define TABLE_ENTRIES 10
#define TABLE_SIZE (TABLE_ENTRIES * 3 * sizeof(unsigned long))

/* Exception code and signal of each entry. */
static const unsigned long table_signals[TABLE_ENTRIES][2] = {
    {STATUS_ACCESS_VIOLATION, SIGSEGV},       {STATUS_ILLEGAL_INSTRUCTION, SIGILL},
    {STATUS_PRIVILEGED_INSTRUCTION, SIGILL},  {STATUS_FLOAT_DENORMAL_OPERAND, SIGFPE},
    {STATUS_FLOAT_DIVIDE_BY_ZERO, SIGFPE},    {STATUS_FLOAT_INEXACT_RESULT, SIGFPE},
    {STATUS_FLOAT_INVALID_OPERATION, SIGFPE}, {STATUS_FLOAT_OVERFLOW, SIGFPE},
    {STATUS_FLOAT_STACK_CHECK, SIGFPE},       {STATUS_FLOAT_UNDERFLOW, SIGFPE},
};

/* The size variable of the table at words (_XcptActTabSize), which is next
   to the count (_XcptActTabCount) after the table; NULL if words is not
   the table. */
static unsigned long *table_size(const unsigned long *words)
{
    unsigned long *size = NULL;
    int count = 0, i;

    for (i = 0; i < TABLE_ENTRIES; i++)
        if (words[3 * i] != table_signals[i][0] || words[3 * i + 1] != table_signals[i][1])
            return NULL;
    for (i = 3 * TABLE_ENTRIES; i < 3 * TABLE_ENTRIES + 3; i++) {
        if (words[i] == TABLE_SIZE && size == NULL)
            size = (unsigned long *)&words[i];
        else if (words[i] == TABLE_ENTRIES)
            count = 1;
    }
    /* The signal field of the entry after the table. */
    i = 3 * TABLE_ENTRIES + 1;
    if (words[i] == SIGSEGV || words[i] == SIGILL || words[i] == SIGFPE)
        return NULL;
    return count ? size : NULL;
}

#ifdef _DLL
/* The table in the writable sections of crtdll.dll. */
static unsigned long *find_table_size(void)
{
    unsigned char *base = (unsigned char *)GetModuleHandleA("crtdll.dll");
    IMAGE_NT_HEADERS *nt;
    IMAGE_SECTION_HEADER *section;
    int i;

    if (base == NULL)
        return NULL;
    nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    section = IMAGE_FIRST_SECTION(nt);
    for (i = 0; i < nt->FileHeader.NumberOfSections; i++, section++) {
        unsigned long *words = (unsigned long *)(base + section->VirtualAddress);
        DWORD length = section->Misc.VirtualSize ? section->Misc.VirtualSize : section->SizeOfRawData;
        DWORD j;

        if (!(section->Characteristics & IMAGE_SCN_MEM_WRITE))
            continue;
        for (j = 0; j + TABLE_SIZE + 3 * sizeof(unsigned long) <= length; j += sizeof(unsigned long)) {
            unsigned long *size = table_size(&words[j / sizeof(unsigned long)]);
            if (size != NULL)
                return size;
        }
    }
    return NULL;
}
#else
static unsigned long *find_table_size(void) { return table_size(_XcptActTab); }
#endif

nt31_signal_handler __cdecl signal(int sig, nt31_signal_handler handler)
{
    static int lengthened;

    if (!lengthened) {
        unsigned long *size = find_table_size();

        if (size != NULL)
            *size = TABLE_SIZE + 3 * sizeof(unsigned long);
        lengthened = 1;
    }
    return nt31_crt_signal(sig, handler);
}
