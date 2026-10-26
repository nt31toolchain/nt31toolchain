#ifndef NT31_PROCESS_H
#define NT31_PROCESS_H
/* <process.h> of the SDK, with the thread functions of later C runtimes
   (src/nt31_threads.c). The SDK C runtime has only _beginthread. */
#include_next <process.h>

#ifndef RC_INVOKED
#ifdef __cplusplus
extern "C" {
#endif
unsigned long _beginthreadex(void *security, unsigned stackSize, unsigned(__stdcall *start)(void *), void *argument,
                             unsigned flags, unsigned *threadId);
void _endthreadex(unsigned code);
#ifdef __cplusplus
}
#endif
#endif
#endif
