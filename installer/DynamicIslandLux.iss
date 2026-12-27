; Inno Setup script — Dynamic Island for Windows Lux
; Build: scripts\make-installer.bat  (requires Inno Setup 6+)
; Same AppId across releases → reinstall updates in place (settings kept).

#ifndef MyAppVersion
  #error "MyAppVersion must be supplied by scripts/make-installer.bat"
#endif

#define MyAppName "Dynamic Island for Windows Lux"
#define MyAppNameShort "Dynamic Island Lux"
#define MyAppPublisher "Averixor"
#define MyAppCopyright "Copyright (c) 2026 Averixor; portions (c) 2026 devcode90"
#define MyAppExeName "Dynamic Island Lux.exe"
#define MyAppGuid "A7C4E2F1-9B8D-4E6A-9F31-2D5C8B0A1E77"
; Inno AppId uses {{GUID} so the first brace is a literal {.
#define MyAppId "{{" + MyAppGuid + "}"
; Host window class from app\main.h (kHostClassName). Hidden top-level popup, not HWND_MESSAGE.
#define MyAppHostClass "DynamicIslandLux.Host"
#define VerRest1 Copy(MyAppVersion, Pos(".", MyAppVersion) + 1)
#define VerRest2 Copy(VerRest1, Pos(".", VerRest1) + 1)
#if Pos(".", VerRest2)
  #define MyAppVersionInfo MyAppVersion
#else
  #define MyAppVersionInfo MyAppVersion + ".0"
#endif

[Setup]
AppId={#MyAppId}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppCopyright={#MyAppCopyright}
DefaultDirName={localappdata}\DynamicIslandLux
DefaultGroupName={#MyAppNameShort}
DisableDirPage=auto
DisableProgramGroupPage=yes
UsePreviousAppDir=yes
UsePreviousTasks=yes
UsePreviousLanguage=yes
OutputDir=..\dist\v{#MyAppVersion}
OutputBaseFilename=DynamicIslandLux-{#MyAppVersion}
SetupIconFile=..\app\app.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
UninstallDisplayName={#MyAppName}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest
; Package is native x64. x64compatible also covers ARM64 Windows via x64 emulation.
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
; AppMutex is omitted: the running app creates Local\DynamicIslandLux-<SID>, which Setup
; cannot name. StopRunningApp / StopAppForUninstall close the process instead.
; CloseApplications=force still uses Restart Manager on locked install files.
CloseApplications=force
RestartApplications=no
AllowNoIcons=yes
VersionInfoVersion={#MyAppVersionInfo}
VersionInfoCompany={#MyAppPublisher}
VersionInfoCopyright={#MyAppCopyright}
VersionInfoDescription={#MyAppName} Setup
VersionInfoProductName={#MyAppName}
VersionInfoProductVersion={#MyAppVersion}
#ifdef LUX_SIGN
SignTool=luxsign
SignedUninstaller=yes
#endif

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"; LicenseFile: "..\LICENSE"; InfoBeforeFile: "info-en.txt"
Name: "ukrainian"; MessagesFile: "compiler:Languages\Ukrainian.isl"; LicenseFile: "..\LICENSE"; InfoBeforeFile: "info-uk.txt"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"; LicenseFile: "..\LICENSE"; InfoBeforeFile: "info-ru.txt"

[CustomMessages]
english.UpgradeWelcomeTitle=Update {#MyAppNameShort}
english.UpgradeWelcomeBody=Setup detected an existing installation of {#MyAppName}.%n%nInstalled version: %1%nThis package: {#MyAppVersion}%n%nThe old program files will be replaced with this version in the same folder. Desktop shortcuts stay where they are. Your settings, runtime data, and logs are kept.%n%nClick Next to continue.
english.UpgradeReady=Setup is ready to update {#MyAppName} to version {#MyAppVersion}.
english.UpgradeButton=&Update
english.UpgradeStatus=Updating {#MyAppNameShort}…
english.ClosingApp=Closing {#MyAppNameShort} so files can be replaced…
english.RemovingOld=Removing leftover files from the previous installation…
english.AutostartTask=Start with Windows
english.AutostartGroup=Startup:
english.SettingsShortcut=Settings
english.VersionUnknown=unknown
english.UninstallIntro=Remove {#MyAppNameShort} from this PC.%nProgram files, shortcuts, and autostart are always removed.%nSettings and user data are kept unless you opt in below.
english.UninstallWipeData=Also delete my settings and user data
english.UninstallConfirm=&Uninstall

ukrainian.UpgradeWelcomeTitle=Оновлення {#MyAppNameShort}
ukrainian.UpgradeWelcomeBody=Програма встановлення виявила наявну інсталяцію {#MyAppName}.%n%nВстановлена версія: %1%nЦей пакет: {#MyAppVersion}%n%nСтарі файли програми буде замінено цією версією в тій самій теці. Ярлики на робочому столі залишаться на своїх місцях. Налаштування, робочі дані та журнали збережуться.%n%nНатисніть «Далі», щоб продовжити.
ukrainian.UpgradeReady=Готово оновити {#MyAppName} до версії {#MyAppVersion}.
ukrainian.UpgradeButton=&Оновити
ukrainian.UpgradeStatus=Оновлення {#MyAppNameShort}…
ukrainian.ClosingApp=Закриття {#MyAppNameShort}, щоб замінити файли…
ukrainian.RemovingOld=Видалення застарілих файлів попередньої інсталяції…
ukrainian.AutostartTask=Запускати разом із Windows
ukrainian.AutostartGroup=Автозапуск:
ukrainian.SettingsShortcut=Налаштування
ukrainian.VersionUnknown=невідома
ukrainian.UninstallIntro=Видалити {#MyAppNameShort} із цього ПК.%nФайли програми, ярлики та автозапуск завжди видаляються.%nНалаштування й дані користувача збережуться, якщо не позначити нижче.
ukrainian.UninstallWipeData=Також видалити мої налаштування та дані
ukrainian.UninstallConfirm=&Видалити

russian.UpgradeWelcomeTitle=Обновление {#MyAppNameShort}
russian.UpgradeWelcomeBody=Программа установки обнаружила уже установленную копию {#MyAppName}.%n%nУстановленная версия: %1%nЭтот пакет: {#MyAppVersion}%n%nСтарые файлы программы будут заменены этой версией в той же папке. Ярлыки на рабочем столе останутся на своих местах. Настройки, рабочие данные и журналы сохранятся.%n%nНажмите «Далее», чтобы продолжить.
russian.UpgradeReady=Готово обновить {#MyAppName} до версии {#MyAppVersion}.
russian.UpgradeButton=&Обновить
russian.UpgradeStatus=Обновление {#MyAppNameShort}…
russian.ClosingApp=Закрытие {#MyAppNameShort}, чтобы заменить файлы…
russian.RemovingOld=Удаление устаревших файлов предыдущей установки…
russian.AutostartTask=Запускать вместе с Windows
russian.AutostartGroup=Автозапуск:
russian.SettingsShortcut=Настройки
russian.VersionUnknown=неизвестна
russian.UninstallIntro=Удалить {#MyAppNameShort} с этого ПК.%nФайлы программы, ярлыки и автозапуск удаляются всегда.%nНастройки и данные пользователя сохраняются, если не отметить ниже.
russian.UninstallWipeData=Также удалить мои настройки и данные
russian.UninstallConfirm=&Удалить

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "autostart"; Description: "{cm:AutostartTask}"; GroupDescription: "{cm:AutostartGroup}"; Flags: unchecked

[InstallDelete]
; Start-menu folder belongs to the product; [Icons] recreates those shortcuts.
; Desktop .lnk files are not deleted: Windows Explorer keeps icon positions only
; when the same shortcut file stays in place (including OneDrive-redirected desktops).
Type: filesandordirs; Name: "{userprograms}\{#MyAppNameShort}"

[Files]
Source: "..\build\Release\{#MyAppExeName}"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE-MIT"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\NOTICE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\INSTALL.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\PRIVACY.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\RELEASE_NOTES.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\{#MyAppNameShort}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"
Name: "{group}\{cm:SettingsShortcut}"; Filename: "{app}\{#MyAppExeName}"; Parameters: "--settings"; WorkingDir: "{app}"
Name: "{group}\{cm:UninstallProgram,{#MyAppNameShort}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppNameShort}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon; Check: NeedDesktopIcon

[Registry]
; Same value name as app\autostart.cpp (DynamicIslandLux).
; --enable-autostart is consumed on first launch and rewritten to "--minimized" only.
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "DynamicIslandLux"; ValueData: """{app}\{#MyAppExeName}"" --minimized --enable-autostart"; Flags: uninsdeletevalue; Tasks: autostart
; ValueType none: do not create StartupApproved, but delete it on uninstall if the app wrote it.
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run"; ValueType: none; ValueName: "DynamicIslandLux"; Flags: uninsdeletevalue

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#MyAppNameShort}}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; Leave settings/logs unless the user opted in during uninstall (see GWipeUserData).
; Only remove an empty install dir after Inno deletes tracked files.
Type: dirifempty; Name: "{app}"

[Code]
const
  WM_CLOSE = 16;
  SHCNE_ASSOCCHANGED = $08000000;
  SHCNF_IDLIST = $0000;

procedure SHChangeNotify(wEventId: Integer; uFlags: Cardinal; dwItem1: Integer; dwItem2: Integer);
  external 'SHChangeNotify@shell32.dll stdcall';

var
  GIsUpgrade: Boolean;
  GInstalledVersion: String;
  GWipeUserData: Boolean;

function UninstallRegKey: String;
begin
  Result := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{' + '{#MyAppGuid}' + '}_is1';
end;

function QueryUninstallString(out Value: String): Boolean;
begin
  Result := RegQueryStringValue(HKEY_CURRENT_USER, UninstallRegKey, 'UninstallString', Value);
  if not Result then
    Result := RegQueryStringValue(HKEY_LOCAL_MACHINE, UninstallRegKey, 'UninstallString', Value);
  if Result and (Trim(Value) = '') then
    Result := False;
end;

function QueryInstalledVersionRaw: String;
begin
  Result := '';
  if not RegQueryStringValue(HKEY_CURRENT_USER, UninstallRegKey, 'DisplayVersion', Result) then
    RegQueryStringValue(HKEY_LOCAL_MACHINE, UninstallRegKey, 'DisplayVersion', Result);
  Result := Trim(Result);
end;

function DesktopShortcutPath(const Folder: String): String;
begin
  Result := ExpandConstant(Folder) + '\{#MyAppNameShort}.lnk';
end;

function DesktopShortcutExists: Boolean;
begin
  Result := FileExists(DesktopShortcutPath('{userdesktop}')) or
            FileExists(DesktopShortcutPath('{commondesktop}')) or
            FileExists(DesktopShortcutPath('{autodesktop}'));
end;

function NeedDesktopIcon: Boolean;
begin
  Result := (not GIsUpgrade) and (not DesktopShortcutExists);
end;

procedure UpdateDesktopShortcutFile(const Path: String);
var
  Shell: Variant;
  Link: Variant;
begin
  if not FileExists(Path) then
    Exit;
  try
    Shell := CreateOleObject('WScript.Shell');
    Link := Shell.CreateShortcut(Path);
    Link.TargetPath := ExpandConstant('{app}\{#MyAppExeName}');
    Link.WorkingDirectory := ExpandConstant('{app}');
    Link.IconLocation := ExpandConstant('{app}\{#MyAppExeName}') + ',0';
    Link.Save;
  except
  end;
end;

procedure PreserveDesktopShortcutsInFolder(const Folder: String);
var
  FindRec: TFindRec;
  Path: String;
  Shell: Variant;
  Link: Variant;
  TargetName: String;
begin
  if (Folder = '') or (not DirExists(Folder)) then
    Exit;
  if FindFirst(AddBackslash(Folder) + '*.lnk', FindRec) then
  try
    repeat
      Path := AddBackslash(Folder) + FindRec.Name;
      try
        Shell := CreateOleObject('WScript.Shell');
        Link := Shell.CreateShortcut(Path);
        TargetName := ExtractFileName(Link.TargetPath);
        if CompareText(TargetName, '{#MyAppExeName}') = 0 then
          UpdateDesktopShortcutFile(Path);
      except
      end;
    until not FindNext(FindRec);
  finally
    FindClose(FindRec);
  end;
end;

procedure PreserveDesktopShortcuts;
begin
  { Update existing .lnk files in place, including renamed shortcuts and OneDrive desktops. }
  UpdateDesktopShortcutFile(DesktopShortcutPath('{userdesktop}'));
  UpdateDesktopShortcutFile(DesktopShortcutPath('{commondesktop}'));
  UpdateDesktopShortcutFile(DesktopShortcutPath('{autodesktop}'));
  PreserveDesktopShortcutsInFolder(ExpandConstant('{userdesktop}'));
  PreserveDesktopShortcutsInFolder(ExpandConstant('{commondesktop}'));
  PreserveDesktopShortcutsInFolder(ExpandConstant('{autodesktop}'));
end;

function DetectUpgrade: Boolean;
var
  UninstallString: String;
begin
  Result := QueryUninstallString(UninstallString);
end;

function InitializeSetup: Boolean;
begin
  GIsUpgrade := DetectUpgrade;
  GInstalledVersion := '';
  if GIsUpgrade then
    GInstalledVersion := QueryInstalledVersionRaw;
  Result := True;
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := False;
  if not GIsUpgrade then
    Exit;
  { Faster update path: keep dir/tasks from previous install; skip license/readme. }
  if (PageID = wpLicense) or (PageID = wpInfoBefore) or (PageID = wpSelectTasks) then
    Result := True;
end;

procedure ApplyUpgradeWelcomeText;
begin
  if not GIsUpgrade then
    Exit;
  WizardForm.WelcomeLabel1.Caption := CustomMessage('UpgradeWelcomeTitle');
  WizardForm.WelcomeLabel2.Caption :=
    FmtMessage(CustomMessage('UpgradeWelcomeBody'), [GInstalledVersion]);
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if CurPageID = wpWelcome then
    ApplyUpgradeWelcomeText
  else if (CurPageID = wpReady) and GIsUpgrade then
  begin
    WizardForm.ReadyLabel.Caption := CustomMessage('UpgradeReady');
    WizardForm.NextButton.Caption := CustomMessage('UpgradeButton');
  end
  else if (CurPageID = wpInstalling) and GIsUpgrade then
    WizardForm.StatusLabel.Caption := CustomMessage('UpgradeStatus');
end;

procedure InitializeWizard;
begin
  { Language is known here; fill the localized fallback if DisplayVersion was empty. }
  if GIsUpgrade and (GInstalledVersion = '') then
    GInstalledVersion := CustomMessage('VersionUnknown');
end;

function ActiveAppLanguageCode: String;
var
  Lang: String;
begin
  Lang := ActiveLanguage;
  if Lang = 'ukrainian' then
    Result := 'uk'
  else if Lang = 'russian' then
    Result := 'ru'
  else
    Result := 'en';
end;

function JsonEscape(const S: String): String;
begin
  Result := S;
  StringChangeEx(Result, '\', '\\', True);
  StringChangeEx(Result, '"', '\"', True);
  StringChangeEx(Result, #13, '\r', True);
  StringChangeEx(Result, #10, '\n', True);
  StringChangeEx(Result, #9, '\t', True);
end;

procedure EnsureAppLanguageFromWizard;
var
  SettingsDir: String;
  SettingsPath: String;
  LangCode: String;
  Body: String;
begin
  { First install only — do not overwrite a user's chosen language on upgrade. }
  if GIsUpgrade then
    Exit;

  SettingsDir := ExpandConstant('{userappdata}\DynamicIslandLux');
  SettingsPath := SettingsDir + '\settings.json';
  if FileExists(SettingsPath) then
    Exit;

  if not DirExists(SettingsDir) then
    if not ForceDirectories(SettingsDir) then
      Exit;

  LangCode := ActiveAppLanguageCode;
  Body := '{' + #13#10 +
          '  "General.Language": "' + JsonEscape(LangCode) + '"' + #13#10 +
          '}' + #13#10;
  SaveStringToFile(SettingsPath, Body, False);
end;

function ExeIsLocked(const ExePath: String): Boolean;
var
  ProbePath: String;
begin
  Result := False;
  if not FileExists(ExePath) then
    Exit;
  ProbePath := ExePath + '.update-lock';
  DeleteFile(ProbePath);
  if RenameFile(ExePath, ProbePath) then
    RenameFile(ProbePath, ExePath)
  else
    Result := True;
end;

procedure StopRunningApp;
var
  ExePath: String;
  ResultCode: Integer;
  Host: HWND;
  Attempt: Integer;
begin
  ExePath := ExpandConstant('{app}\{#MyAppExeName}');
  if FileExists(ExePath) then
    Exec(ExePath, '--quit', ExpandConstant('{app}'), SW_HIDE, ewWaitUntilTerminated, ResultCode);

  if ExeIsLocked(ExePath) then
  begin
    Host := FindWindowByClassName('{#MyAppHostClass}');
    if Host <> 0 then
      PostMessage(Host, WM_CLOSE, 0, 0);
  end;

  { Quiet-quit posts WM_CLOSE, which flushes settings.json / runtime.json first.
    User data lives under Roaming AppData\DynamicIslandLux, not the install folder. }
  for Attempt := 1 to 40 do
  begin
    if not ExeIsLocked(ExePath) then
      Break;
    Sleep(250);
  end;

  if ExeIsLocked(ExePath) then
  begin
    { Last resort if Uninit hung. Settings were already flushed on WM_CLOSE. }
    Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /IM "{#MyAppExeName}"', '', SW_HIDE,
         ewWaitUntilTerminated, ResultCode);
    Sleep(400);
  end;
end;

function IsCurrentPackageItem(const Name: String): Boolean;
begin
  { Files this package installs. Anything else in the install folder is leftover from an older copy. }
  Result :=
    (CompareText(Name, ExpandConstant('{#MyAppExeName}')) = 0) or
    (CompareText(Name, 'LICENSE') = 0) or
    (CompareText(Name, 'LICENSE-MIT') = 0) or
    (CompareText(Name, 'NOTICE') = 0) or
    (CompareText(Name, 'INSTALL.txt') = 0) or
    (CompareText(Name, 'PRIVACY.md') = 0) or
    (CompareText(Name, 'RELEASE_NOTES.md') = 0);
end;

function IsKnownLuxLeftover(const Name: String): Boolean;
var
  Lower: String;
begin
  { Only drop known previous Lux binaries. Leave user-dropped files in place. }
  Lower := Lowercase(Name);
  Result :=
    (CompareText(Name, 'DynamicIslandLux.exe') = 0) or
    (CompareText(Name, 'Dynamic Island.exe') = 0) or
    ((Pos('dynamicislandlux-portable-', Lower) = 1) and (Pos('.exe', Lower) > 0)) or
    (CompareText(Name, 'Dynamic Island Lux.pdb') = 0);
end;

function IsKeptUserOrSetupItem(const Name: String): Boolean;
begin
  { logs = app data. unins000.* belongs to Setup and is rewritten by this install.
    Add future persistent install-folder names here; every other leftover is removed. }
  Result := (CompareText(Name, 'logs') = 0) or
            (CompareText(Copy(Name, 1, 7), 'unins00') = 0);
end;

procedure RemoveObsoleteInstallFiles;
var
  AppDir: String;
  FindRec: TFindRec;
  FullPath: String;
begin
  AppDir := ExpandConstant('{app}');
  if not DirExists(AppDir) then
    Exit;

  if FindFirst(AppDir + '\*', FindRec) then
  try
    repeat
      if (FindRec.Name <> '.') and (FindRec.Name <> '..') and
         IsKnownLuxLeftover(FindRec.Name) and
         (not IsCurrentPackageItem(FindRec.Name)) and
         (not IsKeptUserOrSetupItem(FindRec.Name)) then
      begin
        FullPath := AppDir + '\' + FindRec.Name;
        if (FindRec.Attributes and FILE_ATTRIBUTE_DIRECTORY) <> 0 then
          DelTree(FullPath, True, True, True)
        else
          DeleteFile(FullPath);
      end;
    until not FindNext(FindRec);
  finally
    FindClose(FindRec);
  end;
end;

procedure RefreshShellIcons;
var
  ResultCode: Integer;
  Ie4uinit: String;
begin
  { Clearing the icon cache can reshuffle desktop icon cells. Skip it on upgrade. }
  if GIsUpgrade then
  begin
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, 0, 0);
    Exit;
  end;
  Ie4uinit := ExpandConstant('{sys}\ie4uinit.exe');
  if FileExists(Ie4uinit) then
  begin
    Exec(Ie4uinit, '-ClearIconCache', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
    Exec(Ie4uinit, '-show', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  end;
  SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, 0, 0);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  NeedsRestart := False;
  Result := '';

  WizardForm.StatusLabel.Caption := CustomMessage('ClosingApp');
  StopRunningApp;
  if GIsUpgrade then
    WizardForm.StatusLabel.Caption := CustomMessage('RemovingOld');
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
  begin
    { New files are already in the install folder. Drop anything that is not part of this package. }
    if GIsUpgrade then
      WizardForm.StatusLabel.Caption := CustomMessage('RemovingOld');
    RemoveObsoleteInstallFiles;
    PreserveDesktopShortcuts;
    EnsureAppLanguageFromWizard;
    RefreshShellIcons;
  end;
end;

function InitializeUninstall: Boolean;
var
  Form: TSetupForm;
  Info: TNewStaticText;
  WipeCheck: TNewCheckBox;
  OkButton: TNewButton;
  CancelButton: TNewButton;
  Param: String;
begin
  Result := True;
  GWipeUserData := False;

  { Silent uninstall keeps user data unless /DELETEUSERDATA=1 is passed. }
  if UninstallSilent then
  begin
    Param := ExpandConstant('{param:DELETEUSERDATA|}');
    GWipeUserData := (Param = '1') or (CompareText(Param, 'yes') = 0) or
                     (CompareText(Param, 'true') = 0);
    Exit;
  end;

  { Inno 6.6+: CreateCustomForm(width, height, KeepSizeX, KeepSizeY); sizes are scaled. }
  Form := CreateCustomForm(440, 168, False, True);
  try
    Form.Caption := ExpandConstant('{#MyAppNameShort}');
    Form.Position := poScreenCenter;

    Info := TNewStaticText.Create(Form);
    Info.Parent := Form;
    Info.Left := ScaleX(16);
    Info.Top := ScaleY(14);
    Info.Width := Form.ClientWidth - ScaleX(32);
    Info.Height := ScaleY(56);
    Info.AutoSize := False;
    Info.WordWrap := True;
    Info.Caption := CustomMessage('UninstallIntro');

    WipeCheck := TNewCheckBox.Create(Form);
    WipeCheck.Parent := Form;
    WipeCheck.Left := ScaleX(16);
    WipeCheck.Top := ScaleY(78);
    WipeCheck.Width := Form.ClientWidth - ScaleX(32);
    WipeCheck.Caption := CustomMessage('UninstallWipeData');
    WipeCheck.Checked := False;

    OkButton := TNewButton.Create(Form);
    OkButton.Parent := Form;
    OkButton.Caption := CustomMessage('UninstallConfirm');
    OkButton.ModalResult := mrOk;
    OkButton.Default := True;
    OkButton.Width := ScaleX(110);
    OkButton.Height := ScaleY(28);
    OkButton.Left := Form.ClientWidth - ScaleX(16 + 110 + 8 + 110);
    OkButton.Top := Form.ClientHeight - ScaleY(16 + 28);

    CancelButton := TNewButton.Create(Form);
    CancelButton.Parent := Form;
    CancelButton.Caption := SetupMessage(msgButtonCancel);
    CancelButton.ModalResult := mrCancel;
    CancelButton.Cancel := True;
    CancelButton.Width := ScaleX(110);
    CancelButton.Height := ScaleY(28);
    CancelButton.Left := Form.ClientWidth - ScaleX(16 + 110);
    CancelButton.Top := OkButton.Top;

    Result := Form.ShowModal = mrOk;
    if Result then
      GWipeUserData := WipeCheck.Checked;
  finally
    Form.Free;
  end;
end;

procedure StopAppForUninstall;
var
  ExePath: String;
  ResultCode: Integer;
  Host: HWND;
  Attempt: Integer;
begin
  ExePath := ExpandConstant('{app}\{#MyAppExeName}');
  if FileExists(ExePath) then
    Exec(ExePath, '--quit', ExpandConstant('{app}'), SW_HIDE, ewWaitUntilTerminated, ResultCode);

  if ExeIsLocked(ExePath) then
  begin
    Host := FindWindowByClassName('{#MyAppHostClass}');
    if Host <> 0 then
      PostMessage(Host, WM_CLOSE, 0, 0);
  end;

  { Quiet-quit flushes AppData settings before teardown. Do not delete Roaming
    AppData unless the uninstall checkbox or DELETEUSERDATA opted in. }
  for Attempt := 1 to 40 do
  begin
    if not ExeIsLocked(ExePath) then
      Break;
    Sleep(250);
  end;

  if ExeIsLocked(ExePath) then
  begin
    Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /IM "{#MyAppExeName}"', '', SW_HIDE,
         ewWaitUntilTerminated, ResultCode);
    Sleep(400);
  end;
end;

procedure PurgeUserData;
begin
  { Only when the uninstall checkbox or /DELETEUSERDATA=1 opted in.
    Settings, lyrics cache, and runtime live under Roaming AppData.
    Install files and logs live under Local AppData.
    Clipboard PNG exports in Pictures\DynamicIslandLux are left in place. }
  DelTree(ExpandConstant('{userappdata}\DynamicIslandLux'), True, True, True);
  DelTree(ExpandConstant('{localappdata}\DynamicIslandLux'), True, True, True);
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
  begin
    StopAppForUninstall;
    { App-created Run / StartupApproved values are not tracked by [Registry] Tasks. }
    RegDeleteValue(HKEY_CURRENT_USER, 'Software\Microsoft\Windows\CurrentVersion\Run', 'DynamicIslandLux');
    RegDeleteValue(HKEY_CURRENT_USER, 'Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run', 'DynamicIslandLux');
  end
  else if (CurUninstallStep = usPostUninstall) and GWipeUserData then
    PurgeUserData;
end;
