/* Structured exception handling: __try/__except/__finally. */
#include <windows.h>
#include <string.h>
#include <setjmp.h>
#include <stdio.h>

static int pass, fail;
#define CHECK(c) do { if (c) ++pass; else { ++fail; printf("FAIL line %d\n", __LINE__); } } while (0)

__declspec(noinline) static void raise(unsigned code) { RaiseException(code, 0, 0, 0); }
__declspec(noinline) static void nothing(void) { }

static int filter_calls;
static int filter(unsigned code, unsigned want, int *seen) {
  ++filter_calls;
  *seen = (int)code;
  return code == want ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
}

static int except_basic(void) {
  int seen = 0, r = 0;
  __try {
    raise(0xE0000001);
    r = 1;
  } __except (filter(GetExceptionCode(), 0xE0000001, &seen)) {
    r = 2 + (GetExceptionCode() == 0xE0000001);
  }
  return r * 10 + (seen == (int)0xE0000001);
}

static int finally_order(void) {
  volatile int trace = 0;
  __try {
    __try {
      raise(0xE0000002);
    } __finally {
      trace = trace * 10 + (AbnormalTermination() ? 1 : 9);
    }
  } __except (trace = trace * 10 + 2, EXCEPTION_EXECUTE_HANDLER) {
    trace = trace * 10 + 3;
  }
  __try {
    nothing();
  } __finally {
    trace = trace * 10 + (AbnormalTermination() ? 9 : 4);
  }
  return trace; /* filter 2, finally 1, handler 3, normal finally 4 */
}

static int nested_search(void) {
  int seen = 0, r = 0;
  __try {
    __try {
      raise(0xE0000003);
    } __except (filter(GetExceptionCode(), 0xE0000099, &seen)) {
      r = 100;
    }
  } __except (filter(GetExceptionCode(), 0xE0000003, &seen)) {
    r += 7;
  }
  return r;
}

__declspec(noinline) static void inner_frames(volatile int *trace) {
  __try {
    raise(0xE0000004);
  } __finally {
    *trace = *trace * 10 + 1;
  }
}

static int across_frames(void) {
  volatile int trace = 0;
  __try {
    inner_frames(&trace);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    trace = trace * 10 + 2;
  }
  return trace;
}

static int fault_filter(EXCEPTION_POINTERS *info, void **address) {
  *address = (void *)info->ExceptionRecord->ExceptionInformation[1];
  return EXCEPTION_EXECUTE_HANDLER;
}

__declspec(noinline) static int read_from(volatile int *p) { return *p; }

static int access_violation(void) {
  void *address = 0;
  int r = 0;
  __try {
    r = read_from((volatile int *)0x10);
  } __except (fault_filter(GetExceptionInformation(), &address)) {
    r = GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? 5 : 6;
  }
  return r + (address == (void *)0x10);
}

static int continue_calls;
static int continue_filter(EXCEPTION_POINTERS *info) {
  ++continue_calls;
  return info->ExceptionRecord->ExceptionCode == 0xE0000005 ? EXCEPTION_CONTINUE_EXECUTION
                                                          : EXCEPTION_CONTINUE_SEARCH;
}

static int continue_execution(void) {
  int r = 0;
  __try {
    raise(0xE0000005); /* continuable: RaiseException returns */
    r = 1;
  } __except (continue_filter(GetExceptionInformation())) {
    r = 2;
  }
  return r * 10 + continue_calls;
}

static int loop_with_leave(void) {
  int i, sum = 0;
  for (i = 0; i < 5; ++i) {
    __try {
      if (i == 3)
        __leave;
      if (i == 1)
        raise(0xE0000006);
      sum += 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
      sum += 100;
    }
  }
  return sum; /* i = 0, 2, 4: 3; i = 1: 100 */
}

static jmp_buf jump;
__declspec(noinline) static void jump_out(volatile int *trace) {
  __try {
    longjmp(jump, 1);
  } __finally {
    *trace += 10;
  }
}

static int rethrow_from_handler(void) {
  volatile int r = 0;
  __try {
    __try {
      raise(0xE0000007);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
      r += 1;
      raise(0xE0000008);
    }
  } __except (GetExceptionCode() == 0xE0000008) {
    r += 10;
  }
  return r;
}

/* The body cannot raise an exception, so the compiler removes the __try
   block, but the filter still refers to a local variable of this function.
   (The MIPS delay slot filler once moved the marker of that reference into
   a delay slot.) */
static int record_filter(EXCEPTION_POINTERS *info, EXCEPTION_RECORD *record) {
  *record = *info->ExceptionRecord;
  return EXCEPTION_EXECUTE_HANDLER;
}

static int removed_try(char *to, const char *from, unsigned count) {
  EXCEPTION_RECORD record;
  __try {
    memcpy(to, from, count);
  } __except (record_filter(GetExceptionInformation(), &record)) {
    return (int)record.ExceptionCode;
  }
  return to[0] + count;
}

int main(void) {
  volatile int trace = 0;
  CHECK(except_basic() == 31);
  CHECK(filter_calls == 1);
  CHECK(finally_order() == 2134);
  CHECK(nested_search() == 7);
  CHECK(across_frames() == 12);
  CHECK(access_violation() == 6);
  CHECK(continue_execution() == 11);
  CHECK(loop_with_leave() == 103);
  CHECK(rethrow_from_handler() == 11);
  {
    char buffer[4];
    CHECK(removed_try(buffer, "abc", 4) == 'a' + 4);
  }
  if (setjmp(jump) == 0)
    jump_out(&trace);
  CHECK(trace == 10 || trace == 0); /* a longjmp need not run __finally blocks */
  printf("seh: pass %d fail %d\n", pass, fail);
  return fail == 0 && pass == 11 ? 42 : 1;
}
