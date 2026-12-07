; ═══════════════════════════════════════════════════════════════════
;  Fraktal612 – Windows-Installer (Inno Setup)
;  Wird automatisch vom GitHub-Build erzeugt (.github/workflows/build.yml).
; ═══════════════════════════════════════════════════════════════════
#ifndef MyAppVersion
  #define MyAppVersion "1.4.0"
#endif
#define Root "..\.."
#define Build Root + "\build\Fraktal612_artefacts\Release"

[Setup]
AppId={{8F3C2A51-6D2E-4B7A-9C11-F612A0B1C612}
AppName=Fraktal612
AppVersion={#MyAppVersion}
AppVerName=Fraktal612 {#MyAppVersion}
AppPublisher=Richard Blaha
AppPublisherURL=https://richblaha.com
AppSupportURL=https://richblaha.com
DefaultDirName={autopf}\Fraktal612
DefaultGroupName=Fraktal612
DisableProgramGroupPage=yes
LicenseFile={#Root}\LICENSE
OutputDir={#Root}\Installer\Output
OutputBaseFilename=Fraktal612-{#MyAppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UsedUserAreasWarning=no
UninstallDisplayIcon={app}\Fraktal612.exe

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "german";  MessagesFile: "compiler:Languages\German.isl"

[Types]
Name: "full";   Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3";    Description: "VST3 plugin";                     Types: full custom
Name: "app";     Description: "Standalone app";                  Types: full custom
Name: "content"; Description: "Factory presets and samples (Documents\Fraktal612)"; Types: full custom

[Files]
; VST3 → C:\Program Files\Common Files\VST3
Source: "{#Build}\VST3\Fraktal612.vst3\*"; DestDir: "{commoncf64}\VST3\Fraktal612.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion; Components: vst3
; Standalone
Source: "{#Build}\Standalone\Fraktal612.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: app
; Dokumente
Source: "README.txt";                                   DestDir: "{app}"; Flags: ignoreversion isreadme
Source: "{#Root}\Installer\Docs\CHANGELOG.txt";          DestDir: "{app}"; Flags: ignoreversion
Source: "{#Root}\Installer\Docs\THIRD-PARTY-NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Root}\LICENSE";                               DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion
; Presets + Samples → Dokumente\Fraktal612 (vorhandene Dateien bleiben unangetastet)
Source: "{#Root}\Installer\Factory\Presets\*"; DestDir: "{userdocs}\Fraktal612\Presets"; Flags: recursesubdirs createallsubdirs onlyifdoesntexist uninsneveruninstall skipifsourcedoesntexist; Components: content
Source: "{#Root}\Installer\Factory\Samples\*"; DestDir: "{userdocs}\Fraktal612\Samples"; Flags: recursesubdirs createallsubdirs onlyifdoesntexist uninsneveruninstall skipifsourcedoesntexist; Components: content

[Icons]
Name: "{group}\Fraktal612"; Filename: "{app}\Fraktal612.exe"; Components: app
Name: "{autodesktop}\Fraktal612"; Filename: "{app}\Fraktal612.exe"; Tasks: desktopicon; Components: app

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Components: app; Flags: unchecked

[Run]
Filename: "{app}\Fraktal612.exe"; Description: "{cm:LaunchProgram,Fraktal612}"; Flags: nowait postinstall skipifsilent; Components: app
