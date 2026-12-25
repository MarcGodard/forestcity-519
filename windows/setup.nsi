; Forest-City-Setup.exe: into the player's own folders, without admin rights, so that the game can update itself there. Made by scripts/package-windows.sh:
;   makensis -DVERSION=0.2 -DFOUR=0.2.0.0 -DFROM=<folder of the package> -DOUT=<file> -DSIZE=<KB> windows/setup.nsi
; The folder is fixed: it is ours alone, so the uninstaller may empty it, whatever updates have put there. Old one runs over it, too.
; Silent: Forest-City-Setup.exe /S [/DESKTOP], Uninstall.exe /S. Ends with 2 when the game runs, 3 when a newer one is there, 4 when it does not fit this Windows, 5 without room.
Unicode true
ManifestDPIAware true
ManifestSupportedOS all
RequestExecutionLevel user
AllowSkipFiles off
SetCompressor /SOLID lzma
!include MUI2.nsh
!include LogicLib.nsh
!include WinVer.nsh
!include x64.nsh
!include WordFunc.nsh
!include FileFunc.nsh
!define NAME "Forest City"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Forest City"
Name "${NAME}"
OutFile "${OUT}"
SpaceTexts none
BrandingText "forestcity519.ca"
VIProductVersion "${FOUR}"
VIAddVersionKey ProductName "${NAME}"
VIAddVersionKey ProductVersion "${VERSION}"
VIAddVersionKey FileVersion "${VERSION}"
VIAddVersionKey FileDescription "${NAME} Setup"
VIAddVersionKey CompanyName "forestcity519.ca"
VIAddVersionKey LegalCopyright "MIT licence"

!define MUI_ICON icon.ico
!define MUI_UNICON icon.ico
!define MUI_WELCOMEFINISHPAGE_BITMAP setup.bmp
!define MUI_WELCOMEPAGE_TITLE "Forest City ${VERSION}"
!define MUI_WELCOMEPAGE_TEXT "This puts the game on your computer, for you alone. No administrator is needed.$\r$\n$\r$\nIf you have played before, your saved games stay. A folder of an older version that you unzipped yourself is no longer needed afterwards.$\r$\n$\r$\nThe game needs Windows 10 or 11 and a graphics card with OpenGL 4.1."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "Ready to play"
!define MUI_FINISHPAGE_TEXT "Forest City is in the Start menu. New versions are offered on the first page of the game."
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "Play now"
!define MUI_FINISHPAGE_RUN_FUNCTION play
!define MUI_FINISHPAGE_SHOWREADME
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Put an icon on the desktop"
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION desktop
!define MUI_FINISHPAGE_NOREBOOTSUPPORT
!insertmacro MUI_PAGE_FINISH
!define MUI_PAGE_HEADER_TEXT "Remove Forest City"
!define MUI_PAGE_HEADER_SUBTEXT "Your saved games stay, unless you tick it."
!define MUI_COMPONENTSPAGE_TEXT_TOP "The game is removed from this computer. Tick the second line only if your saved games should go, too."
!define MUI_COMPONENTSPAGE_TEXT_COMPLIST "What to remove:"
!define MUI_COMPONENTSPAGE_SMALLDESC
!insertmacro MUI_UNPAGE_COMPONENTS
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE English

; The program of a running game cannot be opened for writing. .update: one that is just putting in an update.
!macro CLOSED un
Function ${un}closed
  again:
    StrCpy $1 ""
    ${For} $2 0 2
      StrCpy $3 "$INSTDIR\ForestCity.exe"
      ${If} $2 = 1
        StrCpy $3 "$INSTDIR\.update\new\ForestCity.exe"
      ${ElseIf} $2 = 2
        StrCpy $3 "$INSTDIR\.update\old\ForestCity.exe"
      ${EndIf}
      ${If} ${FileExists} $3
        ClearErrors
        FileOpen $0 $3 a
        ${If} ${Errors}
          StrCpy $1 yes
        ${Else}
          FileClose $0
        ${EndIf}
      ${EndIf}
    ${Next}
    ${If} $1 == yes
      MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "Forest City is running. Please close the game, then click Retry." /SD IDCANCEL IDRETRY again
      SetErrorLevel 2
      Quit
    ${EndIf}
FunctionEnd
!macroend
!insertmacro CLOSED ""
!insertmacro CLOSED un.

Function .onInit
  StrCpy $INSTDIR "$LOCALAPPDATA\Programs\Forest City"
  SetRegView 64
  ${IfNot} ${RunningX64}
  ${OrIfNot} ${AtLeastWin10}
    MessageBox MB_OK|MB_ICONSTOP "Forest City needs Windows 10 or 11, 64 bit." /SD IDOK
    SetErrorLevel 4
    Quit
  ${EndIf}
  ReadRegStr $0 HKCU "${KEY}" DisplayVersion
  ${If} $0 != ""
  ${AndIf} ${FileExists} "$INSTDIR\ForestCity.exe"
    ${VersionCompare} $0 "${VERSION}" $1
    ${If} $1 = 1
      MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2 "You already have Forest City $0, which is newer than ${VERSION}. Go back to ${VERSION}?" /SD IDNO IDYES older
      SetErrorLevel 3
      Quit
      older:
    ${EndIf}
  ${EndIf}
  Call closed
FunctionEnd

Section
  Call closed  ; it may have been started while the first page stood there
  ${GetRoot} $INSTDIR $0
  ${DriveSpace} "$0\" "/D=F /S=M" $1
  IntOp $2 ${SIZE} / 1024
  IntOp $2 $2 + 50
  ${If} $1 < $2
    MessageBox MB_OK|MB_ICONSTOP "There is not enough room on this computer. Forest City needs $2 MB, and $1 MB are free. Nothing has changed." /SD IDOK
    SetErrorLevel 5
    Quit
  ${EndIf}
  SetOutPath $INSTDIR
  SetOverwrite on
  ; First what removes it again, should the rest be cut off
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  ; The game keeps DisplayVersion right after an update (winListed in posix.cpp), by InstallLocation
  WriteRegStr HKCU "${KEY}" DisplayName "${NAME}"
  WriteRegStr HKCU "${KEY}" DisplayVersion "${VERSION}"
  WriteRegStr HKCU "${KEY}" DisplayIcon "$INSTDIR\ForestCity.exe"
  WriteRegStr HKCU "${KEY}" Publisher "forestcity519.ca"
  WriteRegStr HKCU "${KEY}" URLInfoAbout "https://forestcity519.ca"
  WriteRegStr HKCU "${KEY}" InstallLocation "$INSTDIR"
  WriteRegStr HKCU "${KEY}" UninstallString '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "${KEY}" QuietUninstallString '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKCU "${KEY}" EstimatedSize ${SIZE}
  WriteRegDWORD HKCU "${KEY}" NoModify 1
  WriteRegDWORD HKCU "${KEY}" NoRepair 1
  RMDir /r "$INSTDIR\.update"  ; an update that was cut off
  RMDir /r "$INSTDIR\ads"
  RMDir /r "$INSTDIR\cities"
  RMDir /r "$INSTDIR\linux"
  File /r "${FROM}\*"
  CreateShortCut "$SMPROGRAMS\Forest City.lnk" "$INSTDIR\ForestCity.exe"
  ${GetParameters} $0
  ClearErrors
  ${GetOptions} $0 "/DESKTOP" $1
  ${IfNot} ${Errors}
    Call desktop
  ${EndIf}
SectionEnd

Function play
  SetOutPath $INSTDIR
  Exec '"$INSTDIR\ForestCity.exe"'
FunctionEnd
Function desktop
  SetOutPath $INSTDIR  ; becomes the folder the icon starts in
  CreateShortCut "$DESKTOP\Forest City.lnk" "$INSTDIR\ForestCity.exe"
FunctionEnd

Function un.onInit
  StrCpy $INSTDIR "$LOCALAPPDATA\Programs\Forest City"  ; never the folder somebody has copied the uninstaller to
  SetRegView 64
  Call un.closed
FunctionEnd
Section "un.Forest City" GAME
  SectionIn RO
  Call un.closed  ; it may have been started since
  SetOutPath $TEMP
  Delete "$SMPROGRAMS\Forest City.lnk"
  Delete "$DESKTOP\Forest City.lnk"
  RMDir /r $INSTDIR
  DeleteRegKey HKCU "${KEY}"
SectionEnd
Section /o "un.My saved games" SAVES
  RMDir /r "$LOCALAPPDATA\Forest City"
SectionEnd
!insertmacro MUI_UNFUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${GAME} "The game and everything in its folder."
  !insertmacro MUI_DESCRIPTION_TEXT ${SAVES} "All your games, your options and your sign in. Leave this off if you may come back."
!insertmacro MUI_UNFUNCTION_DESCRIPTION_END
