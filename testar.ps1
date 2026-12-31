# Confere tudo de uma vez, em menos de um minuto.
#   .\testar.ps1          testes, estilo, compilação e o programa de verdade
#   .\testar.ps1 -Fotos   e fotografa a janela nos cinco idiomas, em testes\fotos
# Abre janelas e consulta as lojas. Usa uma pasta de dados temporária e devolve o
# registro do Windows como estava.
param([switch]$Fotos)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$relogio = [Diagnostics.Stopwatch]::StartNew()
$script:erros = 0
function Conferir([string]$O, [bool]$Certo, [string]$Detalhe = '') {
    if (-not $Certo) { $script:erros++ }
    '{0,5:n1} s  {1}  {2} {3}' -f $relogio.Elapsed.TotalSeconds, $(if ($Certo) { 'ok   ' } else { 'FALHA' }), $O, $Detalhe | Write-Host
}

if (Get-Process DropGoblin -ErrorAction SilentlyContinue) { throw 'O DropGoblin está aberto. Feche em Sair, no ícone perto do relógio, e tente de novo.' }

$saida = blood test
Conferir 'testes automáticos' ($LASTEXITCODE -eq 0) ($saida | Select-Object -Last 1)
if ($LASTEXITCODE -ne 0) { $saida; exit 1 }
$saida = blood lint
Conferir 'estilo' ($LASTEXITCODE -eq 0 -and "$saida" -match ' 0 lint') ($saida | Select-Object -Last 1)
& .\empacotar.ps1 -SoPrograma | Out-Null
Conferir 'compilação' $true

$exe = "$PSScriptRoot\aplicativo\DropGoblin.exe"
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type -ReferencedAssemblies System.Drawing @'
using System; using System.Drawing; using System.Runtime.InteropServices; using System.Text;
public static class J {
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr FindWindowW(string c, IntPtr t);
    [DllImport("user32.dll")] static extern IntPtr GetDlgItem(IntPtr h, int i);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr h);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr FindWindowExW(IntPtr pai, IntPtr depois, string c, IntPtr t);
    [DllImport("user32.dll")] static extern int GetWindowThreadProcessId(IntPtr h, out int p);
    [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr h, uint m, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
    [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(Point p);
    [DllImport("user32.dll")] static extern IntPtr GetAncestor(IntPtr h, uint f);
    [DllImport("user32.dll")] static extern int GetWindowLongW(IntPtr h, int i);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("shell32.dll")] static extern int SHQueryUserNotificationState(out int s);
    struct R { public int l, t, r, b; }
    static IntPtr H { get { return FindWindowW("DropGoblin", IntPtr.Zero); } }
    public static bool Existe { get { return H != IntPtr.Zero; } }
    public static bool Visivel { get { return Existe && IsWindowVisible(H); } }
    public static bool NaFrente { get { return GetForegroundWindow() == H; } }
    public static int DonoDaFrente { get { int p; GetWindowThreadProcessId(GetForegroundWindow(), out p); return p; } }
    public static bool PresaNoTopo { get { return (GetWindowLongW(H, -20) & 8) != 0; } }
    public static bool PorCima { get { R r; GetWindowRect(H, out r); return GetAncestor(WindowFromPoint(new Point((r.l + r.r) / 2, (r.t + r.b) / 2)), 2) == H; } }
    public static bool TelaCheia { get { int s; SHQueryUserNotificationState(out s); return s >= 2 && s <= 4; } }
    public static string Situacao { get { var s = new StringBuilder(512); GetWindowTextW(GetDlgItem(H, 106), s, 512); return s.ToString(); } }
    public static bool Verificando { get { return !IsWindowEnabled(GetDlgItem(H, 105)); } }
    // Quantas linhas aparecem no mapa e no histórico.
    public static int Linhas(int primeira, int n) { int v = 0; for (int i = 0; i < n; i++) if (IsWindowVisible(GetDlgItem(H, primeira + i))) v++; return v; }
    // O menu aberto pelo programa, e as teclas para ele.
    static IntPtr Menu { get { int dono, p; GetWindowThreadProcessId(H, out dono); for (var m = FindWindowExW(IntPtr.Zero, IntPtr.Zero, "#32768", IntPtr.Zero); m != IntPtr.Zero; m = FindWindowExW(IntPtr.Zero, m, "#32768", IntPtr.Zero)) { GetWindowThreadProcessId(m, out p); if (p == dono && IsWindowVisible(m)) return m; } return IntPtr.Zero; } }
    public static bool MenuAberto { get { return Menu != IntPtr.Zero; } }
    public static void Apertar(int controle) { PostMessageW(GetDlgItem(H, controle), 0xF5, IntPtr.Zero, IntPtr.Zero); }
    public static void Tecla(int codigo) { PostMessageW(H, 0x100, (IntPtr)codigo, (IntPtr)1); }
    public static void FotoDaTela(string arquivo) {
        R r, m; GetWindowRect(H, out r); if (GetWindowRect(Menu, out m)) { r.t = Math.Min(r.t, m.t); r.r = Math.Max(r.r, m.r); r.b = Math.Max(r.b, m.b); }
        using (var b = new Bitmap(r.r - r.l, r.b - r.t)) { using (var g = Graphics.FromImage(b)) g.CopyFromScreen(r.l, r.t, 0, 0, b.Size); b.Save(arquivo); }
    }
    public static void Sair() { PostMessageW(H, 0x8003, IntPtr.Zero, IntPtr.Zero); }
    public static void Foto(string arquivo) {
        R r; GetWindowRect(H, out r);
        using (var b = new Bitmap(r.r - r.l, r.b - r.t)) {
            using (var g = Graphics.FromImage(b)) { var dc = g.GetHdc(); PrintWindow(H, dc, 2); g.ReleaseHdc(dc); }
            b.Save(arquivo);
        }
    }
    // O som que sai de um processo agora, de 0 a 1. Sem placa de som, -1.
    [ComImport, Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")] class Aparelhos { }
    [Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IAparelhos { void a(); void Padrao(int f, int p, out IAparelho d); }
    [Guid("D666063F-1587-4E43-81F1-B948E807363F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IAparelho { void Ativar(ref Guid i, int c, IntPtr p, [MarshalAs(UnmanagedType.IUnknown)] out object o); }
    [Guid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IGerente { void a(); void b(); void Lista(out ILista l); }
    [Guid("E2F5BB11-0570-40CA-ACDD-3AA01277DEE8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface ILista { void Quantos(out int n); void Um(int i, [MarshalAs(UnmanagedType.IUnknown)] out object s); }
    [Guid("bfb7ff88-7239-4fc9-8fa2-07c950be9c6d"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface ISessao { void a(); void b(); void c(); void d(); void e(); void f(); void g(); void h(); void i(); void j(); void k(); void Processo(out int p); }
    [Guid("C02216F6-8C67-4B5B-9D00-D008E73E0064"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IMedidor { void Pico(out float v); }
    public static float Som(int processo) {
        try {
            IAparelho d; ((IAparelhos)new Aparelhos()).Padrao(0, 1, out d);
            var id = typeof(IGerente).GUID; object o; d.Ativar(ref id, 23, IntPtr.Zero, out o);
            ILista l; ((IGerente)o).Lista(out l); int n; l.Quantos(out n);
            for (int i = 0; i < n; i++) {
                object s; l.Um(i, out s); int p; ((ISessao)s).Processo(out p);
                if (p == processo) { float v; ((IMedidor)s).Pico(out v); return v; }
            }
            return 0;
        } catch (COMException) { return -1; }
    }
}
'@
[void][J]::SetProcessDPIAware()

$temporaria = Join-Path $env:TEMP "dropgoblin-teste-$PID"
$dados = New-Item -ItemType Directory -Force "$temporaria\DropGoblin"
$estado = "$dados\state.json"
$chaves = 'Software\DropGoblin', 'Software\Classes\dropgoblin', 'Software\Classes\AppUserModelId\Bnickbr.DropGoblin'

function Abrir([string]$Como) {
    $antes = $env:LOCALAPPDATA
    $env:LOCALAPPDATA = $temporaria
    try { $p = if ($Como) { Start-Process $exe $Como -PassThru } else { Start-Process $exe -PassThru } } finally { $env:LOCALAPPDATA = $antes }
    $null = $p.Handle
    $p
}
function Fechar($P) { [J]::Sair(); if (-not $P.WaitForExit(5000)) { $P.Kill(); Conferir 'fecha quando pedido' $false } }
# Espera só o necessário. Devolve se aconteceu.
function Esperar([scriptblock]$O, [double]$Segundos) {
    $t = [Diagnostics.Stopwatch]::StartNew()
    while ($t.Elapsed.TotalSeconds -lt $Segundos) { [Windows.Forms.Application]::DoEvents(); if (& $O) { return $true }; Start-Sleep -Milliseconds 15 }
    $false
}
function Gravar($Agora, $Ultima, $Historico = @(), $Problemas = @()) {
    # O PowerShell troca uma lista vazia por nulo, e o programa recusaria o arquivo.
    $lista = { param($l) , @($l | Where-Object { $null -ne $_ }) }
    $e = @{ agora = (& $lista $Agora); historico = (& $lista $Historico); ultima = $Ultima; ultima_tentativa = $Ultima; tentativas = 0; problemas = (& $lista $Problemas) }
    [IO.File]::WriteAllText($estado, (ConvertTo-Json $e -Depth 6 -Compress))
}
function Ler { try { [IO.File]::ReadAllText($estado) | ConvertFrom-Json } catch { $null } }
function Checou { $e = Ler; $e -and $e.ultima_tentativa -gt 0 }

$tela = $null; $p = $null
try {
    foreach ($c in $chaves) { if (Test-Path "HKCU:\$c") { reg export "HKCU\$c" "$temporaria\$($chaves.IndexOf($c)).reg" /y | Out-Null } }
    [void](New-Item HKCU:\Software\DropGoblin -Force)
    Set-ItemProperty HKCU:\Software\DropGoblin Language pt

    # Alguém digitando em outra janela.
    $tela = New-Object Windows.Forms.Form -Property @{ Text = 'digitando'; Width = 900; Height = 700; StartPosition = 'CenterScreen' }
    $tela.Show(); $tela.Activate(); [void][J]::SetForegroundWindow($tela.Handle)
    [void](Esperar { [J]::GetForegroundWindow() -eq $tela.Handle } 2)
    $frente = [J]::GetForegroundWindow()

    $p = Abrir '--minute 200'
    [void](Esperar { [J]::Existe } 5)
    Conferir 'começa escondido' (-not [J]::Visivel)
    $abriu = Esperar { [J]::Visivel } 30
    $achou = @((Ler).agora | Where-Object { $_.quando -ne 'Lembrete' }).Count
    $calou = (Ler).problemas -join ', '
    if ($achou -eq 0) {
        Conferir 'consulta às lojas' (Checou) '- nenhum jogo grátis agora: a abertura sozinha não foi testada'
    } else {
        Conferir 'abre sozinho com jogo novo' $abriu "- $achou jogos$(if ($calou) { ", sem resposta de $calou" })"
        Conferir 'fica por cima, sem prender' ([J]::PorCima -and -not [J]::PresaNoTopo)
        $dono = if ([J]::GetForegroundWindow() -ne $frente) { "- na frente ficou $((Get-Process -Id ([J]::DonoDaFrente) -ErrorAction SilentlyContinue).Name)" }
        Conferir 'não tira o teclado de quem digita' (-not [J]::NaFrente) $dono
        $script:pico = 0
        [void](Esperar { $script:pico = [Math]::Max($script:pico, [J]::Som($p.Id)); $script:pico -gt 0.1 } 1.2)
        # Este endereço só existe no Windows 11 recente.
        $silencio = try { [string][Windows.UI.Notifications.ToastNotificationManager, Windows.UI.Notifications, ContentType = WindowsRuntime]::GetDefault().NotificationMode } catch { '' }
        if ($silencio -and $silencio -ne 'Unrestricted') { Conferir 'baú mudo no Não perturbe' ($script:pico -eq 0) }
        else { Conferir 'baú faz barulho' ($script:pico -gt 0.1) "- pico $($script:pico)" }
        Fechar $p

        $e = Ler; Gravar $e.agora 0 $e.historico
        $p = Abrir '--minute 200'
        $checou = Esperar { Checou } 30
        $abriu = Esperar { [J]::Visivel } 1.5
        # Uma loja que falhou na primeira consulta e respondeu na segunda traz jogos novos.
        $novos = @((Ler).agora | Where-Object { $_.link -notin $e.agora.link }).Count
        if ($novos) { Conferir 'jogo repetido' $abriu "- não testado: uma loja respondeu só agora, com $novos novos" }
        else { Conferir 'jogo repetido não abre a janela' ($checou -and -not $abriu) }
        Fechar $p

        Gravar @() 0
        $tela.FormBorderStyle = 'None'; $tela.TopMost = $true; $tela.Bounds = [Windows.Forms.Screen]::PrimaryScreen.Bounds
        $tela.Activate(); [void][J]::SetForegroundWindow($tela.Handle)
        if (Esperar { [J]::TelaCheia } 5) {
            $p = Abrir '--minute 200'
            $checou = Esperar { Checou } 30
            Conferir 'em tela cheia, espera' ($checou -and -not (Esperar { [J]::Visivel } 1.5))
            $tela.Close()
            Conferir 'abre quando a tela cheia acaba' (Esperar { [J]::Visivel } 20)
        } else { Conferir 'em tela cheia, espera' $false '- o Windows não reconheceu a tela cheia' }
    }
    Fechar $p; $p = $null
    if (-not $tela.IsDisposed) { $tela.Close() }

    $album = New-Item -ItemType Directory -Force "$PSScriptRoot\testes\fotos"
    $agora = ([DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()) * 1000000
    $hora = 3600000000000

    # Um jogo achado ontem e não aberto acaba em 10 horas: a janela abre uma vez só.
    $perto = @{ titulo = 'Quase no fim'; loja = 'GOG'; tipo = 'Jogo'; quando = 'Ate'; link = 'ftp://exemplo'; vence = [long]($agora + 10 * $hora) }
    $ontem = $perto.Clone(); $ontem.quando = @{ Avisado = @{ '0' = (Get-Date).AddDays(-1).ToString('yyyy-MM-dd') } }
    Gravar @($perto) $agora @($ontem)
    Remove-Item "$dados\opened.json" -ErrorAction SilentlyContinue
    $p = Abrir '--minute 200'
    $abriu = Esperar { [J]::Visivel } 5
    $disse = [J]::Situacao
    if ($Fotos) { [J]::Foto("$album\ultimo-aviso.png") }
    Conferir 'último aviso abre a janela' ($abriu -and $disse -match 'Quase no fim' -and -not [J]::NaFrente -and -not [J]::PresaNoTopo) "- $disse"
    # As notificações que o Windows guardou deste programa.
    $textos = { try { @([Windows.UI.Notifications.ToastNotificationManager, Windows.UI.Notifications, ContentType = WindowsRuntime]::History.GetHistory('Bnickbr.DropGoblin') | ForEach-Object { $_.Content.InnerText }) -join '|' } catch { "erro: $_" } }
    Conferir 'último aviso vira notificação' (Esperar { (& $textos) -match 'Quase no fim' } 3)
    Fechar $p
    $p = Abrir '--minute 200'
    Conferir 'último aviso não se repete' (-not (Esperar { [J]::Visivel } 1.5))
    Fechar $p; $p = $null

    # Desmarca a primeira loja, a Epic, pelo menu, e confere que o jogo dela some da janela.
    $um = { param($t, $l) @{ titulo = $t; loja = $l; tipo = 'Jogo'; quando = 'Ate'; link = 'ftp://exemplo'; vence = [long]($agora + 80 * $hora) } }
    Gravar @((& $um 'Da Epic' 'Epic'), (& $um 'Da GOG' 'GOG')) $agora
    $p = Abrir ''
    [void](Esperar { [J]::Visivel -and [J]::Situacao } 10)
    $antes = [J]::Linhas(200, 4)
    [J]::Apertar(110)
    $menu = Esperar { [J]::MenuAberto } 3
    if ($Fotos) { Start-Sleep -Milliseconds 400; [J]::FotoDaTela("$album\menu-lojas.png") }
    [J]::Tecla(0x28); [J]::Tecla(0x0D)
    $sumiu = Esperar { [J]::Linhas(200, 4) -eq 1 } 3
    $reabriu = Esperar { [J]::MenuAberto } 3
    [J]::Tecla(0x1B)
    $fechou = Esperar { -not [J]::MenuAberto } 3
    $gravou = (Test-Path "$dados\stores.json") -and -not ([IO.File]::ReadAllText("$dados\stores.json") | ConvertFrom-Json).epic
    Conferir 'escolha de lojas' ($antes -eq 2 -and $menu -and $sumiu -and $reabriu -and $fechou -and $gravou -and -not [J]::Verificando) "- $antes $menu $sumiu $reabriu $fechou $gravou"

    # Marca de novo: o jogo volta na hora, e começa uma busca.
    [J]::Apertar(110); [void](Esperar { [J]::MenuAberto } 3); [J]::Tecla(0x28); [J]::Tecla(0x0D)
    $voltou = Esperar { [J]::Linhas(200, 4) -eq 2 } 3
    [void](Esperar { [J]::MenuAberto } 3); [J]::Tecla(0x1B)
    Conferir 'loja marcada pede uma busca' ($voltou -and (Esperar { [J]::Verificando } 3)) "- $voltou"
    [void](Esperar { -not [J]::Verificando } 40)
    Fechar $p; $p = $null
    Remove-Item "$dados\stores.json"

    # Escolhe 00:00: em Ajustes, o último item; na lista de horas, o segundo.
    Gravar @() $agora
    $p = Abrir ''
    [void](Esperar { [J]::Visivel -and [J]::Situacao } 10)
    [J]::Apertar(110); [void](Esperar { [J]::MenuAberto } 3); [J]::Tecla(0x26); [J]::Tecla(0x0D); Start-Sleep -Milliseconds 300
    $horas = [J]::MenuAberto
    if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::FotoDaTela("$album\menu-horas.png") }
    [J]::Tecla(0x28); [J]::Tecla(0x28); [J]::Tecla(0x0D)
    $gravou = Esperar { (Test-Path "$dados\schedule.json") -and ([IO.File]::ReadAllText("$dados\schedule.json") | ConvertFrom-Json).hora -eq 0 } 3
    [void](Esperar { [J]::Situacao -match '00:00' } 2)
    if ($Fotos) { [J]::Foto("$album\hora-escolhida.png") }
    Conferir 'escolha da hora' ($horas -and $gravou -and [J]::Situacao -match '00:00') "- $([J]::Situacao)"
    Fechar $p

    # A hora desta ronda acabou de passar. Só busca se a última foi antes dela.
    [IO.File]::WriteAllText("$dados\schedule.json", "{`"hora`":$((Get-Date).Hour)}")
    foreach ($caso in @(@('PC ligado depois da hora confere', 26, $true), @('com a ronda de hoje feita, espera', 0, $false))) {
        $antes = [long]($agora - $caso[1] * $hora)
        Gravar @() $antes
        $p = Abrir '--minute 200'
        $buscou = Esperar { $e = Ler; $e -and $e.ultima_tentativa -gt $antes } $(if ($caso[2]) { 30 } else { 2 })
        Conferir $caso[0] ($buscou -eq $caso[2])
        Fechar $p
    }
    $p = $null
    Remove-Item "$dados\schedule.json"

    if ($Fotos) {
        function Jogo($Titulo, $Loja, $Quando, $Horas, $Tipo = 'Jogo') { @{ titulo = $Titulo; loja = $Loja; tipo = $Tipo; quando = $Quando; link = 'ftp://exemplo'; vence = $(if ($Horas) { [long]($agora + $Horas * $hora) } else { 0 }) } }
        $vistos = (Jogo 'Avisado' 'Epic' @{ Avisado = @{ '0' = '2026-12-05' } } 0), (Jogo '' 'Luna' @{ ListaAvisada = @{ '0' = '2026-11-09' } } 0 $null), (Jogo 'Outro (DLC)' 'Steam' @{ Avisado = @{ '0' = '2025-01-31' } } 0)
        $ate = { param($h) Jogo "Em $h h" 'Epic' 'Ate' $h }
        $lembrete = Jogo '' 'Luna' 'Lembrete' 99 $null
        $casos = [ordered]@{
            prazos      = @((& $ate 0.5), (& $ate 14), (Jogo 'Dia certo' 'GOG' @{ NoDia = @{ '0' = '2027-01-09' } } 300), (Jogo 'Desde (DLC)' 'Luna' @{ Desde = @{ '0' = 8; '1' = 1 } } 700 'Dlc'))
            luna        = @($lembrete, (Jogo '' 'Luna' 'ListaDoMes' 99 $null), (Jogo 'Bloodshed' 'Luna' 'Disponivel' 99), (Jogo 'Sem prazo' 'Epic' 'SemPrazo' 0 $null))
            rola        = @(1..7 | ForEach-Object { & $ate (20 * $_) })
            lembrete    = @($lembrete)
            um_hoje     = @(& $ate 0.5)
            um_longe    = @(& $ate 80)
            dois_longe  = @((& $ate 80), (& $ate 90))
            sem_prazo   = @(Jogo 'X' 'Epic' 'SemPrazo' 0)
            vazio       = @()
            falha       = @()
            falha_jogo  = @(& $ate 80)
            memoria     = @()
        }
        $n = 0; $erradas = @()
        foreach ($lingua in 'pt', 'en', 'es', 'it', 'fr') {
            Set-ItemProperty HKCU:\Software\DropGoblin Language $lingua
            foreach ($c in $casos.Keys) {
                $problemas = if ($c -like 'falha*') { 'Epic', 'Adrenaline' } elseif ($c -eq 'memoria') { 'memoria' } else { @() }
                Gravar $casos[$c] $agora $(if ($c -eq 'vazio') { @() } else { $vistos }) $problemas
                $p = Abrir ''
                if (Esperar { [J]::Visivel -and [J]::Situacao } 10) { [J]::Foto("$album\$lingua-$c.png"); $n++ }
                $esperadas = "$([Math]::Min(4, $casos[$c].Count)) $(if ($c -eq 'vazio') { 0 } else { 3 }) False"
                if ("$([J]::Linhas(200, 4)) $([J]::Linhas(300, 3)) $([J]::Verificando)" -ne $esperadas) { $erradas += "$lingua-$c" }
                Fechar $p; $p = $null
            }
        }
        Conferir 'fotos da janela' ($n -eq 5 * $casos.Count -and -not $erradas) "- $n em testes\fotos $(if ($erradas) { "; sem o conteúdo certo: $erradas" })"
    }
} finally {
    if ($p -and -not $p.HasExited) { $p.Kill() }
    # Limpa a central, inclusive de avisos antigos do DropGoblin.
    try { [Windows.UI.Notifications.ToastNotificationManager, Windows.UI.Notifications, ContentType = WindowsRuntime]::History.Clear('Bnickbr.DropGoblin') } catch { 'As notificações de teste ficaram na central do Windows.' }
    if ($tela -and -not $tela.IsDisposed) { $tela.Close() }
    foreach ($c in $chaves) {
        if (Test-Path "HKCU:\$c") { Remove-Item -Recurse -Force "HKCU:\$c" }
        $copia = "$temporaria\$($chaves.IndexOf($c)).reg"
        if (Test-Path $copia) { cmd /c "reg import `"$copia`" 2>nul" | Out-Null }
    }
    Remove-Item -Recurse -Force $temporaria -ErrorAction SilentlyContinue
}
if ($script:erros) { "$($script:erros) falha(s)."; exit 1 }
'Tudo certo em {0:n0} segundos.' -f $relogio.Elapsed.TotalSeconds
