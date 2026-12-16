; Macro for the plug-in Link: a second name for a file in its directory
; (symbolic link, else hard link, else copy; see link.c). It sets the error
; flag if no name was made.
;
;   ${LinkMake} "C:\dir" "clang.exe" "i686-pc-windows-msvc-clang.exe"
!ifndef LINK_NSH_INCLUDED
!define LINK_NSH_INCLUDED

!macro _LinkMake DIRECTORY FILE NAME
  Push $0
  Link::Make '${DIRECTORY}' '${FILE}' '${NAME}'
  Pop $0
  StrCmp $0 "symbolic" +4
  StrCmp $0 "hard" +3
  StrCmp $0 "copy" +2
    SetErrors
  Pop $0
!macroend
!define LinkMake "!insertmacro _LinkMake"

!endif
