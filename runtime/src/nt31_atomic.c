/* 64-bit atomic operations for processors that have no instruction for
   them (MIPS R4000 in 32-bit mode, Intel 486): the functions that the
   compiler calls for __atomic_* and <stdatomic.h> on an 8-byte object.
   A spin lock, selected by the address of the object, protects each
   operation. */

#include <windows.h>

enum { LOCK_COUNT = 16 };
static volatile LONG locks[LOCK_COUNT];

static volatile LONG *acquire(const volatile void *object) {
    volatile LONG *lock = &locks[((unsigned long)object >> 3) % LOCK_COUNT];
    while (__sync_lock_test_and_set(lock, 1))
        Sleep(0);
    return lock;
}

static void release(volatile LONG *lock) { __sync_lock_release(lock); }

unsigned long long __atomic_load_8(const volatile void *object, int order) {
    volatile LONG *lock = acquire(object);
    unsigned long long value = *(const volatile unsigned long long *)object;
    release(lock);
    return value;
}

void __atomic_store_8(volatile void *object, unsigned long long value, int order) {
    volatile LONG *lock = acquire(object);
    *(volatile unsigned long long *)object = value;
    release(lock);
}

unsigned long long __atomic_exchange_8(volatile void *object, unsigned long long value, int order) {
    volatile LONG *lock = acquire(object);
    unsigned long long old = *(volatile unsigned long long *)object;
    *(volatile unsigned long long *)object = value;
    release(lock);
    return old;
}

_Bool __atomic_compare_exchange_8(volatile void *object, void *expected, unsigned long long desired,
                                  int success, int failure) {
    volatile LONG *lock = acquire(object);
    unsigned long long old = *(volatile unsigned long long *)object;
    _Bool equal = old == *(unsigned long long *)expected;
    if (equal)
        *(volatile unsigned long long *)object = desired;
    else
        *(unsigned long long *)expected = old;
    release(lock);
    return equal;
}

#define FETCH_OPERATION(name, expression)                                                          \
    unsigned long long __atomic_fetch_##name##_8(volatile void *object, unsigned long long value,  \
                                                 int order) {                                      \
        volatile LONG *lock = acquire(object);                                                     \
        unsigned long long old = *(volatile unsigned long long *)object;                           \
        *(volatile unsigned long long *)object = (expression);                                     \
        release(lock);                                                                             \
        return old;                                                                                \
    }

FETCH_OPERATION(add, old + value)
FETCH_OPERATION(sub, old - value)
FETCH_OPERATION(and, old & value)
FETCH_OPERATION(or, old | value)
FETCH_OPERATION(xor, old ^ value)
FETCH_OPERATION(nand, ~(old & value))

/* __atomic_is_lock_free, which the compiler calls when it cannot decide
   it: lock free for 1, 2 and 4 bytes; the 8-byte operations above use a
   lock. The name of a built-in function cannot be defined in C. */
#if defined(_M_IX86)
_Bool nt31_atomic_is_lock_free(unsigned int size, const volatile void *object) __asm__("___atomic_is_lock_free");
#else
_Bool nt31_atomic_is_lock_free(unsigned int size, const volatile void *object) __asm__("__atomic_is_lock_free");
#endif
_Bool nt31_atomic_is_lock_free(unsigned int size, const volatile void *object) {
    return (size == 1 || size == 2 || size == 4) && ((unsigned long)object & (size - 1)) == 0;
}
