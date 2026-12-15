/* RtlGenRandom (SystemFunction036) for Windows NT 3.x, which has no
   random generator. The seed comes from the performance counter, the
   counters of the system and a registry value that each start replaces;
   the output is SHA-256 of the key and a counter, and the key changes
   after each output. There is no hardware source: the quality depends on
   the timer of the machine. */
#include <windows.h>
#include <string.h>

typedef struct {
    DWORD state[8];
    unsigned char block[64];
    DWORD used;
    unsigned __int64 length;
} sha256;

static const DWORD sha256_k[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

#define ROR(x, n) ((x) >> (n) | (x) << (32 - (n)))

static void sha256_block(sha256 *h, const unsigned char *p) {
    DWORD w[64], s[8], t1, t2;
    int i;
    for (i = 0; i < 16; ++i)
        w[i] = (DWORD)p[4 * i] << 24 | (DWORD)p[4 * i + 1] << 16 | (DWORD)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (; i < 64; ++i)
        w[i] = w[i - 16] + (ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] +
               (ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ w[i - 2] >> 10);
    memcpy(s, h->state, sizeof(s));
    for (i = 0; i < 64; ++i) {
        t1 = s[7] + (ROR(s[4], 6) ^ ROR(s[4], 11) ^ ROR(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) +
             sha256_k[i] + w[i];
        t2 = (ROR(s[0], 2) ^ ROR(s[0], 13) ^ ROR(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
        memmove(s + 1, s, 7 * sizeof(DWORD));
        s[4] += t1;
        s[0] = t1 + t2;
    }
    for (i = 0; i < 8; ++i)
        h->state[i] += s[i];
}

static void sha256_start(sha256 *h) {
    static const DWORD initial[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                      0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    memcpy(h->state, initial, sizeof(initial));
    h->used = 0;
    h->length = 0;
}

static void sha256_add(sha256 *h, const void *data, DWORD size) {
    const unsigned char *p = data;
    h->length += size;
    while (size > 0) {
        DWORD part = 64 - h->used;
        if (part > size)
            part = size;
        memcpy(h->block + h->used, p, part);
        h->used += part;
        p += part;
        size -= part;
        if (h->used == 64) {
            sha256_block(h, h->block);
            h->used = 0;
        }
    }
}

static void sha256_finish(sha256 *h, unsigned char digest[32]) {
    unsigned __int64 bits = h->length * 8;
    unsigned char tail[72];
    DWORD padding = (h->used < 56 ? 56 : 120) - h->used;
    int i;
    memset(tail, 0, sizeof(tail));
    tail[0] = 0x80;
    for (i = 0; i < 8; ++i)
        tail[padding + i] = (unsigned char)(bits >> (56 - 8 * i));
    sha256_add(h, tail, padding + 8);
    for (i = 0; i < 32; ++i)
        digest[i] = (unsigned char)(h->state[i / 4] >> (24 - 8 * (i % 4)));
}

typedef LONG(NTAPI *query_system_information)(ULONG information_class, PVOID buffer, ULONG size, PULONG used);

static unsigned char generator_key[32];
static unsigned __int64 generator_counter;
static int generator_seeded;
static DWORD generator_collect_time;
static LONG generator_lock;

static const char seed_key_name[] = "Software\\NT31 Toolchain";
static const char seed_value_name[] = "RandomSeed";

static void add_counter(sha256 *h) {
    LARGE_INTEGER counter;
    DWORD ticks = GetTickCount();
    QueryPerformanceCounter(&counter);
    sha256_add(h, &counter, sizeof(counter));
    sha256_add(h, &ticks, sizeof(ticks));
}

/* The counters of the system that change with its activity. */
static void add_system_state(sha256 *h) {
    /* Performance, time of day, processes, processor times, interrupts. */
    static const ULONG classes[] = { 2, 3, 5, 8, 23 };
    query_system_information query =
        (query_system_information)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQuerySystemInformation");
    MEMORYSTATUS memory;
    FILETIME times[4];
    SYSTEMTIME now;
    POINT cursor;
    DWORD values[4], i;
    ULONG size = 0x10000;
    void *buffer = query ? VirtualAlloc(NULL, size, MEM_COMMIT, PAGE_READWRITE) : NULL;

    for (i = 0; buffer && i < sizeof(classes) / sizeof(classes[0]); ++i) {
        ULONG used = 0;
        LONG status = query(classes[i], buffer, size, &used);
        /* STATUS_INFO_LENGTH_MISMATCH: a system with many processes. */
        while (status == (LONG)0xC0000004 && size < 0x100000) {
            VirtualFree(buffer, 0, MEM_RELEASE);
            size *= 2;
            buffer = VirtualAlloc(NULL, size, MEM_COMMIT, PAGE_READWRITE);
            if (!buffer)
                break;
            status = query(classes[i], buffer, size, &used);
        }
        sha256_add(h, &status, sizeof(status));
        if (buffer && status >= 0 && used <= size)
            sha256_add(h, buffer, used);
        add_counter(h);
    }
    if (buffer)
        VirtualFree(buffer, 0, MEM_RELEASE);
    memory.dwLength = sizeof(memory);
    GlobalMemoryStatus(&memory);
    sha256_add(h, &memory, sizeof(memory));
    if (GetProcessTimes(GetCurrentProcess(), &times[0], &times[1], &times[2], &times[3]))
        sha256_add(h, times, sizeof(times));
    if (GetThreadTimes(GetCurrentThread(), &times[0], &times[1], &times[2], &times[3]))
        sha256_add(h, times, sizeof(times));
    if (GetCursorPos(&cursor))
        sha256_add(h, &cursor, sizeof(cursor));
    if (GetDiskFreeSpaceA(NULL, &values[0], &values[1], &values[2], &values[3]))
        sha256_add(h, values, sizeof(values));
    GetSystemTime(&now);
    sha256_add(h, &now, sizeof(now));
    values[0] = GetCurrentProcessId();
    values[1] = GetCurrentThreadId();
    values[2] = (DWORD)(ULONG_PTR)&memory;
    values[3] = (DWORD)(ULONG_PTR)buffer;
    sha256_add(h, values, sizeof(values));
}

/* Readings of the performance counter with work of changing length and
   short waits between them. */
static void add_timer_jitter(sha256 *h, int readings) {
    static volatile unsigned char work[4096];
    LARGE_INTEGER counter;
    DWORD i, j, steps;
    for (i = 0; i < (DWORD)readings; ++i) {
        QueryPerformanceCounter(&counter);
        sha256_add(h, &counter, sizeof(counter));
        steps = (counter.LowPart & 63) + 1;
        for (j = 0; j < steps; ++j)
            work[(counter.LowPart + j * 61) & 4095] += (unsigned char)j;
        if (i % 128 == 127)
            Sleep(1);
        else if (i % 16 == 15)
            Sleep(0);
    }
}

static void add_registry_seed(sha256 *h) {
    unsigned char seed[64];
    DWORD size = sizeof(seed), type;
    HKEY key;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, seed_key_name, 0, KEY_READ, &key) != ERROR_SUCCESS)
        return;
    if (RegQueryValueExA(key, (char *)seed_value_name, NULL, &type, seed, &size) == ERROR_SUCCESS && size <= sizeof(seed))
        sha256_add(h, seed, size);
    RegCloseKey(key);
}

static void generate(unsigned char *out, ULONG size);

static void replace_registry_seed(void) {
    unsigned char seed[32];
    DWORD disposition;
    HKEY key;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, seed_key_name, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &key,
                        &disposition) != ERROR_SUCCESS)
        return;
    generate(seed, sizeof(seed));
    RegSetValueExA(key, seed_value_name, 0, REG_BINARY, seed, sizeof(seed));
    RegCloseKey(key);
    memset(seed, 0, sizeof(seed));
}

/* The new key: the hash of the old key and the collected data. */
static void collect(int readings, int with_registry) {
    sha256 h;
    sha256_start(&h);
    sha256_add(&h, generator_key, sizeof(generator_key));
    add_system_state(&h);
    add_timer_jitter(&h, readings);
    if (with_registry)
        add_registry_seed(&h);
    add_system_state(&h);
    sha256_finish(&h, generator_key);
    generator_collect_time = GetTickCount();
}

static void generate(unsigned char *out, ULONG size) {
    unsigned char block[32];
    sha256 h;

    /* The clocks at each call. */
    sha256_start(&h);
    sha256_add(&h, generator_key, sizeof(generator_key));
    add_counter(&h);
    sha256_finish(&h, generator_key);

    while (size > 0) {
        ULONG part = size < sizeof(block) ? size : sizeof(block);
        sha256_start(&h);
        sha256_add(&h, "\1", 1);
        sha256_add(&h, generator_key, sizeof(generator_key));
        sha256_add(&h, &generator_counter, sizeof(generator_counter));
        sha256_finish(&h, block);
        ++generator_counter;
        memcpy(out, block, part);
        out += part;
        size -= part;
    }
    sha256_start(&h);
    sha256_add(&h, "\2", 1);
    sha256_add(&h, generator_key, sizeof(generator_key));
    sha256_finish(&h, generator_key);
    memset(block, 0, sizeof(block));
    memset(&h, 0, sizeof(h));
}

static void own_generator(unsigned char *out, ULONG size) {
    while (InterlockedExchange(&generator_lock, 1) != 0)
        Sleep(0);
    if (!generator_seeded) {
        collect(1024, 1);
        generator_seeded = 1;
        replace_registry_seed();
    } else if (GetTickCount() - generator_collect_time > 60000) {
        collect(64, 0);
    }
    generate(out, size);
    InterlockedExchange(&generator_lock, 0);
}

/* The generator of the system: 1 if it filled the buffer. */
static int system_generator(unsigned char *out, ULONG size) {
    typedef BOOLEAN(WINAPI *gen_random)(PVOID, ULONG);
    typedef BOOL(WINAPI *acquire_context)(ULONG_PTR *, LPCSTR, LPCSTR, DWORD, DWORD);
    typedef BOOL(WINAPI *crypt_gen_random)(ULONG_PTR, DWORD, BYTE *);
    static int looked_up;
    static gen_random rtl_gen_random;
    static crypt_gen_random crypt_random;
    static ULONG_PTR provider;

    if (!looked_up) {
        HMODULE advapi = GetModuleHandleA("advapi32.dll");
        acquire_context acquire;
        if (!advapi)
            advapi = LoadLibraryA("advapi32.dll");
        rtl_gen_random = (gen_random)GetProcAddress(advapi, "SystemFunction036");
        acquire = (acquire_context)GetProcAddress(advapi, "CryptAcquireContextA");
        if (!rtl_gen_random && acquire) {
            ULONG_PTR handle = 0;
            /* PROV_RSA_FULL, CRYPT_VERIFYCONTEXT */
            if (acquire(&handle, NULL, NULL, 1, 0xF0000000) && handle) {
                provider = handle;
                crypt_random = (crypt_gen_random)GetProcAddress(advapi, "CryptGenRandom");
            }
        }
        looked_up = 1;
    }
    if (rtl_gen_random)
        return rtl_gen_random(out, size) != 0;
    if (crypt_random)
        return crypt_random(provider, size, out) != 0;
    return 0;
}

BOOLEAN WINAPI nt31_RtlGenRandom(PVOID buffer, ULONG size) {
    if (!system_generator(buffer, size))
        own_generator(buffer, size);
    return TRUE;
}

/* BCryptGenRandom of <bcrypt.h>: the same generator, with the status code
   of that interface. */
LONG WINAPI nt31_BCryptGenRandom(PVOID algorithm, PUCHAR buffer, ULONG size, ULONG flags) {
    (void)algorithm;
    (void)flags;
    return nt31_RtlGenRandom(buffer, size) ? 0 : (LONG)0xC0000001L; /* STATUS_UNSUCCESSFUL */
}

/* The provider of BCRYPT_RNG_ALGORITHM: a handle that only BCryptGenRandom
   takes. Other algorithms are not supported (STATUS_NOT_SUPPORTED). */
static const WCHAR rng_algorithm[] = L"RNG";

LONG WINAPI nt31_BCryptOpenAlgorithmProvider(PVOID *algorithm, LPCWSTR name, LPCWSTR implementation, ULONG flags) {
    (void)implementation;
    if (flags != 0 || name == NULL || lstrcmpW(name, rng_algorithm) != 0)
        return (LONG)0xC00000BBL;
    *algorithm = (PVOID)rng_algorithm;
    return 0;
}

LONG WINAPI nt31_BCryptCloseAlgorithmProvider(PVOID algorithm, ULONG flags) {
    (void)flags;
    return algorithm == rng_algorithm ? 0 : (LONG)0xC0000008L; /* STATUS_INVALID_HANDLE */
}

/* The export name of RtlGenRandom; sources declare it themselves. */
#undef SystemFunction036
BOOLEAN WINAPI SystemFunction036(PVOID buffer, ULONG size) { return nt31_RtlGenRandom(buffer, size); }

/* For tests: the generator of this file also where the system has one,
   and its hash function. */
void WINAPI nt31_random_own_generator(PVOID buffer, ULONG size) { own_generator(buffer, size); }
void WINAPI nt31_random_hash(const void *data, ULONG size, unsigned char digest[32]) {
    sha256 h;
    sha256_start(&h);
    sha256_add(&h, data, size);
    sha256_finish(&h, digest);
}
