/* The filter of SetUnhandledExceptionFilter gets an unhandled exception. */
#include <windows.h>
#include <stdio.h>
static LONG WINAPI filter(EXCEPTION_POINTERS *p) {
  printf("filter: code %08lx\n", p->ExceptionRecord->ExceptionCode);
  fflush(stdout);
  ExitProcess(42);
  return 0;
}
__declspec(noinline) static int fault(int v) {
  printf("in fault\n"); fflush(stdout);
  RaiseException(0xE0000001, 0, 0, 0);
  return v;
}
int main(int argc, char **argv) {
  SetUnhandledExceptionFilter(filter);
  return fault(3);
}
