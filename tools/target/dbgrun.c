/* Runs a program under the debug interface of the system and reports an
   exception that the program does not handle: code, address, the module
   of the address, and the words of the stack that are addresses in a
   module (candidates for return addresses). For the test system, where no
   debugger with symbols is available: look the offsets up in the map
   file of the module (-Wl,/map:<file>).
   Usage: dbgrun <command line>
   The exit code is that of the program.
   With the environment variable DBGRUN_SNAPSHOT=<seconds> it also prints,
   once, the position and stack of each thread of a program that still
   runs after that time (to find where a program waits).
   On x86, DBGRUN_WATCH=<hex address> stops at each write to the 4 bytes
   at that address (a debug register of the main thread) and prints the
   new value, the position and the stack (to find what overwrites data).
   DBGRUN_FIRST=<hex code> also reports each first-chance exception with
   that code (to find an exception that a handler catches and replaces).
   DBGRUN_DLLS=1 also prints each DLL when it is loaded and the exit code of
   the program (to find the DLL whose initialization fails, 0xc0000142). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

/* The compatibility layer has CreateThread as a macro, which also renames
   the member of DEBUG_EVENT; this program starts no thread. */
#undef CreateThread

#define MAX_MODULES 64

static struct {
    DWORD base, size;
    char name[64];
} modules[MAX_MODULES];
static int module_count;

static void add_module(HANDLE process, DWORD base)
{
    IMAGE_DOS_HEADER dos;
    IMAGE_NT_HEADERS nt;
    IMAGE_EXPORT_DIRECTORY exports;
    DWORD got, rva;

    if (module_count == MAX_MODULES)
        return;
    modules[module_count].base = base;
    modules[module_count].size = 0;
    strcpy(modules[module_count].name, "?");
    if (ReadProcessMemory(process, (LPCVOID)base, &dos, sizeof(dos), &got) &&
        ReadProcessMemory(process, (LPCVOID)(base + dos.e_lfanew), &nt, sizeof(nt), &got)) {
        modules[module_count].size = nt.OptionalHeader.SizeOfImage;
        rva = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
        if (rva != 0 && ReadProcessMemory(process, (LPCVOID)(base + rva), &exports, sizeof(exports), &got) &&
            exports.Name != 0) {
            ReadProcessMemory(process, (LPCVOID)(base + exports.Name), modules[module_count].name,
                              sizeof(modules[module_count].name) - 1, &got);
            modules[module_count].name[sizeof(modules[module_count].name) - 1] = 0;
        } else if (module_count == 0) {
            strcpy(modules[module_count].name, "(program)");
        }
    }
    ++module_count;
}

static int print_address(const char *label, DWORD address)
{
    int i;
    for (i = 0; i < module_count; ++i) {
        if (address >= modules[i].base && address - modules[i].base < modules[i].size) {
            printf("%s %08lx  %s+0x%lx\n", label, address, modules[i].name, address - modules[i].base);
            return 1;
        }
    }
    return 0;
}

static void print_stack(HANDLE process, HANDLE thread, int with_pc)
{
    CONTEXT context;
    DWORD stack[512], got = 0, sp = 0, pc = 0, i;

    memset(&context, 0, sizeof(context));
    context.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
    if (!GetThreadContext(thread, &context))
        return;
#if defined(_M_IX86)
    sp = context.Esp;
    pc = context.Eip;
#elif defined(_M_MRX000) || defined(__mips__) || defined(_M_ALPHA)
    sp = (DWORD)context.IntSp;
    pc = (DWORD)context.Fir;
#endif
    if (with_pc && !print_address("  at  ", pc))
        printf("  at   %08lx  (no module)\n", pc);
#if defined(_M_MRX000) || defined(__mips__) || defined(_M_ALPHA)
    print_address("  ra  ", (DWORD)context.IntRa);
#endif
    if (sp == 0 || !ReadProcessMemory(process, (LPCVOID)sp, stack, sizeof(stack), &got))
        return;
    for (i = 0; i < got / sizeof(DWORD); ++i)
        print_address("  stack", stack[i]);
}

static void report(HANDLE process, HANDLE thread, const EXCEPTION_RECORD *record)
{
    printf("\n##EXCEPTION %08lx at %08lx", record->ExceptionCode, (DWORD)record->ExceptionAddress);
    if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record->NumberParameters >= 2)
        printf(" (%s %08lx)", record->ExceptionInformation[0] ? "write" : "read", record->ExceptionInformation[1]);
    printf("\n");
    if (!print_address("  at  ", (DWORD)record->ExceptionAddress))
        printf("  at   %08lx  (no module)\n", (DWORD)record->ExceptionAddress);
    print_stack(process, thread, 0);
}

static void snapshot(HANDLE process, HANDLE *threads, const DWORD *thread_ids, int thread_count)
{
    int i;
    for (i = 0; i < thread_count; ++i) {
        if (SuspendThread(threads[i]) == (DWORD)-1)
            continue;
        printf("\n##THREAD %lu\n", thread_ids[i]);
        print_stack(process, threads[i], 1);
        ResumeThread(threads[i]);
    }
    fflush(stdout);
}

/* On MIPS the program counter stays at the break instruction: the debugger
   moves it. On x86 it is behind the instruction already. */
static void skip_breakpoint(HANDLE thread)
{
#if defined(_M_MRX000) || defined(__mips__) || defined(_M_ALPHA)
    CONTEXT context;
    memset(&context, 0, sizeof(context));
    context.ContextFlags = CONTEXT_CONTROL;
    if (GetThreadContext(thread, &context)) {
        context.Fir += 4;
        SetThreadContext(thread, &context);
    }
#else
    (void)thread;
#endif
}

#if defined(_M_IX86)
static DWORD watch_address;

static void set_watch(HANDLE thread)
{
    CONTEXT context;
    memset(&context, 0, sizeof(context));
    context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    context.Dr0 = watch_address;
    context.Dr7 = 0x000D0001; /* L0, write, 4 bytes */
    if (!SetThreadContext(thread, &context))
        printf("##WATCH not set: error %lu\n", GetLastError());
}

static void report_watch(HANDLE process, HANDLE thread)
{
    DWORD value = 0, got;
    ReadProcessMemory(process, (LPCVOID)watch_address, &value, sizeof(value), &got);
    printf("\n##WATCH %08lx = %08lx\n", watch_address, value);
    print_stack(process, thread, 1);
    fflush(stdout);
}
#endif

int main(void)
{
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    DEBUG_EVENT event;
    HANDLE threads[256];
    DWORD thread_ids[256], code = 1, main_process;
    int thread_count = 0, i, reported = 0, seen_loader_breakpoint = 0;
    char *command = GetCommandLineA();
    const char *snapshot_after = getenv("DBGRUN_SNAPSHOT");
    const char *first = getenv("DBGRUN_FIRST");
    const char *dlls = getenv("DBGRUN_DLLS");
    DWORD first_code = first ? strtoul(first, NULL, 16) : 0;
    DWORD snapshot_time = snapshot_after ? GetTickCount() + 1000 * strtoul(snapshot_after, NULL, 10) : 0;
#if defined(_M_IX86)
    const char *watch = getenv("DBGRUN_WATCH");
    watch_address = watch ? strtoul(watch, NULL, 16) : 0;
#endif

    if (*command == '"') {
        command = strchr(command + 1, '"');
        command = command ? command + 1 : "";
    } else {
        while (*command && *command != ' ')
            ++command;
    }
    while (*command == ' ')
        ++command;
    if (!*command) {
        printf("usage: dbgrun <command line>\n");
        return 2;
    }
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, DEBUG_ONLY_THIS_PROCESS, NULL, NULL, &startup, &process)) {
        printf("cannot start: error %lu\n", GetLastError());
        return 2;
    }
    main_process = process.dwProcessId;

    for (;;) {
        DWORD status = DBG_CONTINUE;
        if (!WaitForDebugEvent(&event, snapshot_after ? 1000 : INFINITE)) {
            if (!snapshot_after)
                break;
            if ((LONG)(GetTickCount() - snapshot_time) >= 0) {
                snapshot(process.hProcess, threads, thread_ids, thread_count);
                snapshot_after = NULL;
            }
            continue;
        }
        switch (event.dwDebugEventCode) {
        case CREATE_PROCESS_DEBUG_EVENT:
            add_module(process.hProcess, (DWORD)event.u.CreateProcessInfo.lpBaseOfImage);
            threads[0] = event.u.CreateProcessInfo.hThread;
            thread_ids[0] = event.dwThreadId;
            thread_count = 1;
            break;
        case CREATE_THREAD_DEBUG_EVENT:
            if (thread_count < 256) {
                threads[thread_count] = event.u.CreateThread.hThread;
                thread_ids[thread_count++] = event.dwThreadId;
            }
            break;
        case LOAD_DLL_DEBUG_EVENT:
            add_module(process.hProcess, (DWORD)event.u.LoadDll.lpBaseOfDll);
            if (dlls) {
                printf("##DLL %08lx %s\n", (DWORD)event.u.LoadDll.lpBaseOfDll, modules[module_count - 1].name);
                fflush(stdout);
            }
            break;
        case EXCEPTION_DEBUG_EVENT:
            if (event.u.Exception.ExceptionRecord.ExceptionCode == EXCEPTION_BREAKPOINT &&
                event.u.Exception.dwFirstChance && !seen_loader_breakpoint) {
                /* The breakpoint of the loader at the start of the process. */
                seen_loader_breakpoint = 1;
                skip_breakpoint(threads[0]);
#if defined(_M_IX86)
                if (watch_address)
                    set_watch(threads[0]);
#endif
                break;
            }
#if defined(_M_IX86)
            if (watch_address && event.u.Exception.ExceptionRecord.ExceptionCode == EXCEPTION_SINGLE_STEP) {
                for (i = 0; i < thread_count; ++i)
                    if (thread_ids[i] == event.dwThreadId)
                        report_watch(process.hProcess, threads[i]);
                break;
            }
#endif
            status = DBG_EXCEPTION_NOT_HANDLED;
            if (first && event.u.Exception.dwFirstChance &&
                event.u.Exception.ExceptionRecord.ExceptionCode == first_code) {
                for (i = 0; i < thread_count; ++i)
                    if (thread_ids[i] == event.dwThreadId) {
                        printf("##FIRST CHANCE, thread %lu\n", event.dwThreadId);
                        report(process.hProcess, threads[i], &event.u.Exception.ExceptionRecord);
                        fflush(stdout);
                    }
            }
            if (!event.u.Exception.dwFirstChance && !reported) {
                HANDLE thread = NULL;
                for (i = 0; i < thread_count; ++i)
                    if (thread_ids[i] == event.dwThreadId)
                        thread = threads[i];
                report(process.hProcess, thread, &event.u.Exception.ExceptionRecord);
                fflush(stdout);
                reported = 1;
                TerminateProcess(process.hProcess, event.u.Exception.ExceptionRecord.ExceptionCode);
            }
            break;
        case EXIT_PROCESS_DEBUG_EVENT:
            if (event.dwProcessId == main_process) {
                code = event.u.ExitProcess.dwExitCode;
                if (dlls)
                    printf("##EXIT %08lx\n", code);
                ContinueDebugEvent(event.dwProcessId, event.dwThreadId, DBG_CONTINUE);
                return (int)code;
            }
            break;
        }
        ContinueDebugEvent(event.dwProcessId, event.dwThreadId, status);
    }
    return (int)code;
}
