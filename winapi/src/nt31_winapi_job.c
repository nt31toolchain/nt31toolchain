/* Job objects for systems before Windows 2000, which have none. A job is
   an event handle and a list in this process: the processes assigned to
   it, by identifier and creation time. Ending a job ends these processes
   and all processes that they started. A job with
   JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE ends when the process that made it
   ends normally; the system does not enforce a job. Windows NT 3.1 does
   not record the parent of a process: there a job ends only the processes
   assigned to it. */
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "nt31_winapi_lookup.h"

#define JOB_LIMITS_OF_THE_LAYER                                                                                    \
    (JOB_OBJECT_LIMIT_BREAKAWAY_OK | JOB_OBJECT_LIMIT_SILENT_BREAKAWAY_OK | JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE |   \
     JOB_OBJECT_LIMIT_DIE_ON_UNHANDLED_EXCEPTION)
#define MAX_TREE 256

/* Offsets in an entry of SystemProcessInformation of Windows NT 3.x. */
#define ENTRY_NEXT 0x00
#define ENTRY_CREATED 0x20
#define ENTRY_ID 0x44
#define ENTRY_PARENT 0x48

struct job_process {
    DWORD id;
    FILETIME created;
};

struct job {
    struct job *next;
    HANDLE handle;
    DWORD limits;
    int count, capacity;
    struct job_process *processes;
};

static struct job *jobs;
static LONG jobs_lock;

static void lock_jobs(void) {
    while (InterlockedExchange(&jobs_lock, 1) != 0)
        Sleep(0);
}

static void unlock_jobs(void) { InterlockedExchange(&jobs_lock, 0); }

static struct job *find_job(HANDLE handle) {
    struct job *job;

    for (job = jobs; job != NULL; job = job->next)
        if (job->handle == handle)
            return job;
    SetLastError(ERROR_INVALID_HANDLE);
    return NULL;
}

static BOOL process_identity(HANDLE process, struct job_process *identity) {
    typedef LONG(WINAPI * query_function)(HANDLE, int, void *, ULONG, ULONG *);
    query_function query =
        (query_function)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationProcess");
    struct {
        LONG ExitStatus;
        void *PebBaseAddress;
        ULONG_PTR AffinityMask;
        LONG BasePriority;
        ULONG_PTR UniqueProcessId;
        ULONG_PTR InheritedFromUniqueProcessId;
    } basic;
    FILETIME exited, kernel, user;

    /* ProcessBasicInformation */
    if (query == NULL || query(process, 0, &basic, sizeof(basic), NULL) < 0 ||
        !GetProcessTimes(process, &identity->created, &exited, &kernel, &user)) {
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    identity->id = (DWORD)basic.UniqueProcessId;
    return TRUE;
}

/* Ends the processes and all processes that they started. A process
   identifier can be in use again for another process: a process belongs
   to the tree only if it is not older than its parent. */
static void end_process_tree(const struct job_process *processes, int count, UINT code) {
    typedef LONG(WINAPI * query_function)(int, void *, ULONG, ULONG *);
    query_function query =
        (query_function)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQuerySystemInformation");
    struct job_process *tree;
    ULONG size = 256 * 1024;
    BYTE *list = NULL, *entry;
    int tree_count, i, added = 1;

    if (count == 0 || query == NULL)
        return;
    tree = (struct job_process *)malloc(MAX_TREE * sizeof(*tree));
    while (tree != NULL && (list = (BYTE *)malloc(size)) != NULL && query(5, list, size, NULL) < 0 &&
           size < 16 * 1024 * 1024) {
        free(list);
        list = NULL;
        size *= 2;
    }
    if (tree == NULL || list == NULL) {
        free(tree);
        free(list);
        return;
    }
    tree_count = count < MAX_TREE ? count : MAX_TREE;
    memcpy(tree, processes, tree_count * sizeof(*tree));
    while (added) {
        added = 0;
        for (entry = list;; entry += *(ULONG *)(entry + ENTRY_NEXT)) {
            DWORD id = *(DWORD *)(entry + ENTRY_ID), parent = *(DWORD *)(entry + ENTRY_PARENT);
            FILETIME created = *(FILETIME *)(entry + ENTRY_CREATED);
            BOOL known = FALSE, child = FALSE;

            for (i = 0; i < tree_count; i++) {
                if (tree[i].id == id)
                    known = TRUE;
                if (tree[i].id == parent && CompareFileTime(&created, &tree[i].created) >= 0)
                    child = TRUE;
            }
            if (child && !known && tree_count < MAX_TREE && id != GetCurrentProcessId()) {
                tree[tree_count].id = id;
                tree[tree_count++].created = created;
                added = 1;
            }
            if (*(ULONG *)(entry + ENTRY_NEXT) == 0)
                break;
        }
    }
    for (entry = list;; entry += *(ULONG *)(entry + ENTRY_NEXT)) {
        DWORD id = *(DWORD *)(entry + ENTRY_ID);
        FILETIME created = *(FILETIME *)(entry + ENTRY_CREATED);

        for (i = 0; i < tree_count; i++) {
            if (tree[i].id == id && CompareFileTime(&created, &tree[i].created) == 0) {
                HANDLE process = OpenProcess(PROCESS_TERMINATE, FALSE, id);
                if (process != NULL) {
                    TerminateProcess(process, code);
                    CloseHandle(process);
                }
            }
        }
        if (*(ULONG *)(entry + ENTRY_NEXT) == 0)
            break;
    }
    free(list);
    free(tree);
}

static void end_jobs_at_exit(void) {
    struct job *job;

    lock_jobs();
    for (job = jobs; job != NULL; job = job->next)
        if (job->limits & JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE)
            end_process_tree(job->processes, job->count, 0);
    unlock_jobs();
}

static HANDLE create_job(HANDLE event) {
    static BOOL registered;
    struct job *job;

    if (event == NULL)
        return NULL;
    job = (struct job *)calloc(1, sizeof(*job));
    if (job == NULL) {
        CloseHandle(event);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    job->handle = event;
    lock_jobs();
    job->next = jobs;
    jobs = job;
    if (!registered) {
        registered = TRUE;
        atexit(end_jobs_at_exit);
    }
    unlock_jobs();
    return event;
}

HANDLE WINAPI nt31_create_job_object_w(LPSECURITY_ATTRIBUTES security, LPCWSTR name) {
    return create_job(CreateEventW(security, TRUE, FALSE, name));
}

HANDLE WINAPI nt31_create_job_object_a(LPSECURITY_ATTRIBUTES security, LPCSTR name) {
    return create_job(CreateEventA(security, TRUE, FALSE, name));
}

BOOL WINAPI nt31_set_information_job_object(HANDLE handle, JOBOBJECTINFOCLASS type, LPVOID information, DWORD size) {
    struct job *job;
    DWORD limits;

    if ((type != JobObjectBasicLimitInformation || size < sizeof(JOBOBJECT_BASIC_LIMIT_INFORMATION)) &&
        (type != JobObjectExtendedLimitInformation || size < sizeof(JOBOBJECT_EXTENDED_LIMIT_INFORMATION))) {
        SetLastError(ERROR_NOT_SUPPORTED);
        return FALSE;
    }
    limits = ((JOBOBJECT_BASIC_LIMIT_INFORMATION *)information)->LimitFlags;
    if (limits & ~JOB_LIMITS_OF_THE_LAYER) {
        SetLastError(ERROR_NOT_SUPPORTED);
        return FALSE;
    }
    lock_jobs();
    job = find_job(handle);
    if (job != NULL)
        job->limits = limits;
    unlock_jobs();
    return job != NULL;
}

/* The limits: only the flags of SetInformationJobObject; the other
   members are 0, as for a new job of the system. */
BOOL WINAPI nt31_query_information_job_object(HANDLE handle, JOBOBJECTINFOCLASS type, LPVOID information, DWORD size,
                                              LPDWORD written) {
    DWORD needed = type == JobObjectBasicLimitInformation      ? sizeof(JOBOBJECT_BASIC_LIMIT_INFORMATION)
                   : type == JobObjectExtendedLimitInformation ? sizeof(JOBOBJECT_EXTENDED_LIMIT_INFORMATION)
                                                               : 0;
    struct job *job;
    DWORD limits = 0;

    if (needed == 0) {
        SetLastError(ERROR_NOT_SUPPORTED);
        return FALSE;
    }
    if (size < needed) {
        SetLastError(ERROR_BAD_LENGTH);
        return FALSE;
    }
    lock_jobs();
    job = find_job(handle);
    if (job != NULL)
        limits = job->limits;
    unlock_jobs();
    if (job == NULL) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    memset(information, 0, needed);
    ((JOBOBJECT_BASIC_LIMIT_INFORMATION *)information)->LimitFlags = limits;
    if (written != NULL)
        *written = needed;
    return TRUE;
}

BOOL WINAPI nt31_assign_process_to_job_object(HANDLE handle, HANDLE process) {
    struct job_process identity;
    struct job *job;
    BOOL done = FALSE;
    int i;

    if (!process_identity(process, &identity))
        return FALSE;
    lock_jobs();
    job = find_job(handle);
    if (job != NULL) {
        for (i = 0; i < job->count; i++)
            if (job->processes[i].id == identity.id &&
                CompareFileTime(&job->processes[i].created, &identity.created) == 0)
                break;
        if (i == job->count && job->count == job->capacity) {
            struct job_process *larger =
                (struct job_process *)realloc(job->processes, (job->capacity * 2 + 8) * sizeof(*larger));
            if (larger != NULL) {
                job->processes = larger;
                job->capacity = job->capacity * 2 + 8;
            }
        }
        if (i < job->count) {
            done = TRUE;
        } else if (job->count < job->capacity) {
            job->processes[job->count++] = identity;
            done = TRUE;
        } else {
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        }
    }
    /* No error box for an unhandled exception: the error mode of this
       process, which its child processes inherit. */
    if (done && (job->limits & JOB_OBJECT_LIMIT_DIE_ON_UNHANDLED_EXCEPTION) && identity.id == GetCurrentProcessId())
        SetErrorMode(SetErrorMode(0) | SEM_NOGPFAULTERRORBOX);
    unlock_jobs();
    return done;
}

BOOL WINAPI nt31_terminate_job_object(HANDLE handle, UINT code) {
    struct job_process *processes = NULL;
    struct job *job;
    int count = 0;

    lock_jobs();
    job = find_job(handle);
    if (job != NULL && job->count > 0 &&
        (processes = (struct job_process *)malloc(job->count * sizeof(*processes))) != NULL) {
        memcpy(processes, job->processes, job->count * sizeof(*processes));
        count = job->count;
        job->count = 0;
    }
    unlock_jobs();
    if (job == NULL)
        return FALSE;
    end_process_tree(processes, count, code);
    free(processes);
    return TRUE;
}
