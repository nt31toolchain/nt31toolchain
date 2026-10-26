; Installer of "Old Moon" (the Pale Moon browser on Windows NT 3.51) for
; NSIS as built by ports/apps/nsis. port.cmake runs makensis with these
; definitions:
;   TARGET   x86-unicode or mips-unicode
;   STAGE    the directory with the files of the program (dist/palemoon)
;   OUTFILE  the installer to make
;   VERSION  the version text
;   ARCHNAME the processor name for the title (x86, MIPS)
;   ICON     the program icon
;
; The upstream installer scripts need plug-ins and system functions that
; this system does not have; this script does what an installation needs:
; the files, an entry for the removal, and a group of the Program Manager
; (the Start menu of later systems).
Target ${TARGET}
SetCompressor zlib
!include MUI2.nsh
!include ProgMan.nsh

!define NAME "Old Moon"
!define GROUP "Old Moon"
!define SETTINGS_KEY "Software\Old Moon"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Old Moon"

Name "${NAME} ${VERSION} (${ARCHNAME})"
OutFile "${OUTFILE}"
!define MUI_ICON "${ICON}"
!define MUI_UNICON "${ICON}"
; No InstallDir: .onInit gives the default, if neither the option /D nor an
; older installation gave a directory.
InstallDir ""
InstallDirRegKey HKLM "${SETTINGS_KEY}" "InstallDir"
RequestExecutionLevel admin
ShowInstDetails show

BrandingText "${NAME} ${VERSION} (${ARCHNAME})"

!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${STAGE}/license.txt"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

; Windows NT 3.x has no directory for programs: the default is a directory
; on the system drive, with a name that all programs can use.
Function .onInit
  StrCmp $INSTDIR "" 0 done
  StrCpy $INSTDIR "$PROGRAMFILES\${NAME}"
  ReadRegStr $0 HKLM "SOFTWARE\Microsoft\Windows NT\CurrentVersion" "CurrentVersion"
  StrCpy $0 $0 2
  StrCmp $0 "3." 0 done
  StrCpy $0 $WINDIR 2
  StrCpy $INSTDIR "$0\OLDMOON"
done:
FunctionEnd

Section "${NAME}"
  SetOutPath "$INSTDIR"
  File /r /x helper.exe "${STAGE}/*.*"
  CreateDirectory "$INSTDIR\uninstall"
  WriteUninstaller "$INSTDIR\uninstall\helper.exe"

  WriteRegStr HKLM "${SETTINGS_KEY}" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "${NAME} ${VERSION}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\palemoon.exe"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall\helper.exe"'

  ; The Program Manager takes a command without quotes: the short names.
  GetFullPathName /SHORT $1 "$INSTDIR\palemoon.exe"
  GetFullPathName /SHORT $2 "$INSTDIR\uninstall\helper.exe"
  ClearErrors
  ${ProgManCreateGroup} "${GROUP}"
  ${ProgManAddItem} "${GROUP}" "${NAME}" "$1" "$1" 0
  ${ProgManAddItem} "${GROUP}" "Remove ${NAME}" "$2" "$2" 0
  IfErrors 0 +2
    DetailPrint "No program group was made."
SectionEnd

Section "Uninstall"
  ; The removal program is in a directory of the program directory.
  GetFullPathName $0 "$INSTDIR\.."
  IfFileExists "$0\palemoon.exe" +3
    MessageBox MB_OK|MB_ICONSTOP "${NAME} was not found in $0."
    Abort
  ${ProgManDeleteGroup} "${GROUP}"
  DeleteRegKey HKLM "${UNINSTALL_KEY}"
  DeleteRegKey HKLM "${SETTINGS_KEY}"
  RMDir /r "$0"
SectionEnd
