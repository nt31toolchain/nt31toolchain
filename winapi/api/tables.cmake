# The tables of this directory, for the build of the library and of its
# tests.
#
# <table>:<name suffix of the generated files>:<header with the types of the table>
set(NT31_WINAPI_TABLES
  "base::nt31_winapi_shim_types.h"
  "ole:_ole:ole2.h"
  "shell:_shell:shellapi.h"
  "shlobj:_shlobj:shlobj.h"
  "uxtheme:_uxtheme:uxtheme.h"
  "dwmapi:_dwmapi:dwmapi.h"
  "user:_user:windows.h"
  "setupapi:_setupapi:setupapi.h"
  "usp10:_usp10:usp10.h"
  "imm:_imm:windows.h"
  "comctl:_comctl:commctrl.h"
  "lsa:_lsa:ntsecapi.h"
  "crypt:_crypt:wincrypt.h"
  "mpr:_mpr:winnetwk.h"
  "iphlpapi:_iphlpapi:iphlpapi.h"
  "dbghelp:_dbghelp:dbghelp.h"
  "powrprof:_powrprof:powrprof.h"
  "secur:_secur:security.h"
  "winhttp:_winhttp:winhttp.h")
