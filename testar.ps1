# Confere o programa.
#   .\testar.ps1             o essencial, para o dia a dia
#   .\testar.ps1 -Fotos      e fotografa a janela em português, em testes\fotos
#   .\testar.ps1 -Completo   tudo, nos cinco idiomas. Para antes de publicar uma versão
# Abre janelas e consulta as lojas. Usa uma pasta de dados temporária e devolve o
# registro do Windows como estava.
param([switch]$Fotos, [switch]$Completo)
if ($Completo) { $Fotos = $true }
$linguas = @(if ($Completo) { 'pt', 'en', 'es', 'it', 'fr' } else { 'pt' })
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$relogio = [Diagnostics.Stopwatch]::StartNew()
$script:erros = 0
$script:pulados = 0
function Conferir([string]$O, [bool]$Certo, [string]$Detalhe = '') {
    if (-not $Certo) { $script:erros++ }
    '{0,5:n1} s  {1}  {2} {3}' -f $relogio.Elapsed.TotalSeconds, $(if ($Certo) { 'ok   ' } else { 'FALHA' }), $O, $Detalhe | Write-Host
}

# Alguns testes dependem da janela que está na frente, e o Windows não deixa tomar a frente de
# quem está usando outro programa.
function ConferirNaFrente([string]$O, [bool]$Certo, [string]$Detalhe = '') {
    if ($Certo -or -not $script:ocupado) { Conferir $O $Certo $Detalhe }
    else { $script:pulados++; '{0,5:n1} s  pulei  {1} - outra janela estava em uso: {2}' -f $relogio.Elapsed.TotalSeconds, $O, $script:ocupado | Write-Host }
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
Add-Type -ReferencedAssemblies System.Drawing, System.Windows.Forms, Accessibility @'
using System; using System.Drawing; using System.Runtime.InteropServices; using System.Text;
public static class J {
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr FindWindowW(string c, IntPtr t);
    [DllImport("user32.dll")] static extern IntPtr GetDlgItem(IntPtr h, int i);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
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
    [DllImport("user32.dll")] static extern bool GetGUIThreadInfo(int t, ref G g);
    struct R { public int l, t, r, b; }
    struct G { public int tamanho, estado; public IntPtr ativa, foco, presa, menu, movendo, cursor; public R r; }
    // O controle em que o teclado está.
    public static bool ComFoco(int controle) { int p; var g = new G(); g.tamanho = Marshal.SizeOf(g); return GetGUIThreadInfo(GetWindowThreadProcessId(H, out p), ref g) && g.foco != IntPtr.Zero && g.foco == GetDlgItem(H, controle); }
    static IntPtr H { get { return FindWindowW("DropGoblin", IntPtr.Zero); } }
    public static bool Existe { get { return H != IntPtr.Zero; } }
    public static bool Visivel { get { return Existe && IsWindowVisible(H); } }
    public static bool NaFrente { get { return GetForegroundWindow() == H; } }
    public static int DonoDaFrente { get { int p; GetWindowThreadProcessId(GetForegroundWindow(), out p); return p; } }
    public static bool PresaNoTopo { get { return (GetWindowLongW(H, -20) & 8) != 0; } }
    public static bool PorCima { get { R r; GetWindowRect(H, out r); return GetAncestor(WindowFromPoint(new Point((r.l + r.r) / 2, (r.t + r.b) / 2)), 2) == H; } }
    public static bool TelaCheia { get { int s; SHQueryUserNotificationState(out s); return s >= 2 && s <= 4; } }
    public static string Situacao { get { var s = new StringBuilder(512); GetWindowTextW(GetDlgItem(H, 106), s, 512); return s.ToString(); } }
    // Enquanto procura, o botão diz "Farejando...", em qualquer idioma com reticências.
    public static bool Verificando { get { return Escrito(105).EndsWith("..."); } }
    // Quantas linhas aparecem no mapa e no histórico.
    public static int Linhas(int primeira, int n) { int v = 0; for (int i = 0; i < n; i++) if (IsWindowVisible(GetDlgItem(H, primeira + i))) v++; return v; }
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr SendMessageW(IntPtr h, uint m, IntPtr w, string l);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr SendMessageW(IntPtr h, uint m, IntPtr w, StringBuilder l);
    public static void Escrever(int controle, string texto) { SendMessageW(GetDlgItem(H, controle), 0xC, IntPtr.Zero, texto); }
    public static string Escrito(int controle) { var s = new StringBuilder(512); SendMessageW(GetDlgItem(H, controle), 0xD, (IntPtr)512, s); return s.ToString(); }
    // O aviso de clique que o botão manda à janela. O BM_CLICK às vezes se perde atrás de outra janela.
    public static void Apertar(int controle) { PostMessageW(H, 0x111, (IntPtr)controle, GetDlgItem(H, controle)); }
    public static void Tecla(int codigo) { PostMessageW(H, 0x100, (IntPtr)codigo, (IntPtr)1); }
    public static void TeclaEm(int controle, int codigo) { PostMessageW(GetDlgItem(H, controle), 0x100, (IntPtr)codigo, (IntPtr)1); }
    // Em pontos da janela, com a tela na escala em que ela estiver.
    [DllImport("user32.dll")] static extern int GetDpiForWindow(IntPtr h);
    [DllImport("user32.dll")] static extern bool ClientToScreen(IntPtr h, ref Point p);
    public static void Roda(int x, int y, int passos) {
        int d = GetDpiForWindow(H); var p = new Point(x * d / 96, y * d / 96); ClientToScreen(H, ref p);
        PostMessageW(H, 0x20A, (IntPtr)(-120 * passos << 16), (IntPtr)(p.Y << 16 | p.X & 0xFFFF));
    }
    // Segura o meio do controle e puxa para baixo.
    public static void Arrastar(int controle, int pontos) {
        IntPtr c = GetDlgItem(H, controle); R r; GetWindowRect(c, out r); var o = new Point(0, 0); ClientToScreen(H, ref o);
        int d = GetDpiForWindow(H), x = (r.l + r.r) / 2 - o.X, y = (r.t + r.b) / 2 - o.Y;
        PostMessageW(c, 0x201, (IntPtr)1, (IntPtr)((r.b - r.t) / 2 << 16 | (r.r - r.l) / 2));
        for (int i = 1; i <= 4; i++) PostMessageW(H, 0x200, (IntPtr)1, (IntPtr)(y + pontos * d / 96 * i / 4 << 16 | x));
        PostMessageW(H, 0x202, IntPtr.Zero, (IntPtr)(y + pontos * d / 96 << 16 | x));
    }
    // O menu do ícone: abre como um clique com o botão direito, onde o mouse estiver.
    public static void AbrirMenu() { PostMessageW(H, 0x8001, IntPtr.Zero, (IntPtr)0x205); }
    public static IntPtr Menu { get {
        int nosso, p; GetWindowThreadProcessId(H, out nosso);
        for (IntPtr m = IntPtr.Zero; (m = FindWindowExW(IntPtr.Zero, m, "#32768", IntPtr.Zero)) != IntPtr.Zero; ) { GetWindowThreadProcessId(m, out p); if (p == nosso && IsWindowVisible(m)) return m; }
        return IntPtr.Zero;
    } }
    // O que o leitor de telas recebe.
    [DllImport("oleacc.dll")] static extern int AccessibleObjectFromWindow(IntPtr h, uint i, ref Guid g, [MarshalAs(UnmanagedType.Interface)] out Accessibility.IAccessible o);
    public static string NomesDoMenu { get {
        var g = typeof(Accessibility.IAccessible).GUID; Accessibility.IAccessible o; string s = "";
        if (AccessibleObjectFromWindow(Menu, 0xFFFFFFFC, ref g, out o) == 0) for (int i = 1; i <= o.accChildCount; i++) s += o.get_accName(i) + "|";
        return s;
    } }
    public static void FotoDoMenu(string arquivo) {
        R r; GetWindowRect(Menu, out r);
        using (var b = new Bitmap(r.r - r.l, r.b - r.t)) {
            // Da tela mesmo, só onde o menu está: o contorno é pintado depois, e o PrintWindow não o vê.
            using (var g = Graphics.FromImage(b)) g.CopyFromScreen(r.l, r.t, 0, 0, b.Size);
            b.Save(arquivo);
        }
    }
    // O balão perto do relógio.
    public static IntPtr Balao { get { return FindWindowW("DropGoblinBalao", IntPtr.Zero); } }
    public static string Fala { get { var s = new StringBuilder(512); GetWindowTextW(Balao, s, 512); return s.ToString(); } }
    public static bool BalaoNaTela { get { R r; GetWindowRect(Balao, out r); var a = System.Windows.Forms.Screen.FromPoint(new Point(r.l, r.t)).WorkingArea; return r.l >= a.Left && r.r <= a.Right && r.t >= a.Top && r.b <= a.Bottom; } }
    public static void ClicarNoBalao() { PostMessageW(Balao, 0x202, IntPtr.Zero, IntPtr.Zero); }
    public static void FotoDoBalao(string arquivo) {
        R r; GetWindowRect(Balao, out r);
        using (var b = new Bitmap(r.r - r.l, r.b - r.t)) {
            using (var g = Graphics.FromImage(b)) { g.Clear(Color.SteelBlue); var dc = g.GetHdc(); PrintWindow(Balao, dc, 2); g.ReleaseHdc(dc); }
            b.Save(arquivo);
        }
    }
    // Só o balão e a barra logo abaixo dele, para ver para onde o bico aponta.
    public static void CantoDaTela(string arquivo) {
        R r; GetWindowRect(Balao, out r);
        using (var b = new Bitmap(r.r - r.l, r.b - r.t + 60)) { using (var g = Graphics.FromImage(b)) g.CopyFromScreen(r.l, r.t, 0, 0, b.Size); b.Save(arquivo); }
    }
    public static int Largura { get { R r; GetWindowRect(H, out r); return r.r - r.l; } }
    public static void MudarEscala(int dpi) { PostMessageW(H, 0x8004, (IntPtr)(dpi << 16 | dpi), IntPtr.Zero); }
    public static void Mostrar() { PostMessageW(H, 0x8002, IntPtr.Zero, IntPtr.Zero); }
    public static void Trazer() { SetForegroundWindow(H); }
    public static void Sair() { PostMessageW(H, 0x8003, IntPtr.Zero, IntPtr.Zero); }
    public static void Foto(string arquivo) {
        R r; GetWindowRect(H, out r);
        using (var b = new Bitmap(r.r - r.l, r.b - r.t)) {
            // Logo que a janela abre, o Windows ainda pode mostrar só um fundo preto.
            for (int i = 0; i < 50; i++) {
                using (var g = Graphics.FromImage(b)) { var dc = g.GetHdc(); PrintWindow(H, dc, 2); g.ReleaseHdc(dc); }
                if ((b.GetPixel(b.Width / 2, b.Height / 2).ToArgb() & 0xFFFFFF) != 0) break;
                System.Threading.Thread.Sleep(20);
            }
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
function Fechar($P) { [J]::Sair(); if (-not $P.WaitForExit(5000)) { $P.Kill(); if (-not $script:ocupado) { Conferir 'fecha quando pedido' $false } } }
# Espera só o necessário. Devolve se aconteceu.
function Esperar([scriptblock]$O, [double]$Segundos) {
    $t = [Diagnostics.Stopwatch]::StartNew()
    while ($t.Elapsed.TotalSeconds -lt $Segundos) { [Windows.Forms.Application]::DoEvents(); if (& $O) { return $true }; Start-Sleep -Milliseconds 15 }
    $false
}
function Gravar($Agora, $Ultima, $Historico = @(), $Problemas = @()) {
    # O PowerShell troca uma lista vazia por nulo, e o programa recusaria o arquivo.
    $lista = { param($l) , @($l | Where-Object { $null -ne $_ }) }
    $breve = { $_.quando -is [hashtable] -and $_.quando.Comeca }
    $e = @{ agora = (& $lista ($Agora | Where-Object { -not (& $breve) })); em_breve = (& $lista ($Agora | Where-Object $breve)); historico = (& $lista $Historico); ultima = $Ultima; ultima_tentativa = $Ultima; tentativas = 0; problemas = (& $lista $Problemas) }
    [IO.File]::WriteAllText($estado, (ConvertTo-Json $e -Depth 6 -Compress))
}
function Ler { try { [IO.File]::ReadAllText($estado) | ConvertFrom-Json } catch { $null } }
function Checou { $e = Ler; $e -and $e.ultima_tentativa -gt 0 }

$tela = $null; $p = $null
try {
    foreach ($c in $chaves) { if (Test-Path "HKCU:\$c") { reg export "HKCU\$c" "$temporaria\$($chaves.IndexOf($c)).reg" /y | Out-Null } }
    [void](New-Item HKCU:\Software\DropGoblin -Force)
    Set-ItemProperty HKCU:\Software\DropGoblin Language pt

    # A frase do dia já foi dita: nenhum balão aparece no meio dos outros testes.
    $calar = { [IO.File]::WriteAllText("$dados\chat.json", (ConvertTo-Json @{ dia = (Get-Date -Format 'yyyy-MM-dd'); contadas = 0; semente = 0 } -Compress)) }
    & $calar

    # Alguém digitando em outra janela.
    $tela = New-Object Windows.Forms.Form -Property @{ Text = 'teste do DropGoblin'; Width = 320; Height = 140; StartPosition = 'CenterScreen'; BackColor = 'Black' }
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
        Conferir 'abre sozinho com jogo novo' $abriu "- $achou jogos, $(@((Ler).agora | Where-Object { $_.valor }).Count) com preço$(if ($calou) { ", sem resposta de $calou" })"
        Conferir 'fica por cima, sem prender' ([J]::PorCima -and -not [J]::PresaNoTopo)
        $dono = if ([J]::GetForegroundWindow() -ne $frente) { "- na frente ficou $((Get-Process -Id ([J]::DonoDaFrente) -ErrorAction SilentlyContinue).Name)" }
        Conferir 'não tira o teclado de quem digita' (-not [J]::NaFrente) $dono
        $script:pico = 0
        [void](Esperar { $script:pico = [Math]::Max($script:pico, [J]::Som($p.Id)); $script:pico -gt 0.1 } 1.2)
        # Este endereço só existe no Windows 11 recente.
        $silencio = try { [string][Windows.UI.Notifications.ToastNotificationManager, Windows.UI.Notifications, ContentType = WindowsRuntime]::GetDefault().NotificationMode } catch { '' }
        if ($silencio -and $silencio -ne 'Unrestricted') { Conferir 'baú mudo no Não perturbe' ($script:pico -eq 0) }
        else { Conferir 'baú faz barulho' ($script:pico -gt 0.1) "- pico $($script:pico)" }
    }
    if ($achou -and $Completo) {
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
    $gratis = (Ler).agora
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
    # Ao subir, ela passa um instante presa.
    $presa = -not (Esperar { -not [J]::PresaNoTopo } 1)
    if ($Fotos) { [J]::Foto("$album\ultimo-aviso.png") }
    Conferir 'último aviso abre a janela' ($abriu -and $disse -match 'Quase no fim' -and -not [J]::NaFrente -and -not $presa) "- $disse$(if ([J]::NaFrente) { ' (tirou o teclado de quem digita)' })$(if ($presa) { ' (ficou presa no topo)' })$(if (-not $abriu) { ' (demorou para abrir)' })"
    # As notificações que o Windows guardou deste programa.
    $textos = { try { @([Windows.UI.Notifications.ToastNotificationManager, Windows.UI.Notifications, ContentType = WindowsRuntime]::History.GetHistory('Bnickbr.DropGoblin') | ForEach-Object { $_.Content.InnerText }) -join '|' } catch { "erro: $_" } }
    Conferir 'último aviso vira notificação' (Esperar { (& $textos) -match 'Quase no fim' } 3)
    Fechar $p
    $p = $null

    if ($Completo) {
        $p = Abrir '--minute 200'
        Conferir 'último aviso não se repete' (-not (Esperar { [J]::Visivel } 1.5))
        Fechar $p; $p = $null

        # Desmarca a primeira loja, a Epic, na plaquinha, e confere que o jogo dela some da janela.
        $um = { param($t, $l) @{ titulo = $t; loja = $l; tipo = 'Jogo'; quando = 'Ate'; link = 'ftp://exemplo'; vence = [long]($agora + 80 * $hora) } }
        Gravar @((& $um 'Da Epic' 'Epic'), (& $um 'Da GOG' 'GOG')) $agora
        $p = Abrir ''
        [void](Esperar { [J]::Visivel -and [J]::Situacao } 10)
        $antes = [J]::Linhas(200, 4)
        [J]::Apertar(110)
        $abriu = Esperar { [J]::Linhas(610, 7) -eq 7 } 3
        [J]::Apertar(610)
        $gravou = Esperar { try { -not ([IO.File]::ReadAllText("$dados\stores.json") | ConvertFrom-Json).epic } catch { $false } } 3
        [J]::TeclaEm(610, 0x1B)
        $sumiu = Esperar { [J]::Linhas(610, 7) -eq 0 -and [J]::Linhas(200, 4) -eq 1 } 3
        Conferir 'escolha de lojas' ($antes -eq 2 -and $abriu -and $gravou -and $sumiu -and -not [J]::Verificando) "- $antes $abriu $gravou $sumiu"

        # Marca de novo: o jogo volta, e a busca só começa em Pronto.
        [J]::Apertar(110); [void](Esperar { [J]::Linhas(610, 7) -eq 7 } 3); [J]::Apertar(610)
        $gravou = Esperar { try { ([IO.File]::ReadAllText("$dados\stores.json") | ConvertFrom-Json).epic } catch { $false } } 3
        [J]::Apertar(605)
        Conferir 'loja marcada pede uma busca' ($gravou -and (Esperar { [J]::Linhas(200, 4) -eq 2 } 3) -and (Esperar { [J]::Verificando } 3)) "- $gravou"
        [void](Esperar { -not [J]::Verificando } 40)
        Fechar $p; $p = $null
        Remove-Item "$dados\stores.json" -ErrorAction SilentlyContinue

        # Desmarca as DLCs: só a DLC some, e marcar de novo a traz de volta sem busca.
        $extra = & $um 'Roupas (DLC)' 'Epic'; $extra.tipo = 'Dlc'
        Gravar @((& $um 'Da Epic' 'Epic'), $extra) $agora
        $p = Abrir ''
        [void](Esperar { [J]::Visivel -and [J]::Situacao } 10)
        $antes = [J]::Linhas(200, 4)
        $vistas = foreach ($falta in 1, 2) {
            [J]::Apertar(110); [void](Esperar { [J]::Linhas(617, 1) -eq 1 } 3); [J]::Apertar(617); [J]::Apertar(605)
            Esperar { [J]::Linhas(617, 1) -eq 0 -and [J]::Linhas(200, 4) -eq $falta } 3
        }
        Conferir 'esconde e mostra as DLCs' ($antes -eq 2 -and $vistas -notcontains $false -and -not [J]::Verificando) "- $antes $vistas"
        Fechar $p; $p = $null
        Remove-Item "$dados\stores.json" -ErrorAction SilentlyContinue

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
    }

    # "Já peguei" leva um jogo só, mesmo com dois cliques, e a plaquinha do baú devolve.
    $guardado = "$dados\claimed.json"
    $noBau = { try { @(([IO.File]::ReadAllText($guardado) | ConvertFrom-Json).pegos) } catch { @() } }
    $um = { param($t, $h) @{ titulo = $t; loja = 'Epic'; tipo = 'Jogo'; quando = 'Ate'; link = 'ftp://exemplo'; vence = [long]($agora + $h * $hora); valor = @{ centavos = 8999; moeda = 'BRL' } } }
    Gravar @((& $um 'Primeiro' 80), (& $um 'Segundo' 90)) $agora
    $p = Abrir ''
    [void](Esperar { [J]::Visivel -and [J]::Situacao } 10)
    $antes = "$([J]::Linhas(640, 4)) $([J]::Linhas(117, 1))"
    [J]::Apertar(640); [J]::Apertar(640)
    $pegou = (Esperar { [J]::Linhas(640, 4) -eq 1 -and [J]::Linhas(117, 1) -eq 1 } 3) -and [J]::Situacao -match '89,99'
    $disse = [J]::Situacao
    $soUm = @(& $noBau).Count -eq 1 -and @(& $noBau)[0].titulo -eq 'Primeiro'
    [J]::Apertar(117); $abriu = Esperar { [J]::Linhas(630, 5) -eq 1 } 3
    [J]::Apertar(630); $tirou = Esperar { @(& $noBau).Count -eq 0 -and [J]::Escrito(630) -match 'fora do baú' } 3
    [J]::TeclaEm(630, 0x1B)
    $voltou = Esperar { [J]::Linhas(630, 5) -eq 0 -and [J]::Linhas(640, 4) -eq 2 -and [J]::Linhas(117, 1) -eq 0 } 3
    Conferir '"Já peguei" guarda no baú, e dá para desfazer' ($antes -eq '2 0' -and $pegou -and $soUm -and $abriu -and $tirou -and $voltou) "- $antes $pegou $soUm $abriu $tirou $voltou - $disse"
    Fechar $p; $p = $null
    Remove-Item $guardado -ErrorAction SilentlyContinue

    # A plaquinha da hora: abre pelo botão da ronda, na plaquinha de Ajustes. Digita, gira, arrasta e combina.
    $horario = "$dados\schedule.json"
    $gravada = { try { $h = [IO.File]::ReadAllText($horario) | ConvertFrom-Json; '{0:00}:{1:00}' -f $h.hora, $h.minuto } catch { '' } }
    $rolos = { "$([J]::Escrito(600) -replace '\D')$([J]::Escrito(601) -replace '\D')" }
    Gravar @() $agora
    $p = Abrir ''
    [void](Esperar { [J]::Visivel -and [J]::Situacao } 10)
    $lingua = $linguas[0]
    $abrirPlaca = { [J]::Apertar(110); [void](Esperar { [J]::Linhas(610, 7) -eq 7 } 3); if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\$lingua-lojas.png") }; [J]::Apertar(606); Esperar { [J]::Linhas(600, 2) -eq 2 } 3 }
    $abriu = & $abrirPlaca
    if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\hora-automatica.png") }
    $sozinha = $abriu -and [J]::Linhas(104, 12) -eq 1 -and [J]::Linhas(606, 14) -eq 0
    [J]::TeclaEm(600, 0x31); [J]::TeclaEm(600, 0x34); [J]::TeclaEm(601, 0x33); [J]::TeclaEm(601, 0x35)
    $digitou = Esperar { (& $rolos) -eq '1435' } 2
    [J]::TeclaEm(600, 0x28); [J]::Roda(218, 248, 1); $girou = Esperar { (& $rolos) -eq '1635' } 2
    [J]::Arrastar(601, 48); $arrastou = Esperar { (& $rolos) -eq '1633' } 2
    if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\hora-placa.png") }
    [J]::TeclaEm(600, 0x32); [J]::TeclaEm(600, 0x37); $recusou = Esperar { (& $rolos) -eq '0233' } 2
    if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\hora-errada.png") }
    [J]::TeclaEm(600, 0x1B)
    $fechou = (Esperar { [J]::Linhas(600, 6) -eq 0 } 2) -and [J]::Visivel -and -not (& $gravada)
    Conferir 'plaquinha da hora digita, gira, arrasta e cancela' ($sozinha -and $digitou -and $girou -and $arrastou -and $recusou -and $fechou) "- $sozinha $digitou $girou $arrastou $recusou $fechou"
    [void](& $abrirPlaca)
    foreach ($t in 0x30, 0x30) { [J]::TeclaEm(600, $t) }
    foreach ($t in 0x30, 0x35, 0x0D) { [J]::TeclaEm(601, $t) }
    Conferir 'escolha da hora' ((Esperar { (& $gravada) -eq '00:05' } 3) -and (Esperar { [J]::Situacao -match '00:05' } 2)) "- $(& $gravada) $([J]::Situacao)"
    if ($Fotos) { [J]::Foto("$album\hora-escolhida.png") }
    Fechar $p; $p = $null
    if ($Fotos) {
        foreach ($lingua in $linguas) {
            Set-ItemProperty HKCU:\Software\DropGoblin Language $lingua
            $p = Abrir ''
            [void](Esperar { [J]::Visivel -and [J]::Situacao } 10)
            if (& $abrirPlaca) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\$lingua-hora.png") }
            Fechar $p; $p = $null
        }
        Set-ItemProperty HKCU:\Software\DropGoblin Language $linguas[0]
    }
    Remove-Item $horario -ErrorAction SilentlyContinue

    # O menu do ícone: os nomes para o leitor de telas, as setas, o Esc e a primeira letra.
    $menuAberto = { [J]::Menu -ne [IntPtr]::Zero }
    Gravar @() $agora
    $p = Abrir '--minimized'
    [void](Esperar { [J]::Existe } 5)
    [J]::AbrirMenu(); $abriu = Esperar $menuAberto 3
    $lidos = if ($abriu) { [J]::NomesDoMenu }
    [J]::Tecla(0x1B); $fechou = Esperar { -not (& $menuAberto) } 2
    [J]::AbrirMenu(); [void](Esperar $menuAberto 3)
    [J]::Tecla(0x28); [J]::Tecla(0x0D); $escolheu = Esperar { [J]::Visivel } 3
    [J]::AbrirMenu(); [void](Esperar $menuAberto 3)
    # Dois começam com S: a letra passa pelo Sobre e chega ao Sair.
    foreach ($t in 0x53, 0x53, 0x0D) { [J]::Tecla($t); Start-Sleep -Milliseconds 60 }
    $saiu = $p.WaitForExit(5000)
    if ($saiu) { $p = $null } else { Fechar $p; $p = $null }
    Conferir 'menu do ícone' ($abriu -and $lidos -match 'Abrir.*Farejar agora.*Ajustes.*Sobre.*Sair' -and $fechou -and $escolheu -and $saiu) "- $abriu [$lidos] $fechou $escolheu $saiu"
    if ($Fotos) {
        foreach ($lingua in $linguas) {
            Set-ItemProperty HKCU:\Software\DropGoblin Language $lingua
            $p = Abrir '--minimized'
            [void](Esperar { [J]::Existe } 5)
            [J]::AbrirMenu(); [void](Esperar $menuAberto 3)
            [J]::Tecla(0x28); [J]::Tecla(0x28); Start-Sleep -Milliseconds 300; [J]::FotoDoMenu("$album\$lingua-menu.png")
            [J]::Tecla(0x1B); [void](Esperar { -not (& $menuAberto) } 2)
            if ($lingua -eq $linguas[0]) {
                [J]::Apertar(105); [J]::AbrirMenu(); [void](Esperar $menuAberto 3)
                Start-Sleep -Milliseconds 300; [J]::FotoDoMenu("$album\menu-farejando.png")
                [J]::Tecla(0x1B); [void](Esperar { -not (& $menuAberto) } 2)
            }
            Fechar $p; $p = $null
        }
        Set-ItemProperty HKCU:\Software\DropGoblin Language $linguas[0]
    }

    # A plaquinha Sobre, pelo menu e pelos ajustes. O botão do GitHub não é apertado: abriria o navegador.
    $p = Abrir '--minimized'
    [void](Esperar { [J]::Existe } 5)
    [J]::AbrirMenu(); [void](Esperar $menuAberto 3)
    # Coladas, o Enter chegaria antes da letra.
    foreach ($t in 0x53, 0x0D) { [J]::Tecla($t); Start-Sleep -Milliseconds 60 }
    $noMenu = (Esperar { [J]::Visivel -and [J]::Linhas(651, 1) -eq 1 } 3)
    $conta = [J]::Escrito(120)
    [J]::TeclaEm(651, 0x1B); $some = Esperar { [J]::Linhas(651, 1) -eq 0 } 2
    [J]::Apertar(110); [void](Esperar { [J]::Linhas(650, 1) -eq 1 } 2)
    if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\ajustes-sobre.png") }
    [J]::Apertar(650); $nosAjustes = Esperar { [J]::Linhas(651, 1) -eq 1 -and [J]::Linhas(650, 1) -eq 0 } 2
    Conferir 'plaquinha Sobre' ($noMenu -and $conta -match 'Versão: [\d.]+\..*Bnickbr' -and $some -and $nosAjustes) "- $noMenu $some $nosAjustes $conta"
    Fechar $p; $p = $null
    if ($Fotos) {
        foreach ($lingua in $linguas) {
            Set-ItemProperty HKCU:\Software\DropGoblin Language $lingua
            $p = Abrir ''
            [void](Esperar { [J]::Visivel } 10)
            [J]::Apertar(110); [void](Esperar { [J]::Linhas(650, 1) -eq 1 } 2)
            if ($lingua -ne 'pt') { Start-Sleep -Milliseconds 300; [J]::Foto("$album\$lingua-ajustes.png") }
            [J]::Apertar(650); [void](Esperar { [J]::Linhas(651, 1) -eq 1 } 2)
            Start-Sleep -Milliseconds 300; [J]::Foto("$album\$lingua-sobre.png")
            Fechar $p; $p = $null
        }
        Set-ItemProperty HKCU:\Software\DropGoblin Language $linguas[0]
    }

    # Só o rosto: o resto da janela pode mudar por outros motivos, como o mouse passando.
    $cara = {
        [J]::Foto("$temporaria\cara.png")
        $inteira = [Drawing.Bitmap]::FromFile("$temporaria\cara.png")
        $e = $inteira.Width / 576
        $rosto = $inteira.Clone([Drawing.Rectangle]::new(110 * $e, 60 * $e, 140 * $e, 120 * $e), $inteira.PixelFormat)
        $rosto.Save("$temporaria\rosto.png"); $rosto.Dispose(); $inteira.Dispose()
        (Get-FileHash "$temporaria\rosto.png").Hash
    }
    # Desligar os sons e os gestos, nos ajustes.
    $gravado = { try { [IO.File]::ReadAllText("$dados\effects.json") | ConvertFrom-Json } catch { $null } }
    $abrirEfeitos = { [J]::Apertar(110); [void](Esperar { [J]::Linhas(652, 1) -eq 1 } 2); [J]::Apertar(652); Esperar { [J]::Linhas(653, 3) -eq 3 } 2 }
    # Com um jogo na lista: sem nenhum, ele dorme, e a cara nunca mudaria.
    Gravar @((& $um 'Primeiro' 80)) $agora
    $p = Abrir '--minute 200'
    [void](Esperar { [J]::Existe } 5); [J]::Mostrar(); [void](Esperar { [J]::Visivel } 3)
    $abriu = & $abrirEfeitos
    [J]::Apertar(653); [J]::Apertar(654); [J]::Apertar(655)
    $gravou = Esperar { $e = & $gravado; $e -and -not $e.sons -and -not $e.gestos -and -not $e.frases } 3
    [J]::TeclaEm(653, 0x1B); [void](Esperar { [J]::Linhas(653, 3) -eq 0 } 2); Start-Sleep -Milliseconds 300
    $caras = @{}
    [void](Esperar { $caras[(& $cara)] = 1; $caras.Count -ge 2 } 3)
    Conferir 'desliga sons, gestos e frases' ($abriu -and $gravou -and $caras.Count -eq 1) "- $abriu $gravou $($caras.Count) cara"
    Fechar $p; $p = $null
    # Com as frases desligadas, não há balão. Ligadas, há um só no dia, que some sozinho ou com um clique.
    $dito = "$dados\chat.json"
    Remove-Item $dito -ErrorAction SilentlyContinue
    $p = Abrir '--talk 200'
    $calado = -not (Esperar { [J]::Balao -ne [IntPtr]::Zero } 2) -and -not (Test-Path $dito)
    Fechar $p; $p = $null
    Remove-Item "$dados\effects.json" -ErrorAction SilentlyContinue
    $livre = -not [J]::TelaCheia
    $p = Abrir '--talk 200'
    $falou = Esperar { [J]::Balao -ne [IntPtr]::Zero } 4
    if ($falou) {
        $cabe = [J]::BalaoNaTela -and [J]::Fala.Length -gt 20
        $foco = [J]::DonoDaFrente -ne $p.Id
        [J]::FotoDoBalao("$temporaria\balao.png"); [J]::CantoDaTela("$temporaria\canto.png")
        if ($Fotos) { Copy-Item "$temporaria\balao.png", "$temporaria\canto.png" $album }
        # A dica para sair de trás da setinha fica mais tempo que a piada.
        $some = Esperar { [J]::Balao -eq [IntPtr]::Zero } 18
        # Os minutos do teste passam depressa: a próxima tentativa já teria vindo.
        $umaSo = -not (Esperar { [J]::Balao -ne [IntPtr]::Zero } 2)
        Fechar $p; $p = Abrir '--talk 200'
        $umaSo = $umaSo -and -not (Esperar { [J]::Balao -ne [IntPtr]::Zero } 2)
        Fechar $p; Remove-Item $dito; $p = Abrir '--talk 200'
        [void](Esperar { [J]::Balao -ne [IntPtr]::Zero } 4)
        [J]::ClicarNoBalao(); $clique = Esperar { [J]::Balao -eq [IntPtr]::Zero } 1
        Conferir 'o balão fala uma vez por dia e some' ($calado -and $cabe -and $foco -and $some -and $umaSo -and $clique) "- $calado $cabe $foco $some $umaSo $clique"
    } else { Conferir 'o balão espera a tela cheia' (-not $livre -and -not (Test-Path $dito)) "- livre: $livre" }
    Fechar $p; $p = $null
    if ($Fotos) {
        foreach ($lingua in $linguas) {
            Set-ItemProperty HKCU:\Software\DropGoblin Language $lingua
            # A piada mais comprida do idioma, que é a que pode não caber.
            $linhas = [IO.File]::ReadAllText("$PSScriptRoot\radar\piadas_$lingua.blood") -replace '(?s)^.*?r#"|"#\s*$' -split "`n"
            $maior = [array]::IndexOf($linhas, ($linhas | Sort-Object Length -Descending | Select-Object -First 1))
            [IO.File]::WriteAllText($dito, (ConvertTo-Json @{ dia = ''; contadas = 0; semente = $maior } -Compress))
            $p = Abrir '--talk 200'
            if (Esperar { [J]::Balao -ne [IntPtr]::Zero } 4) { [J]::FotoDoBalao("$album\$lingua-balao.png") }
            Fechar $p; $p = $null
        }
        Set-ItemProperty HKCU:\Software\DropGoblin Language $linguas[0]
    }
    & $calar
    if ($Fotos) {
        foreach ($lingua in $linguas) {
            Set-ItemProperty HKCU:\Software\DropGoblin Language $lingua
            $p = Abrir ''
            [void](Esperar { [J]::Visivel } 10)
            [void](& $abrirEfeitos); Start-Sleep -Milliseconds 300; [J]::Foto("$album\$lingua-efeitos.png")
            Fechar $p; $p = $null
        }
        Set-ItemProperty HKCU:\Software\DropGoblin Language $linguas[0]
    }

    # Parado, o goblin se mexe sozinho. Com minutos de 200 ms, em um instante passam vários gestos.
    # Eles são sorteados: em 8 segundos, às vezes não saíam quatro caras diferentes.
    $p = Abrir '--minute 200'
    [void](Esperar { [J]::Existe } 5); [J]::Mostrar(); [void](Esperar { [J]::Visivel } 3)
    $caras = @{}
    [void](Esperar { $caras[(& $cara)] = 1; $caras.Count -ge 4 } 25)
    Conferir 'o goblin se mexe sozinho' ($caras.Count -ge 4) "- $($caras.Count) caras"
    Fechar $p; $p = $null
    Gravar @() $agora

    # A aba das promoções, com a Steam de verdade: procura, escolhe na plaquinha e muda o desconto.
    $lista = "$dados\watched.json"; $precos = "$dados\prices.json"
    $olhou = { try { $c = [IO.File]::ReadAllText($precos) | ConvertFrom-Json; $c.ultima -gt 0 -and $c.jogos.Count -gt 0 } catch { $false } }
    $vigiado = { try { @(([IO.File]::ReadAllText($lista) | ConvertFrom-Json).jogos) } catch { @() } }
    Gravar @() $agora
    $p = Abrir ''
    [void](Esperar { [J]::Visivel -and [J]::Situacao } 10)
    [J]::Apertar(112)
    [void](Esperar { [J]::Linhas(114, 1) } 3)
    [J]::Escrever(114, 'hades'); [J]::Apertar(115)
    $achou = Esperar { [J]::Linhas(630, 5) -ge 2 } 20
    if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\busca.png") }
    # Com mais de cinco jogos, a lista rola. Esc desiste e deixa o nome no campo.
    $rola = [J]::Linhas(630, 5) -eq 5
    if ($rola) {
        [J]::TeclaEm(630, 0x23); $rola = Esperar { [J]::Linhas(404, 1) -eq 1 } 2
        if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\busca-fim.png") }
    }
    [J]::TeclaEm(630, 0x1B)
    $desistiu = Esperar { [J]::Linhas(630, 5) -eq 0 -and [J]::Escrito(114) -eq 'hades' -and (& $vigiado).Count -eq 0 } 3
    Conferir 'a busca rola, e Esc desiste' ($achou -and $rola -and $desistiu) "- $achou $rola $desistiu"
    [J]::Apertar(115); [void](Esperar { [J]::Linhas(630, 5) -ge 2 } 20); [J]::Apertar(631)
    $entrou = Esperar { [J]::Linhas(500, 4) -eq 1 -and -not [J]::Escrito(114) } 3
    ConferirNaFrente 'procura e vigia um jogo' ($achou -and $entrou -and (& $vigiado)[0].alvo -eq 50) "- $([J]::Situacao)"
    ConferirNaFrente 'preço do jogo vigiado' (Esperar $olhou 20) "- $([J]::Escrito(500))"
    $naEpic = { try { ([IO.File]::ReadAllText($precos) | ConvertFrom-Json).jogos[0].epic } catch { } }
    ConferirNaFrente 'um botão para cada loja' ((Esperar { [J]::Linhas(660, 12) -eq 3 } 3) -and (& $naEpic).situacao -in 'AVenda', 'NaoAchei') "- $([J]::Escrito(660)) | $([J]::Escrito(661)) | $([J]::Escrito(662))"
    $abrirDesconto = { [J]::Apertar(500); Esperar { [J]::Linhas(620, 7) -eq 7 } 3 }
    $abriu = & $abrirDesconto
    if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\desconto.png") }
    [J]::Apertar(620)
    ConferirNaFrente 'muda o desconto' ($abriu -and (Esperar { (& $vigiado)[0].alvo -eq 25 -and [J]::Linhas(620, 7) -eq 0 } 3)) "- $([J]::Situacao)"
    # Em vez do desconto, um preço. O que não é preço não fecha a plaquinha.
    [void](& $abrirDesconto); [J]::Escrever(608, 'barato'); [J]::Apertar(609)
    $recusou = (Esperar { [J]::Situacao -match 'só o preço' } 3) -and [J]::Linhas(608, 1) -eq 1 -and -not (& $vigiado)[0].ate
    if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\preco-errado.png") }
    [J]::Escrever(608, '1,50'); [J]::TeclaEm(608, 0x0D)
    $pediu = Esperar { (& $vigiado)[0].ate -eq 150 -and [J]::Linhas(608, 1) -eq 0 -and [J]::Situacao -match 'custar R\$.1,50 ou menos' } 3
    $dito = [J]::Situacao
    [void](& $abrirDesconto); $lembrou = [J]::Escrito(608) -eq '1,50'
    $frente = [J]::NaFrente; $foco = -not $frente -or (Esperar { [J]::ComFoco(608) } 2)
    if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\preco.png") }
    [J]::TeclaEm(620, 0x1B); [void](Esperar { [J]::Linhas(620, 7) -eq 0 } 3)
    ConferirNaFrente 'pede um preço' ($recusou -and $pediu -and $lembrou -and $foco) "- $recusou $pediu $lembrou $foco (na frente: $frente) $dito"
    # Um link copiado da Epic. A área de transferência volta a ser o que era; se nela não há só texto, o teste não mexe.
    $antes = [Windows.Forms.Clipboard]::GetDataObject()
    if (-not $antes -or -not $antes.GetFormats().Count -or [Windows.Forms.Clipboard]::ContainsText()) {
        $texto = [Windows.Forms.Clipboard]::GetText()
        try {
            [Windows.Forms.Clipboard]::SetText('https://store.epicgames.com/pt-BR/p/hades-ii')
            [void](& $abrirDesconto); [J]::Apertar(607)
            $colou = (Esperar { (& $vigiado)[0].epic -eq 'hades-ii' } 3) -and (Esperar { (& $naEpic).slug -eq 'hades-ii' -and (& $naEpic).atual -gt 0 } 20)
        } finally { if ($texto) { [Windows.Forms.Clipboard]::SetText($texto) } else { [Windows.Forms.Clipboard]::Clear() } }
        ConferirNaFrente 'cola o link da Epic' $colou "- $((& $naEpic).atual)"
    }
    [void](& $abrirDesconto); [J]::Apertar(606)
    ConferirNaFrente 'para de vigiar' (Esperar { [J]::Linhas(500, 4) -eq 0 -and (& $vigiado).Count -eq 0 -and [J]::Escrito(114) } 3) "- $([J]::Situacao)"
    # Como se a janela fosse levada a um monitor em 150%.
    $antes = [J]::Largura
    [J]::MudarEscala(144)
    Conferir 'outra escala no meio do uso' (Esperar { [J]::Largura -gt $antes * 1.4 } 3) "- $antes para $([J]::Largura)"
    if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\escala.png") }
    [J]::Tecla(0x1B)
    Conferir 'Esc fecha, e o goblin diz onde fica' ((Esperar { -not [J]::Visivel } 3) -and (Esperar { (& $textos) -match 'perto do relógio' } 3) -and -not $p.HasExited)
    Fechar $p; $p = $null

    if ($Completo) {
        # Quem troca de janela no meio da busca acha a plaquinha pronta, e o teclado continua com a outra.
        $p = Abrir 'dropgoblin:deals'
        [void](Esperar { [J]::Visivel -and [J]::Situacao } 10)
        $outra = New-Object Windows.Forms.Form -Property @{ Text = 'outra janela'; Width = 300; Height = 200 }
        [J]::Escrever(114, 'hades'); [J]::Apertar(115)
        [void](Esperar { [J]::Situacao -match 'olhando na Steam' } 2)
        $outra.Show(); $outra.Activate(); [void][J]::SetForegroundWindow($outra.Handle)
        $atras = Esperar { [J]::GetForegroundWindow() -eq $outra.Handle } 2
        if (-not $atras) { $script:ocupado = (Get-Process -Id ([J]::DonoDaFrente) -ErrorAction SilentlyContinue).Name }
        $abriu = Esperar { [J]::Linhas(630, 5) -ge 2 } 20
        ConferirNaFrente 'a busca não toma o teclado de outra janela' ($atras -and $abriu -and -not [J]::NaFrente) "- $atras $abriu"
        $outra.Close()
        Fechar $p; $p = $null

        # Um dos jogos achados, se estiver com desconto hoje, abre a janela sozinho. Uma vez só.
        $barato = ([IO.File]::ReadAllText("$dados\found.json") | ConvertFrom-Json).Jogos.'0' | Where-Object { $_.desconto -gt 0 } | Select-Object -First 1
        if ($barato) {
            [IO.File]::WriteAllText($lista, (ConvertTo-Json @{ jogos = @(@{ id = $barato.id; nome = $barato.nome; alvo = $barato.desconto }) } -Depth 4 -Compress))
            Remove-Item $precos -ErrorAction SilentlyContinue
            # Os jogos grátis de agora já são conhecidos: a novidade é só o preço.
            Gravar $gratis $agora
            # E já foram abertos: um que acaba hoje daria o último aviso.
            [IO.File]::WriteAllText("$dados\opened.json", (ConvertTo-Json @{ chaves = @($gratis | ForEach-Object { "$($_.loja)|$($_.titulo)" }) } -Compress))
            $p = Abrir '--minute 200'
            $abriu = Esperar { [J]::Visivel } 30
            Conferir 'bom negócio abre a janela' ($abriu -and [J]::Linhas(500, 4) -eq 1 -and -not [J]::NaFrente) "- $([J]::Situacao)"
            $nome = [regex]::Escape($barato.nome)
            Conferir 'bom negócio vira notificação' (Esperar { (& $textos) -match $nome } 3)
            Fechar $p
            $p = Abrir '--minute 200'
            Conferir 'bom negócio não se repete' (-not (Esperar { [J]::Visivel } 1.5))
            Fechar $p; $p = $null
        } else { Conferir 'bom negócio abre a janela' $true '- não testado: nenhum jogo achado tem desconto hoje' }
    }
    Remove-Item $lista, $precos -ErrorAction SilentlyContinue

    # A aba das assinaturas, com o anúncio de verdade do Xbox: marcar lê, guarda e mostra; desmarcar esconde na hora.
    $estante = "$dados\library.json"
    $assina = { try { [IO.File]::ReadAllText("$dados\subscriptions.json") | ConvertFrom-Json } catch { $null } }
    Gravar @() $agora
    $p = Abrir 'dropgoblin:subs'
    [void](Esperar { [J]::Visivel -and [J]::Situacao } 10)
    $vazia = [J]::Linhas(680, 4) -eq 4 -and [J]::Linhas(690, 12) -eq 0 -and [J]::Situacao -match 'O que você assina' -and -not (Test-Path $estante)
    [J]::Apertar(680)
    $lendo = Esperar { [J]::Situacao -match 'lendo os anúncios' } 2
    $leu = Esperar { (Test-Path $estante) -and [J]::Situacao -notmatch 'lendo os anúncios' } 60
    $e = try { [IO.File]::ReadAllText($estante) | ConvertFrom-Json } catch { $null }
    $quantos = @($e.novidades | Where-Object { $_ }).Count
    $capas = @(Get-ChildItem "$dados\covers" -ErrorAction SilentlyContinue).Count
    $mostra = Esperar { [J]::Linhas(690, 12) -ge [Math]::Min(4, $quantos) } 3
    if ($Fotos) { Start-Sleep -Milliseconds 300; [J]::Foto("$album\assinaturas-de-verdade.png") }
    [J]::Apertar(683); $soPc = Esperar { (& $assina).so_pc } 3
    [J]::Apertar(680); $some = Esperar { [J]::Linhas(690, 12) -eq 0 -and -not (& $assina).gamepass } 3
    Conferir 'aba das assinaturas' ($vazia -and $lendo -and $leu -and $mostra -and $soPc -and $some) "- $vazia $lendo $leu $mostra $soPc $some - $quantos jogos, $capas capas$(if ($e.falhas) { ", sem resposta de $($e.falhas)" })"
    Fechar $p; $p = $null
    Remove-Item $estante, "$dados\subscriptions.json" -ErrorAction SilentlyContinue

    if ($Fotos) {
        function Jogo($Titulo, $Loja, $Quando, $Horas, $Tipo = 'Jogo') { @{ titulo = $Titulo; loja = $Loja; tipo = $Tipo; quando = $Quando; link = $(if ($Loja -eq 'GOG') { 'https://www.gamerpower.com/exemplo' } else { 'ftp://exemplo' }); vence = $(if ($Horas) { [long]($agora + $Horas * $hora) } else { 0 }) } }
        $vistos = (Jogo 'Avisado' 'Epic' @{ Avisado = @{ '0' = '2026-12-05' } } 0), (Jogo '' 'Luna' @{ ListaAvisada = @{ '0' = '2026-11-09' } } 0 $null), (Jogo 'Outro (DLC)' 'Steam' @{ Avisado = @{ '0' = '2025-01-31' } } 0)
        $ate = { param($h) Jogo "Em $h h" 'Epic' 'Ate' $h }
        $vem = { param($t, $h, $tipo) Jogo $t 'Epic' @{ Comeca = @{ '0' = [long]($agora + $h * $hora) } } 340 $tipo }
        $lembrete = Jogo '' 'Luna' 'Lembrete' 99 $null
        $caro = { param($j, $c) $j.valor = @{ centavos = $c; moeda = 'BRL' }; $j }
        $pego = { param($t, $l, $c) $x = @{ titulo = $t; loja = $l; dia = '2026-12-28' }; if ($c) { $x.valor = @{ centavos = $c; moeda = 'BRL' } }; $x }
        $pegos = @((& $pego 'Avisado' 'Epic' 8999), (& $pego 'Outro (DLC)' 'Steam' 2490), (& $pego 'Sem preco' 'Luna' 0), (& $pego 'The Witcher 3: Wild Hunt - Complete Edition' 'GOG' 12999), (& $pego 'Hollow Knight' 'GOG' 4699), (& $pego 'Hades' 'Epic' 7399))
        $casos = [ordered]@{
            bau         = @((& $caro (& $ate 14) 8999), (& $caro (Jogo 'Divinity: Original Sin - Enhanced Edition' 'GOG' 'Ate' 90) 12999), (Jogo 'Bloodshed' 'Luna' 'Disponivel' 99), $lembrete)
            versao      = @(& $ate 80)
            bau_cheio   = @(Jogo 'Avisado' 'Epic' 'Ate' 80)
            prazos      = @((& $ate 0.5), (& $ate 14), (Jogo 'Dia certo' 'GOG' @{ NoDia = @{ '0' = '2027-01-09' } } 300), (Jogo 'Desde (DLC)' 'Luna' @{ Desde = @{ '0' = 8; '1' = 1 } } 700 'Dlc'))
            luna        = @($lembrete, (Jogo '' 'Luna' 'ListaDoMes' 99 $null), (Jogo 'Bloodshed' 'Luna' 'Disponivel' 99), (Jogo 'Sem prazo' 'Epic' 'SemPrazo' 0 $null))
            rola        = @(1..7 | ForEach-Object { & $ate (20 * $_) })
            lembrete    = @($lembrete)
            um_hoje     = @(& $ate 0.5)
            um_longe    = @(& $ate 80)
            dois_longe  = @((& $ate 80), (& $ate 90))
            sem_prazo   = @(Jogo 'X' 'Epic' 'SemPrazo' 0)
            vazio       = @()
            breve       = @((& $ate 80), (& $caro (& $vem 'Hogwarts Legacy' 20 'Jogo') 24999), (& $vem 'Mystery Game 16 - Holiday Sale 2026' 170 'Jogo'), (& $vem 'Atrasado (DLC)' (-2) 'Dlc'))
            breve_so    = @(& $vem 'Hades' 170 'Jogo')
            falha       = @()
            falha_jogo  = @(& $ate 80)
            memoria     = @()
        }
        $n = 0; $erradas = @()
        foreach ($lingua in $linguas) {
            Set-ItemProperty HKCU:\Software\DropGoblin Language $lingua
            foreach ($c in $casos.Keys) {
                $problemas = if ($c -like 'falha*') { 'Epic', 'Adrenaline' } elseif ($c -eq 'memoria') { 'memoria' } else { @() }
                if ($c -like 'bau*') { [IO.File]::WriteAllText($guardado, (ConvertTo-Json @{ pegos = $pegos } -Depth 5 -Compress)) } else { Remove-Item $guardado -ErrorAction SilentlyContinue }
                if ($c -eq 'versao') { [IO.File]::WriteAllText("$dados\latest.json", '{"versao":"10.12.3"}') } else { Remove-Item "$dados\latest.json" -ErrorAction SilentlyContinue }
                Gravar $casos[$c] $agora $(if ($c -eq 'vazio') { @() } elseif ($c -eq 'rola') { $vistos * 3 } else { $vistos }) $problemas
                $p = Abrir ''
                if (Esperar { [J]::Visivel -and [J]::Situacao } 10) { [J]::Foto("$album\$lingua-$c.png"); $n++ }
                if ($c -eq 'bau') { [J]::Apertar(117); [void](Esperar { [J]::Linhas(630, 5) -eq 5 } 3); [J]::Apertar(631); Start-Sleep -Milliseconds 300; [J]::Foto("$album\$lingua-bau-placa.png"); [J]::TeclaEm(630, 0x1B); [void](Esperar { [J]::Linhas(300, 6) -eq 3 } 3) }
                $esperadas = "$(if ($c -eq 'bau_cheio') { 0 } else { [Math]::Min(4, $casos[$c].Count) }) $(if ($c -eq 'vazio') { 0 } elseif ($c -eq 'rola') { 6 } else { 3 }) False"
                if ("$([J]::Linhas(200, 4)) $([J]::Linhas(300, 6)) $([J]::Verificando)" -ne $esperadas -or [J]::Linhas(118, 1) -ne [int]($c -eq 'versao') -or [J]::Linhas(107, 1) -ne [int]($c -ne 'versao')) { $erradas += "$lingua-$c" }
                Fechar $p; $p = $null
            }
        }
        Remove-Item $guardado -ErrorAction SilentlyContinue
        # As mesmas fotos na aba das promoções, aberta pelo link da notificação.
        function Preco($Id, $Nome, $Alvo, $Desconto, $Atual, $Cheio, $Horas, $Menor, $Hoje, $Situacao = 'AVenda', $Epic, $EpicCheio, $Ate = 0, $Antes = 0) {
            $recorde = $null
            if ($Hoje) { $recorde = @{ jogo = '1'; menor = $Menor; hoje = $Hoje; negocio = 'x' } }
            $cent = { param($s) [long]($s -replace '\D') }
            $e = @{ situacao = 'NaoAchei'; slug = ''; atual = 0; cheio = 0; moeda = 'BRL'; desconto = 0; fim = 0; quando = $agora }
            if ($Epic -eq 'x') { $e.situacao = 'SemResposta' } elseif ($Epic) {
                $e.situacao = 'AVenda'; $e.slug = 'jogo'; $e.atual = [long]$Epic; $e.cheio = [long]$EpicCheio
                $e.desconto = [long][Math]::Round(100 - 100 * $Epic / $EpicCheio)
                if ($e.desconto) { $e.fim = [long]($agora + 170 * $hora) }
            }
            # Um preço mais alto há 95 dias, e o de agora desde anteontem.
            $historia = $null
            if ($Antes) { $historia = @{ id = $Id; moeda = 'BRL'; desde = [long]($agora - 95 * 24 * $hora); visto = [long]$agora; pontos = @(@{ quando = [long]($agora - 95 * 24 * $hora); centavos = $Antes; loja = 'Epic' }, @{ quando = [long]($agora - 48 * $hora); centavos = (& $cent $Atual); loja = 'Steam' }) } }
            @{ vigia = @{ id = $Id; nome = $Nome; alvo = $Alvo; ate = $Ate; moeda = 'BRL' }
               nota = @{ avisado = 0; recorde = $recorde; epic = $e; historia = $historia
                   preco = @{ id = $Id; nome = $Nome; situacao = $Situacao; atual = $Atual; cheio = $Cheio; desconto = $Desconto; fim = $(if ($Horas) { [long]($agora + $Horas * $hora) } else { 0 }); dlc = $false; centavos = (& $cent $Atual); centavos_cheio = (& $cent $Cheio) } } }
        }
        $bom = Preco 10 'Hades' 50 75 'R$ 18,49' 'R$ 73,99' 90 624 624 'AVenda' 1339 7399
        $promocoes = [ordered]@{
            'deals'       = @($bom, (Preco 11 'The Witcher 3: Wild Hunt - Complete Edition' 80 80 'R$ 25,99' 'R$ 129,99' 90 999 1999 'AVenda' 2599 12999 -Antes 12999), (Preco 12 'Hollow Knight' 75 50 'R$ 23,49' 'R$ 46,99' 90 299 749 'AVenda' 2820 4699), (Preco 13 'Hades II' 50 0 'R$ 88,99' 'R$ 88,99' 0 1799 2999 -Ate 5000))
            'deals-rola'  = @($bom, (Preco 14 'Agora gratis' 50 0 '' '' 0 0 0 'Gratis'), (Preco 15 'Fora' 50 0 '' '' 0 0 0 'Sumiu' 'x'), (Preco 16 'Sem preco' 50 0 '' '' 0 0 0 'SemPreco'), (Preco 17 'Outro' 50 0 'R$ 1.088,99' 'R$ 1.088,99' 0 0 0 'AVenda' 108899 108899))
            'deals-espera' = @((Preco 12 'Hollow Knight' 75 50 'R$ 23,49' 'R$ 46,99' 90 299 749 'AVenda' 2820 4699), (Preco 13 'Hades II' 50 0 'R$ 88,99' 'R$ 88,99' 0 1799 2999))
            'deals-vazia' = @()
            'deals-falha' = @((Preco 13 'Hades II' 50 0 'R$ 88,99' 'R$ 88,99' 0 1799 2999 'AVenda' 'x'))
        }
        foreach ($lingua in $linguas) {
            Set-ItemProperty HKCU:\Software\DropGoblin Language $lingua
            foreach ($c in $promocoes.Keys) {
                Gravar @() $agora $vistos
                [IO.File]::WriteAllText($lista, (ConvertTo-Json @{ jogos = @($promocoes[$c] | ForEach-Object { $_.vigia }) } -Depth 6 -Compress))
                [IO.File]::WriteAllText($precos, (ConvertTo-Json @{ ultima = $agora; falhou = $c -eq 'deals-falha'; jogos = @($promocoes[$c] | ForEach-Object { $_.nota }) } -Depth 8 -Compress))
                $p = Abrir 'dropgoblin:deals'
                if (Esperar { [J]::Visivel -and [J]::Situacao } 10) { [J]::Foto("$album\$lingua-$c.png"); $n++ }
                if ($c -eq 'deals') { [J]::Apertar(501); [void](Esperar { [J]::Linhas(620, 7) -eq 7 } 3); Start-Sleep -Milliseconds 300; [J]::Foto("$album\$lingua-desconto.png"); [J]::TeclaEm(620, 0x1B); [void](Esperar { [J]::Linhas(500, 4) -eq 4 } 3) }
                if ($c -eq 'deals-vazia') { [J]::Escrever(114, 'witcher'); [J]::Apertar(115); [void](Esperar { [J]::Linhas(630, 5) -ge 2 } 20); Start-Sleep -Milliseconds 300; [J]::Foto("$album\$lingua-busca.png"); [J]::TeclaEm(630, 0x1B); [void](Esperar { [J]::Linhas(105, 1) -eq 1 } 3) }
                if ("$([J]::Linhas(500, 4)) $([J]::Linhas(300, 6))" -ne "$([Math]::Min(4, $promocoes[$c].Count)) 0") { $erradas += "$lingua-$c" }
                Fechar $p; $p = $null
            }
        }
        Remove-Item $lista, $precos -ErrorAction SilentlyContinue
        # E na das assinaturas, com capas inventadas: as de verdade são das empresas.
        [void](New-Item -ItemType Directory -Force "$dados\covers")
        foreach ($f in @(@('larga.jpg', 231, 87, 'SteelBlue'), @('alta.jpg', 360, 203, 'IndianRed'))) {
            $b = New-Object Drawing.Bitmap $f[1], $f[2]; $g = [Drawing.Graphics]::FromImage($b); $g.Clear([Drawing.Color]::($f[3]))
            $g.FillEllipse([Drawing.Brushes]::Gold, $f[1] / 2 - 30, $f[2] / 2 - 30, 60, 60); $g.Dispose(); $b.Save("$dados\covers\$($f[0])", [Drawing.Imaging.ImageFormat]::Jpeg); $b.Dispose()
        }
        function Nova($Nome, $Dias, $Lojas, $Capa, [switch]$Ps, [switch]$Premium, [switch]$SoConsole) {
            $dia = (Get-Date).AddDays(-$Dias).ToString('yyyy-MM-dd')
            @{ nome = $Nome; outro_nome = ''; da_ps_plus = [bool]$Ps; dia = $dia; anunciado = (Get-Date).ToString('yyyy-MM-dd'); pc = -not $SoConsole; console = $true; aparelhos = $(if ($Ps) { 'PS5/PS4' } else { '' }); premium = [bool]$Premium
               steam = $(if ($Lojas -match 's') { 'https://store.steampowered.com/app/1' } else { '' }); epic = $(if ($Lojas -match 'e') { 'jogo' } else { '' }); capa = ''; arquivo = $Capa }
        }
        $quatro = @((Nova 'Echo Generation 2' 1 's' 'larga.jpg'), (Nova 'The Precinct' 2 'se' 'alta.jpg'), (Nova 'The Witcher 3: Wild Hunt - Complete Edition' 3 'se' 'larga.jpg' -Premium), (Nova 'Football Manager 2027 Console' 4 '' '' -SoConsole))
        $clube = [ordered]@{
            'subs'       = @($quatro, @{ gamepass = $true })
            'subs-rola'  = @((@((Nova 'Astro Bot' 0 '' '' -Ps), (Nova 'Hogwarts Legacy' 0 'se' 'larga.jpg' -Ps)) + $quatro), @{ gamepass = $true; psplus = $true; humble = $true; so_pc = $true })
            'subs-vazia' = @(@(), @{})
            'subs-humble' = @(@(), @{ humble = $true })
        }
        foreach ($lingua in $linguas) {
            Set-ItemProperty HKCU:\Software\DropGoblin Language $lingua
            foreach ($c in $clube.Keys) {
                Gravar @() $agora $vistos
                $marcadas = @{ gamepass = $false; psplus = $false; humble = $false; so_pc = $false }
                foreach ($k in $clube[$c][1].Keys) { $marcadas[$k] = $true }
                [IO.File]::WriteAllText("$dados\subscriptions.json", (ConvertTo-Json $marcadas -Compress))
                [IO.File]::WriteAllText($estante, (ConvertTo-Json @{ novidades = @($clube[$c][0]); noticias = @(); falhas = @(); humble = '' } -Depth 5 -Compress))
                $p = Abrir 'dropgoblin:subs'
                if (Esperar { [J]::Visivel -and [J]::Situacao } 10) { [J]::Foto("$album\$lingua-$c.png"); $n++ }
                $primeiros = 0; foreach ($i in 0..3) { $primeiros += [J]::Linhas(690 + 3 * $i, 1) }
                $esperados = switch ($c) { 'subs' { 4 } 'subs-rola' { 4 } 'subs-humble' { 1 } default { 0 } }
                if ("$primeiros $([J]::Linhas(680, 4)) $([J]::Linhas(300, 6)) $([J]::Linhas(114, 1))" -ne "$esperados 4 0 0") { $erradas += "$lingua-$c" }
                Fechar $p; $p = $null
            }
        }
        Conferir 'fotos da janela' ($n -eq $linguas.Count * ($casos.Count + $promocoes.Count + $clube.Count) -and -not $erradas) "- $n em testes\fotos $(if ($erradas) { "; sem o conteúdo certo: $erradas" })"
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
if ($script:pulados) { "$($script:pulados) sem conferir: rode de novo sem usar outras janelas." }
'Tudo certo no que foi conferido, em {0:n0} segundos.' -f $relogio.Elapsed.TotalSeconds
