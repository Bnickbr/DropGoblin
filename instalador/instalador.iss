; Instalador para a conta do usuário, sem pedir administrador.
; Os textos em cada idioma ficam em [Messages] e [CustomMessages].
[Setup]
AppId={{6B0B1C59-3C0E-4C57-9C39-0E7E6D5B2F41}
AppName=DropGoblin
AppVersion=0.30.3
AppPublisher=Bnickbr
PrivilegesRequired=lowest
DefaultDirName={localappdata}\Programs\DropGoblin
DisableProgramGroupPage=yes
DisableDirPage=yes
UninstallDisplayName=DropGoblin
UninstallDisplayIcon={app}\DropGoblin.exe
SetupIconFile=..\aplicativo\icone.ico
WizardSmallImageFile=..\aplicativo\icone.png
OutputDir=saida
OutputBaseFilename=DropGoblin-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
CloseApplications=no
; Sempre pergunta o idioma. O do Windows, ou o da instalação anterior, já vem escolhido.
ShowLanguageDialog=yes

; Os nomes "en", "pt" etc. são o que o programa lê no Registro. Se o Windows estiver em
; outro idioma, vale o primeiro.
[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "pt"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"
Name: "it"; MessagesFile: "compiler:Languages\Italian.isl"

[Messages]
en.SelectLanguageLabel=Choose the language for Setup and for DropGoblin:
pt.SelectLanguageLabel=Escolha o idioma do instalador e do DropGoblin:
es.SelectLanguageLabel=Elija el idioma del instalador y de DropGoblin:
fr.SelectLanguageLabel=Choisissez la langue de l'installation et de DropGoblin :
it.SelectLanguageLabel=Scegli la lingua dell'installazione e di DropGoblin:
; O Windows 11 esconde os ícones novos, e só quem usa pode tirá-los de lá.
en.FinishedLabel=[name] is installed.%n%nThe goblin lives next to the clock. Can't see him? Click the ^ arrow and drag him out, next to the clock.
pt.FinishedLabel=O [name] está instalado.%n%nO goblin fica perto do relógio. Não está vendo? Clique na setinha ^ e arraste o goblin para perto do relógio.
es.FinishedLabel=[name] está instalado.%n%nEl goblin se queda junto al reloj. ¿No lo ve? Haga clic en la flechita ^ y arrastre el goblin junto al reloj.
fr.FinishedLabel=[name] est installé.%n%nLe goblin reste près de l'horloge. Vous ne le voyez pas ? Cliquez sur la petite flèche ^ et faites glisser le goblin près de l'horloge.
it.FinishedLabel=[name] è installato.%n%nIl goblin resta accanto all'orologio. Non si vede? Fare clic sulla freccetta ^ e trascinare il goblin accanto all'orologio.

[CustomMessages]
en.Iniciar=Start with Windows (recommended)
pt.Iniciar=Iniciar com o Windows (recomendado)
es.Iniciar=Iniciar con Windows (recomendado)
fr.Iniciar=Démarrer avec Windows (recommandé)
it.Iniciar=Avvia con Windows (consigliato)
en.Atalho=Create a desktop shortcut
pt.Atalho=Criar atalho na área de trabalho
es.Atalho=Crear un acceso directo en el escritorio
fr.Atalho=Créer un raccourci sur le bureau
it.Atalho=Crea un collegamento sul desktop
en.Abrir=Open now
pt.Abrir=Abrir agora
es.Abrir=Abrir ahora
fr.Abrir=Ouvrir maintenant
it.Abrir=Apri ora
en.Apagar=Delete the game history too?
pt.Apagar=Apagar também o histórico de jogos?
es.Apagar=¿Borrar también el historial de juegos?
fr.Apagar=Supprimer aussi l'historique des jeux ?
it.Apagar=Eliminare anche la cronologia dei giochi?

[Tasks]
Name: "iniciar"; Description: "{cm:Iniciar}"
Name: "atalho"; Description: "{cm:Atalho}"; Flags: unchecked

[Files]
Source: "..\aplicativo\DropGoblin.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\aplicativo\vcruntime140.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\aplicativo\vcruntime140_1.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\aplicativo\icone.png"; DestDir: "{app}"; DestName: "DropGoblin.png"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\THIRD-PARTY-LICENSES.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\DropGoblin"; Filename: "{app}\DropGoblin.exe"
Name: "{userdesktop}\DropGoblin"; Filename: "{app}\DropGoblin.exe"; Tasks: atalho

[Registry]
Root: HKCU; Subkey: "Software\DropGoblin"; ValueType: string; ValueName: "Language"; ValueData: "{language}"; Flags: uninsdeletekey
; O próprio programa grava estas chaves. Aqui elas entram para sair na desinstalação.
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "DropGoblin"; ValueData: """{app}\DropGoblin.exe"" --minimized"; Tasks: iniciar
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: none; ValueName: "DropGoblin"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\AppUserModelId\Bnickbr.DropGoblin"; ValueType: none; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\dropgoblin"; ValueType: none; Flags: uninsdeletekey

[Run]
Filename: "{app}\DropGoblin.exe"; Description: "{cm:Abrir}"; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "{app}\DropGoblin.exe"; Parameters: "--exit"; RunOnceId: "sair"

[Code]
// Na atualização, fecha o programa antes de trocar o arquivo.
function PrepareToInstall(var NeedsRestart: Boolean): String;
var Codigo: Integer; Programa: String;
begin
  Programa := ExpandConstant('{app}\DropGoblin.exe');
  if FileExists(Programa) then
    Exec(Programa, '--exit', '', SW_HIDE, ewWaitUntilTerminated, Codigo);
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
  if (CurUninstallStep = usPostUninstall) and DirExists(ExpandConstant('{localappdata}\DropGoblin')) then
    if SuppressibleMsgBox(CustomMessage('Apagar'), mbConfirmation, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES then
      DelTree(ExpandConstant('{localappdata}\DropGoblin'), True, True, True);
end;
