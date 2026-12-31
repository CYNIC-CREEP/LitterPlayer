; Installs a candidate player per user. Windows retains control of UserChoice.
!define LP_PROGID "LitterPlayer.Video"
!define LP_APP "Software\Classes\Applications\LitterPlayer.exe"
!define LP_CAP "Software\LitterPlayer\Capabilities"
!define LP_CLASS "Software\Classes\${LP_PROGID}"

!macro OfferExtension ext
    WriteRegStr HKCU "${LP_APP}\SupportedTypes" ".${ext}" ""
    WriteRegStr HKCU "${LP_CAP}\FileAssociations" ".${ext}" "${LP_PROGID}"
    WriteRegStr HKCU "Software\Classes\.${ext}\OpenWithProgids" "${LP_PROGID}" ""
!macroend
!macro WithdrawExtension ext
    DeleteRegValue HKCU "Software\Classes\.${ext}\OpenWithProgids" "${LP_PROGID}"
    DeleteRegKey /ifempty HKCU "Software\Classes\.${ext}\OpenWithProgids"
    DeleteRegKey /ifempty HKCU "Software\Classes\.${ext}"
!macroend
!macro RegisterPlayer
    WriteRegStr HKCU "${LP_CLASS}" "" "LitterPlayer Video"
    WriteRegStr HKCU "${LP_CLASS}\Application" "ApplicationName" "LitterPlayer"
    WriteRegStr HKCU "${LP_CLASS}\Application" "ApplicationIcon" '"$INSTDIR\LitterPlayer.exe",0'
    WriteRegStr HKCU "${LP_CLASS}\DefaultIcon" "" '"$INSTDIR\LitterPlayer.exe",0'
    WriteRegStr HKCU "${LP_CLASS}\shell\open\command" "" '"$INSTDIR\LitterPlayer.exe" "%1"'
    WriteRegStr HKCU "${LP_APP}" "FriendlyAppName" "LitterPlayer"
    WriteRegStr HKCU "${LP_APP}\DefaultIcon" "" '"$INSTDIR\LitterPlayer.exe",0'
    WriteRegStr HKCU "${LP_APP}\shell\open\command" "" '"$INSTDIR\LitterPlayer.exe" "%1"'
    WriteRegStr HKCU "${LP_CAP}" "ApplicationName" "LitterPlayer"
    WriteRegStr HKCU "${LP_CAP}" "ApplicationDescription" "本地视频与屏幕录制播放"
    WriteRegStr HKCU "${LP_CAP}" "ApplicationIcon" '"$INSTDIR\LitterPlayer.exe",0'
    !insertmacro EachVideoFormat OfferExtension
    WriteRegStr HKCU "Software\RegisteredApplications" "LitterPlayer" "${LP_CAP}"
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
!macroend

!macro UnregisterPlayer
    ReadRegStr $2 HKCU "${LP_CLASS}\shell\open\command" ""
    StrCmp $2 '"$INSTDIR\LitterPlayer.exe" "%1"' 0 keepOtherInstall
    !insertmacro EachVideoFormat WithdrawExtension
    DeleteRegKey HKCU "${LP_CLASS}"
    ReadRegStr $2 HKCU "${LP_APP}\shell\open\command" ""
    StrCmp $2 '"$INSTDIR\LitterPlayer.exe" "%1"' 0 +2
    DeleteRegKey HKCU "${LP_APP}"
    DeleteRegValue HKCU "Software\RegisteredApplications" "LitterPlayer"
    DeleteRegKey HKCU "${LP_CAP}"
    DeleteRegKey /ifempty HKCU "Software\LitterPlayer"
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
    keepOtherInstall:
!macroend
