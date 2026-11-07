/* Resources in several languages on Windows NT 3.1, which finds a resource
   only when it has one language. Before the C++ initializers, each module
   keeps only the best language of each resource in its resource
   directory: that of the user interface, the thread, the user, the
   system, English (United States), or else the first one. */
#include "nt31_runtime.h"

#include <windows.h>

extern IMAGE_DOS_HEADER __ImageBase;

static BOOL CALLBACK first_language(HMODULE module, LPCWSTR type, LPCWSTR name, WORD language, LONG_PTR result)
{
    (void)module, (void)type, (void)name;
    *(WORD *)result = language;
    return FALSE;
}

static WORD wanted[5];

static void wanted_languages(void)
{
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");

    wanted[0] = 0;
    if (ntdll != NULL)
        EnumResourceLanguagesW(ntdll, (LPCWSTR)RT_VERSION, MAKEINTRESOURCEW(1), (ENUMRESLANGPROC)first_language,
                               (LONG_PTR)&wanted[0]);
    wanted[1] = LANGIDFROMLCID(GetThreadLocale());
    wanted[2] = GetUserDefaultLangID();
    wanted[3] = GetSystemDefaultLangID();
    wanted[4] = MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US);
}

static int rank(WORD language)
{
    int i;

    for (i = 0; i < 5; ++i)
        if (wanted[i] != 0 && language == wanted[i])
            return 20 - i;
    for (i = 0; i < 5; ++i)
        if (wanted[i] != 0 && PRIMARYLANGID(language) == PRIMARYLANGID(wanted[i]))
            return 10 - i;
    return 0;
}

/* Keeps the best entry of a language directory as its only entry. */
static void select_language(IMAGE_RESOURCE_DIRECTORY *directory)
{
    IMAGE_RESOURCE_DIRECTORY_ENTRY *entries = (IMAGE_RESOURCE_DIRECTORY_ENTRY *)(directory + 1), first;
    int count = directory->NumberOfNamedEntries + directory->NumberOfIdEntries, best = 0, i;

    if (directory->NumberOfNamedEntries != 0 || count < 2)
        return;
    for (i = 0; i < count; ++i) {
        if (entries[i].Name == 0)
            return;
        if (rank((WORD)entries[i].Name) > rank((WORD)entries[best].Name))
            best = i;
    }
    first = entries[0];
    entries[0] = entries[best];
    entries[best] = first;
    directory->NumberOfIdEntries = 1;
}

static IMAGE_RESOURCE_DIRECTORY *subdirectory(BYTE *root, IMAGE_RESOURCE_DIRECTORY_ENTRY *entry)
{
    if (!(entry->OffsetToData & IMAGE_RESOURCE_DATA_IS_DIRECTORY))
        return NULL;
    return (IMAGE_RESOURCE_DIRECTORY *)(root + (entry->OffsetToData & ~IMAGE_RESOURCE_DATA_IS_DIRECTORY));
}

static void __cdecl select_resource_languages(void)
{
    DWORD version = GetVersion(), protection;
    BYTE *base = (BYTE *)&__ImageBase, *root;
    IMAGE_NT_HEADERS *headers = (IMAGE_NT_HEADERS *)(base + __ImageBase.e_lfanew);
    IMAGE_DATA_DIRECTORY *resources = &headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_RESOURCE];
    IMAGE_RESOURCE_DIRECTORY *types;
    IMAGE_RESOURCE_DIRECTORY_ENTRY *type;
    int t, n;

    if (LOBYTE(LOWORD(version)) != 3 || HIBYTE(LOWORD(version)) >= 50 || resources->VirtualAddress == 0 ||
        resources->Size == 0)
        return;
    wanted_languages();
    root = base + resources->VirtualAddress;
    if (!VirtualProtect(root, resources->Size, PAGE_READWRITE, &protection))
        return;
    types = (IMAGE_RESOURCE_DIRECTORY *)root;
    type = (IMAGE_RESOURCE_DIRECTORY_ENTRY *)(types + 1);
    for (t = 0; t < types->NumberOfNamedEntries + types->NumberOfIdEntries; ++t) {
        IMAGE_RESOURCE_DIRECTORY *names = subdirectory(root, &type[t]);
        IMAGE_RESOURCE_DIRECTORY_ENTRY *name;

        if (names == NULL)
            continue;
        name = (IMAGE_RESOURCE_DIRECTORY_ENTRY *)(names + 1);
        for (n = 0; n < names->NumberOfNamedEntries + names->NumberOfIdEntries; ++n) {
            IMAGE_RESOURCE_DIRECTORY *languages = subdirectory(root, &name[n]);
            if (languages != NULL)
                select_language(languages);
        }
    }
    VirtualProtect(root, resources->Size, protection, &protection);
}

#pragma section(".CRT$XCU", read)
__declspec(allocate(".CRT$XCU")) void(__cdecl *__nt31_resource_languages)(void) = select_resource_languages;
