/* NSIS plug-in: commands for the Program Manager over DDE.

   Windows NT 3.x has no Start menu and no shortcut files: a program gets
   its icon as an item of a group of the Program Manager. The Program
   Manager takes commands over DDE (service and topic PROGMAN), and so do
   the shells of later systems, which then make Start menu folders. Thus an
   installer can use this plug-in on every system.

   ProgMan::Execute "<commands>"
     Sends the command string, for example
       [CreateGroup("My Program")][AddItem("C:\dir\app.exe","My Program")]
     Result on the stack: "ok", or "error" and a text with the place.
   See ProgMan.nsh for macros. */
#include <windows.h>
#include <ddeml.h>
#include <nsis/pluginapi.h>

#define COMMAND_LENGTH 4096
#define DDE_TIMEOUT 15000

static HDDEDATA CALLBACK dde_callback(UINT type, UINT format, HCONV conversation, HSZ first, HSZ second,
                                      HDDEDATA data, DWORD first_data, DWORD second_data)
{
    /* A number in the SDK of Windows NT 3.1, a pointer in later ones. */
    return (HDDEDATA)0;
}

static const TCHAR *execute(const TCHAR *commands)
{
    DWORD instance = 0;
    HSZ name;
    HCONV conversation;
    HDDEDATA result;
    const TCHAR *error = NULL;

    if (DdeInitialize(&instance, (PFNCALLBACK)dde_callback, APPCMD_CLIENTONLY, 0) != DMLERR_NO_ERROR)
        return _T("error: DDE not available");
    name = DdeCreateStringHandle(instance, _T("PROGMAN"), sizeof(TCHAR) > 1 ? CP_WINUNICODE : CP_WINANSI);
    conversation = DdeConnect(instance, name, name, NULL);
    if (conversation == (HCONV)0) {
        error = _T("error: no connection to the Program Manager");
    } else {
        result = DdeClientTransaction((LPBYTE)commands, (lstrlen(commands) + 1) * sizeof(TCHAR), conversation,
                                      0, 0, XTYP_EXECUTE, DDE_TIMEOUT, NULL);
        if (result == (HDDEDATA)0)
            error = _T("error: the Program Manager did not accept the command");
        DdeDisconnect(conversation);
    }
    DdeFreeStringHandle(instance, name);
    DdeUninitialize(instance);
    return error;
}

void __declspec(dllexport) Execute(HWND parent, int string_size, TCHAR *variables, stack_t **stacktop,
                                   extra_parameters *extra)
{
    static TCHAR commands[COMMAND_LENGTH];
    const TCHAR *error;
    HWND foreground = GetForegroundWindow();

    EXDLL_INIT();
    if (popstringn(commands, COMMAND_LENGTH) != 0) {
        pushstring(_T("error: no command"));
        return;
    }
    error = execute(commands);
    /* CreateGroup and ShowGroup activate the Program Manager, which is
       usually maximized: the installer comes back to the front. */
    if (foreground == NULL || !IsWindow(foreground))
        foreground = parent;
    if (foreground != NULL)
        SetForegroundWindow(foreground);
    pushstring(error ? error : _T("ok"));
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    return TRUE;
}
