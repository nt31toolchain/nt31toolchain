/* operator new and operator delete.

   They use the process heap, not malloc: they also work before the C
   runtime is initialized and in a program without the start-up code of the
   C runtime. If there is no memory, operator new calls the new-handler of
   the program, and throws std::bad_alloc without one.

   A program can replace each of these functions with its own. Thus each
   function is in an object file of its own: this file is compiled once for
   each value of NT31_NEW_PART (1 to NT31_NEW_PARTS in CMakeLists.txt), and
   the linker takes only the functions that the program does not have. As
   the standard says, the array forms and the forms with std::nothrow_t
   call the simple forms, so that a program that replaces only those gets
   all of them. */
#include <windows.h>
#include <stddef.h>

namespace std {
struct nothrow_t;
enum class align_val_t : size_t {};
typedef void (*new_handler)();
new_handler get_new_handler() noexcept;
}
extern "C" __declspec(noreturn) void __nt31_throw_bad_alloc(void);
/* In nt31_secure.c: C programs use them too. */
extern "C" void *_aligned_malloc(size_t size, size_t alignment);
extern "C" void _aligned_free(void *pointer);

void *operator new(size_t n);
void *operator new[](size_t n);
void operator delete(void *p) noexcept;
void operator delete[](void *p) noexcept;
void *operator new(size_t n, std::align_val_t a);
void *operator new[](size_t n, std::align_val_t a);
void operator delete(void *p, std::align_val_t a) noexcept;
void operator delete[](void *p, std::align_val_t a) noexcept;

/* Calls the new-handler as long as there is no memory and there is a
   handler. */
template <class Allocate> static inline void *allocate_or_throw(Allocate allocate) {
    for (;;) {
        void *memory = allocate();
        if (memory)
            return memory;
        std::new_handler handler = std::get_new_handler();
        if (!handler)
            __nt31_throw_bad_alloc();
        handler();
    }
}

/* The forms with std::nothrow_t: the simple form, and a null pointer
   instead of std::bad_alloc. Without C++ exceptions (PowerPC) the simple
   form cannot report it; these forms then allocate themselves. */
#if defined(__cpp_exceptions)
#define NT31_NOTHROW(simple, ...) \
    try {                         \
        return simple;            \
    } catch (...) {               \
        return nullptr;           \
    }
#else
#define NT31_NOTHROW(simple, ...) return allocate_or_null(__VA_ARGS__);
template <class Allocate> static inline void *allocate_or_null(Allocate allocate) {
    for (;;) {
        void *memory = allocate();
        if (memory)
            return memory;
        std::new_handler handler = std::get_new_handler();
        if (!handler)
            return nullptr;
        handler();
    }
}
#endif

#if NT31_NEW_PART == 1
/* HeapAlloc of Windows NT 3.x rounds a size near 4 GB up to a small one;
   no block can be larger than the 2 GB address space of a process. */
void *operator new(size_t n) {
    return allocate_or_throw([n]() -> void * {
        return n <= 0x7FFFFFFF ? HeapAlloc(GetProcessHeap(), 0, n ? n : 1) : nullptr;
    });
}
#endif
#if NT31_NEW_PART == 2
void *operator new[](size_t n) { return ::operator new(n); }
#endif
#if NT31_NEW_PART == 3
void *operator new(size_t n, const std::nothrow_t &) noexcept {
    NT31_NOTHROW(::operator new(n), [n]() -> void * { return n <= 0x7FFFFFFF ? HeapAlloc(GetProcessHeap(), 0, n ? n : 1) : nullptr; })
}
#endif
#if NT31_NEW_PART == 4
void *operator new[](size_t n, const std::nothrow_t &) noexcept {
    NT31_NOTHROW(::operator new[](n), [n]() -> void * { return n <= 0x7FFFFFFF ? HeapAlloc(GetProcessHeap(), 0, n ? n : 1) : nullptr; })
}
#endif
#if NT31_NEW_PART == 5
void operator delete(void *p) noexcept {
    if (p)
        HeapFree(GetProcessHeap(), 0, p);
}
#endif
#if NT31_NEW_PART == 6
void operator delete[](void *p) noexcept { ::operator delete(p); }
#endif
#if NT31_NEW_PART == 7
void operator delete(void *p, size_t) noexcept { ::operator delete(p); }
#endif
#if NT31_NEW_PART == 8
void operator delete[](void *p, size_t) noexcept { ::operator delete[](p); }
#endif
#if NT31_NEW_PART == 9
void operator delete(void *p, const std::nothrow_t &) noexcept { ::operator delete(p); }
#endif
#if NT31_NEW_PART == 10
void operator delete[](void *p, const std::nothrow_t &) noexcept { ::operator delete[](p); }
#endif
#if NT31_NEW_PART == 11
void *operator new(size_t n, std::align_val_t a) {
    return allocate_or_throw([n, a] { return _aligned_malloc(n ? n : 1, (size_t)a); });
}
#endif
#if NT31_NEW_PART == 12
void *operator new[](size_t n, std::align_val_t a) { return ::operator new(n, a); }
#endif
#if NT31_NEW_PART == 13
void *operator new(size_t n, std::align_val_t a, const std::nothrow_t &) noexcept {
    NT31_NOTHROW(::operator new(n, a), [n, a]() -> void * { return _aligned_malloc(n ? n : 1, (size_t)a); })
}
#endif
#if NT31_NEW_PART == 14
void *operator new[](size_t n, std::align_val_t a, const std::nothrow_t &) noexcept {
    NT31_NOTHROW(::operator new[](n, a), [n, a]() -> void * { return _aligned_malloc(n ? n : 1, (size_t)a); })
}
#endif
#if NT31_NEW_PART == 15
void operator delete(void *p, std::align_val_t) noexcept { _aligned_free(p); }
#endif
#if NT31_NEW_PART == 16
void operator delete[](void *p, std::align_val_t a) noexcept { ::operator delete(p, a); }
#endif
#if NT31_NEW_PART == 17
void operator delete(void *p, size_t, std::align_val_t a) noexcept { ::operator delete(p, a); }
#endif
#if NT31_NEW_PART == 18
void operator delete[](void *p, size_t, std::align_val_t a) noexcept { ::operator delete[](p, a); }
#endif
#if NT31_NEW_PART == 19
void operator delete(void *p, std::align_val_t a, const std::nothrow_t &) noexcept { ::operator delete(p, a); }
#endif
#if NT31_NEW_PART == 20
void operator delete[](void *p, std::align_val_t a, const std::nothrow_t &) noexcept { ::operator delete[](p, a); }
#endif
