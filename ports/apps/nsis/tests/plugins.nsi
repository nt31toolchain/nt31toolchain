; Test of the installer stub and the plug-ins System and nsExec, without
; a window. Compile with -DTARGET=x86-unicode, -DTARGET=mips-unicode or
; -DTARGET=ppc-unicode and run the result: it writes plugins-result.txt next
; to itself. The content must be the same as plugins-expected.txt.
Target ${TARGET}
SetCompressor zlib
Name "NSIS plug-in test"
OutFile "plugins-${TARGET}.exe"
SilentInstall silent
RequestExecutionLevel user

Section
  FileOpen $9 "$EXEDIR\plugins-result.txt" w

  System::Call 'kernel32::MulDiv(i 6, i 70, i 10) i .r1'
  FileWrite $9 "MulDiv: $1$\r$\n"

  ; More arguments than the registers hold, C calling convention.
  System::Call 'user32::wsprintfW(w .r4, w "%d-%d-%d-%d-%d-%d-%d", i 1, i 2, i 3, i 4, i 5, i 6, i 7) i .r5 ? c'
  FileWrite $9 "wsprintf: $4 ($5)$\r$\n"

  ; A string result and a string argument.
  System::Call 'kernel32::lstrlenW(w "twelve chars") i .r1'
  FileWrite $9 "lstrlen: $1$\r$\n"
  System::Call 'kernel32::GetWindowsDirectoryW(w .r2, i 260) i .r3'
  StrLen $1 $2
  IntCmp $1 $3 0 +2 +2
    FileWrite $9 "GetWindowsDirectory: length ok$\r$\n"

  ; A 64-bit argument. The function gives a structure of 64 bits: in the
  ; registers on x86, on MIPS and PowerPC through a pointer that is the first
  ; argument (the 64-bit argument then needs the two words at an even
  ; position).
!if "${TARGET}" != "x86-unicode"
  System::Call 'ntdll::RtlExtendedIntegerMultiply(*l .r7, l 5000000000, i 3)'
!else
  System::Call 'ntdll::RtlExtendedIntegerMultiply(l 5000000000, i 3) l .r7'
!endif
  FileWrite $9 "64-bit: $7$\r$\n"
  System::Int64Op 3000000000 * 4
  Pop $6
  FileWrite $9 "Int64Op: $6$\r$\n"

  ; The error code of the system.
  System::Call 'kernel32::DeleteFileW(w "$EXEDIR\no such file.zzz") i .r1 ? e'
  Pop $2
  FileWrite $9 "DeleteFile: $1 error $2$\r$\n"

  ; A structure.
  System::Call '*(i 11, i 22, &w16 "text") p .r0'
  System::Call '*$0(i .r1, i .r2, &w16 .r3)'
  System::Free $0
  FileWrite $9 "structure: $1 $2 $3$\r$\n"

  nsExec::ExecToStack 'cmd.exe /c echo hello from cmd'
  Pop $0
  Pop $1
  StrCpy $1 $1 14
  FileWrite $9 "nsExec: $0 $1$\r$\n"

  ; Installer functions: files, registry, integer and string operations.
  SetOutPath "$EXEDIR\plugins-test-dir"
  File "plugins.nsi"
  IfFileExists "$EXEDIR\plugins-test-dir\plugins.nsi" 0 +2
    FileWrite $9 "File: extracted$\r$\n"
  Delete "$EXEDIR\plugins-test-dir\plugins.nsi"
  SetOutPath "$EXEDIR"
  RMDir "$EXEDIR\plugins-test-dir"
  IfFileExists "$EXEDIR\plugins-test-dir\*.*" +2 0
    FileWrite $9 "RMDir: removed$\r$\n"
  WriteRegStr HKCU "Software\NSIS plug-in test" "Value" "registry text"
  ReadRegStr $1 HKCU "Software\NSIS plug-in test" "Value"
  DeleteRegKey HKCU "Software\NSIS plug-in test"
  FileWrite $9 "registry: $1$\r$\n"
  IntOp $1 1000 * 1000
  IntOp $1 $1 / 7
  FileWrite $9 "IntOp: $1$\r$\n"

  FileClose $9
SectionEnd
