/* The SIGSEGV handler of signal() gets an access violation. */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
static void on_segv(int sig) {
  printf("SIGSEGV handler called, sig %d\n", sig);
  fflush(stdout);
  _exit(sig == SIGSEGV ? 42 : 3);
}
__declspec(noinline) static int fault(volatile int *p) {
  volatile char pad[5000];
  pad[0] = 1; pad[4999] = 2;
  printf("in fault\n"); fflush(stdout);
  return *p + pad[0];
}
__declspec(noinline) static int mid(volatile int *p) { volatile int x = 3; return fault(p) + x; }
int main(void) {
  signal(SIGSEGV, on_segv);
  return mid((int *)0x10);
}
