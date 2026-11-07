/* A stack overflow that the program catches, two times: after the first
   one, _resetstkoflw makes the guard page of the stack again. Without it
   the second overflow is an access violation that no handler takes.

   Windows NT 3.1 gives the program no stack overflow exception: the stack
   grows to its last page, and the access violation there has no stack for
   a handler. The test does not run there. */
#include <windows.h>

#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>

static volatile unsigned depth;

__attribute__((noinline)) static unsigned use_stack(unsigned level)
{
    volatile char block[2048];

    block[0] = (char)level;
    depth = level;
    return use_stack(level + 1) + block[0];
}

static int overflow_is_caught(void)
{
    int caught = 0;

    __try {
        use_stack(1);
    } __except (GetExceptionCode() == EXCEPTION_STACK_OVERFLOW ? EXCEPTION_EXECUTE_HANDLER
                                                               : EXCEPTION_CONTINUE_SEARCH) {
        caught = 1;
    }
    return caught;
}

int main(void)
{
    unsigned first;
    DWORD version = GetVersion();

    if (LOBYTE(LOWORD(version)) == 3 && HIBYTE(LOWORD(version)) == 10) {
        printf("not on Windows NT 3.1: the system has no stack overflow exception for the program\n");
        return 42;
    }
    if (!overflow_is_caught()) {
        printf("the first stack overflow was not caught\n");
        return 1;
    }
    first = depth;
    if (!_resetstkoflw()) {
        printf("_resetstkoflw failed\n");
        return 1;
    }
    if (!overflow_is_caught()) {
        printf("the second stack overflow was not caught\n");
        return 1;
    }
    if (!_resetstkoflw()) {
        printf("_resetstkoflw failed after the second overflow\n");
        return 1;
    }
    printf("two stack overflows caught at depth %u and %u\n", first, (unsigned)depth);
    return 42;
}
