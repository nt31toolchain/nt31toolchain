; Macros for the plug-in ProgMan: groups and items of the Program Manager
; (Windows NT 3.x), which later systems show as Start menu folders.
; Each macro sets the error flag if the command failed.
;
;   ${ProgManCreateGroup} "Group"
;   ${ProgManAddItem} "Group" "Title" "C:\dir\app.exe" "C:\dir\app.exe" 0
;                      (command line, icon file, icon index)
;   ${ProgManDeleteItem} "Group" "Title"
;   ${ProgManDeleteGroup} "Group"
!ifndef PROGMAN_NSH_INCLUDED
!define PROGMAN_NSH_INCLUDED

!macro _ProgManExecute COMMANDS
  Push $0
  ProgMan::Execute '${COMMANDS}'
  Pop $0
  StrCmp $0 "ok" +2
    SetErrors
  Pop $0
!macroend

!macro _ProgManCreateGroup GROUP
  !insertmacro _ProgManExecute '[CreateGroup("${GROUP}")][ShowGroup("${GROUP}",1)]'
!macroend
!define ProgManCreateGroup "!insertmacro _ProgManCreateGroup"

; The item is added to the group that is made active here. An item with
; this title from an installation before is removed first; that command
; fails if there is none, thus its result is not used.
!macro _ProgManAddItem GROUP TITLE COMMAND ICONFILE ICONINDEX
  ProgMan::Execute '[CreateGroup("${GROUP}")][DeleteItem("${TITLE}")]'
  Exch $0
  Pop $0
  !insertmacro _ProgManExecute '[CreateGroup("${GROUP}")][AddItem("${COMMAND}","${TITLE}","${ICONFILE}",${ICONINDEX})]'
!macroend
!define ProgManAddItem "!insertmacro _ProgManAddItem"

!macro _ProgManDeleteItem GROUP TITLE
  !insertmacro _ProgManExecute '[ShowGroup("${GROUP}",1)][DeleteItem("${TITLE}")]'
!macroend
!define ProgManDeleteItem "!insertmacro _ProgManDeleteItem"

!macro _ProgManDeleteGroup GROUP
  !insertmacro _ProgManExecute '[DeleteGroup("${GROUP}")]'
!macroend
!define ProgManDeleteGroup "!insertmacro _ProgManDeleteGroup"

!endif
