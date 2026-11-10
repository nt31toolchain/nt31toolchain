/* <mmsystem.h> for ported programs: the SDK header, then the names of
   later SDK versions: WAVEFORMATEX (in <mmreg.h> before), the callback
   kinds of Windows NT 3.5 and later, and in C++ waveOutOpen with
   WAVEFORMATEX. Windows NT 3.1 knows the callback kinds of its SDK only;
   waveOutOpen fails for the others. */
#include_next <mmsystem.h>

#if !defined(NT31_WINAPI_MMSYSTEM_H) && !defined(RC_INVOKED)
#define NT31_WINAPI_MMSYSTEM_H
#ifndef _WAVEFORMATEX_
#define _WAVEFORMATEX_
#pragma pack(push, 1)
typedef struct tWAVEFORMATEX {
    WORD wFormatTag;
    WORD nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD nBlockAlign;
    WORD wBitsPerSample;
    WORD cbSize;
} WAVEFORMATEX, *PWAVEFORMATEX, *LPWAVEFORMATEX;
#pragma pack(pop)
#endif
typedef const WAVEFORMATEX *LPCWAVEFORMATEX;
#ifndef CALLBACK_EVENT
#define CALLBACK_THREAD 0x00020000L
#define CALLBACK_EVENT 0x00050000L
#endif
#ifndef TIME_CALLBACK_FUNCTION
#define TIME_CALLBACK_FUNCTION 0x0000
#define TIME_CALLBACK_EVENT_SET 0x0010
#define TIME_CALLBACK_EVENT_PULSE 0x0020
#endif
#ifdef __cplusplus
/* The format of the SDK is the first part of WAVEFORMATEX. */
extern "C++" inline MMRESULT waveOutOpen(LPHWAVEOUT wave, UINT device, LPCWAVEFORMATEX format,
                                         DWORD_PTR callback, DWORD_PTR instance, DWORD flags)
{
    return waveOutOpen(wave, device, (LPWAVEFORMAT)format, (DWORD)callback, (DWORD)instance, flags);
}
/* The SDK declares the timer callback without its calling convention
   (CALLBACK); the system calls it with CALLBACK. Only i386 has another
   calling convention for CALLBACK. */
#ifdef _M_IX86
typedef void(CALLBACK *NT31_LPTIMECALLBACK)(UINT timer, UINT message, DWORD_PTR user, DWORD_PTR first,
                                            DWORD_PTR second);
extern "C++" inline MMRESULT timeSetEvent(UINT delay, UINT resolution, NT31_LPTIMECALLBACK function,
                                          DWORD_PTR user, UINT flags)
{
    return timeSetEvent(delay, resolution, (LPTIMECALLBACK)function, (DWORD)user, flags);
}
#endif
#endif
#endif
