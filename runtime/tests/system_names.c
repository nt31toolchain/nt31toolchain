/* Functions of later Windows versions that the run-time library has for
   Windows NT 3.x: system information, locks, one-time initialization,
   fiber-local storage, files, UTF-8, security identifiers and access
   control lists. */
#include <windows.h>
#include <aclapi.h>
#include <nt31_utf8.h>
#include <sddl.h>
#include <direct.h>
#include <stdio.h>
#include <string.h>

#include "nt31_munit.h"

TEST(system_information)
{
    SYSTEM_INFO information;
    OSVERSIONINFOA version;

    memset(&information, 0xff, sizeof(information));
    GetSystemInfo(&information);
#if defined(_M_IX86)
    munit_assert_int(information.wProcessorArchitecture, ==, PROCESSOR_ARCHITECTURE_INTEL);
    munit_assert_int(information.wProcessorLevel, >=, 3);
#elif defined(_M_ALPHA)
    munit_assert_int(information.wProcessorArchitecture, ==, PROCESSOR_ARCHITECTURE_ALPHA);
    munit_assert_int(information.wProcessorLevel, >=, 21064);
#elif defined(_M_PPC)
    munit_assert_int(information.wProcessorArchitecture, ==, PROCESSOR_ARCHITECTURE_PPC);
    munit_assert_int(information.wProcessorLevel, >=, 1);
#else
    munit_assert_int(information.wProcessorArchitecture, ==, PROCESSOR_ARCHITECTURE_MIPS);
    munit_assert_int(information.wProcessorLevel, ==, 4);
#endif
    munit_assert_int(information.dwNumberOfProcessors, >=, 1);
    version.dwOSVersionInfoSize = sizeof(version);
    munit_assert_true(GetVersionExA(&version));
    munit_assert_int(version.dwMajorVersion, >=, 3);
    munit_assert_int(version.dwPlatformId, ==, VER_PLATFORM_WIN32_NT);
}

static SRWLOCK lock;
static CONDITION_VARIABLE condition;
static int ready, counter;

static DWORD WINAPI add_with_lock(LPVOID unused)
{
    int i;

    for (i = 0; i < 5000; ++i) {
        AcquireSRWLockExclusive(&lock);
        ++counter;
        ReleaseSRWLockExclusive(&lock);
    }
    AcquireSRWLockExclusive(&lock);
    ++ready;
    ReleaseSRWLockExclusive(&lock);
    WakeAllConditionVariable(&condition);
    return 0;
}

/* The exit code: whether this thread got the critical section. */
static DWORD WINAPI try_enter_section(LPVOID section)
{
    if (!TryEnterCriticalSection((LPCRITICAL_SECTION)section))
        return 0;
    LeaveCriticalSection((LPCRITICAL_SECTION)section);
    return 1;
}

TEST(locks_and_condition_variables)
{
    HANDLE threads[2], other;
    DWORD id, code;
    CRITICAL_SECTION section;

    InitializeSRWLock(&lock);
    InitializeConditionVariable(&condition);
    munit_assert_true(TryAcquireSRWLockExclusive(&lock));
    munit_assert_false(TryAcquireSRWLockExclusive(&lock));
    ReleaseSRWLockExclusive(&lock);
    threads[0] = CreateThread(NULL, 0, add_with_lock, NULL, 0, &id);
    threads[1] = CreateThread(NULL, 0, add_with_lock, NULL, 0, NULL);
    AcquireSRWLockExclusive(&lock);
    while (ready < 2)
        munit_assert_true(SleepConditionVariableSRW(&condition, &lock, 10000, 0));
    ReleaseSRWLockExclusive(&lock);
    WaitForMultipleObjects(2, threads, TRUE, INFINITE);
    munit_assert_int(counter, ==, 10000);
    /* A wait without a wake ends with a timeout. */
    AcquireSRWLockExclusive(&lock);
    munit_assert_false(SleepConditionVariableSRW(&condition, &lock, 20, 0));
    munit_assert_int(GetLastError(), ==, ERROR_TIMEOUT);
    ReleaseSRWLockExclusive(&lock);

    InitializeCriticalSection(&section);
    munit_assert_true(TryEnterCriticalSection(&section));
    LeaveCriticalSection(&section);
    /* Taken by EnterCriticalSection of the system and then again by
       TryEnterCriticalSection: another thread does not get it. */
    EnterCriticalSection(&section);
    munit_assert_true(TryEnterCriticalSection(&section));
    LeaveCriticalSection(&section);
    other = CreateThread(NULL, 0, try_enter_section, &section, 0, &id);
    WaitForSingleObject(other, INFINITE);
    GetExitCodeThread(other, &code);
    CloseHandle(other);
    munit_assert_ulong(code, ==, 0);
    LeaveCriticalSection(&section);
    DeleteCriticalSection(&section);
}

static SRWLOCK shared_lock = SRWLOCK_INIT;
static CRITICAL_SECTION waiting_section;
static CONDITION_VARIABLE shared_condition = CONDITION_VARIABLE_INIT;
static int shared_ready;

/* The exit code: whether this thread got the lock in the given mode. */
static DWORD WINAPI try_shared(LPVOID unused) { return TryAcquireSRWLockShared(&shared_lock) ? 1 : 0; }
static DWORD WINAPI try_exclusive(LPVOID unused) { return TryAcquireSRWLockExclusive(&shared_lock) ? 1 : 0; }

static DWORD thread_result(LPTHREAD_START_ROUTINE start)
{
    HANDLE thread = CreateThread(NULL, 0, start, NULL, 0, NULL);
    DWORD code = 2;

    WaitForSingleObject(thread, INFINITE);
    GetExitCodeThread(thread, &code);
    CloseHandle(thread);
    return code;
}

static DWORD WINAPI signal_shared(LPVOID unused)
{
    EnterCriticalSection(&waiting_section);
    ++shared_ready;
    LeaveCriticalSection(&waiting_section);
    WakeConditionVariable(&shared_condition);
    AcquireSRWLockExclusive(&shared_lock);
    ++shared_ready;
    ReleaseSRWLockExclusive(&shared_lock);
    WakeConditionVariable(&shared_condition);
    return 0;
}

TEST(shared_locks_and_critical_section_waits)
{
    HANDLE thread;

    /* Readers share the lock; a writer waits for all of them. */
    AcquireSRWLockShared(&shared_lock);
    munit_assert_ulong(thread_result(try_shared), ==, 1);
    munit_assert_ulong(thread_result(try_exclusive), ==, 0);
    ReleaseSRWLockShared(&shared_lock);
    munit_assert_ulong(thread_result(try_exclusive), ==, 0);
    ReleaseSRWLockShared(&shared_lock);
    munit_assert_ulong(thread_result(try_exclusive), ==, 1);
    munit_assert_ulong(thread_result(try_shared), ==, 0);
    ReleaseSRWLockExclusive(&shared_lock);

    InitializeCriticalSection(&waiting_section);
    EnterCriticalSection(&waiting_section);
    AcquireSRWLockShared(&shared_lock);
    thread = CreateThread(NULL, 0, signal_shared, NULL, 0, NULL);
    while (shared_ready < 1)
        munit_assert_true(SleepConditionVariableCS(&shared_condition, &waiting_section, 10000));
    LeaveCriticalSection(&waiting_section);
    /* The wait in shared mode gives the lock free for the writer. */
    while (shared_ready < 2)
        munit_assert_true(SleepConditionVariableSRW(&shared_condition, &shared_lock, 10000,
                                                    CONDITION_VARIABLE_LOCKMODE_SHARED));
    ReleaseSRWLockShared(&shared_lock);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    EnterCriticalSection(&waiting_section);
    munit_assert_false(SleepConditionVariableCS(&shared_condition, &waiting_section, 20));
    munit_assert_int(GetLastError(), ==, ERROR_TIMEOUT);
    LeaveCriticalSection(&waiting_section);
    DeleteCriticalSection(&waiting_section);
}

void __nt31_plain_paths_always(void);

/* Paths with \\?\ (Windows NT 3.1 takes them only through the runtime);
   then the same with the redirection of the runtime on each system. */
static void check_prefixed_paths(void)
{
    WCHAR wide[MAX_PATH + 16] = L"\\\\?\\";
    CHAR narrow[MAX_PATH + 16] = "\\\\?\\";

    munit_assert_true(GetWindowsDirectoryW(wide + 4, MAX_PATH) != 0);
    munit_assert_true(GetWindowsDirectoryA(narrow + 4, MAX_PATH) != 0);
    munit_assert_true((GetFileAttributesW(wide) & FILE_ATTRIBUTE_DIRECTORY) != 0);
    munit_assert_true((GetFileAttributesA(narrow) & FILE_ATTRIBUTE_DIRECTORY) != 0);
    munit_assert_ulong(GetFileAttributesW(L"\\\\?\\Q:\\nt31\\no such directory"), ==, 0xFFFFFFFF);
    munit_assert_true(GetCurrentDirectoryW(MAX_PATH, wide + 4) != 0);
    lstrcatW(wide, L"\\nt31pfx.tmp");
    munit_assert_true(CreateDirectoryW(wide, NULL));
    munit_assert_true(RemoveDirectoryW(wide));
    /* The C runtime gives the path to the narrow functions of crtdll.dll. */
    munit_assert_int(_wmkdir(wide), ==, 0);
    munit_assert_int(_wrmdir(wide), ==, 0);
}

TEST(prefixed_paths)
{
    check_prefixed_paths();
    __nt31_plain_paths_always();
    check_prefixed_paths();
}

static int initializations;

static BOOL WINAPI initialize_once(PINIT_ONCE once, PVOID parameter, PVOID *context)
{
    ++initializations;
    return TRUE;
}

static int fls_callbacks;
static VOID WINAPI count_fls(PVOID value) { ++fls_callbacks; }

TEST(once_and_fiber_local_storage)
{
    INIT_ONCE once = INIT_ONCE_STATIC_INIT;
    DWORD slot;

    munit_assert_true(InitOnceExecuteOnce(&once, initialize_once, NULL, NULL));
    munit_assert_true(InitOnceExecuteOnce(&once, initialize_once, NULL, NULL));
    munit_assert_int(initializations, ==, 1);

    slot = FlsAlloc(count_fls);
    munit_assert_true(slot != 0xFFFFFFFF);
    munit_assert_null(FlsGetValue(slot));
    munit_assert_true(FlsSetValue(slot, &slot));
    munit_assert_ptr_equal(FlsGetValue(slot), &slot);
    munit_assert_true(FlsFree(slot));
    munit_assert_true(GetThreadId(GetCurrentThread()) == GetCurrentThreadId());
}

TEST(files)
{
    WIN32_FILE_ATTRIBUTE_DATA attributes;
    FILE_STANDARD_INFO standard;
    LARGE_INTEGER distance, position;
    ULARGE_INTEGER available, total;
    WCHAR path[MAX_PATH];
    DWORD written, flags;
    HANDLE file = CreateFileW(L"sysnames.tmp", GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, NULL);

    munit_assert_true(file != INVALID_HANDLE_VALUE);
    munit_assert_true(WriteFile(file, "0123456789", 10, &written, NULL));
    distance.QuadPart = -4;
    munit_assert_true(SetFilePointerEx(file, distance, &position, FILE_END));
    munit_assert_true(position.QuadPart == 6);
    munit_assert_true(GetFileInformationByHandleEx(file, FileStandardInfo, &standard, sizeof(standard)));
    munit_assert_true(standard.EndOfFile.QuadPart == 10 && !standard.Directory);
    munit_assert_true(GetHandleInformation(file, &flags));
    CloseHandle(file);

    munit_assert_true(GetFileAttributesExW(L"sysnames.tmp", GetFileExInfoStandard, &attributes));
    munit_assert_true(attributes.nFileSizeLow == 10 && !(attributes.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY));
    munit_assert_false(GetFileAttributesExW(L"no such file.tmp", GetFileExInfoStandard, &attributes));
    munit_assert_true(GetLongPathNameW(L"sysnames.tmp", path, MAX_PATH) > 0);
    munit_assert_true(GetDiskFreeSpaceExW(NULL, &available, &total, NULL));
    munit_assert_true(total.QuadPart >= available.QuadPart && total.QuadPart > 0);
    DeleteFileW(L"sysnames.tmp");
}

TEST(links)
{
    BY_HANDLE_FILE_INFORMATION information;
    WCHAR fileSystem[16];
    char text[8] = {0};
    DWORD count;
    BOOL ntfs = GetVolumeInformationW(NULL, NULL, 0, NULL, NULL, NULL, fileSystem, 16) &&
                wcscmp(fileSystem, L"NTFS") == 0;
    HANDLE file = CreateFileW(L"syslink1.tmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

    munit_assert_true(file != INVALID_HANDLE_VALUE);
    munit_assert_true(WriteFile(file, "linked", 6, &count, NULL));
    CloseHandle(file);
    DeleteFileW(L"syslink2.tmp");
    DeleteFileA("syslink3.tmp");
    if (!ntfs) {
        munit_assert_false(CreateHardLinkW(L"syslink2.tmp", L"syslink1.tmp", NULL));
        DeleteFileW(L"syslink1.tmp");
        return;
    }
    munit_assert_true(CreateHardLinkW(L"syslink2.tmp", L"syslink1.tmp", NULL));
    munit_assert_true(CreateHardLinkA("syslink3.tmp", "syslink1.tmp", NULL));
    munit_assert_false(CreateHardLinkW(L"syslink2.tmp", L"syslink1.tmp", NULL));
    munit_assert_int(GetLastError(), ==, ERROR_ALREADY_EXISTS);
    file = CreateFileW(L"syslink2.tmp", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    munit_assert_true(file != INVALID_HANDLE_VALUE);
    munit_assert_true(ReadFile(file, text, 6, &count, NULL) && count == 6);
    munit_assert_string_equal(text, "linked");
    munit_assert_true(GetFileInformationByHandle(file, &information));
    munit_assert_int(information.nNumberOfLinks, ==, 3);
    CloseHandle(file);
    munit_assert_true(DeleteFileW(L"syslink1.tmp") && DeleteFileW(L"syslink2.tmp") && DeleteFileA("syslink3.tmp"));
}

TEST(rename_by_handle)
{
    static const WCHAR target[] = L"sysrenamed.tmp";
    struct {
        FILE_RENAME_INFO info;
        WCHAR name[MAX_PATH];
    } request;
    WCHAR path[MAX_PATH];
    HANDLE file = CreateFileW(L"sysrename.tmp", GENERIC_WRITE | DELETE, 0, NULL, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, NULL);

    munit_assert_true(file != INVALID_HANDLE_VALUE);
    memset(&request, 0, sizeof(request));
    request.info.ReplaceIfExists = TRUE;
    request.info.FileNameLength = sizeof(target) - sizeof(WCHAR);
    memcpy(request.info.FileName, target, sizeof(target));
    munit_assert_true(SetFileInformationByHandle(file, FileRenameInfo, &request, sizeof(request)));
    munit_assert_true(GetFinalPathNameByHandleW(file, path, MAX_PATH, VOLUME_NAME_NT) > 0);
    munit_assert_true(wcsncmp(path, L"\\Device\\", 8) == 0);
    CloseHandle(file);
    munit_assert_true(GetFileAttributesW(L"sysrename.tmp") == INVALID_FILE_ATTRIBUTES);
    munit_assert_true(DeleteFileW(target));
}

TEST(utf8)
{
    static const char text[] = "gr\xc3\xb6\xc3\x9f" "e \xe2\x82\xac \xf0\x9f\x98\x80";
    WCHAR wide[16];
    char back[32];
    int length = MultiByteToWideChar(CP_UTF8, 0, text, -1, wide, 16);

    /* "größe", the euro sign, and one character outside the first plane as a
       surrogate pair. */
    munit_assert_int(length, ==, 11);
    munit_assert_true(wide[2] == 0x00F6 && wide[3] == 0x00DF && wide[6] == 0x20AC);
    munit_assert_true(wide[8] == 0xD83D && wide[9] == 0xDE00);
    munit_assert_int(WideCharToMultiByte(CP_UTF8, 0, wide, -1, back, sizeof(back), NULL, NULL), ==, (int)sizeof(text));
    munit_assert_string_equal(back, text);
    munit_assert_int(MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0), ==, 11);
    /* A sequence that is not UTF-8 is an error with this flag. */
    munit_assert_int(MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, "\xc3(", -1, wide, 16), ==, 0);
    munit_assert_int(GetLastError(), ==, ERROR_NO_UNICODE_TRANSLATION);
    /* Without the flag: the replacement character. */
    munit_assert_int(MultiByteToWideChar(CP_UTF8, 0, "\xc3(", -1, wide, 16), ==, 3);
    munit_assert_true(wide[0] == 0xFFFD && wide[1] == L'(');
    /* The flag with a code page of the system, which refuses it. */
    munit_assert_int(MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, "ab", -1, wide, 16), ==, 3);
}

TEST(security_identifiers)
{
    BYTE buffer[SECURITY_MAX_SID_SIZE];
    DWORD size = sizeof(buffer);
    LPSTR text = NULL;
    PSID parsed = NULL;
    PSECURITY_DESCRIPTOR descriptor = NULL;
    BOOL present, defaulted, member = -1;
    PACL acl = NULL;

    munit_assert_true(CreateWellKnownSid(WinBuiltinAdministratorsSid, NULL, buffer, &size));
    munit_assert_true(IsWellKnownSid(buffer, WinBuiltinAdministratorsSid));
    munit_assert_true(ConvertSidToStringSidA(buffer, &text));
    munit_assert_string_equal(text, "S-1-5-32-544");
    munit_assert_true(ConvertStringSidToSidA(text, &parsed));
    munit_assert_true(EqualSid(parsed, buffer));
    LocalFree(text);
    LocalFree(parsed);
    munit_assert_false(ConvertStringSidToSidA("not a sid", &parsed));
    munit_assert_true(CheckTokenMembership(NULL, buffer, &member));
    munit_assert_true(member == TRUE || member == FALSE);

    /* Owner: system; access: all for the administrators, read for all. */
    munit_assert_true(ConvertStringSecurityDescriptorToSecurityDescriptorA("O:SYD:(A;;GA;;;BA)(A;;GR;;;WD)", SDDL_REVISION_1,
                                                                           &descriptor, NULL));
    munit_assert_true(IsValidSecurityDescriptor(descriptor));
    munit_assert_true(GetSecurityDescriptorDacl(descriptor, &present, &acl, &defaulted) && present && acl != NULL);
    munit_assert_int(acl->AceCount, ==, 2);
    LocalFree(descriptor);
    munit_assert_false(ConvertStringSecurityDescriptorToSecurityDescriptorA("D:(not an entry)", SDDL_REVISION_1,
                                                                            &descriptor, NULL));
}

/* SetEntriesInAcl, and the security of an object by its handle. */
TEST(access_control_lists)
{
    BYTE world[SECURITY_MAX_SID_SIZE], network[SECURITY_MAX_SID_SIZE], administrators[SECURITY_MAX_SID_SIZE];
    DWORD size = sizeof(world);
    EXPLICIT_ACCESS_A entries[2];
    PACL first = NULL, second = NULL, read = NULL;
    PSECURITY_DESCRIPTOR descriptor = NULL;
    ACE_HEADER *ace;
    HANDLE event;

    munit_assert_true(CreateWellKnownSid(WinWorldSid, NULL, world, &size));
    size = sizeof(network);
    munit_assert_true(CreateWellKnownSid(WinNetworkSid, NULL, network, &size));
    size = sizeof(administrators);
    munit_assert_true(CreateWellKnownSid(WinBuiltinAdministratorsSid, NULL, administrators, &size));
    memset(entries, 0, sizeof(entries));
    entries[0].grfAccessPermissions = GENERIC_READ;
    entries[0].grfAccessMode = GRANT_ACCESS;
    entries[0].Trustee.TrusteeForm = TRUSTEE_IS_SID;
    entries[0].Trustee.ptstrName = (LPSTR)world;
    entries[1].grfAccessPermissions = GENERIC_ALL;
    entries[1].grfAccessMode = DENY_ACCESS;
    entries[1].Trustee.TrusteeForm = TRUSTEE_IS_SID;
    entries[1].Trustee.ptstrName = (LPSTR)network;
    munit_assert_int(SetEntriesInAclA(2, entries, NULL, &first), ==, ERROR_SUCCESS);
    /* Denying entries first. */
    munit_assert_int(first->AceCount, ==, 2);
    munit_assert_true(GetAce(first, 0, (LPVOID *)&ace) && ace->AceType == ACCESS_DENIED_ACE_TYPE);
    munit_assert_true(GetAce(first, 1, (LPVOID *)&ace) && ace->AceType == ACCESS_ALLOWED_ACE_TYPE);

    /* The old entries of a SID that is revoked go; the others stay. */
    entries[0].grfAccessMode = REVOKE_ACCESS;
    entries[1].grfAccessPermissions = GENERIC_ALL;
    entries[1].grfAccessMode = SET_ACCESS;
    entries[1].Trustee.ptstrName = (LPSTR)administrators;
    munit_assert_int(SetEntriesInAclA(2, entries, first, &second), ==, ERROR_SUCCESS);
    munit_assert_int(second->AceCount, ==, 2);
    munit_assert_true(GetAce(second, 0, (LPVOID *)&ace) && ace->AceType == ACCESS_DENIED_ACE_TYPE &&
                      EqualSid(&((ACCESS_DENIED_ACE *)ace)->SidStart, network));
    munit_assert_true(GetAce(second, 1, (LPVOID *)&ace) && ace->AceType == ACCESS_ALLOWED_ACE_TYPE &&
                      EqualSid(&((ACCESS_ALLOWED_ACE *)ace)->SidStart, administrators));

    /* A named object: Windows NT 3.x keeps no security for one without
       a name (ERROR_NO_SECURITY_ON_OBJECT). */
    event = CreateEventA(NULL, FALSE, FALSE, "nt31_access_control_lists");
    munit_assert_int(SetSecurityInfo(event, SE_KERNEL_OBJECT, DACL_SECURITY_INFORMATION, NULL, NULL, second, NULL),
                     ==, ERROR_SUCCESS);
    munit_assert_int(GetSecurityInfo(event, SE_KERNEL_OBJECT, DACL_SECURITY_INFORMATION, NULL, NULL, &read, NULL,
                                     &descriptor),
                     ==, ERROR_SUCCESS);
    munit_assert_not_null(read);
    munit_assert_int(read->AceCount, ==, 2);
    LocalFree(descriptor);
    CloseHandle(event);
    LocalFree(first);
    LocalFree(second);
}

/* A program can call an interlocked function of the run-time header through
   a pointer with the calling convention of the system functions (SQLite
   does); the values around the call show a stack that is not in order. */
TEST(interlocked_through_pointer)
{
    LONG(WINAPI *volatile compare_exchange)(LONG volatile *, LONG, LONG) = InterlockedCompareExchange;
    LONG(WINAPI *volatile exchange_add)(LONG volatile *, LONG) = InterlockedExchangeAdd;
    volatile LONG before = 0x11111111, value = 1, after = 0x22222222;
    int i;

    for (i = 0; i < 4; ++i) {
        munit_assert_long(compare_exchange(&value, 2, 1), ==, 1);
        munit_assert_long(compare_exchange(&value, 1, 2), ==, 2);
        munit_assert_long(exchange_add(&value, 5), ==, 1);
        munit_assert_long(exchange_add(&value, -5), ==, 6);
    }
    munit_assert_long(value, ==, 1);
    munit_assert_long(before, ==, 0x11111111);
    munit_assert_long(after, ==, 0x22222222);
}

static MunitTest tests[] = {
    NT31_TEST_ENTRY(system_information),
    NT31_TEST_ENTRY(interlocked_through_pointer),
    NT31_TEST_ENTRY(locks_and_condition_variables),
    NT31_TEST_ENTRY(shared_locks_and_critical_section_waits),
    NT31_TEST_ENTRY(prefixed_paths),
    NT31_TEST_ENTRY(once_and_fiber_local_storage),
    NT31_TEST_ENTRY(files),
    NT31_TEST_ENTRY(links),
    NT31_TEST_ENTRY(utf8),
    NT31_TEST_ENTRY(security_identifiers),
    NT31_TEST_ENTRY(access_control_lists),
    NT31_TEST_END};

NT31_TEST_MAIN("/system_names", tests)
