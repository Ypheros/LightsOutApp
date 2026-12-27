; Installs lightsout for the current user; no administrator rights needed.
Unicode true
!include MUI2.nsh
!include Sections.nsh

!define VERSION "1.1.0"
!define RUN_KEY "Software\Microsoft\Windows\CurrentVersion\Run"
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\lightsout"

Name "lightsout"
OutFile "lightsout-setup.exe"
BrandingText "lightsout ${VERSION}"
InstallDir "$LOCALAPPDATA\Programs\lightsout"
InstallDirRegKey HKCU "${UNINST_KEY}" "InstallLocation"
RequestExecutionLevel user
SetCompressor /SOLID lzma
ManifestDPIAware true
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "lightsout"
VIAddVersionKey "FileDescription" "lightsout installer"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" ""

!define MUI_ICON "lightsout.ico"
!define MUI_UNICON "lightsout.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "installer-side.bmp"
!define MUI_COMPONENTSPAGE_SMALLDESC
!define MUI_COMPONENTSPAGE_TEXT_TOP "Choose where you want lightsout to appear. You can change this later in the lightsout settings."
!define MUI_FINISHPAGE_TITLE "lightsout is installed"
!define MUI_FINISHPAGE_TEXT "Click a lightsout icon to turn off your monitors. Move the mouse or press a key to turn them back on.$\r$\n$\r$\nTo add or remove icons later, right-click the icon near the clock and choose Settings, or find lightsout under Installed apps in Windows Settings and choose Modify."

!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

; Close a running tray icon so that its .exe can be replaced or deleted.
!macro CloseTray
  StrCpy $1 0
  ${Do}
    FindWindow $0 "LightsoutTray"
    ${If} $0 = 0
    ${OrIf} $1 > 20
      ${Break}
    ${EndIf}
    SendMessage $0 ${WM_CLOSE} 0 0 /TIMEOUT=1000
    Sleep 200
    IntOp $1 $1 + 1
  ${Loop}
  Sleep 300
!macroend

Section "lightsout (required)" SecApp
  SectionIn RO
  !insertmacro CloseTray
  SetOutPath "$INSTDIR"
  File "lightsout.exe"
  WriteUninstaller "$INSTDIR\uninstall.exe"
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayName" "lightsout"
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayIcon" "$INSTDIR\lightsout.exe"
  WriteRegStr HKCU "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINST_KEY}" "ModifyPath" '"$INSTDIR\lightsout.exe" /settings'
  WriteRegStr HKCU "${UNINST_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr HKCU "${UNINST_KEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
  WriteRegDWORD HKCU "${UNINST_KEY}" "NoRepair" 1
SectionEnd

Section /o "Desktop icon" SecDesktop
SectionEnd

Section "Start menu icon" SecStart
SectionEnd

Section "Icon near the clock" SecTray
SectionEnd

; Runs last: adds the chosen icons and removes the ones not chosen.
Section "-icons"
  ${If} ${SectionIsSelected} ${SecDesktop}
    CreateShortcut "$DESKTOP\lightsout.lnk" "$INSTDIR\lightsout.exe" "" "" "" "" "" "Turn off the monitors"
  ${Else}
    Delete "$DESKTOP\lightsout.lnk"
  ${EndIf}
  ${If} ${SectionIsSelected} ${SecStart}
    CreateShortcut "$SMPROGRAMS\lightsout.lnk" "$INSTDIR\lightsout.exe" "" "" "" "" "" "Turn off the monitors"
  ${Else}
    Delete "$SMPROGRAMS\lightsout.lnk"
  ${EndIf}
  ${If} ${SectionIsSelected} ${SecTray}
    WriteRegStr HKCU "${RUN_KEY}" "lightsout" '"$INSTDIR\lightsout.exe" /tray'
    Exec '"$INSTDIR\lightsout.exe" /tray'
  ${Else}
    DeleteRegValue HKCU "${RUN_KEY}" "lightsout"
  ${EndIf}
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecApp} "The app itself."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} "Adds a lightsout icon to your desktop."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecStart} "Adds lightsout to the apps in the Start menu."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecTray} "Shows a lightsout icon in the system tray, and starts it when you sign in."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; When lightsout is already installed, start from the icons it has now.
Function .onInit
  ReadRegStr $0 HKCU "${UNINST_KEY}" "UninstallString"
  ${If} $0 != ""
    ${If} ${FileExists} "$DESKTOP\lightsout.lnk"
      !insertmacro SelectSection ${SecDesktop}
    ${EndIf}
    ${IfNot} ${FileExists} "$SMPROGRAMS\lightsout.lnk"
      !insertmacro UnselectSection ${SecStart}
    ${EndIf}
    ReadRegStr $0 HKCU "${RUN_KEY}" "lightsout"
    ${If} $0 == ""
      !insertmacro UnselectSection ${SecTray}
    ${EndIf}
  ${EndIf}
FunctionEnd

Section "Uninstall"
  !insertmacro CloseTray
  Delete "$DESKTOP\lightsout.lnk"
  Delete "$SMPROGRAMS\lightsout.lnk"
  DeleteRegValue HKCU "${RUN_KEY}" "lightsout"
  Delete "$INSTDIR\lightsout.exe"
  Delete "$INSTDIR\uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKCU "${UNINST_KEY}"
SectionEnd
