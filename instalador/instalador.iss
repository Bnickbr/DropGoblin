; Instalador para a conta do usuário, sem pedir administrador.
[Setup]
AppId={{6B0B1C59-3C0E-4C57-9C39-0E7E6D5B2F41}
AppName=Jogos grátis
AppVersion=0.2.0
AppPublisher=Bnickbr
PrivilegesRequired=lowest
DefaultDirName={localappdata}\Programs\Jogos gratis
DisableProgramGroupPage=yes
DisableDirPage=yes
UninstallDisplayName=Jogos grátis
UninstallDisplayIcon={app}\resgate-jogos.exe
SetupIconFile=..\aplicativo\icone.ico
OutputDir=saida
OutputBaseFilename=instalar-jogos-gratis
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
CloseApplications=no

[Languages]
Name: "ptbr"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Tasks]
Name: "iniciar"; Description: "Iniciar com o Windows (recomendado)"
Name: "atalho"; Description: "Criar atalho na área de trabalho"; Flags: unchecked

[Files]
Source: "..\aplicativo\resgate-jogos.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\Jogos grátis"; Filename: "{app}\resgate-jogos.exe"
Name: "{userdesktop}\Jogos grátis"; Filename: "{app}\resgate-jogos.exe"; Tasks: atalho

[Registry]
; O próprio programa grava estas chaves. Aqui elas entram para sair na desinstalação.
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "ResgateDeJogos"; ValueData: """{app}\resgate-jogos.exe"" --minimizado"; Tasks: iniciar
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: none; ValueName: "ResgateDeJogos"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\AppUserModelId\Bnickbr.ResgateDeJogos"; ValueType: none; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\resgate-jogos"; ValueType: none; Flags: uninsdeletekey

[Run]
Filename: "{app}\resgate-jogos.exe"; Description: "Abrir agora"; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "{app}\resgate-jogos.exe"; Parameters: "--sair"; RunOnceId: "sair"

[Code]
// Na atualização, fecha o programa antes de trocar o arquivo.
function PrepareToInstall(var NeedsRestart: Boolean): String;
var Codigo: Integer; Programa: String;
begin
  Programa := ExpandConstant('{app}\resgate-jogos.exe');
  if FileExists(Programa) then
    Exec(Programa, '--sair', '', SW_HIDE, ewWaitUntilTerminated, Codigo);
  Result := '';
end;

// O programa substitui a tarefa agendada das versões anteriores. Sem isto, haveria dois avisos.
procedure CurStepChanged(CurStep: TSetupStep);
var Codigo: Integer;
begin
  if CurStep = ssPostInstall then
    Exec(ExpandConstant('{sys}\schtasks.exe'), '/Delete /F /TN "Resgate de jogos"', '', SW_HIDE, ewWaitUntilTerminated, Codigo);
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if (CurUninstallStep = usPostUninstall) and DirExists(ExpandConstant('{localappdata}\resgate-jogos')) then
    if SuppressibleMsgBox('Apagar também o histórico de jogos?', mbConfirmation, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES then
      DelTree(ExpandConstant('{localappdata}\resgate-jogos'), True, True, True);
end;
