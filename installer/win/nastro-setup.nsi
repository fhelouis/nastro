; FCP NASTRO - setup per Windows (NSIS, compilato sul Mac con makensis), 09/12/2026. AGPL-3.0-only
; - plugin VST3 nella cartella comune C:\Program Files\Common Files\VST3 (tutte le DAW la controllano);
; - README, LEGGIMI, LICENSE e l'installer di FCP Factory in C:\Program Files\FCP NASTRO, con il disinstallatore;
; - alla fine propone FCP Factory (niente domanda nelle installazioni silenziose).
; makensis -DVERSION=1.0.0 -DSRC=<cartella con FCP NASTRO.vst3, i txt e FCP-Factory-win-setup.exe> -DOUT=<setup.exe> nastro-setup.nsi
Unicode true
SetCompressor /SOLID lzma
!include "MUI2.nsh"
!include "x64.nsh"
Name "FCP NASTRO ${VERSION}"
OutFile "${OUT}"
InstallDir "$PROGRAMFILES64\FCP NASTRO"
RequestExecutionLevel admin
BrandingText "Feliciano Chiriaco Plugins"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "FCP NASTRO"
VIAddVersionKey "CompanyName" "Feliciano Chiriaco Plugins"
VIAddVersionKey "FileDescription" "FCP NASTRO setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "(c) 2026 Feliciano Chiriaco Plugins - AGPL-3.0-only"
!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_LICENSE "${SRC}\README - License and privacy.txt"
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Italian"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "FCP NASTRO needs 64-bit Windows 10 or 11. / FCP NASTRO richiede Windows 10 o 11 a 64 bit."
    Abort
  ${EndIf}
  SetRegView 64
FunctionEnd

Section "FCP NASTRO"
  SetShellVarContext all
  SetOutPath "$INSTDIR"
  File "${SRC}\README - License and privacy.txt"
  File "${SRC}\LEGGIMI - Licenza e privacy.txt"
  File "${SRC}\LICENSE.txt"
  File "${SRC}\FCP-Factory-win-setup.exe"
  CreateDirectory "$COMMONFILES64\VST3"
  RMDir /r "$COMMONFILES64\VST3\FCP NASTRO.vst3"
  SetOutPath "$COMMONFILES64\VST3"
  File /r "${SRC}\FCP NASTRO.vst3"
  WriteUninstaller "$INSTDIR\Uninstall FCP NASTRO.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP NASTRO" "DisplayName" "FCP NASTRO"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP NASTRO" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP NASTRO" "Publisher" "Feliciano Chiriaco Plugins"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP NASTRO" "URLInfoAbout" "https://felicianochiriaco.it/software-nastro.html"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP NASTRO" "UninstallString" '"$INSTDIR\Uninstall FCP NASTRO.exe"'
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP NASTRO" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP NASTRO" "NoRepair" 1
  IfSilent done
  MessageBox MB_YESNO|MB_ICONQUESTION "Install FCP Factory too? It is the free app to download and update all FCP software, manuals, patches and tutorials.$\r$\n$\r$\nInstallare anche FCP Factory? È l'app gratuita per scaricare e aggiornare tutti i software FCP, i manuali, le patch e i tutorial." IDNO done
  Exec '"$INSTDIR\FCP-Factory-win-setup.exe"'
  done:
SectionEnd

Section "Uninstall"
  SetShellVarContext all
  SetRegView 64
  RMDir /r "$COMMONFILES64\VST3\FCP NASTRO.vst3"
  Delete "$INSTDIR\README - License and privacy.txt"
  Delete "$INSTDIR\LEGGIMI - Licenza e privacy.txt"
  Delete "$INSTDIR\LICENSE.txt"
  Delete "$INSTDIR\FCP-Factory-win-setup.exe"
  Delete "$INSTDIR\Uninstall FCP NASTRO.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP NASTRO"
SectionEnd
