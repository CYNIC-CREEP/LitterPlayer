Unicode True
Name "LitterPlayer"
RequestExecutionLevel user
SilentInstall silent
OutFile "..\build\RegisterInstalled.exe"
Icon "..\assets\app.ico"
!include "..\build\formats.nsh"
!include "associations.nsh"

; For existing installations that predate file associations. Never register a build tree.
Section
    SetShellVarContext current
    SetRegView 64
    ReadRegStr $INSTDIR HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LitterPlayer" "InstallLocation"
    StrCmp $INSTDIR "$LOCALAPPDATA\Programs\LitterPlayer" 0 fail
    IfFileExists "$INSTDIR\LitterPlayer.exe" 0 fail
    IfFileExists "$INSTDIR\Uninstall.exe" 0 fail
    ClearErrors
    !insertmacro RegisterPlayer
    IfErrors fail
    SetErrorLevel 0
    Quit
    fail:
    SetErrorLevel 1
SectionEnd
