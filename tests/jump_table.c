/* A switch statement that the compiler makes into a jump table. */
#include <stdio.h>

int g1(int),g2(int),g3(int),g4(int),g5(int),g6(int);
__declspec(noinline) int h(int x){ switch(x){case 0:return g1(x);case 1:return g2(x+2);case 2:return g3(x*3);case 3:return g4(x-1);case 4:return g5(4);case 5:return g6(x);case 6: return g1(3)+g2(2); default:return -1;} }
__attribute__((noinline)) int g1(int a){return a+1;} __attribute__((noinline)) int g2(int a){return a+20;} __attribute__((noinline)) int g3(int a){return a+300;} __attribute__((noinline)) int g4(int a){return a+4000;} __attribute__((noinline)) int g5(int a){return a+50000;} __attribute__((noinline)) int g6(int a){return a+600000;}
int main(void){ int s=0; for(volatile int i=0;i<8;i++) s+=h(i); printf("sum %d\n", s); return s==1+23+306+4002+50004+600005+4+22-1 ? 42 : 1; }
