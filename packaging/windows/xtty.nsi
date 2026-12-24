; Edition:
;;  24/12/2026 by Tsukini
;
; File Name:
;;  xtty.nsi
;
; File Description:
;;  Windows installer of xtty (NSIS): the files of the bundle, the Start menu shortcut, the folder added to the
;;  PATH of the machine, Add or remove programs, uninstaller. The uninstaller removes the installed files only:
;;  the folder may be chosen by the user. The hosts and the settings of the user are kept
;;  makensis -DVERSION=x.y.z -DSOURCE=<bundle folder> -DFILES=<list> -DOUTFILE=<setup.exe> packaging/windows/xtty.nsi

Unicode true
SetCompressor /SOLID lzma
SetCompressorDictSize 64

!ifndef VERSION
    !define VERSION "0.0.0"
!endif
!ifndef SOURCE
    !error "SOURCE (folder of the bundle: xtty.exe, its dlls and licenses) is required"
!endif
!ifndef FILES
    !error "FILES (removal of the installed files, made by scripts/bundle_windows.sh) is required"
!endif
!ifndef OUTFILE
    !define OUTFILE "xtty-windows-x64-setup.exe"
!endif
!define ICON "${__FILEDIR__}\..\..\cmake\windows\xtty.ico"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\xtty"
; The PATH stays a REG_EXPAND_SZ and is never read by NSIS (its strings are cut at 1024 characters)
!define ENVIRONMENT "HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager\Environment"
!define READ_PATH "$$p = @((Get-Item '${ENVIRONMENT}').GetValue('Path', '', 'DoNotExpandEnvironmentNames') -split ';' -ne '' -ne '$INSTDIR')"
!define WRITE_PATH "Set-ItemProperty -Path '${ENVIRONMENT}' -Name Path -Type ExpandString -Value"

!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"

Name "xtty ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\xtty"
RequestExecutionLevel admin
BrandingText "xtty ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "xtty"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "xtty installer"
VIAddVersionKey "CompanyName" "TsukiNi22"
VIAddVersionKey "LegalCopyright" "MIT"

!define MUI_ICON "${ICON}"
!define MUI_UNICON "${ICON}"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\xtty.exe"
!define MUI_FINISHPAGE_RUN_PARAMETERS "--gui"
!define MUI_FINISHPAGE_RUN_TEXT "xtty"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${SOURCE}\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "French"

Function .onInit
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP "xtty needs a 64 bits Windows." /SD IDOK
        Abort
    ${EndIf}
    SetRegView 64
    SetShellVarContext all

    ; An update goes where the program is (InstallDirRegKey would read the 32 bits view); /D= still wins
    ${If} $INSTDIR == "$PROGRAMFILES64\xtty"
        ReadRegStr $0 HKLM "Software\xtty" "InstallDir"
        ${If} $0 != ""
            StrCpy $INSTDIR $0
        ${EndIf}
    ${EndIf}
FunctionEnd

Function un.onInit
    SetRegView 64
    SetShellVarContext all
FunctionEnd

Section "xtty"
    ; Never in a folder which holds something else than xtty
    ${DirState} "$INSTDIR" $0
    ${If} $0 == 1
    ${AndIfNot} ${FileExists} "$INSTDIR\xtty.exe"
        MessageBox MB_ICONSTOP "$INSTDIR is not empty: choose a folder of its own for xtty." /SD IDOK
        SetErrorLevel 2
        Abort
    ${EndIf}

    ; An update: the daemon and the windows hold the files
    nsExec::Exec 'taskkill /F /IM xtty.exe'
    Pop $0

    ; The former version removes its own files first: none of them is left for good
    ReadRegStr $0 HKLM "Software\xtty" "InstallDir"
    ${If} $0 == $INSTDIR
    ${AndIf} ${FileExists} "$INSTDIR\uninstall.exe"
        ExecWait '"$INSTDIR\uninstall.exe" /S _?=$INSTDIR'
    ${EndIf}
    SetOutPath "$INSTDIR"
    File /r "${SOURCE}\*"
    File "/oname=xtty.ico" "${ICON}"
    WriteUninstaller "$INSTDIR\uninstall.exe"

    CreateDirectory "$SMPROGRAMS\xtty"
    CreateShortcut "$SMPROGRAMS\xtty\xtty.lnk" "$INSTDIR\xtty.exe" "--gui" "$INSTDIR\xtty.ico"
    CreateShortcut "$SMPROGRAMS\xtty\Uninstall xtty.lnk" "$INSTDIR\uninstall.exe"

    ; Add or remove programs
    WriteRegStr HKLM "Software\xtty" "InstallDir" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "xtty"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "TsukiNi22"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "URLInfoAbout" "https://github.com/TsukiNi22/xtty"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\xtty.ico"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1

    ; "xtty" from any new terminal
    nsExec::ExecToLog `powershell -NoProfile -Command "${READ_PATH}; ${WRITE_PATH} (($$p + '$INSTDIR') -join ';')"`
    Pop $0
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
SectionEnd

Section "Uninstall"
    nsExec::Exec 'taskkill /F /IM xtty.exe'
    Pop $0
    nsExec::ExecToLog `powershell -NoProfile -Command "${READ_PATH}; ${WRITE_PATH} ($$p -join ';')"`
    Pop $0
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
    Delete "$SMPROGRAMS\xtty\xtty.lnk"
    Delete "$SMPROGRAMS\xtty\Uninstall xtty.lnk"
    RMDir "$SMPROGRAMS\xtty"

    ; The installed files only, then the folders left empty: a file of the user is never removed
    !include "${FILES}"
    Delete "$INSTDIR\xtty.ico"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"
    DeleteRegKey HKLM "${UNINSTALL_KEY}"
    DeleteRegKey HKLM "Software\xtty"
SectionEnd
