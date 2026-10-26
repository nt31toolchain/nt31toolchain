/*
 * User logon for the OpenSSH server on Windows NT 3.x. This file replaces
 * contrib/win32/win32compat/win32_usertoken_utils.c, which uses logon
 * without a password (S4U), virtual accounts and user profiles of later
 * Windows versions.
 *
 * What the server can do here:
 * - A session for the user that runs sshd, with every authentication
 *   method: the session gets the token of the sshd process.
 * - A session for another user with password authentication: LogonUser
 *   (Windows NT 3.51 and later) gives the token. The caller needs the
 *   privilege "Act as part of the operating system", which a service of
 *   the LocalSystem account has.
 * - A session for another local user with public key authentication, if
 *   sshd is a service of the LocalSystem account: see nt31_createtoken.c.
 *
 */

#include <windows.h>
#include <lm.h>

#include <string.h>
#include <wchar.h>

#include "inc/utf.h"
#include "misc_internal.h"
#include "debug.h"

#ifndef LOGON32_LOGON_INTERACTIVE
#define LOGON32_LOGON_INTERACTIVE 2
#define LOGON32_PROVIDER_DEFAULT 0
#endif

HANDLE nt31_create_user_token(const wchar_t *user);

HANDLE password_auth_token = NULL;
HANDLE sspi_auth_user = NULL;

/* 1 if the name (with or without a domain) is the user of this process. */
static int
is_process_user(const wchar_t *user)
{
	wchar_t current[256];
	DWORD size = ARRAYSIZE(current);
	const wchar_t *name = wcsrchr(user, L'\\');

	name = name != NULL ? name + 1 : user;
	if (!GetUserNameW(current, &size))
		return 0;
	return _wcsicmp(name, current) == 0;
}

static HANDLE
process_token(void)
{
	HANDLE token = NULL;

	if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ALL_ACCESS, &token))
		debug("OpenProcessToken failed, error: %d", GetLastError());
	return token;
}

/*
 * Returns a primary token of the user. The second argument selects the
 * kind of logon on later Windows versions; the token is for
 * CreateProcessAsUser in each case.
 */
HANDLE
get_user_token(const char *user, int impersonation)
{
	wchar_t *user_utf16 = utf8_to_utf16(user);
	HANDLE token = NULL;

	if (user_utf16 == NULL) {
		debug("out of memory");
		return NULL;
	}
	/* "sshd" is the unprivileged user of the pre-authentication phase. */
	if (wcscmp(user_utf16, L"sshd") == 0 || is_process_user(user_utf16))
		token = process_token();
	else
		token = nt31_create_user_token(user_utf16);
	free(user_utf16);
	return token;
}

/* No user profiles to load on this system. */
int
load_user_profile(HANDLE user_token, char *user)
{
	return 0;
}

/* Returns 1 and sets password_auth_token if the password is correct. */
int
windows_password_auth(const char *username, const char *password)
{
	typedef BOOL(WINAPI *logon_function)(LPCWSTR, LPCWSTR, LPCWSTR, DWORD, DWORD, PHANDLE);
	HMODULE advapi = GetModuleHandleA("advapi32.dll");
	logon_function logon =
	    advapi != NULL ? (logon_function)GetProcAddress(advapi, "LogonUserW") : NULL;
	wchar_t *user_utf16 = utf8_to_utf16(username);
	wchar_t *pwd_utf16 = utf8_to_utf16(password);
	wchar_t *name = user_utf16, *domain = NULL, *backslash;
	wchar_t account_domain[DNLEN + 1] = L"";
	HANDLE token = NULL;

	if (user_utf16 == NULL || pwd_utf16 == NULL) {
		debug("out of memory");
		goto done;
	}
	if (logon == NULL) {
		error("password authentication needs LogonUser of Windows NT 3.51");
		goto done;
	}
	if ((backslash = wcschr(user_utf16, L'\\')) != NULL) {
		*backslash = L'\0';
		domain = user_utf16;
		name = backslash + 1;
	} else {
		/* LogonUser of Windows NT 3.51 does not find the domain itself. */
		BYTE sid[128];
		DWORD sid_size = sizeof(sid), domain_size = ARRAYSIZE(account_domain);
		SID_NAME_USE use;

		if (!LookupAccountNameW(NULL, name, sid, &sid_size, account_domain, &domain_size, &use)) {
			domain_size = ARRAYSIZE(account_domain);
			GetComputerNameW(account_domain, &domain_size);
		}
		domain = account_domain;
	}
	if (logon(name, domain, pwd_utf16, LOGON32_LOGON_INTERACTIVE,
	    LOGON32_PROVIDER_DEFAULT, &token))
		password_auth_token = token;
	else if (GetLastError() == ERROR_PRIVILEGE_NOT_HELD)
		error("password authentication: sshd has not the privilege "
		    "\"Act as part of the operating system\"; run it as a service");
	else
		debug("Windows authentication failed for user: %ls domain: %ls error: %d",
		    name, domain, GetLastError());

done:
	if (pwd_utf16 != NULL) {
		SecureZeroMemory(pwd_utf16, sizeof(wchar_t) * wcslen(pwd_utf16));
		free(pwd_utf16);
	}
	free(user_utf16);
	return password_auth_token != NULL ? 1 : 0;
}

/* No custom authentication packages. */
char *
get_custom_lsa_package()
{
	return NULL;
}

HANDLE
process_custom_lsa_auth(const char *user, const char *pwd, const char *lsa_pkg)
{
	return NULL;
}

/*
 * The path of an open file. The returned value points to a static buffer.
 */
wchar_t *
get_final_path_by_handle(HANDLE h)
{
	static wchar_t path_buf[PATH_MAX];

	if (GetFinalPathNameByHandleW(h, path_buf, PATH_MAX, 0) == 0) {
		errno = EOTHER;
		debug3("failed to get final path of file with handle:%d error:%d", h, GetLastError());
		return NULL;
	}
	return path_buf;
}

/* No user principal names without a directory service. */
int
lookup_principal_name(const wchar_t *sam_account_name, wchar_t *user_principal_name)
{
	return -1;
}

/*
 * The home directory of a user; 0 on success. For the user of this
 * process, the logon process has set it in the environment
 * (%HOMEDRIVE%%HOMEPATH%). For another user it comes from the user
 * account; an account without a home directory gets the default of the
 * system, \users\default on the system drive.
 */
int
nt31_home_directory(const wchar_t *user, const wchar_t *domain, wchar_t *home, size_t size)
{
	wchar_t drive[8], path[MAX_PATH];
	USER_INFO_3 *info = NULL;
	int found = 0;

	if (is_process_user(user) &&
	    GetEnvironmentVariableW(L"HOMEDRIVE", drive, ARRAYSIZE(drive)) > 0 &&
	    GetEnvironmentVariableW(L"HOMEPATH", path, ARRAYSIZE(path)) > 0)
		return swprintf_s(home, size, L"%s%s", drive, path) < 0 ? -1 : 0;

	if (NetUserGetInfo(NULL, (LPWSTR)user, 3, (LPBYTE *)&info) == NERR_Success && info != NULL) {
		if (info->usri3_home_dir != NULL && info->usri3_home_dir[0] != L'\0')
			found = swprintf_s(home, size, L"%s", info->usri3_home_dir) >= 0;
		NetApiBufferFree(info);
	}
	if (found)
		return 0;
	if (GetEnvironmentVariableW(L"SystemDrive", drive, ARRAYSIZE(drive)) == 0)
		wcscpy_s(drive, ARRAYSIZE(drive), L"C:");
	return swprintf_s(home, size, L"%s\\users\\default", drive) < 0 ? -1 : 0;
}
