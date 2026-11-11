; Additions of the VNC port to its installer (ports/cmake/installer.nsi.in):
; the server can start at the logon of a user, from the group "Startup" of
; the Program Manager (the Startup folder of later systems). A page then
; asks for the password, the port and the poll interval; they are on the
; command line of the item. The options /STARTUP, /PASSWORD=, /PORT= and
; /POLL= of the command line select and set it, for an installation without
; questions (/S).
!include FileFunc.nsh
!include nsDialogs.nsh
!include LogicLib.nsh
!include Sections.nsh

Var VncPassword
Var VncPort
Var VncPoll
Var VncPasswordField
Var VncPortField
Var VncPollField

!macro PortSections
Section /o "Start the server at logon (group Startup)" PortStartupSection
  ${If} $VncPassword == ""
    MessageBox MB_OK|MB_ICONEXCLAMATION "No item was made in the group Startup: the server needs a password." /SD IDOK
    Return
  ${EndIf}
  GetFullPathName /SHORT $1 "$INSTDIR\nt31vnc.exe"
  GetFullPathName /SHORT $3 "$INSTDIR"
  ProgMan::Execute '[CreateGroup("Startup")][DeleteItem("${NAME}")]'
  Pop $0
  ; The last argument of AddItem: start minimized.
  ProgMan::Execute '[CreateGroup("Startup")][AddItem("$1 -passwd $VncPassword -rfbport $VncPort -poll $VncPoll","${NAME}","$1",0,-1,-1,"$3",0,1)]'
  Pop $0
  ${If} $0 != "ok"
    MessageBox MB_OK|MB_ICONEXCLAMATION "No item was made in the group Startup ($0)." /SD IDOK
  ${EndIf}
SectionEnd

Function VncOptionsPage
  ${IfNot} ${SectionIsSelected} ${PortStartupSection}
    Abort
  ${EndIf}
  !insertmacro MUI_HEADER_TEXT "Server options" "The server starts with these options at logon."
  nsDialogs::Create 1018
  Pop $0
  ${If} $0 == error
    Abort
  ${EndIf}
  ${NSD_CreateLabel} 0 0 100% 10u "Password (VNC uses the first 8 characters):"
  Pop $0
  ${NSD_CreatePassword} 0 12u 50% 12u $VncPassword
  Pop $VncPasswordField
  ${NSD_CreateLabel} 0 32u 100% 10u "Port:"
  Pop $0
  ${NSD_CreateNumber} 0 44u 25% 12u $VncPort
  Pop $VncPortField
  ${NSD_CreateLabel} 0 64u 100% 10u "Interval of the screen poll (milliseconds):"
  Pop $0
  ${NSD_CreateNumber} 0 76u 25% 12u $VncPoll
  Pop $VncPollField
  nsDialogs::Show
FunctionEnd

Function VncOptionsLeave
  ${NSD_GetText} $VncPasswordField $VncPassword
  ${NSD_GetText} $VncPortField $VncPort
  ${NSD_GetText} $VncPollField $VncPoll
  ${If} $VncPassword == ""
    MessageBox MB_OK|MB_ICONEXCLAMATION "The server needs a password."
    Abort
  ${EndIf}
  ; The Program Manager command and the arguments of the server end at
  ; these characters.
  StrCpy $0 0
  ${Do}
    StrCpy $1 $VncPassword 1 $0
    ${If} $1 == ""
      ${Break}
    ${EndIf}
    ${If} $1 == " "
    ${OrIf} $1 == '"'
    ${OrIf} $1 == ")"
    ${OrIf} $1 == "]"
      MessageBox MB_OK|MB_ICONEXCLAMATION 'The password must not contain spaces or the characters " ) ].'
      Abort
    ${EndIf}
    IntOp $0 $0 + 1
  ${Loop}
  ${If} $VncPort == ""
    StrCpy $VncPort 5900
  ${EndIf}
  ${If} $VncPoll == ""
    StrCpy $VncPoll 200
  ${EndIf}
FunctionEnd
!macroend

!macro PortPages
Page custom VncOptionsPage VncOptionsLeave
!macroend

!macro PortInit
  StrCpy $VncPort 5900
  StrCpy $VncPoll 200
  ${GetParameters} $1
  ClearErrors
  ${GetOptions} $1 "/STARTUP" $2
  ${IfNot} ${Errors}
    !insertmacro SelectSection ${PortStartupSection}
  ${EndIf}
  ClearErrors
  ${GetOptions} $1 "/PASSWORD=" $2
  ${IfNot} ${Errors}
    StrCpy $VncPassword $2
  ${EndIf}
  ClearErrors
  ${GetOptions} $1 "/PORT=" $2
  ${IfNot} ${Errors}
    StrCpy $VncPort $2
  ${EndIf}
  ClearErrors
  ${GetOptions} $1 "/POLL=" $2
  ${IfNot} ${Errors}
    StrCpy $VncPoll $2
  ${EndIf}
!macroend

!macro PortBeforeFiles
  IfFileExists "$INSTDIR\nt31vnc.exe" 0 no_server
    nsExec::Exec '"$INSTDIR\nt31vnc.exe" -stop'
    Pop $0
no_server:
!macroend

!macro PortUninstall
  nsExec::Exec '"$INSTDIR\nt31vnc.exe" -stop'
  Pop $0
  ProgMan::Execute '[ShowGroup("Startup",1)][DeleteItem("${NAME}")]'
  Pop $0
!macroend
