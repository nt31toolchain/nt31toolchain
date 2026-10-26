; Additions of the OpenSSH port to its installer (ports/cmake/installer.nsi.in):
; the server as a service of the system. The option /SERVICE of the
; command line selects it, for an installation without questions (/S).
!include FileFunc.nsh
!include Sections.nsh

!macro PortSections
; The service of an older installation in this directory was stopped for
; the copy of the files. The service of another installation stays as it is.
Section "-Start an installed service again"
  nsExec::ExecToLog '"$INSTDIR\sshd-service.exe" start "$INSTDIR\sshd.exe"'
  Pop $0
SectionEnd

Section /o "Server as a service (sshd, starts with the system)" PortServiceSection
  nsExec::ExecToLog '"$INSTDIR\sshd-service.exe" install "$INSTDIR\sshd.exe"'
  Pop $0
  StrCmp $0 "0" installed
    MessageBox MB_OK|MB_ICONEXCLAMATION "The service was not installed (sshd-service: $0)."
    Goto service_done
installed:
  nsExec::ExecToLog '"$INSTDIR\sshd-service.exe" start'
  Pop $0
  StrCmp $0 "0" service_done
    MessageBox MB_OK|MB_ICONEXCLAMATION "The service was installed but did not start (sshd-service: $0)."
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
  IfFileExists "$INSTDIR\sshd-service.exe" 0 no_service_program
    nsExec::ExecToLog '"$INSTDIR\sshd-service.exe" stop "$INSTDIR\sshd.exe"'
    Pop $0
no_service_program:
!macroend

!macro PortUninstall
  nsExec::ExecToLog '"$INSTDIR\sshd-service.exe" remove "$INSTDIR\sshd.exe"'
  Pop $0
!macroend
