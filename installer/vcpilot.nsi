; Installs for the current user only, so it needs no administrator rights.
; Build: makensis /DBIN=<folder with the programs> /DOUT=<installer> vcpilot.nsi

!include MUI2.nsh

!define VERSION 0.1.0
!define RUN_KEY "Software\Microsoft\Windows\CurrentVersion\Run"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\vcpilot"

Unicode true
Name "vcpilot"
OutFile "${OUT}"
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\Programs\vcpilot"
SetCompressor /SOLID lzma

!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE English

!macro StopAgent
  ${If} ${FileExists} "$INSTDIR\vcpilot-agent.exe"
    ExecWait '"$INSTDIR\vcpilot-agent.exe" --quit'
  ${EndIf}
!macroend

Section
  !insertmacro StopAgent
  SetOutPath "$INSTDIR"
  File "${BIN}\vcpilot.exe"
  File "${BIN}\vcpilot-agent.exe"
  WriteUninstaller "$INSTDIR\uninstall.exe"

  WriteRegStr HKCU "${RUN_KEY}" "vcpilot" '"$INSTDIR\vcpilot-agent.exe"'
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "vcpilot"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "Publisher" "Sinco"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoRepair" 1

  Exec '"$INSTDIR\vcpilot-agent.exe"'
SectionEnd

Section Uninstall
  !insertmacro StopAgent
  DeleteRegValue HKCU "${RUN_KEY}" "vcpilot"
  DeleteRegKey HKCU "${UNINSTALL_KEY}"
  Delete "$INSTDIR\vcpilot.exe"
  Delete "$INSTDIR\vcpilot-agent.exe"
  Delete "$INSTDIR\uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$LOCALAPPDATA\vcpilot\agent.log"
  Delete "$LOCALAPPDATA\vcpilot\brightness.txt"
  RMDir "$LOCALAPPDATA\vcpilot"
SectionEnd
