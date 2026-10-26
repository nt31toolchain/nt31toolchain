#ifndef NT31_WINAPI_USERENV_H
#define NT31_WINAPI_USERENV_H
/* Header of later SDK versions: user profiles (userenv.dll, Windows NT
   4.0). No environment block for another user: the call fails, and the
   new process gets the environment of the caller. */
#include <windows.h>

#define CreateEnvironmentBlock(environment, token, inherit) (*(environment) = NULL, FALSE)
#define DestroyEnvironmentBlock(environment) ((void)(environment), FALSE)
#endif
