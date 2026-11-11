/*
 * A logon token for a local user account without the password, for public
 * key authentication of the OpenSSH server on Windows NT 3.x.
 *
 * Later Windows versions have a logon without a password (S4U). This
 * system does not. The LocalSystem account has the privilege "Create a
 * token object": sshd, as a service of that account, makes the token
 * itself, with the groups and privileges that the account database gives
 * the user. Accounts of a domain are not supported: they must use password
 * authentication.
 *
 */

#include <windows.h>
#include <lm.h>

#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

#include "debug.h"

#define MAX_GROUPS 64
#define MAX_PRIVILEGES 64
#define SID_SIZE 68
#define ACCOUNT_VIEW 1
#define POLICY_VIEW_LOCAL_INFORMATION 1
#define POLICY_LOOKUP_NAMES 0x800

typedef LONG NT_STATUS;
typedef void *LSA_HANDLE;

typedef struct {
	ULONG Length;
	HANDLE RootDirectory;
	void *ObjectName;
	ULONG Attributes;
	void *SecurityDescriptor;
	void *SecurityQualityOfService;
} OBJECT_ATTRIBUTES;

typedef NT_STATUS(NTAPI *create_token_function)(HANDLE *, ACCESS_MASK, OBJECT_ATTRIBUTES *,
    TOKEN_TYPE, LUID *, LARGE_INTEGER *, TOKEN_USER *, TOKEN_GROUPS *, TOKEN_PRIVILEGES *,
    TOKEN_OWNER *, TOKEN_PRIMARY_GROUP *, TOKEN_DEFAULT_DACL *, TOKEN_SOURCE *);
typedef NT_STATUS(NTAPI *open_policy_function)(void *, OBJECT_ATTRIBUTES *, ACCESS_MASK, LSA_HANDLE *);
typedef NT_STATUS(NTAPI *open_account_function)(LSA_HANDLE, PSID, ACCESS_MASK, LSA_HANDLE *);
typedef NT_STATUS(NTAPI *account_privileges_function)(LSA_HANDLE, PRIVILEGE_SET **);
typedef NT_STATUS(NTAPI *lsa_free_function)(void *);
typedef NT_STATUS(NTAPI *lsa_close_function)(LSA_HANDLE);

struct token_parts {
	BYTE sids[MAX_GROUPS][SID_SIZE];
	DWORD attributes[MAX_GROUPS];
	int group_count;
	LUID_AND_ATTRIBUTES privileges[MAX_PRIVILEGES];
	int privilege_count;
	int administrator;
};

static const SID_IDENTIFIER_AUTHORITY nt_authority = SECURITY_NT_AUTHORITY;
static const SID_IDENTIFIER_AUTHORITY world_authority = SECURITY_WORLD_SID_AUTHORITY;
static const SID_IDENTIFIER_AUTHORITY local_authority = SECURITY_LOCAL_SID_AUTHORITY;

static void
add_group(struct token_parts *parts, PSID sid, DWORD attributes)
{
	int index;

	for (index = 0; index < parts->group_count; index++)
		if (EqualSid((PSID)parts->sids[index], sid))
			return;
	if (parts->group_count == MAX_GROUPS || GetLengthSid(sid) > SID_SIZE)
		return;
	CopySid(SID_SIZE, (PSID)parts->sids[parts->group_count], sid);
	parts->attributes[parts->group_count++] = attributes;
}

static void
add_well_known_group(struct token_parts *parts, const SID_IDENTIFIER_AUTHORITY *authority,
    int count, DWORD first, DWORD second, DWORD third, DWORD attributes)
{
	BYTE sid[SID_SIZE];

	InitializeSid((PSID)sid, (PSID_IDENTIFIER_AUTHORITY)authority, (BYTE)count);
	*GetSidSubAuthority((PSID)sid, 0) = first;
	if (count > 1)
		*GetSidSubAuthority((PSID)sid, 1) = second;
	if (count > 2)
		*GetSidSubAuthority((PSID)sid, 2) = third;
	add_group(parts, (PSID)sid, attributes);
}

static void
add_named_group(struct token_parts *parts, const wchar_t *name, DWORD attributes)
{
	BYTE sid[SID_SIZE];
	wchar_t domain[DNLEN + 1];
	DWORD sid_size = sizeof(sid), domain_size = ARRAYSIZE(domain);
	SID_NAME_USE use;

	if (LookupAccountNameW(NULL, name, (PSID)sid, &sid_size, domain, &domain_size, &use))
		add_group(parts, (PSID)sid, attributes);
}

/* 1 if a member of the list is the user or a group that the token has. */
static int
has_member(const struct token_parts *parts, PSID user, const LOCALGROUP_MEMBERS_INFO_0 *members,
    DWORD count)
{
	DWORD member;
	int index;

	for (member = 0; member < count; member++) {
		if (EqualSid(members[member].lgrmi0_sid, user))
			return 1;
		for (index = 0; index < parts->group_count; index++)
			if (EqualSid(members[member].lgrmi0_sid, (PSID)parts->sids[index]))
				return 1;
	}
	return 0;
}

/* Windows NT 3.1 has no NetUserGetLocalGroups (ERROR_INVALID_PARAMETER):
   the local groups come from their member lists. parts must hold the global
   groups of the user. */
static void
add_local_groups_by_members(struct token_parts *parts, PSID user, DWORD attributes)
{
	LOCALGROUP_INFO_0 *groups = NULL;
	LOCALGROUP_MEMBERS_INFO_0 *members;
	DWORD count = 0, total = 0, member_count, member_total, index;
	DWORD_PTR resume = 0;

	if (NetLocalGroupEnum(NULL, 0, (LPBYTE *)&groups, (DWORD)-1, &count, &total, &resume) !=
	    NERR_Success || groups == NULL)
		return;
	for (index = 0; index < count; index++) {
		DWORD_PTR member_resume = 0;

		members = NULL;
		member_count = 0;
		if (NetLocalGroupGetMembers(NULL, groups[index].lgrpi0_name, 0, (LPBYTE *)&members,
		    (DWORD)-1, &member_count, &member_total, &member_resume) != NERR_Success ||
		    members == NULL)
			continue;
		if (has_member(parts, user, members, member_count))
			add_named_group(parts, groups[index].lgrpi0_name, attributes);
		NetApiBufferFree(members);
	}
	NetApiBufferFree(groups);
}

static void
add_privilege(struct token_parts *parts, LUID luid, DWORD attributes)
{
	int index;

	for (index = 0; index < parts->privilege_count; index++) {
		if (parts->privileges[index].Luid.LowPart == luid.LowPart &&
		    parts->privileges[index].Luid.HighPart == luid.HighPart) {
			parts->privileges[index].Attributes |= attributes;
			return;
		}
	}
	if (parts->privilege_count == MAX_PRIVILEGES)
		return;
	parts->privileges[parts->privilege_count].Luid = luid;
	parts->privileges[parts->privilege_count++].Attributes = attributes;
}

/* The privileges that the security policy gives the user and the groups. */
static void
add_account_privileges(struct token_parts *parts, PSID user)
{
	HMODULE advapi = GetModuleHandleA("advapi32.dll");
	open_policy_function open_policy = (open_policy_function)GetProcAddress(advapi, "LsaOpenPolicy");
	open_account_function open_account = (open_account_function)GetProcAddress(advapi, "LsaOpenAccount");
	account_privileges_function account_privileges =
	    (account_privileges_function)GetProcAddress(advapi, "LsaEnumeratePrivilegesOfAccount");
	lsa_free_function lsa_free = (lsa_free_function)GetProcAddress(advapi, "LsaFreeMemory");
	lsa_close_function lsa_close = (lsa_close_function)GetProcAddress(advapi, "LsaClose");
	OBJECT_ATTRIBUTES attributes;
	LSA_HANDLE policy, account;
	LUID change_notify;
	int index;
	DWORD privilege;

	/* All users of a default installation have this one, by the group Everyone. */
	if (LookupPrivilegeValueA(NULL, "SeChangeNotifyPrivilege", &change_notify))
		add_privilege(parts, change_notify, SE_PRIVILEGE_ENABLED | SE_PRIVILEGE_ENABLED_BY_DEFAULT);
	if (open_policy == NULL || open_account == NULL || account_privileges == NULL ||
	    lsa_free == NULL || lsa_close == NULL)
		return;
	memset(&attributes, 0, sizeof(attributes));
	attributes.Length = sizeof(attributes);
	if (open_policy(NULL, &attributes, POLICY_VIEW_LOCAL_INFORMATION | POLICY_LOOKUP_NAMES, &policy) < 0)
		return;
	for (index = -1; index < parts->group_count; index++) {
		PRIVILEGE_SET *set = NULL;

		if (open_account(policy, index < 0 ? user : (PSID)parts->sids[index], ACCOUNT_VIEW, &account) < 0)
			continue;
		if (account_privileges(account, &set) >= 0 && set != NULL) {
			for (privilege = 0; privilege < set->PrivilegeCount; privilege++)
				add_privilege(parts, set->Privilege[privilege].Luid, 0);
			lsa_free(set);
		}
		lsa_close(account);
	}
	lsa_close(policy);
}

/* 1 if the account can log on now. */
static int
account_is_usable(const wchar_t *name, DWORD *primary_group)
{
	USER_INFO_3 *info = NULL;
	int usable;

	if (NetUserGetInfo(NULL, (LPWSTR)name, 3, (LPBYTE *)&info) != NERR_Success || info == NULL)
		return 0;
	usable = !(info->usri3_flags & (UF_ACCOUNTDISABLE | UF_LOCKOUT)) &&
	    (info->usri3_acct_expires == TIMEQ_FOREVER || info->usri3_acct_expires > (DWORD)time(NULL));
	*primary_group = info->usri3_primary_group_id;
	NetApiBufferFree(info);
	return usable;
}

static void
add_account_groups(struct token_parts *parts, const wchar_t *name, PSID user, DWORD primary_group)
{
	const DWORD enabled = SE_GROUP_MANDATORY | SE_GROUP_ENABLED | SE_GROUP_ENABLED_BY_DEFAULT;
	BYTE sid[SID_SIZE], administrators[SID_SIZE];
	GROUP_USERS_INFO_0 *global = NULL;
	LOCALGROUP_USERS_INFO_0 *local = NULL;
	DWORD count = 0, total = 0, index;
	LUID logon;

	/* The primary group is in the domain of the account: first in the list. */
	CopySid(sizeof(sid), (PSID)sid, user);
	*GetSidSubAuthority((PSID)sid, *GetSidSubAuthorityCount((PSID)sid) - 1) = primary_group;
	add_group(parts, (PSID)sid, enabled);

	if (NetUserGetGroups(NULL, (LPWSTR)name, 0, (LPBYTE *)&global, (DWORD)-1, &count, &total) ==
	    NERR_Success && global != NULL) {
		for (index = 0; index < count; index++)
			add_named_group(parts, global[index].grui0_name, enabled);
		NetApiBufferFree(global);
	}
	count = 0;
	if (NetUserGetLocalGroups(NULL, (LPWSTR)name, 0, LG_INCLUDE_INDIRECT, (LPBYTE *)&local,
	    (DWORD)-1, &count, &total) == NERR_Success && local != NULL) {
		for (index = 0; index < count; index++)
			add_named_group(parts, local[index].lgrui0_name, enabled);
		NetApiBufferFree(local);
	} else
		add_local_groups_by_members(parts, user, enabled);

	InitializeSid((PSID)administrators, (PSID_IDENTIFIER_AUTHORITY)&nt_authority, 2);
	*GetSidSubAuthority((PSID)administrators, 0) = SECURITY_BUILTIN_DOMAIN_RID;
	*GetSidSubAuthority((PSID)administrators, 1) = DOMAIN_ALIAS_RID_ADMINS;
	for (index = 0; index < (DWORD)parts->group_count; index++) {
		if (EqualSid((PSID)parts->sids[index], (PSID)administrators)) {
			parts->attributes[index] |= SE_GROUP_OWNER;
			parts->administrator = (int)index + 1;
		}
	}

	add_well_known_group(parts, &world_authority, 1, SECURITY_WORLD_RID, 0, 0, enabled);
	add_well_known_group(parts, &local_authority, 1, SECURITY_LOCAL_RID, 0, 0, enabled);
	add_well_known_group(parts, &nt_authority, 1, SECURITY_INTERACTIVE_RID, 0, 0, enabled);
	if (AllocateLocallyUniqueId(&logon))
		add_well_known_group(parts, &nt_authority, 3, SECURITY_LOGON_IDS_RID, logon.HighPart,
		    logon.LowPart, enabled | SE_GROUP_LOGON_ID);
}

static int
enable_create_token_privilege(void)
{
	TOKEN_PRIVILEGES privileges;
	HANDLE token;
	int enabled;

	if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token))
		return 0;
	privileges.PrivilegeCount = 1;
	privileges.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
	enabled = LookupPrivilegeValueA(NULL, "SeCreateTokenPrivilege", &privileges.Privileges[0].Luid) &&
	    AdjustTokenPrivileges(token, FALSE, &privileges, 0, NULL, NULL) &&
	    GetLastError() == ERROR_SUCCESS;
	CloseHandle(token);
	return enabled;
}

/* Returns a primary token for the local user, or NULL. */
HANDLE
nt31_create_user_token(const wchar_t *user)
{
	create_token_function create_token =
	    (create_token_function)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtCreateToken");
	const wchar_t *name = wcsrchr(user, L'\\');
	wchar_t domain[DNLEN + 1], computer[MAX_COMPUTERNAME_LENGTH + 1];
	DWORD sid_size = SID_SIZE, domain_size = ARRAYSIZE(domain), computer_size = ARRAYSIZE(computer);
	DWORD primary_group = 0, list_size;
	BYTE user_sid[SID_SIZE], system_sid[SID_SIZE], list_memory[256];
	struct token_parts *parts = NULL;
	TOKEN_GROUPS *groups = NULL;
	TOKEN_PRIVILEGES *privileges = NULL;
	SECURITY_QUALITY_OF_SERVICE quality = { sizeof(quality), SecurityImpersonation,
		SECURITY_STATIC_TRACKING, FALSE };
	OBJECT_ATTRIBUTES attributes = { sizeof(attributes), NULL, NULL, 0, NULL, &quality };
	TOKEN_USER token_user;
	TOKEN_OWNER owner;
	TOKEN_PRIMARY_GROUP primary;
	TOKEN_DEFAULT_DACL default_list;
	TOKEN_SOURCE source;
	LUID session = SYSTEM_LUID;
	LARGE_INTEGER expiry;
	SID_NAME_USE use;
	HANDLE token = NULL;
	NT_STATUS status;
	ACL *list = (ACL *)list_memory;
	int index;

	name = name != NULL ? name + 1 : user;
	if (create_token == NULL || !enable_create_token_privilege()) {
		error("user %ls: sshd can make a logon for public key authentication only as a "
		    "service of the system account; use password authentication", user);
		return NULL;
	}
	if (!LookupAccountNameW(NULL, user, (PSID)user_sid, &sid_size, domain, &domain_size, &use) ||
	    use != SidTypeUser || !GetComputerNameW(computer, &computer_size) ||
	    _wcsicmp(domain, computer) != 0) {
		error("user %ls: not a user account of this computer; an account of a domain "
		    "must use password authentication", user);
		return NULL;
	}
	if (!account_is_usable(name, &primary_group)) {
		error("user %ls: the account is disabled, locked or expired", user);
		return NULL;
	}
	parts = calloc(1, sizeof(*parts));
	if (parts == NULL)
		return NULL;
	add_account_groups(parts, name, (PSID)user_sid, primary_group);
	add_account_privileges(parts, (PSID)user_sid);

	groups = malloc(sizeof(DWORD) + parts->group_count * sizeof(SID_AND_ATTRIBUTES));
	privileges = malloc(sizeof(DWORD) + (parts->privilege_count + 1) * sizeof(LUID_AND_ATTRIBUTES));
	if (groups == NULL || privileges == NULL)
		goto done;
	groups->GroupCount = parts->group_count;
	for (index = 0; index < parts->group_count; index++) {
		groups->Groups[index].Sid = (PSID)parts->sids[index];
		groups->Groups[index].Attributes = parts->attributes[index];
	}
	privileges->PrivilegeCount = parts->privilege_count;
	memcpy(privileges->Privileges, parts->privileges, parts->privilege_count * sizeof(LUID_AND_ATTRIBUTES));

	token_user.User.Sid = (PSID)user_sid;
	token_user.User.Attributes = 0;
	/* As the system does: what an administrator makes belongs to the group. */
	owner.Owner = parts->administrator ? (PSID)parts->sids[parts->administrator - 1] : (PSID)user_sid;
	primary.PrimaryGroup = (PSID)parts->sids[0];

	InitializeSid((PSID)system_sid, (PSID_IDENTIFIER_AUTHORITY)&nt_authority, 1);
	*GetSidSubAuthority((PSID)system_sid, 0) = SECURITY_LOCAL_SYSTEM_RID;
	list_size = sizeof(ACL) + 2 * (sizeof(ACCESS_ALLOWED_ACE) - sizeof(DWORD)) +
	    GetLengthSid(owner.Owner) + GetLengthSid((PSID)system_sid);
	if (list_size > sizeof(list_memory) || !InitializeAcl(list, list_size, ACL_REVISION) ||
	    !AddAccessAllowedAce(list, ACL_REVISION, GENERIC_ALL, owner.Owner) ||
	    !AddAccessAllowedAce(list, ACL_REVISION, GENERIC_ALL, (PSID)system_sid))
		goto done;
	default_list.DefaultDacl = list;

	memcpy(source.SourceName, "sshd\0\0\0\0", TOKEN_SOURCE_LENGTH);
	AllocateLocallyUniqueId(&source.SourceIdentifier);
	expiry.LowPart = 0xFFFFFFFF;
	expiry.HighPart = 0x7FFFFFFF;

	status = create_token(&token, TOKEN_ALL_ACCESS, &attributes, TokenPrimary, &session, &expiry,
	    &token_user, groups, privileges, &owner, &primary, &default_list, &source);
	if (status < 0) {
		error("user %ls: NtCreateToken failed, status %08lx", user, status);
		token = NULL;
	}

done:
	free(groups);
	free(privileges);
	free(parts);
	return token;
}
