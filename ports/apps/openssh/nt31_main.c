/*
 * Entry point of the OpenSSH programs on Windows NT 3.x. The programs
 * have wmain (contrib/win32/win32compat/wmain_*.c), which sets up the POSIX
 * layer and then calls the main function of OpenSSH. The C runtime of 1993
 * has no start-up code for wmain: this main makes the wide arguments and
 * calls it. CMakeLists.txt gives the main function of OpenSSH another name
 * (-Dmain=nt31_openssh_main).
 *
 */

#include <windows.h>

#include <stdlib.h>

#undef main

int wmain(int argc, wchar_t **wargv);

/*
 * An exception that no handler takes ends the program without a message
 * on this system. Say what it was; the addresses identify the functions in
 * a linker map. A program that sshd starts has no place for the message:
 * it also goes to %ProgramData%\ssh\logs\crash.log.
 */
/*
 * Adds the words of the stack that are addresses in the code of the
 * program: the return addresses of the functions that were active.
 */
static void
add_stack(char *text, CONTEXT *context)
{
#if defined(_M_MRX000) || defined(__mips__)
	DWORD *stack = (DWORD *)(DWORD)context->IntSp, first = (DWORD)context->IntRa;
#elif defined(_M_PPC) || defined(__powerpc__)
	DWORD *stack = (DWORD *)context->Gpr1, first = context->Lr;
#elif defined(_M_ALPHA) || defined(__alpha__)
	DWORD *stack = (DWORD *)(DWORD)context->IntSp, first = (DWORD)context->IntRa;
#else
	DWORD *stack = (DWORD *)context->Esp, first = 0;
#endif
	BYTE *image = (BYTE *)GetModuleHandleA(NULL);
	IMAGE_NT_HEADERS *headers = (IMAGE_NT_HEADERS *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
	DWORD start = (DWORD)image + headers->OptionalHeader.BaseOfCode;
	DWORD end = start + headers->OptionalHeader.SizeOfCode;
	int found = 0, index;

	wsprintfA(text + lstrlenA(text), "stack: %08lx", first);
	for (index = 0; index < 1024 && found < 12; index++) {
		if (IsBadReadPtr(stack + index, sizeof(DWORD)))
			break;
		if (stack[index] >= start && stack[index] < end) {
			wsprintfA(text + lstrlenA(text), " %08lx", stack[index]);
			found++;
		}
	}
	lstrcatA(text, "\r\n");
}

static LONG WINAPI
report_exception(EXCEPTION_POINTERS *exception)
{
	char text[512 + MAX_PATH], program[MAX_PATH] = "", log[MAX_PATH + 32];
	const char *directory = getenv("ProgramData");
	DWORD written;
	HANDLE file;

	GetModuleFileNameA(NULL, program, sizeof(program));
	wsprintfA(text, "\r\nexception %08lx at address %08lx in %s\r\n",
	    exception->ExceptionRecord->ExceptionCode,
	    (DWORD)exception->ExceptionRecord->ExceptionAddress, program);
	add_stack(text, exception->ContextRecord);
	WriteFile(GetStdHandle(STD_ERROR_HANDLE), text, lstrlenA(text), &written, NULL);
	if (directory != NULL && lstrlenA(directory) < MAX_PATH) {
		wsprintfA(log, "%s\\ssh\\logs\\crash.log", directory);
		file = CreateFileA(log, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
		    OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (file != INVALID_HANDLE_VALUE) {
			SetFilePointer(file, 0, NULL, FILE_END);
			WriteFile(file, text + 2, lstrlenA(text) - 2, &written, NULL);
			CloseHandle(file);
		}
	}
	return EXCEPTION_EXECUTE_HANDLER;
}

int
main(int argc, char **argv)
{
	wchar_t **wargv = calloc(argc + 1, sizeof(wchar_t *));
	int i;

	SetUnhandledExceptionFilter(report_exception);
	/*
	 * OpenSSH has its configuration for all users in %ProgramData%\ssh.
	 * Windows NT 3.x has no such directory: the Windows directory is
	 * used, as for the other configuration files of the system.
	 */
	if (getenv("ProgramData") == NULL) {
		char setting[MAX_PATH + 16] = "ProgramData=";

		if (GetWindowsDirectoryA(setting + 12, MAX_PATH) != 0)
			_putenv(setting);
	}

	if (wargv == NULL)
		return 255;
	for (i = 0; i < argc; i++) {
		int size = MultiByteToWideChar(CP_ACP, 0, argv[i], -1, NULL, 0);

		wargv[i] = calloc(size + 1, sizeof(wchar_t));
		if (wargv[i] == NULL)
			return 255;
		MultiByteToWideChar(CP_ACP, 0, argv[i], -1, wargv[i], size);
	}
	return wmain(argc, wargv);
}
