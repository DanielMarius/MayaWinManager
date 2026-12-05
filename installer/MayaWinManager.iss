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
DefaultDirName={autopf}\Maya\MayaWinManager
DefaultGroupName=Maya Win-Manager
UninstallDisplayName=Maya Win-Manager
UninstallDisplayIcon={app}\MayaNative.exe
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
CloseApplications=no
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

[Files]
Source: "{#ManagerBuildDir}\MayaNative.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#ManagerBuildDir}\MayaManagerWorker.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BrokerBuildDir}\MayaBroker.exe"; DestDir: "{app}\builds\Broker"; Flags: ignoreversion
Source: "{#RepoRoot}\VERSION"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#RepoRoot}\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#RepoRoot}\README.md"; DestDir: "{app}"; Flags: ignoreversion
#if FileExists(RepoRoot + "\CHANGELOG.md")
Source: "{#RepoRoot}\CHANGELOG.md"; DestDir: "{app}"; Flags: ignoreversion
#endif
#if FileExists(RepoRoot + "\REQUIREMENTS.md")
Source: "{#RepoRoot}\REQUIREMENTS.md"; DestDir: "{app}"; Flags: ignoreversion
#endif
Source: "{#RepoRoot}\build.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#RepoRoot}\src\*"; DestDir: "{app}\src"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#RepoRoot}\Broker\build.ps1"; DestDir: "{app}\Broker"; Flags: ignoreversion
Source: "{#RepoRoot}\Broker\build-media.ps1"; DestDir: "{app}\Broker"; Flags: ignoreversion
Source: "{#RepoRoot}\Broker\src\*"; DestDir: "{app}\Broker\src"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Maya Win-Manager"; Filename: "{app}\MayaNative.exe"; WorkingDir: "{app}"

[Run]
Filename: "{app}\MayaNative.exe"; Description: "Launch Maya Win-Manager"; WorkingDir: "{app}"; Flags: postinstall nowait skipifsilent runasoriginaluser
