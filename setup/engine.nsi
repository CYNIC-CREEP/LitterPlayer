Unicode True
!include "LogicLib.nsh"
!include "FileFunc.nsh"
!include "..\build\formats.nsh"
!include "associations.nsh"
Name "LitterPlayer"
Icon "..\assets\app.ico"
UninstallIcon "..\assets\app.ico"
OutFile "..\build\install-core.exe"
RequestExecutionLevel user
SilentInstall silent
SilentUnInstall silent
InstallDir "$LOCALAPPDATA\Programs\LitterPlayer"
SetCompressor /SOLID zlib
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\LitterPlayer"
VIProductVersion "${NUM}"
VIAddVersionKey /LANG=1033 "ProductName" "LitterPlayer"
VIAddVersionKey /LANG=1033 "FileDescription" "LitterPlayer"
VIAddVersionKey /LANG=1033 "FileVersion" "${VER}"
VIAddVersionKey /LANG=1033 "ProductVersion" "${VER}"
VIAddVersionKey /LANG=1033 "LegalCopyright" "LitterPlayer"
Section
    SetRegView 64
    SetShellVarContext current
    SetOutPath "$INSTDIR"
    SetOverwrite on
    ClearErrors
    File /r "..\${STAGE}\*"
    File "..\build\Maintenance.exe"
    IfErrors failure
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    WriteRegStr HKCU "${KEY}" "DisplayName" "LitterPlayer"
    WriteRegStr HKCU "${KEY}" "DisplayVersion" "${VER}"
    WriteRegStr HKCU "${KEY}" "DisplayIcon" "$INSTDIR\LitterPlayer.exe"
    WriteRegStr HKCU "${KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${KEY}" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\" /confirm'
    WriteRegStr HKCU "${KEY}" "QuietUninstallString" '$\"$INSTDIR\Uninstall.exe$\" /S'
    WriteRegDWORD HKCU "${KEY}" "NoModify" 1
    WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
    !insertmacro RegisterPlayer
    IfErrors failure
    CreateShortCut "$SMPROGRAMS\LitterPlayer.lnk" "$INSTDIR\LitterPlayer.exe"
    ${GetParameters} $0
    ClearErrors
    ${GetOptions} "$0" "/desktop" $1
    IfErrors done
    CreateShortCut "$DESKTOP\LitterPlayer.lnk" "$INSTDIR\LitterPlayer.exe"
    Goto done
    failure:
    SetErrorLevel 2
    Quit
    done:
SectionEnd
Section "Uninstall"
    SetRegView 64
    SetShellVarContext current
    ${GetParameters} $0
    ClearErrors
    ${GetOptions} "$0" "/S" $1
    IfErrors 0 proceed
    StrCpy $1 1
    ExecWait '"$INSTDIR\Maintenance.exe"' $1
    StrCmp $1 0 proceed
    SetErrorLevel 1
    Quit
    proceed:
    ClearErrors
    Delete "$INSTDIR\LitterPlayer.exe"
    IfErrors blocked
    !include "..\build\remove-files.nsh"
    Delete "$INSTDIR\Maintenance.exe"
    Delete "$INSTDIR\Uninstall.exe"
    Delete "$DESKTOP\LitterPlayer.lnk"
    Delete "$SMPROGRAMS\LitterPlayer.lnk"
    !insertmacro UnregisterPlayer
    DeleteRegKey HKCU "${KEY}"
    RMDir "$INSTDIR"
    SetErrorLevel 0
    Quit
    blocked:
    SetErrorLevel 2
SectionEnd
