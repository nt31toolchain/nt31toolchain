/* The folder dialog of SHBrowseForFolder for a system without it
   (Windows NT 3.x): a dialog in the style of the file dialogs of the system,
   with the directories of the current directory and a list of the drives.
   The item ID list of a result has one item with the path; only
   SHGetPathFromIDList of this layer reads it. */
#include <windows.h>
#include <shlobj.h>
#include <wchar.h>

#define ID_TITLE 100
#define ID_PATH 101
#define ID_DIRECTORIES 102
#define ID_DRIVES 103

static const char id_list_signature[8] = "NT31DIR";

typedef struct {
    USHORT size;
    char signature[8];
    WCHAR path[MAX_PATH];
    USHORT end;
} path_id_list;

typedef struct {
    BFFCALLBACK callback;
    LPARAM data;
    LPCWSTR title;
    BOOL initialized;
    WCHAR directory[MAX_PATH];
} browse_state;

static LPITEMIDLIST make_id_list(path_id_list *list, LPCWSTR path) {
    size_t length = wcslen(path);
    memset(list, 0, sizeof(*list));
    list->size = (USHORT)(sizeof(list->size) + sizeof(list->signature) + (length + 1) * sizeof(WCHAR));
    memcpy(list->signature, id_list_signature, sizeof(list->signature));
    memcpy(list->path, path, (length + 1) * sizeof(WCHAR));
    return (LPITEMIDLIST)list;
}

static LPCWSTR id_list_path(LPCITEMIDLIST list) {
    const path_id_list *item = (const path_id_list *)list;
    if (item == NULL || item->size <= sizeof(item->size) + sizeof(item->signature) ||
        memcmp(item->signature, id_list_signature, sizeof(item->signature)) != 0)
        return NULL;
    return item->path;
}

BOOL WINAPI nt31_path_from_id_list_w(LPCITEMIDLIST list, LPWSTR path) {
    LPCWSTR found = id_list_path(list);
    if (found == NULL) {
        path[0] = 0;
        return FALSE;
    }
    wcscpy(path, found);
    return TRUE;
}

BOOL WINAPI nt31_path_from_id_list_a(LPCITEMIDLIST list, LPSTR path) {
    LPCWSTR found = id_list_path(list);
    path[0] = 0;
    return found != NULL && WideCharToMultiByte(CP_ACP, 0, found, -1, path, MAX_PATH, NULL, NULL) > 0;
}

static BOOL is_directory(LPCWSTR path) {
    DWORD attributes = GetFileAttributesW(path);
    return attributes != 0xFFFFFFFF && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static void remove_last_name(LPWSTR path) {
    LPWSTR separator = wcsrchr(path, L'\\');
    if (separator == NULL)
        return;
    if (separator == path + 2 && path[1] == L':')
        separator[1] = 0;
    else
        separator[0] = 0;
}

static void append_name(LPWSTR path, LPCWSTR name) {
    size_t length = wcslen(path);
    if (length + wcslen(name) + 2 >= MAX_PATH)
        return;
    if (length > 0 && path[length - 1] != L'\\')
        wcscat(path, L"\\");
    wcscat(path, name);
}

static void fill_directories(HWND dialog, LPCWSTR directory) {
    HWND list = GetDlgItem(dialog, ID_DIRECTORIES);
    WCHAR pattern[MAX_PATH];
    WIN32_FIND_DATAW found;
    HANDLE search;

    SendMessageW(list, WM_SETREDRAW, FALSE, 0);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    if (wcslen(directory) > 3)
        SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)L"..");
    wcscpy(pattern, directory);
    append_name(pattern, L"*");
    search = FindFirstFileW(pattern, &found);
    if (search != INVALID_HANDLE_VALUE) {
        do {
            if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && wcscmp(found.cFileName, L".") != 0 &&
                wcscmp(found.cFileName, L"..") != 0)
                SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)found.cFileName);
        } while (FindNextFileW(search, &found));
        FindClose(search);
    }
    SendMessageW(list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(list, NULL, TRUE);
}

static void fill_drives(HWND dialog) {
    HWND drives = GetDlgItem(dialog, ID_DRIVES);
    DWORD mask = GetLogicalDrives();
    WCHAR name[3] = L"A:";
    int i;

    for (i = 0; i < 26; i++) {
        if (mask & (1u << i)) {
            name[0] = (WCHAR)(L'A' + i);
            SendMessageW(drives, CB_ADDSTRING, 0, (LPARAM)name);
        }
    }
}

/* Selects the directory, or the nearest directory above it that there is. */
static void select_directory(HWND dialog, browse_state *state, LPCWSTR path) {
    WCHAR directory[MAX_PATH], drive[3];
    path_id_list list;
    LPWSTR name;

    if (path[0] == 0 || GetFullPathNameW(path, MAX_PATH, directory, &name) == 0)
        return;
    while (!is_directory(directory)) {
        size_t length = wcslen(directory);
        remove_last_name(directory);
        if (wcslen(directory) == length)
            return;
    }
    if (wcslen(directory) > 3 && directory[wcslen(directory) - 1] == L'\\')
        directory[wcslen(directory) - 1] = 0;
    wcscpy(state->directory, directory);
    SetDlgItemTextW(dialog, ID_PATH, directory);
    fill_directories(dialog, directory);
    drive[0] = directory[0] >= L'a' && directory[0] <= L'z' ? directory[0] - (L'a' - L'A') : directory[0];
    drive[1] = L':';
    drive[2] = 0;
    SendDlgItemMessageW(dialog, ID_DRIVES, CB_SELECTSTRING, (WPARAM)-1, (LPARAM)drive);
    if (state->callback != NULL && state->initialized)
        state->callback(dialog, BFFM_SELCHANGED, (LPARAM)make_id_list(&list, directory), state->data);
}

static void open_selected_directory(HWND dialog, browse_state *state) {
    WCHAR name[MAX_PATH], directory[MAX_PATH];
    LRESULT index = SendDlgItemMessageW(dialog, ID_DIRECTORIES, LB_GETCURSEL, 0, 0);

    if (index == LB_ERR || SendDlgItemMessageW(dialog, ID_DIRECTORIES, LB_GETTEXTLEN, index, 0) >= MAX_PATH)
        return;
    SendDlgItemMessageW(dialog, ID_DIRECTORIES, LB_GETTEXT, index, (LPARAM)name);
    wcscpy(directory, state->directory);
    if (wcscmp(name, L"..") == 0)
        remove_last_name(directory);
    else
        append_name(directory, name);
    select_directory(dialog, state, directory);
}

static INT_PTR CALLBACK browse_procedure(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
    browse_state *state = (browse_state *)GetWindowLongW(dialog, DWL_USER);
    WCHAR text[MAX_PATH], full[MAX_PATH];

    switch (message) {
    case WM_INITDIALOG:
        state = (browse_state *)lParam;
        SetWindowLongW(dialog, DWL_USER, (LONG)lParam);
        if (state->title != NULL)
            SetDlgItemTextW(dialog, ID_TITLE, state->title);
        SendDlgItemMessageW(dialog, ID_PATH, EM_LIMITTEXT, MAX_PATH - 1, 0);
        fill_drives(dialog);
        GetCurrentDirectoryW(MAX_PATH, text);
        select_directory(dialog, state, text);
        if (state->callback != NULL)
            state->callback(dialog, BFFM_INITIALIZED, 0, state->data);
        state->initialized = TRUE;
        select_directory(dialog, state, state->directory);
        return TRUE;
    case BFFM_SETSELECTIONW:
    case BFFM_SETSELECTIONA:
        if (!wParam) {
            LPCWSTR path = id_list_path((LPCITEMIDLIST)lParam);
            if (path != NULL)
                select_directory(dialog, state, path);
        } else if (message == BFFM_SETSELECTIONW) {
            select_directory(dialog, state, (LPCWSTR)lParam);
        } else if (MultiByteToWideChar(CP_ACP, 0, (LPCSTR)lParam, -1, text, MAX_PATH) > 0) {
            select_directory(dialog, state, text);
        }
        return TRUE;
    case BFFM_ENABLEOK:
        EnableWindow(GetDlgItem(dialog, IDOK), lParam != 0);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_DIRECTORIES:
            if (HIWORD(wParam) == LBN_DBLCLK)
                open_selected_directory(dialog, state);
            return TRUE;
        case ID_DRIVES:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                LRESULT index = SendDlgItemMessageW(dialog, ID_DRIVES, CB_GETCURSEL, 0, 0);
                if (index != CB_ERR) {
                    SendDlgItemMessageW(dialog, ID_DRIVES, CB_GETLBTEXT, index, (LPARAM)text);
                    wcscat(text, L"\\");
                    if (is_directory(text))
                        select_directory(dialog, state, text);
                    else
                        select_directory(dialog, state, state->directory);
                }
            }
            return TRUE;
        case IDOK:
            if (GetFocus() == GetDlgItem(dialog, ID_DIRECTORIES)) {
                open_selected_directory(dialog, state);
                return TRUE;
            }
            GetDlgItemTextW(dialog, ID_PATH, text, MAX_PATH);
            if (!is_directory(text)) {
                MessageBeep(MB_ICONEXCLAMATION);
                return TRUE;
            }
            if (GetFullPathNameW(text, MAX_PATH, full, NULL) != 0 && _wcsicmp(full, state->directory) != 0) {
                select_directory(dialog, state, full);
                return TRUE;
            }
            EndDialog(dialog, IDOK);
            return TRUE;
        case IDCANCEL:
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/* A dialog template in memory: the header, then the controls, each on a
   DWORD boundary. */
typedef struct {
    WORD *next;
    WORD *count;
} template_writer;

static void write_string(template_writer *writer, LPCWSTR text) {
    do
        *writer->next++ = *text;
    while (*text++ != 0);
}

static void write_control(template_writer *writer, DWORD style, short x, short y, short cx, short cy, WORD id,
                          WORD window_class, LPCWSTR text) {
    DLGITEMTEMPLATE *item;

    writer->next = (WORD *)(((ULONG_PTR)writer->next + 3) & ~(ULONG_PTR)3);
    item = (DLGITEMTEMPLATE *)writer->next;
    item->style = style | WS_CHILD | WS_VISIBLE;
    item->dwExtendedStyle = 0;
    item->x = x;
    item->y = y;
    item->cx = cx;
    item->cy = cy;
    item->id = id;
    writer->next = (WORD *)(item + 1);
    *writer->next++ = 0xFFFF;
    *writer->next++ = window_class;
    write_string(writer, text);
    *writer->next++ = 0;
    (*writer->count)++;
}

static LPITEMIDLIST browse(HWND owner, LPCWSTR title, BFFCALLBACK callback, LPARAM data, LPWSTR display_name) {
    static path_id_list fallback_list;
    DWORD buffer[512];
    DLGTEMPLATE *header = (DLGTEMPLATE *)buffer;
    template_writer writer;
    browse_state state;
    path_id_list *result;
    LPWSTR name;

    memset(buffer, 0, sizeof(buffer));
    header->style = DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    header->x = 20;
    header->y = 20;
    header->cx = 200;
    header->cy = 164;
    writer.count = &header->cdit;
    writer.next = (WORD *)(header + 1);
    *writer.next++ = 0;
    *writer.next++ = 0;
    write_string(&writer, L"Browse");
    write_control(&writer, SS_LEFT, 6, 6, 188, 18, ID_TITLE, 0x0082, L"");
    write_control(&writer, ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 6, 26, 188, 12, ID_PATH, 0x0081, L"");
    write_control(&writer, LBS_NOTIFY | LBS_SORT | LBS_HASSTRINGS | WS_VSCROLL | WS_BORDER | WS_TABSTOP, 6, 42, 130,
                  92, ID_DIRECTORIES, 0x0083, L"");
    write_control(&writer, SS_LEFT, 6, 138, 60, 9, 0xFFFF, 0x0082, L"Drives:");
    write_control(&writer, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 6, 146, 130, 80, ID_DRIVES, 0x0085, L"");
    write_control(&writer, BS_DEFPUSHBUTTON | WS_TABSTOP, 144, 42, 50, 14, IDOK, 0x0080, L"OK");
    write_control(&writer, BS_PUSHBUTTON | WS_TABSTOP, 144, 60, 50, 14, IDCANCEL, 0x0080, L"Cancel");

    memset(&state, 0, sizeof(state));
    state.callback = callback;
    state.data = data;
    state.title = title;
    if (DialogBoxIndirectParamW(GetModuleHandleW(NULL), header, owner, browse_procedure, (LPARAM)&state) != IDOK)
        return NULL;
    if (display_name != NULL) {
        name = wcsrchr(state.directory, L'\\');
        wcscpy(display_name, name != NULL && name[1] != 0 ? name + 1 : state.directory);
    }
    /* The caller frees the list with CoTaskMemFree, which does nothing on a
       system without OLE 2. */
    result = (path_id_list *)CoTaskMemAlloc(sizeof(path_id_list));
    if (result == NULL)
        result = &fallback_list;
    return make_id_list(result, state.directory);
}

LPITEMIDLIST WINAPI nt31_browse_for_folder_w(LPBROWSEINFOW info) {
    return browse(info->hwndOwner, info->lpszTitle, info->lpfn, info->lParam, info->pszDisplayName);
}

LPITEMIDLIST WINAPI nt31_browse_for_folder_a(LPBROWSEINFOA info) {
    WCHAR title[MAX_PATH], display_name[MAX_PATH];
    LPITEMIDLIST list;

    if (info->lpszTitle == NULL || MultiByteToWideChar(CP_ACP, 0, info->lpszTitle, -1, title, MAX_PATH) == 0)
        title[0] = 0;
    list = browse(info->hwndOwner, title, info->lpfn, info->lParam, display_name);
    if (list != NULL && info->pszDisplayName != NULL &&
        WideCharToMultiByte(CP_ACP, 0, display_name, -1, info->pszDisplayName, MAX_PATH, NULL, NULL) == 0)
        info->pszDisplayName[0] = 0;
    return list;
}
