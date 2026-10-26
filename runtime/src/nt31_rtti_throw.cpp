/* The exceptions that dynamic_cast<T&>, typeid(*null) and operator new
   throw. This file needs the libc++ headers, so it is compiled after
   libc++ is built. */

#include <new>
#include <typeinfo>

extern "C" {

#if defined(__cpp_exceptions)
__declspec(noreturn) void __nt31_throw_bad_cast(void) { throw std::bad_cast(); }
__declspec(noreturn) void __nt31_throw_bad_typeid(void) { throw std::bad_typeid(); }
__declspec(noreturn) void __nt31_throw_bad_alloc(void) { throw std::bad_alloc(); }
#else
/* A target without C++ exceptions (PowerPC): the program ends. */
void abort(void);
__declspec(noreturn) void __nt31_throw_bad_cast(void) { abort(); }
__declspec(noreturn) void __nt31_throw_bad_typeid(void) { abort(); }
__declspec(noreturn) void __nt31_throw_bad_alloc(void) { abort(); }
#endif

}
