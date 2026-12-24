; RatOS installer. Build with:
;   ISCC /DAppVersion=0.1.0 /DStageDir=<dir containing RatOS\> /DOutDir=<dir> ratos.iss
;
; Per-user by default (no admin prompt); the user may choose all users.
; Saves and settings live in %APPDATA%\RatOS and are NEVER touched by the
; installer, by updates or by the uninstaller.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
; Keep the dev suffix on the package, but the PE version must be numeric.
#define NumericVersion Copy(AppVersion, 1, Pos("-", AppVersion + "-") - 1)
#ifndef StageDir
  #define StageDir "..\..\dist\stage"
#endif
#ifndef OutDir
  #define OutDir "..\..\dist"
#endif

[Setup]
AppId={{6F0B8D5A-3C2E-4B7A-9E41-5A7D2C1B8F36}
AppName=RatOS
AppVersion={#AppVersion}
AppVerName=RatOS {#AppVersion}
AppPublisher=RatOS
DefaultDirName={autopf}\RatOS
DefaultGroupName=RatOS
UninstallDisplayIcon={app}\ratos.exe
UninstallDisplayName=RatOS
SetupIconFile=..\..\assets\icons\ratos.ico
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutDir}
OutputBaseFilename=RatOS-{#AppVersion}-windows-x64-setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
VersionInfoVersion={#NumericVersion}
VersionInfoProductName=RatOS
CloseApplications=yes
DisableProgramGroupPage=yes

[Languages]
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#StageDir}\RatOS\ratos.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\RatOS\ratvm.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\RatOS\memlab.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\RatOS\ratos.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\RatOS\ratos.png"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\RatOS\README.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\RatOS\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\RatOS\BETA_READINESS.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StageDir}\RatOS\docs\*"; DestDir: "{app}\docs"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#StageDir}\RatOS\licenses\*"; DestDir: "{app}\licenses"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\RatOS"; Filename: "{app}\ratos.exe"; IconFilename: "{app}\ratos.ico"
Name: "{group}\RatOS - README"; Filename: "{app}\README.txt"
Name: "{group}\{cm:UninstallProgram,RatOS}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\RatOS"; Filename: "{app}\ratos.exe"; IconFilename: "{app}\ratos.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\ratos.exe"; Description: "{cm:LaunchProgram,RatOS}"; Flags: nowait postinstall skipifsilent

; No [UninstallDelete] entry for %APPDATA%\RatOS: saves, settings and projects stay.
