/* Dialogs from extended templates (DIALOGEX) on Windows NT 3.1, which
   creates dialogs only from DIALOG templates; Windows NT 3.51 creates both.
   Before Windows NT 3.51 an extended template becomes a DIALOG template:
   the help identifiers, the weight, italic flag and character set of the
   font and the upper 16 bits of the control identifiers are lost. */
#include <windows.h>
#include <string.h>

#undef CreateDialogParamW
#undef CreateDialogParamA
#undef CreateDialogIndirectParamW
#undef CreateDialogIndirectParamA
#undef DialogBoxParamW
#undef DialogBoxParamA
#undef DialogBoxIndirectParamW
#undef DialogBoxIndirectParamA

struct writer {
    BYTE *base;
    SIZE_T size;
};

static void put(struct writer *writer, const void *data, SIZE_T size)
{
    if (writer->base != NULL)
        memcpy(writer->base + writer->size, data, size);
    writer->size += size;
}

static void put_word(struct writer *writer, WORD value) { put(writer, &value, sizeof value); }

static void put_dword(struct writer *writer, DWORD value) { put(writer, &value, sizeof value); }

static void put_alignment(struct writer *writer)
{
    while (writer->size % sizeof(DWORD) != 0)
        put_word(writer, 0);
}

/* A name or an ordinal (0xFFFF and a number). */
static const WORD *put_name(struct writer *writer, const WORD *name)
{
    const WORD *end = name;

    if (*end == 0xFFFF)
        end += 2;
    else
        while (*end++ != 0)
            ;
    put(writer, name, (SIZE_T)((const BYTE *)end - (const BYTE *)name));
    return end;
}

static const WORD *aligned(const WORD *address)
{
    return (const WORD *)(((ULONG_PTR)address + sizeof(DWORD) - 1) & ~(ULONG_PTR)(sizeof(DWORD) - 1));
}

/* Writes the DIALOG template of an extended template (only counts the
   size if writer->base is NULL). */
static void put_plain_template(struct writer *writer, const WORD *extended)
{
    const DWORD *header = (const DWORD *)extended;
    DWORD style = header[3];
    WORD count = extended[8];
    const WORD *next;

    put_dword(writer, style);
    put_dword(writer, header[2]);
    put(writer, extended + 8, 5 * sizeof(WORD));
    next = put_name(writer, extended + 13);
    next = put_name(writer, next);
    next = put_name(writer, next);
    if (style & DS_SETFONT) {
        put_word(writer, next[0]);
        next = put_name(writer, next + 3);
    }
    while (count-- > 0) {
        const DWORD *item = (const DWORD *)aligned(next);

        put_alignment(writer);
        put_dword(writer, item[2]);
        put_dword(writer, item[1]);
        put(writer, item + 3, 4 * sizeof(WORD));
        put_word(writer, (WORD)item[5]);
        next = put_name(writer, (const WORD *)(item + 6));
        next = put_name(writer, next);
        put(writer, next, sizeof(WORD) + *next);
        next = (const WORD *)((const BYTE *)next + sizeof(WORD) + *next);
    }
}

static BOOL is_extended(const void *dialog_template)
{
    const WORD *words = (const WORD *)dialog_template;

    return words != NULL && words[0] == 1 && words[1] == 0xFFFF;
}

static BOOL reads_extended_templates(void)
{
    DWORD version = GetVersion();

    return LOBYTE(LOWORD(version)) > 3 || HIBYTE(LOWORD(version)) >= 51;
}

/* The DIALOG template of an extended template, in memory of the process
   heap; NULL if the memory is not available. */
DLGTEMPLATE *WINAPI nt31_plain_dialog_template(const void *extended)
{
    struct writer writer = {NULL, 0};

    put_plain_template(&writer, (const WORD *)extended);
    writer.base = (BYTE *)HeapAlloc(GetProcessHeap(), 0, writer.size);
    if (writer.base == NULL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    writer.size = 0;
    put_plain_template(&writer, (const WORD *)extended);
    return (DLGTEMPLATE *)writer.base;
}

/* The template that the system can read: the template itself, or a copy
   in *copy that the caller frees. NULL if the copy is not available. */
static const DLGTEMPLATE *readable_template(const void *dialog_template, DLGTEMPLATE **copy)
{
    *copy = NULL;
    if (!is_extended(dialog_template) || reads_extended_templates())
        return (const DLGTEMPLATE *)dialog_template;
    *copy = nt31_plain_dialog_template(dialog_template);
    return *copy;
}

static void free_copy(DLGTEMPLATE *copy)
{
    if (copy != NULL)
        HeapFree(GetProcessHeap(), 0, copy);
}

/* The extended template of a resource, or NULL: then the system finds the
   resource, and reports the errors. */
static const void *extended_resource(HINSTANCE instance, const void *name, BOOL wide)
{
    HRSRC resource;
    HGLOBAL data;
    const void *dialog_template;

    if (reads_extended_templates())
        return NULL;
    resource = wide ? FindResourceW(instance, (LPCWSTR)name, MAKEINTRESOURCEW(5))
                    : FindResourceA(instance, (LPCSTR)name, MAKEINTRESOURCEA(5));
    data = resource != NULL ? LoadResource(instance, resource) : NULL;
    dialog_template = data != NULL ? LockResource(data) : NULL;
    return is_extended(dialog_template) ? dialog_template : NULL;
}

HWND WINAPI nt31_CreateDialogIndirectParamW(HINSTANCE instance, LPCDLGTEMPLATEW dialog_template, HWND parent,
                                            DLGPROC procedure, LPARAM parameter)
{
    DLGTEMPLATE *copy;
    const DLGTEMPLATE *readable = readable_template(dialog_template, &copy);
    HWND dialog = readable != NULL ? CreateDialogIndirectParamW(instance, readable, parent, procedure, parameter)
                                   : NULL;

    free_copy(copy);
    return dialog;
}

HWND WINAPI nt31_CreateDialogIndirectParamA(HINSTANCE instance, LPCDLGTEMPLATEA dialog_template, HWND parent,
                                            DLGPROC procedure, LPARAM parameter)
{
    DLGTEMPLATE *copy;
    const DLGTEMPLATE *readable = readable_template(dialog_template, &copy);
    HWND dialog = readable != NULL ? CreateDialogIndirectParamA(instance, readable, parent, procedure, parameter)
                                   : NULL;

    free_copy(copy);
    return dialog;
}

int WINAPI nt31_DialogBoxIndirectParamW(HINSTANCE instance, LPCDLGTEMPLATEW dialog_template, HWND parent,
                                       DLGPROC procedure, LPARAM parameter)
{
    DLGTEMPLATE *copy;
    const DLGTEMPLATE *readable = readable_template(dialog_template, &copy);
    int result = readable != NULL ? DialogBoxIndirectParamW(instance, readable, parent, procedure, parameter) : -1;

    free_copy(copy);
    return result;
}

int WINAPI nt31_DialogBoxIndirectParamA(HINSTANCE instance, LPCDLGTEMPLATEA dialog_template, HWND parent,
                                       DLGPROC procedure, LPARAM parameter)
{
    DLGTEMPLATE *copy;
    const DLGTEMPLATE *readable = readable_template(dialog_template, &copy);
    int result = readable != NULL ? DialogBoxIndirectParamA(instance, readable, parent, procedure, parameter) : -1;

    free_copy(copy);
    return result;
}

HWND WINAPI nt31_CreateDialogParamW(HINSTANCE instance, LPCWSTR name, HWND parent, DLGPROC procedure,
                                    LPARAM parameter)
{
    const void *extended = extended_resource(instance, name, TRUE);

    if (extended == NULL)
        return CreateDialogParamW(instance, name, parent, procedure, parameter);
    return nt31_CreateDialogIndirectParamW(instance, (LPCDLGTEMPLATEW)extended, parent, procedure, parameter);
}

HWND WINAPI nt31_CreateDialogParamA(HINSTANCE instance, LPCSTR name, HWND parent, DLGPROC procedure,
                                    LPARAM parameter)
{
    const void *extended = extended_resource(instance, name, FALSE);

    if (extended == NULL)
        return CreateDialogParamA(instance, name, parent, procedure, parameter);
    return nt31_CreateDialogIndirectParamA(instance, (LPCDLGTEMPLATEA)extended, parent, procedure, parameter);
}

int WINAPI nt31_DialogBoxParamW(HINSTANCE instance, LPCWSTR name, HWND parent, DLGPROC procedure, LPARAM parameter)
{
    const void *extended = extended_resource(instance, name, TRUE);

    if (extended == NULL)
        return DialogBoxParamW(instance, name, parent, procedure, parameter);
    return nt31_DialogBoxIndirectParamW(instance, (LPCDLGTEMPLATEW)extended, parent, procedure, parameter);
}

int WINAPI nt31_DialogBoxParamA(HINSTANCE instance, LPCSTR name, HWND parent, DLGPROC procedure, LPARAM parameter)
{
    const void *extended = extended_resource(instance, name, FALSE);

    if (extended == NULL)
        return DialogBoxParamA(instance, name, parent, procedure, parameter);
    return nt31_DialogBoxIndirectParamA(instance, (LPCDLGTEMPLATEA)extended, parent, procedure, parameter);
}
