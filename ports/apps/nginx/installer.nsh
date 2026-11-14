; Additions of the nginx port to its installer (ports/cmake/installer.nsi.in):
; nginx as a service of the system. The option /SERVICE of the command line
; selects it, for an installation without questions (/S).
!include FileFunc.nsh
!include Sections.nsh

!macro PortSections
; The service of an older installation in this directory was stopped for
; the copy of the files. The service of another installation stays as it is.
Section "-Start an installed service again"
  nsExec::ExecToLog '"$INSTDIR\nginx-service.exe" start "$INSTDIR\nginx-service.exe"'
  Pop $0
SectionEnd

Section /o "nginx as a service (starts with the system)" PortServiceSection
  nsExec::ExecToLog '"$INSTDIR\nginx-service.exe" install'
  Pop $0
  StrCmp $0 "0" installed
    MessageBox MB_OK|MB_ICONEXCLAMATION "The service was not installed (nginx-service: $0)."
    Goto service_done
installed:
  nsExec::ExecToLog '"$INSTDIR\nginx-service.exe" start'
  Pop $0
  StrCmp $0 "0" service_done
    MessageBox MB_OK|MB_ICONEXCLAMATION "The service was installed but did not start (nginx-service: $0)."
service_done:
SectionEnd
!macroend

!macro PortInit
  ${GetParameters} $1
  ClearErrors
  ${GetOptions} $1 "/SERVICE" $2
  IfErrors no_service_option
    !insertmacro SelectSection ${PortServiceSection}
no_service_option:
!macroend

!macro PortBeforeFiles
  IfFileExists "$INSTDIR\nginx-service.exe" 0 no_service_program
    nsExec::ExecToLog '"$INSTDIR\nginx-service.exe" stop "$INSTDIR\nginx-service.exe"'
    Pop $0
no_service_program:
!macroend

!macro PortUninstall
  nsExec::ExecToLog '"$INSTDIR\nginx-service.exe" remove "$INSTDIR\nginx-service.exe"'
  Pop $0
!macroend
