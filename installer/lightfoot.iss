; Lightfoot installer (Inno Setup 6). Builds one setup .exe that installs the
; game, its DLLs and the Visual C++ runtime, adds Start menu (and optionally
; desktop) shortcuts, and registers an uninstaller in Windows' Apps list.
;
; Build the Release game first, then either:
;   cmake --build --preset x64-release --target installer
; or compile this file directly with ISCC.exe. The result goes in installer\output\.

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#define GameBin "..\out\build\x64-release\bin"

[Setup]
AppId={{6B0C8E1D-4F7A-4C2E-9D3B-1A5E7F2C8B90}
AppName=Lightfoot
AppVersion={#AppVersion}
AppPublisher=Faith
DefaultDirName={autopf}\Lightfoot
DefaultGroupName=Lightfoot
UninstallDisplayIcon={app}\lightfoot.exe
OutputDir=output
OutputBaseFilename=Lightfoot-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
; Installs for everyone (Program Files) or, if the player prefers, just for them without admin rights.
PrivilegesRequiredOverridesAllowed=dialog

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
; The game, SFML/Box2D/OpenAL and the Visual C++ runtime DLLs all sit next to the exe.
Source: "{#GameBin}\lightfoot.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#GameBin}\*.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#GameBin}\resources\*"; DestDir: "{app}\resources"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Lightfoot"; Filename: "{app}\lightfoot.exe"; WorkingDir: "{app}"
Name: "{group}\Uninstall Lightfoot"; Filename: "{uninstallexe}"
Name: "{autodesktop}\Lightfoot"; Filename: "{app}\lightfoot.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\lightfoot.exe"; Description: "{cm:LaunchProgram,Lightfoot}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; Settings and best scores (see Platform::save_file), so uninstalling leaves nothing behind.
Type: filesandordirs; Name: "{userappdata}\Lightfoot"
