/* Functions of later systems and C runtimes that the run-time library
   adds for C programs: aligned memory, C99 math, 64-bit atomics, Interlocked
   functions, 64-bit file positions, the Windows Sockets 2 emulation
   (without a network connection), user APCs, waitable timers and the
   environment. */
#include <winsock2.h>
#include <windows.h>

#include <io.h>
#include <fcntl.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "nt31_munit.h"

static int close_to(double a, double b) { return fabs(a - b) <= 1e-13 * fabs(b); }

static _Atomic long long shared;
static volatile LONGLONG interlocked;

static DWORD WINAPI add_many(LPVOID unused) {
  int i;
  for (i = 0; i < 20000; i++) {
    atomic_fetch_add(&shared, 0x100000001LL);
    InterlockedIncrement64(&interlocked);
  }
  return 0;
}

static volatile LONG apcCalls;
static VOID CALLBACK count_apc(ULONG_PTR amount) { apcCalls += (LONG)amount; }
static VOID CALLBACK timer_routine(LPVOID argument, DWORD low, DWORD high) { apcCalls += 100; }

static DWORD WINAPI queue_to(LPVOID thread) {
  Sleep(50);
  QueueUserAPC(count_apc, (HANDLE)thread, 10);
  return 0;
}

TEST(aligned_memory) {
  char *aligned = _aligned_malloc(100, 64);

  CHECK(aligned != NULL && (size_t)aligned % 64 == 0);
  memset(aligned, 0x5a, 100);
  aligned = _aligned_realloc(aligned, 5000, 128);
  CHECK(aligned != NULL && (size_t)aligned % 128 == 0 && aligned[0] == 0x5a && aligned[99] == 0x5a);
  aligned = _aligned_realloc(aligned, 10, 16);
  CHECK(aligned != NULL && aligned[9] == 0x5a);
  _aligned_free(aligned);
}

TEST(math) {
  volatile double x = 2.5, y = -0.0;
  CHECK(round(x) == 3.0 && round(-x) == -3.0 && trunc(-x) == -2.0);
  CHECK(copysign(1.0, y) == -1.0 && nextafter(1.0, 2.0) > 1.0);
  CHECK(hypot(3.0 * x, 4.0 * x) == 12.5 && hypotf(3.0f, 4.0f) == 5.0f);
  CHECK(close_to(log1p(1e-10), 9.9999999995e-11) && close_to(expm1(1e-10), 1.00000000005e-10));
  CHECK(log2(8.0) == 3.0 && exp2(10.0) == 1024.0 && close_to(cbrt(27.0), 3.0));
  CHECK(close_to(asinh(1.0), 0.881373587019543) && close_to(acosh(2.0), 1.3169578969248166) &&
        close_to(atanh(0.5), 0.5493061443340549));
  CHECK(close_to(erf(1.0), 0.8427007929497149) && close_to(erfc(3.0), 2.209049699858544e-05));
  /* 1 + 2^-52 squared, minus 1: only an exact product keeps the last term. */
  CHECK(fma(1.0 + 0x1p-52, 1.0 + 0x1p-52, -1.0) == 0x1p-51 + 0x1p-104);
}

TEST(atomics_with_two_threads) {
  {
    HANDLE threads[2];
    DWORD id;
    threads[0] = CreateThread(NULL, 0, add_many, NULL, 0, &id);
    threads[1] = CreateThread(NULL, 0, add_many, NULL, 0, NULL);
    WaitForMultipleObjects(2, threads, TRUE, INFINITE);
    CHECK(atomic_load(&shared) == 40000 * 0x100000001LL);
    CHECK(interlocked == 40000);
  }
}

TEST(interlocked_functions) {
  {
    LONG value = 5;
    LONGLONG wide = 1;
    CHECK(InterlockedCompareExchange(&value, 9, 5) == 5 && value == 9);
    CHECK(InterlockedExchangeAdd(&value, 3) == 9 && value == 12);
    CHECK(InterlockedCompareExchange64(&wide, 0x500000000LL, 1) == 1 && wide == 0x500000000LL);
  }
}

TEST(file_positions) {
  {
    struct _stati64 status;
    int fd = _open("compat.tmp", _O_CREAT | _O_TRUNC | _O_RDWR | _O_BINARY, _S_IREAD | _S_IWRITE);
    CHECK(fd >= 0 && _write(fd, "0123456789", 10) == 10);
    CHECK(_lseeki64(fd, -4, SEEK_END) == 6 && _telli64(fd) == 6);
    CHECK(_fstati64(fd, &status) == 0 && status.st_size == 10);
    _close(fd);
    CHECK(_stati64("compat.tmp", &status) == 0 && status.st_size == 10);
    remove("compat.tmp");
  }
}

TEST(sockets) {
  {
    WSADATA data;
    struct addrinfo hints, *result = NULL;
    char text[INET_ADDRSTRLEN];
    unsigned char address[4];
    CHECK(WSAStartup(MAKEWORD(2, 2), &data) == 0 && LOBYTE(data.wVersion) == 2);
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_NUMERICHOST;
    CHECK(getaddrinfo("192.0.2.7", "8080", &hints, &result) == 0 && result != NULL &&
          ((struct sockaddr_in *)result->ai_addr)->sin_port == htons(8080));
    if (result)
      freeaddrinfo(result);
    CHECK(getaddrinfo("not a number", NULL, &hints, &result) == EAI_NONAME);
    CHECK(inet_pton(AF_INET, "10.1.2.3", address) == 1 && address[3] == 3 &&
          inet_ntop(AF_INET, address, text, sizeof(text)) != NULL && strcmp(text, "10.1.2.3") == 0);
    {
      /* An event for a listening socket with no client: the wait ends by
         its timeout. */
      SOCKET listener = WSASocket(AF_INET, SOCK_STREAM, 0, NULL, 0, 0);
      struct sockaddr_in local;
      WSAEVENT event = WSACreateEvent();
      memset(&local, 0, sizeof(local));
      local.sin_family = AF_INET;
      local.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
      CHECK(listener != INVALID_SOCKET && bind(listener, (struct sockaddr *)&local, sizeof(local)) == 0 &&
            listen(listener, 1) == 0);
      CHECK(WSAEventSelect(listener, event, FD_ACCEPT) == 0 &&
            WSAWaitForMultipleEvents(1, &event, FALSE, 50, FALSE) == WSA_WAIT_TIMEOUT);
      WSACloseEvent(event);
      closesocket(listener);
    }
    WSACleanup();
  }
}

TEST(apc_and_timers) {
  {
    /* User APCs: to the own thread, and from another thread during an
       alertable wait. */
    HANDLE self = OpenThread(THREAD_ALL_ACCESS, FALSE, GetCurrentThreadId());
    HANDLE other, timer;
    LARGE_INTEGER due;
    DWORD id, start;
    CHECK(self != NULL && QueueUserAPC(count_apc, self, 1) != 0);
    CHECK(SleepEx(1000, TRUE) == WAIT_IO_COMPLETION && apcCalls == 1);
    other = CreateThread(NULL, 0, queue_to, self, 0, &id);
    start = GetTickCount();
    CHECK(SleepEx(5000, TRUE) == WAIT_IO_COMPLETION && apcCalls == 11 && GetTickCount() - start < 3000);
    WaitForSingleObject(other, INFINITE);

    /* An APC that comes while the thread does not wait is not lost. */
    other = CreateThread(NULL, 0, queue_to, self, 0, &id);
    WaitForSingleObject(other, INFINITE);
    Sleep(100);
    CHECK(SleepEx(1000, TRUE) == WAIT_IO_COMPLETION && apcCalls == 21);
    apcCalls = 11;

    /* Waitable timer: the handle becomes signaled; with a routine, the
       routine runs in an alertable wait of this thread. */
    timer = CreateWaitableTimer(NULL, TRUE, NULL);
    due.QuadPart = -1000000; /* 100 ms */
    start = GetTickCount();
    CHECK(timer != NULL && SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE));
    CHECK(WaitForSingleObject(timer, 5000) == WAIT_OBJECT_0 && GetTickCount() - start >= 80);
    CHECK(SetWaitableTimer(timer, &due, 0, timer_routine, NULL, FALSE));
    CHECK(SleepEx(5000, TRUE) == WAIT_IO_COMPLETION && apcCalls == 111);
    due.QuadPart = -30000000;
    CHECK(SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE) && CancelWaitableTimer(timer) &&
          WaitForSingleObject(timer, 200) == WAIT_TIMEOUT);
    CloseHandle(timer);
  }
}

TEST(environment) {
  /* The environment keeps a value after the caller released its string. */
  {
    char *text = malloc(64), *other;
    strcpy(text, "value one");
    CHECK(_putenv_s("NT31_COMPAT_TEST", text) == 0);
    memset(text, 'x', 63);
    free(text);
    other = malloc(64);
    memset(other, 'y', 63);
    CHECK(getenv("NT31_COMPAT_TEST") != NULL && strcmp(getenv("NT31_COMPAT_TEST"), "value one") == 0);
    free(other);
  }
}

static MunitTest tests[] = {
    NT31_TEST_ENTRY(aligned_memory),
    NT31_TEST_ENTRY(math),
    NT31_TEST_ENTRY(atomics_with_two_threads),
    NT31_TEST_ENTRY(interlocked_functions),
    NT31_TEST_ENTRY(file_positions),
    NT31_TEST_ENTRY(sockets),
    NT31_TEST_ENTRY(apc_and_timers),
    NT31_TEST_ENTRY(environment),
    NT31_TEST_END};

NT31_TEST_MAIN("/compat", tests)
