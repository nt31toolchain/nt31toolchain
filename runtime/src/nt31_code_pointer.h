/* Calls of code addresses from the exception tables (funclets, filters).
   On PowerPC a function pointer is the address of a function descriptor
   { code, TOC }; the tables hold the code addresses of this image, whose
   TOC is the one of the caller. __nt31_CallCode (nt31_seh_ppc_asm.s) calls
   such an address. A descriptor on the stack does not work: the compiler
   reads a descriptor for a call after instruction selection, and may load
   it before the stores. Elsewhere a code address is a function pointer. */
#ifndef NT31_CODE_POINTER_H
#define NT31_CODE_POINTER_H
#if defined(_M_PPC)
void *__nt31_CallCode(const void *code, void *argument0, void *argument1);
#define NT31_CALL_CODE(code, argument0, argument1) \
    __nt31_CallCode((const void *)(code), (void *)(argument0), (void *)(argument1))
#else
#define NT31_CALL_CODE(code, argument0, argument1) \
    ((void *(*)(void *, void *))(code))((void *)(argument0), (void *)(argument1))
#endif
#endif
