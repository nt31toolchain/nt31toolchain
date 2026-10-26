/* A program that has its own operator new and operator delete: the forms
   of the library for arrays and for std::nothrow use them. */
#include <cstdio>
#include <cstdlib>
#include <new>
#include <string>

static int g_allocations, g_releases;
/* The compiler must not remove an allocation whose result goes here. */
static int *volatile g_memory;

void *operator new(std::size_t size)
{
    ++g_allocations;
    void *memory = std::malloc(size ? size : 1);
    if (!memory)
        throw std::bad_alloc();
    return memory;
}

void operator delete(void *memory) noexcept
{
    if (memory)
        ++g_releases;
    std::free(memory);
}

int main()
{
    int failures = 0;

    g_memory = new int(1);
    delete g_memory;
    failures += !(g_allocations == 1 && g_releases == 1);
    g_memory = new int[4];
    delete[] g_memory;
    failures += !(g_allocations == 2 && g_releases == 2);
    g_memory = new (std::nothrow) int(2);
    delete g_memory;
    failures += !(g_allocations == 3 && g_releases == 3);
    {
        /* The library allocates with the functions of the program. */
        std::string text(100, 'x');
        failures += !(g_allocations == 4);
    }
    failures += !(g_releases == 4);

    std::printf("operator_new_replace: %s (%d allocations, %d releases)\n", failures ? "FAILED" : "OK", g_allocations,
                g_releases);
    return failures ? 1 : 42;
}
