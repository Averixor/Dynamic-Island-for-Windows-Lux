; Inno Setup script — Dynamic Island for Windows Lux
; Build: scripts\make-installer.bat  (requires Inno Setup 6+)
; Same AppId across releases → reinstall updates in place (settings kept).

#ifndef MyAppVersion
  #define MyAppVersion "1.2.0"
#endif

#define MyAppName "Dynamic Island for Windows Lux"
#define MyAppNameShort "Dynamic Island Lux"
#define MyAppPublisher "Dynamic Island Lux"
#define MyAppExeName "Dynamic Island Lux.exe"
#define MyAppId "{{A7C4E2F1-9B8D-4E6A-9F31-2D5C8B0A1E77}"
#define MyAppMutex "Local\\DynamicIslandLux"
#define MyAppHostClass "DynamicIslandLux.Host"

[Setup]
AppId={#MyAppId}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppCopyright=MIT License
DefaultDirName={localappdata}\DynamicIslandLux
DefaultGroupName={#MyAppNameShort}
DisableDirPage=auto
DisableProgramGroupPage=yes
UsePreviousAppDir=yes
UsePreviousTasks=yes
UsePreviousLanguage=yes
OutputDir=..\dist\v{#MyAppVersion}
OutputBaseFilename=DynamicIslandLux-Setup-{#MyAppVersion}
SetupIconFile=..\app\app.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
UninstallDisplayName={#MyAppName}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
; Fallback when SID-scoped mutex is used by the running app (Local\DynamicIslandLux-<SID>).
AppMutex={#MyAppMutex}
CloseApplications=force
RestartApplications=no
AllowNoIcons=yes
VersionInfoVersion={#MyAppVersion}.0
VersionInfoCompany={#MyAppPublisher}
VersionInfoCopyright=MIT License
VersionInfoDescription={#MyAppName} Setup
VersionInfoProductName={#MyAppName}
VersionInfoProductVersion={#MyAppVersion}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"; LicenseFile: "..\LICENSE"; InfoBeforeFile: "info-en.txt"
Name: "ukrainian"; MessagesFile: "compiler:Languages\Ukrainian.isl"; LicenseFile: "..\LICENSE"; InfoBeforeFile: "info-uk.txt"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"; LicenseFile: "..\LICENSE"; InfoBeforeFile: "info-ru.txt"

[CustomMessages]
english.UpgradeWelcomeTitle=Update {#MyAppNameShort}
english.UpgradeWelcomeBody=Setup detected an existing installation of {#MyAppName}.%n%nInstalled version: %1%nThis package: {#MyAppVersion}%n%nSetup will update the program in the same folder. Your settings, runtime data, and logs are kept.%n%nClick Next to continue.
english.UpgradeReady=Setup is ready to update {#MyAppName} to version {#MyAppVersion}.
english.UpgradeButton=&Update
english.UpgradeStatus=Updating {#MyAppNameShort}…
english.ClosingApp=Closing {#MyAppNameShort} so files can be replaced…
english.AutostartTask=Start with Windows
english.AutostartGroup=Startup:
english.SettingsShortcut=Settings
english.VersionUnknown=unknown

ukrainian.UpgradeWelcomeTitle=Оновлення {#MyAppNameShort}
ukrainian.UpgradeWelcomeBody=Програма встановлення виявила наявну інсталяцію {#MyAppName}.%n%nВстановлена версія: %1%nЦей пакет: {#MyAppVersion}%n%nПрограму буде оновлено в тій самій теці. Налаштування, робочі дані та журнали збережуться.%n%nНатисніть «Далі», щоб продовжити.
ukrainian.UpgradeReady=Готово оновити {#MyAppName} до версії {#MyAppVersion}.
ukrainian.UpgradeButton=&Оновити
ukrainian.UpgradeStatus=Оновлення {#MyAppNameShort}…
ukrainian.ClosingApp=Закриття {#MyAppNameShort}, щоб замінити файли…
ukrainian.AutostartTask=Запускати разом із Windows
ukrainian.AutostartGroup=Автозапуск:
ukrainian.SettingsShortcut=Налаштування
ukrainian.VersionUnknown=невідома

russian.UpgradeWelcomeTitle=Обновление {#MyAppNameShort}
russian.UpgradeWelcomeBody=Программа установки обнаружила уже установленную копию {#MyAppName}.%n%nУстановленная версия: %1%nЭтот пакет: {#MyAppVersion}%n%nПрограмма будет обновлена в той же папке. Настройки, рабочие данные и журналы сохранятся.%n%nНажмите «Далее», чтобы продолжить.
russian.UpgradeReady=Готово обновить {#MyAppName} до версии {#MyAppVersion}.
russian.UpgradeButton=&Обновить
russian.UpgradeStatus=Обновление {#MyAppNameShort}…
russian.ClosingApp=Закрытие {#MyAppNameShort}, чтобы заменить файлы…
russian.AutostartTask=Запускать вместе с Windows
russian.AutostartGroup=Автозапуск:
russian.SettingsShortcut=Настройки
russian.VersionUnknown=неизвестна

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "autostart"; Description: "{cm:AutostartTask}"; GroupDescription: "{cm:AutostartGroup}"; Flags: unchecked

[Files]
Source: "..\build\Release\{#MyAppExeName}"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\NOTICE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\INSTALL.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\RELEASE_NOTES.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\{#MyAppNameShort}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"
Name: "{group}\{cm:SettingsShortcut}"; Filename: "{app}\{#MyAppExeName}"; Parameters: "--settings"; WorkingDir: "{app}"
Name: "{group}\{cm:UninstallProgram,{#MyAppNameShort}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppNameShort}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon

[Registry]
; Same value name as app\autostart.cpp (DynamicIslandLux).
; --enable-autostart is consumed on first launch and rewritten to "--minimized" only.
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "DynamicIslandLux"; ValueData: """{app}\{#MyAppExeName}"" --minimized --enable-autostart"; Flags: uninsdeletevalue; Tasks: autostart
; ValueType none: do not create StartupApproved, but delete it on uninstall if the app wrote it.
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run"; ValueType: none; ValueName: "DynamicIslandLux"; Flags: uninsdeletevalue

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#MyAppNameShort}}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; Leave user settings/logs; only remove empty install dir leftovers.
Type: dirifempty; Name: "{app}"

[Code]
const
  WM_CLOSE = 16;

var
  GIsUpgrade: Boolean;
  GInstalledVersion: String;

function UninstallRegKey: String;
begin
  { AppId uses {{ in #define → single { after preprocess / SetupSetting. }
  Result := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\' +
            ExpandConstant('{#SetupSetting("AppId")}') + '_is1';
end;

function QueryUninstallString(out Value: String): Boolean;
begin
  Result := RegQueryStringValue(HKEY_CURRENT_USER, UninstallRegKey, 'UninstallString', Value);
  if not Result then
    Result := RegQueryStringValue(HKEY_LOCAL_MACHINE, UninstallRegKey, 'UninstallString', Value);
  if Result and (Trim(Value) = '') then
    Result := False;
end;

function QueryInstalledVersion: String;
begin
  Result := '';
  if not RegQueryStringValue(HKEY_CURRENT_USER, UninstallRegKey, 'DisplayVersion', Result) then
    RegQueryStringValue(HKEY_LOCAL_MACHINE, UninstallRegKey, 'DisplayVersion', Result);
  Result := Trim(Result);
  if Result = '' then
    Result := CustomMessage('VersionUnknown');
end;

function DetectUpgrade: Boolean;
var
  UninstallString: String;
begin
  Result := QueryUninstallString(UninstallString);
end;

function InitializeSetup: Boolean;
begin
  { Language may not be chosen yet — resolve DisplayVersion in InitializeWizard. }
  GIsUpgrade := DetectUpgrade;
  GInstalledVersion := '';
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
  if GIsUpgrade then
    GInstalledVersion := QueryInstalledVersion;
  ApplyUpgradeWelcomeText;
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

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  ExePath: String;
  ResultCode: Integer;
  Host: HWND;
begin
  NeedsRestart := False;
  Result := '';

  WizardForm.StatusLabel.Caption := CustomMessage('ClosingApp');

  { Prefer the app's own --quit handoff (CopyData Quit → WM_CLOSE). }
  ExePath := ExpandConstant('{app}\{#MyAppExeName}');
  if FileExists(ExePath) then
    Exec(ExePath, '--quit', ExpandConstant('{app}'), SW_HIDE, ewWaitUntilTerminated, ResultCode);

  { Fallback: close a still-visible host window by class name. }
  Host := FindWindowByClassName('{#MyAppHostClass}');
  if Host <> 0 then
    PostMessage(Host, WM_CLOSE, 0, 0);

  Sleep(400);
  { CloseApplications=force still covers stubborn file locks. }
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
    EnsureAppLanguageFromWizard;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
  begin
    { App-created Run / StartupApproved values are not tracked by [Registry] Tasks. }
    RegDeleteValue(HKEY_CURRENT_USER, 'Software\Microsoft\Windows\CurrentVersion\Run', 'DynamicIslandLux');
    RegDeleteValue(HKEY_CURRENT_USER, 'Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run', 'DynamicIslandLux');
  end;
end;
