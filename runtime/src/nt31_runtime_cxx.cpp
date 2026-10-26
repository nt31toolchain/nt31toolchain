/* The C++ level of the run-time library that needs no libc++ header: the
   constructors of global objects for a program with its own entry point,
   and the virtual function table of std::type_info. operator new and
   operator delete are in nt31_new.cpp. */
#include <windows.h>
#include <stddef.h>

/* For a program with its own entry point (-nostartfiles, /entry): the
   start-up code of the C runtime calls the constructors of global objects,
   and such a program does not have it. The program calls this function
   first. The linker sorts the sections .CRT$XCA, .CRT$XCU (the pointers of
   the compiler) and .CRT$XCZ into this order. No destructor runs at the
   end of the program. */
#pragma section(".CRT$XCA", read)
#pragma section(".CRT$XCZ", read)
extern "C" {
typedef void(__cdecl *_nt31_pvfv)(void);
__declspec(allocate(".CRT$XCA")) _nt31_pvfv __nt31_xc_a[] = {nullptr};
__declspec(allocate(".CRT$XCZ")) _nt31_pvfv __nt31_xc_z[] = {nullptr};
}

extern "C" void __nt31_run_global_constructors(void) {
    for (_nt31_pvfv *p = __nt31_xc_a + 1; p != __nt31_xc_z; ++p) {
        if (*p)
            (*p)();
    }
}

/* The virtual function table of std::type_info, which each type
   descriptor of the compiler names. libc++ has the member functions but
   not the table: with Visual C++ it is in the C++ runtime of Microsoft. The
   table has one entry, the destructor of libc++, by its decorated name
   (the letter of the calling convention: "E" for __thiscall on i386, "A"
   on MIPS). */
#if defined(_M_IX86)
extern "C" void nt31_type_info_dtor(void) asm("??1type_info@std@@UAE@XZ");
#else
extern "C" void nt31_type_info_dtor(void) asm("??1type_info@std@@UAA@XZ");
#endif
extern "C" void *g_nt31_type_info_vftable[1] asm("??_7type_info@@6B@") = {(void *)&nt31_type_info_dtor};
