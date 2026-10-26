/* The object files binmode.obj, commode.obj and setargv.obj of the C
   runtime, for PowerPC without an SDK that has them (the Windows NT 3.1 SDK
   alone). The library directory "fallback" is searched after those of the
   SDK. One object file for each part (NT31_FALLBACK_PART). */
#if NT31_FALLBACK_PART == 1
/* binmode.obj: files open in binary mode by default (_O_BINARY). */
int _fmode = 0x8000;
#elif NT31_FALLBACK_PART == 2
/* commode.obj: fflush commits the data to the disk (_IOCOMMIT). */
int _commode = 0x4000;
#elif NT31_FALLBACK_PART == 3
/* setargv.obj: the start-up code expands wildcards in the arguments. */
void __cdecl __setargv(void);
void __cdecl _setargv(void) { __setargv(); }
#else
#error NT31_FALLBACK_PART is not set
#endif
