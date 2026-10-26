#include "sqlite3.h"
#include <stdio.h>

typedef unsigned long DWORD;
typedef int BOOL;
typedef void *HANDLE;
#define STD_OUTPUT_HANDLE ((DWORD)-11)
__declspec(dllimport) HANDLE __attribute__((stdcall)) GetStdHandle(DWORD);
__declspec(dllimport) BOOL __attribute__((stdcall))
WriteFile(HANDLE, const void *, DWORD, DWORD *, void *);

static void rawlog(const char *s) {
  DWORD n, len = 0;
  while (s[len])
    len++;
  WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), s, len, &n, 0);
}

static int callback(void *notUsed, int argc, char **argv, char **colName) {
  (void)notUsed;
  for (int i = 0; i < argc; i++) {
    printf("  %s = %s\n", colName[i], argv[i] ? argv[i] : "NULL");
  }
  printf("  --\n");
  return 0;
}

int main(void) {
  sqlite3 *db;
  char *errMsg = 0;
  int rc;

  printf("nt31_toolchain SQLite test (mipsel-windows-msvc)\n");
  printf("sqlite3_libversion: %s\n", sqlite3_libversion());

  remove("C:\\test.db");
  rc = sqlite3_open("C:\\test.db", &db);
  if (rc != SQLITE_OK) {
    printf("Cannot open database: %s\n", sqlite3_errmsg(db));
    return 1;
  }
  printf("database opened\n");

  rc = sqlite3_exec(db,
                    "CREATE TABLE IF NOT EXISTS t(id INTEGER PRIMARY KEY, "
                    "name TEXT)",
                    0, 0, &errMsg);
  if (rc != SQLITE_OK) {
    printf("CREATE TABLE failed: %s\n", errMsg);
    sqlite3_free(errMsg);
    return 1;
  }
  printf("table created\n");

  sqlite3_exec(db,
              "INSERT INTO t(name) VALUES "
              "('hello from mipsel-windows-msvc')",
              0, 0, &errMsg);
  sqlite3_exec(db, "INSERT INTO t(name) VALUES ('nt31_toolchain')", 0, 0,
              &errMsg);
  printf("rows inserted\n");

  printf("query results:\n");
  rc = sqlite3_exec(db, "SELECT id, name FROM t", callback, 0, &errMsg);
  if (rc != SQLITE_OK) {
    printf("SELECT failed: %s\n", errMsg);
    sqlite3_free(errMsg);
  }

  sqlite3_close(db);
  printf("done.\n");
  return 42;
}
