#ifndef AppVersion
  #error AppVersion must be supplied by the build workflow.
#endif
#ifndef ManagerBuildDir
  #error ManagerBuildDir must be supplied by the build workflow.
#endif
#ifndef BrokerBuildDir
  #error BrokerBuildDir must be supplied by the build workflow.
#endif
#ifndef RepoRoot
  #error RepoRoot must be supplied by the build workflow.
#endif
#ifndef OutputDir
  #error OutputDir must be supplied by the build workflow.
#endif

[Setup]
AppId={{C551D8B8-77AF-48E8-8B42-FB46C7738B0A}
AppName=Maya Win-Manager
AppVersion={#AppVersion}
AppPublisher=DanielMarius
AppPublisherURL=https://github.com/DanielMarius/MayaWinManager
AppSupportURL=https://github.com/DanielMarius/MayaWinManager/issues
DefaultDirName={code:GetDefaultMayaRoot}
UsePreviousAppDir=no
DefaultGroupName=Maya Win-Manager
UninstallDisplayName=Maya Win-Manager
UninstallDisplayIcon={app}\MayaWinManager\MayaNative.exe
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
CloseApplications=yes
CloseApplicationsFilter=MayaNative.exe,MayaManagerWorker.exe,MayaMobileBridge.exe
RestartApplications=no
OutputDir={#OutputDir}
OutputBaseFilename=MayaWinManager-{#AppVersion}-Setup-x64-unsigned
SetupIconFile={#ManagerBuildDir}\Maya.ico
VersionInfoVersion={#AppVersion}
VersionInfoCompany=DanielMarius
VersionInfoDescription=Maya Win-Manager x64 installer
VersionInfoProductName=Maya Win-Manager
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Messages]
SelectDirDesc=Select the Maya root folder. Win-Manager and Broker will be installed in its MayaWinManager subfolder.

[Files]
Source: "{#ManagerBuildDir}\MayaNative.exe"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
Source: "{#ManagerBuildDir}\MayaManagerWorker.exe"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
Source: "{#ManagerBuildDir}\MayaMobileBridge.exe"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
Source: "{#BrokerBuildDir}\MayaBroker.exe"; DestDir: "{app}\MayaWinManager\builds\Broker"; Flags: ignoreversion
Source: "{#RepoRoot}\VERSION"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
Source: "{#RepoRoot}\CHANNEL"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
Source: "{#RepoRoot}\REVISION"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
Source: "{#RepoRoot}\LICENSE"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
Source: "{#RepoRoot}\README.md"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
#if FileExists(RepoRoot + "\CHANGELOG.md")
Source: "{#RepoRoot}\CHANGELOG.md"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
#endif
#if FileExists(RepoRoot + "\REQUIREMENTS.md")
Source: "{#RepoRoot}\REQUIREMENTS.md"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
#endif
Source: "{#RepoRoot}\build.ps1"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
Source: "{#RepoRoot}\tools\install-instant-companion.ps1"; DestDir: "{app}\MayaWinManager\tools"; Flags: ignoreversion
Source: "{#RepoRoot}\tools\test-instant-companion.ps1"; DestDir: "{app}\MayaWinManager\tools"; Flags: ignoreversion
Source: "{#RepoRoot}\tools\build-retention.ps1"; DestDir: "{app}\MayaWinManager\tools"; Flags: ignoreversion
Source: "{#RepoRoot}\tools\build-storage.ps1"; DestDir: "{app}\MayaWinManager\tools"; Flags: ignoreversion
Source: "{#RepoRoot}\tools\publish-latest-build.ps1"; DestDir: "{app}\MayaWinManager\tools"; Flags: ignoreversion
Source: "{#RepoRoot}\SOUL.md"; DestDir: "{app}\MayaWinManager"; Flags: ignoreversion
Source: "{#RepoRoot}\src\*"; DestDir: "{app}\MayaWinManager\src"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#RepoRoot}\skills\*"; DestDir: "{app}\MayaWinManager\skills"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#RepoRoot}\Broker\build.ps1"; DestDir: "{app}\MayaWinManager\Broker"; Flags: ignoreversion
Source: "{#RepoRoot}\Broker\build-media.ps1"; DestDir: "{app}\MayaWinManager\Broker"; Flags: ignoreversion
Source: "{#RepoRoot}\Broker\src\*"; DestDir: "{app}\MayaWinManager\Broker\src"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Maya Win-Manager"; Filename: "{app}\MayaWinManager\MayaNative.exe"; WorkingDir: "{app}\MayaWinManager"

[Run]
Filename: "{app}\MayaWinManager\MayaNative.exe"; Description: "Launch Maya Win-Manager"; WorkingDir: "{app}\MayaWinManager"; Flags: postinstall nowait skipifsilent runasoriginaluser
Filename: "{app}\MayaWinManager\MayaNative.exe"; WorkingDir: "{app}\MayaWinManager"; Flags: nowait runasoriginaluser; Check: ShouldAutoLaunchManager

[Code]
function GetDefaultMayaRoot(Param: String): String;
var
  PreviousAppPath: String;
  UninstallKey: String;
begin
  Result := ExpandConstant('{autopf}\Maya');
  UninstallKey := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{C551D8B8-77AF-48E8-8B42-FB46C7738B0A}_is1';
  if RegQueryStringValue(HKLM64, UninstallKey, 'Inno Setup: App Path', PreviousAppPath) then
  begin
    PreviousAppPath := RemoveBackslash(PreviousAppPath);
    if (CompareText(ExtractFileName(PreviousAppPath), 'MayaWinManager') = 0) or
       (CompareText(ExtractFileName(PreviousAppPath), 'WinManager') = 0) then
      PreviousAppPath := ExtractFileDir(PreviousAppPath);
    if PreviousAppPath <> '' then
      Result := PreviousAppPath;
  end;
end;

function ShouldAutoLaunchManager: Boolean;
begin
  Result := WizardSilent and (ExpandConstant('{param:AUTOSTART|0}') = '1');
end;
