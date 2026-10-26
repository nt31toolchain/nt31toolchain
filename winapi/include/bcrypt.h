#ifndef NT31_WINAPI_BCRYPT_H
#define NT31_WINAPI_BCRYPT_H
/* Header of later SDK versions: the cryptography functions of Windows
   Vista (bcrypt.dll). Windows NT 3.x has none of them. Random numbers come
   from the generator of this library (nt31_winapi_random.c); each other
   function is not declared: a program that needs one does not build. */
#include <windows.h>

typedef LONG NTSTATUS;
typedef PVOID BCRYPT_HANDLE;
typedef PVOID BCRYPT_ALG_HANDLE;
#ifndef BCRYPT_SUCCESS
#define BCRYPT_SUCCESS(status) (((NTSTATUS)(status)) >= 0)
#endif
#define BCRYPT_RNG_USE_ENTROPY_IN_BUFFER 0x00000001
#define BCRYPT_USE_SYSTEM_PREFERRED_RNG 0x00000002
#define BCRYPT_RNG_ALGORITHM L"RNG"

#ifdef __cplusplus
extern "C" {
#endif
NTSTATUS WINAPI nt31_BCryptGenRandom(BCRYPT_ALG_HANDLE algorithm, PUCHAR buffer, ULONG size, ULONG flags);
#ifdef __cplusplus
}
#endif
#define BCryptGenRandom nt31_BCryptGenRandom
#endif
