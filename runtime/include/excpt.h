#include_next <excpt.h>

/* The SDK header defines the plain words try, except, finally, leave,
   exception_code and exception_info as macros for the SEH keywords, as
   the compilers of 1993 spelled them. They break C++ try/catch, and C code
   that uses one of the words as a name ("goto finally;"). The keywords
   __try, __except, __finally and __leave and the functions
   GetExceptionCode() and GetExceptionInformation() stay. */
#undef try
#undef except
#undef finally
#undef leave
#undef exception_code
#undef exception_info
