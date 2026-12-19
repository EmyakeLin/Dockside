#ifndef Stage
  #error Run installer\package.ps1 to build the clean payload.
#endif
#define AppExe "Bozhou.exe"
#define Home "https://github.com/EmyakeLin/Bozhou"
[Setup]
AppId={{8E8E8D24-5926-47B4-8E92-27D99C440084}
AppName=泊舟 Bozhou
AppVersion={#Version}
AppPublisher=EmyakeLin
AppPublisherURL={#Home}
AppSupportURL={#Home}/issues
AppUpdatesURL={#Home}/releases/latest
DefaultDirName={localappdata}\Programs\Bozhou
DefaultGroupName=泊舟 Bozhou
DisableProgramGroupPage=yes
DisableDirPage=no
DisableWelcomePage=no
AllowNoIcons=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
WizardStyle=modern
WizardImageFile={#Stage}\art\wizard.png
WizardSmallImageFile={#Stage}\art\mark.png
SetupIconFile={#Stage}\src\logo.ico
UninstallDisplayIcon={app}\app\{#AppExe}
VersionInfoCompany=EmyakeLin
VersionInfoVersion={#Version}.0
VersionInfoProductName=Bozhou
VersionInfoDescription=Bozhou for Windows
Compression=lzma2/max
SolidCompression=yes
CloseApplications=no
RestartApplications=no
AllowCancelDuringInstall=yes
OutputBaseFilename=Bozhou-Setup-{#Version}-x64
ChangesEnvironment=no

[Languages]
Name: "zh"; MessagesFile: "{#Stage}\ChineseSimplified.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Messages]
zh.WelcomeLabel2=泊舟在 Windows 上管理 Codex 和 Antigravity 会话。安装程序将为当前用户安装 [name/ver]。%n%n请另行安装 Windows Terminal 和你要使用的 CLI。Docker 模式需要预先配置 WSL 环境。%n%n更新前，请先保存工作并退出旧版泊舟及其终端。
en.WelcomeLabel2=This wizard installs [name/ver] for the current Windows user. The app interface is in Chinese.%n%nInstall Windows Terminal and the Codex or Antigravity CLI separately. Docker mode requires a configured WSL environment.%n%nBefore updating, save your work and close Bozhou and its terminals.

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
; Only known build artifacts. No recursive installation or recursive uninstall.
Source: "{#Stage}\app\Bozhou.exe"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\BozhouTerm.exe"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\Qt6Core.dll"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\Qt6Gui.dll"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\Qt6Widgets.dll"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\Qt6Svg.dll"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\platforms\qwindows.dll"; DestDir: "{app}\app\platforms"; Flags: ignoreversion
Source: "{#Stage}\app\msvcp140.dll"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\msvcp140_1.dll"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\msvcp140_2.dll"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\msvcp140_atomic_wait.dll"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\vcruntime140.dll"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\vcruntime140_1.dll"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "{#Stage}\app\concrt140.dll"; DestDir: "{app}\app"; Flags: ignoreversion
Source: "licenses\NOTICE.txt"; DestDir: "{app}\licenses"; Flags: ignoreversion
Source: "licenses\LGPL-3.0-only.txt"; DestDir: "{app}\licenses"; Flags: ignoreversion
Source: "licenses\GPL-3.0-only.txt"; DestDir: "{app}\licenses"; Flags: ignoreversion
Source: "QuickStart.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Stage}\src\bozhou.sh"; DestDir: "{app}\extras"; Flags: ignoreversion

[Icons]
Name: "{group}\泊舟 Bozhou"; Filename: "{app}\app\{#AppExe}"; WorkingDir: "{app}\app"
Name: "{group}\{cm:QuickStart}"; Filename: "{app}\QuickStart.txt"
Name: "{userdesktop}\泊舟 Bozhou"; Filename: "{app}\app\{#AppExe}"; WorkingDir: "{app}\app"; Tasks: desktopicon

[CustomMessages]
zh.QuickStart=使用说明
en.QuickStart=Quick start

[Run]
Filename: "{app}\app\{#AppExe}"; WorkingDir: "{app}\app"; Description: "{cm:LaunchProgram,泊舟 Bozhou}"; Flags: nowait postinstall skipifsilent

[Code]
function NextButtonClick(CurPageID: Integer): Boolean;
var
  Dir: String;
begin
  Result := True;
  if CurPageID = wpSelectDir then begin
    Dir := WizardDirValue;
    if (Pos(',', Dir) > 0) or (Pos(';', Dir) > 0) or (Copy(Dir, 2, 2) <> ':\') then begin
      if ActiveLanguage = 'zh' then
        MsgBox('请选择本地磁盘上的目录，路径中不能含逗号或分号。', mbError, MB_OK)
      else
        MsgBox('Select a local folder without commas or semicolons.', mbError, MB_OK);
      Result := False;
    end;
  end;
end;
