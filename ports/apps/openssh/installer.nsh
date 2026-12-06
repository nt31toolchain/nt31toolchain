; Additions of the OpenSSH port to its installer (ports/cmake/installer.nsi.in):
; the server as a service of the system, and equal processor time for the
; programs in the background. The options /SERVICE and /TASKING of the
; command line select them, for an installation without questions (/S).
!include FileFunc.nsh
!include Sections.nsh

!macro PortSections
; Starts the service that PortBeforeFiles stopped again; the service of
; another installation stays as it is.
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

; The Tasking option of the System applet; the system reads it at its next start
Section /o "Foreground and background programs equally responsive" PortTaskingSection
  WriteRegDWORD HKLM "SYSTEM\CurrentControlSet\Control\PriorityControl" \
    "Win32PrioritySeparation" 0
SectionEnd
!macroend

!macro PortInit
  ${GetParameters} $1
  ClearErrors
  ${GetOptions} $1 "/SERVICE" $2
  IfErrors no_service_option
    !insertmacro SelectSection ${PortServiceSection}
no_service_option:
  ClearErrors
  ${GetOptions} $1 "/TASKING" $2
  IfErrors no_tasking_option
    !insertmacro SelectSection ${PortTaskingSection}
no_tasking_option:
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
