#include_next <malloc.h>

#ifndef NT31_MALLOC_H
#define NT31_MALLOC_H
/* The heap walk of later C runtimes. With a C runtime that has no
   _heapwalk (NT 3.1 SDK), the walk ends at the first call. */
#define _HEAPEMPTY (-1)
#define _HEAPOK (-2)
#define _HEAPBADBEGIN (-3)
#define _HEAPBADNODE (-4)
#define _HEAPEND (-5)
#define _HEAPBADPTR (-6)
#define _FREEENTRY 0
#define _USEDENTRY 1
typedef struct _heapinfo {
    int *_pentry;
    size_t _size;
    int _useflag;
} _HEAPINFO;
#ifdef __cplusplus
extern "C" {
#endif
int __cdecl _heapwalk(_HEAPINFO *entry);
#ifdef __cplusplus
}
#endif
#endif
