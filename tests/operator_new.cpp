/* operator new as the standard has it: std::bad_alloc if there is no
   memory, nullptr from the form with std::nothrow, and the new-handler of
   the program. */
#include <cstddef>
#include <cstdio>
#include <new>

static int g_failures;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAILED line %d: %s\n", __LINE__, #condition); \
            ++g_failures; \
        } \
    } while (0)

/* More than the address space of a process has. */
static volatile std::size_t g_too_large = 0xfff00000;
/* The compiler must not remove an allocation whose result goes here. */
static char *volatile g_memory;
static int g_handler_calls;

static void handler()
{
    ++g_handler_calls;
    std::set_new_handler(nullptr);
}

int main()
{
    bool thrown = false;
    try {
        g_memory = new char[g_too_large];
        delete[] g_memory;
    } catch (const std::bad_alloc &) {
        thrown = true;
    }
    CHECK(thrown);

    g_memory = new (std::nothrow) char[g_too_large];
    CHECK(g_memory == nullptr);
    g_memory = new (std::nothrow) char[16];
    CHECK(g_memory != nullptr);
    delete[] g_memory;

    /* The handler is called, takes itself away, and the allocation fails. */
    std::set_new_handler(handler);
    thrown = false;
    try {
        g_memory = new char[g_too_large];
        delete[] g_memory;
    } catch (const std::bad_alloc &) {
        thrown = true;
    }
    CHECK(thrown && g_handler_calls == 1);

    struct alignas(64) Wide { char data[64]; };
    Wide *wide = new Wide;
    CHECK(reinterpret_cast<std::size_t>(wide) % 64 == 0);
    delete wide;

    std::printf("operator_new: %s\n", g_failures ? "FAILED" : "OK");
    return g_failures ? 1 : 42;
}
