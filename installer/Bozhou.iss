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
MinVersion=10.0.19045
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
zh.WelcomeLabel2=安装程序将为当前用户安装 [name/ver]。%n%n默认检测 Windows Terminal、Codex CLI 和 Antigravity CLI。缺少的组件将从官方源下载到安装目录。全部缺少时需下载约 545 MB，建议预留 1.5 GB。可在后续步骤取消。%n%n更新前请保存工作并关闭泊舟及其终端。Docker 模式需另行配置。
en.WelcomeLabel2=This wizard installs [name/ver] for the current user. The app is in Chinese.%n%nBy default, missing copies of Windows Terminal, Codex CLI and Antigravity CLI are downloaded from official sources to the app folder (up to 545 MB, allow 1.5 GB free). You can skip this step.%n%nClose Bozhou and its terminals before updating. Docker requires separate setup.

[Tasks]
Name: "tools"; Description: "{cm:PrepareTools}"; GroupDescription: "{cm:RuntimeTools}"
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
zh.RuntimeTools=运行依赖
en.RuntimeTools=Runtime tools
zh.PrepareTools=自动检测并安装缺少的 Windows Terminal、Codex CLI 和 Antigravity CLI
en.PrepareTools=Check and install missing Windows Terminal, Codex CLI and Antigravity CLI
zh.GettingTools=正在准备运行依赖，可在泊舟的设置中重试…
en.GettingTools=Preparing tools. You can retry from Settings in Bozhou.

[Run]
Filename: "{app}\app\{#AppExe}"; Parameters: "--setup-tools"; WorkingDir: "{app}\app"; Tasks: tools; StatusMsg: "{cm:GettingTools}"; Flags: skipifsilent waituntilterminated
Filename: "{app}\app\{#AppExe}"; Parameters: "--setup-tools-silent"; WorkingDir: "{app}\app"; Tasks: tools; StatusMsg: "{cm:GettingTools}"; Flags: skipifnotsilent runhidden waituntilterminated
Filename: "{app}\app\{#AppExe}"; WorkingDir: "{app}\app"; Description: "{cm:LaunchProgram,泊舟 Bozhou}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: dirifempty; Name: "{app}\runtime"

[Code]
function FileAttrs(Path: String): Cardinal;
  external 'GetFileAttributesW@kernel32.dll stdcall';

function PlainDirectory(Path: String): Boolean;
begin
  Result := (FileAttrs(Path) and $410) = $10;
end;

procedure RemoveManagedPackage(Folder, Digest: String);
var
  Dir: String;
  Marker: AnsiString;
begin
  Dir := ExpandConstant('{app}\runtime\') + Folder;
  if PlainDirectory(Dir) and LoadStringFromFile(Dir + '\.bozhou', Marker)
    and (String(Marker) = Digest) then
    DelTree(Dir, True, True, True);
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  { Evaluate ownership now. Components can be installed or removed after setup. }
  if (CurUninstallStep = usUninstall) and PlainDirectory(ExpandConstant('{app}\runtime')) then begin
    RemoveManagedPackage('terminal-1.25.3521.0', 'cb1628dab101d77713bbe180d53fdb8b47caedb42172cc0c4e02f45658091d21');
    RemoveManagedPackage('codex-0.179.0', '8de841b1c6a3615a95f573ea20825d8b1f7f3c545a8dc6ebc5c1e0fcb0c1cf16');
    RemoveManagedPackage('agy-1.6.1', 'd198efc2f2b164e5f8662646967354df2ff73f7d36180ff4d5d9833a2190060b');
    DeleteFile(ExpandConstant('{app}\runtime\setup-status.json'));
  end;
end;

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
