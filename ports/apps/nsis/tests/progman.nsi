; Test of the plug-in ProgMan, without an installer window. It needs the
; desktop of a user (the Program Manager, or the shell of a later system).
; Compile with -DTARGET=x86-unicode or -DTARGET=mips-unicode; with
; -DREMOVE the program removes the group again. The result is in
; progman-result.txt next to the program.
Target ${TARGET}
SetCompressor zlib
!include ProgMan.nsh
Name "NSIS ProgMan test"
!ifdef REMOVE
OutFile "progman-remove-${TARGET}.exe"
!else
OutFile "progman-${TARGET}.exe"
!endif
SilentInstall silent
RequestExecutionLevel user

Section
  FileOpen $9 "$EXEDIR\progman-result.txt" w
  ClearErrors
!ifdef REMOVE
  ${ProgManDeleteItem} "NSIS Test Group" "Test Item"
  IfErrors 0 +2
    FileWrite $9 "DeleteItem failed$\r$\n"
  ClearErrors
  ${ProgManDeleteGroup} "NSIS Test Group"
  IfErrors 0 +2
    FileWrite $9 "DeleteGroup failed$\r$\n"
!else
  ${ProgManCreateGroup} "NSIS Test Group"
  IfErrors 0 +2
    FileWrite $9 "CreateGroup failed$\r$\n"
  ClearErrors
  ${ProgManAddItem} "NSIS Test Group" "Test Item" "$SYSDIR\notepad.exe" "$SYSDIR\notepad.exe" 0
  IfErrors 0 +2
    FileWrite $9 "AddItem failed$\r$\n"
!endif
  FileWrite $9 "done$\r$\n"
  FileClose $9
SectionEnd
