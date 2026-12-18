#define ProductName "Reaper Studio"
#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef OutputDir
  #define OutputDir "dist\\installer"
#endif
#ifndef AppSourceDir
  #define AppSourceDir "package"
#endif
#ifndef MainExecutable
  #define MainExecutable "Reaper-Studio.exe"
#endif

[Setup]
AppId={{2C1B0E55-39B7-4B8E-A8C9-77A4D2D6A102}}
AppName={#ProductName}
AppVersion={#AppVersion}
AppPublisher=Ivan-VHS
DefaultDirName={localappdata}\Programs\Ivan-VHS\{#ProductName}
DefaultGroupName={#ProductName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\..\dist\installer
OutputBaseFilename={#ProductName}-Setup-{#AppVersion}-windows-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\{#MainExecutable}
CloseApplications=yes
RestartApplications=no

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
Source: "{#AppSourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{#ProductName}"; Filename: "{app}\{#MainExecutable}"
Name: "{autodesktop}\{#ProductName}"; Filename: "{app}\{#MainExecutable}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MainExecutable}"; Description: "Launch {#ProductName}"; Flags: postinstall nowait skipifsilent unchecked
