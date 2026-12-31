# Compila o aplicativo e gera o instalador em instalador\saida.
# Precisa do Blood, do LLVM e do Inno Setup 6 (winget install JRSoftware.InnoSetup).
#   .\empacotar.ps1              tudo
#   .\empacotar.ps1 -SoPrograma  só o programa, sem instalador
param([switch]$SoPrograma)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$exe = Join-Path $PSScriptRoot 'aplicativo\DropGoblin.exe'

# Com números diferentes, o programa avisaria de uma versão nova sem haver, ou nunca avisaria.
$versoes = @{ 'radar\versao.blood' = 'VERSAO: str = "([\d.]+)"'; 'aplicativo\package.blood' = 'version: "([\d.]+)"'; 'instalador\instalador.iss' = 'AppVersion=([\d.]+)' }.GetEnumerator() | ForEach-Object { [regex]::Match([IO.File]::ReadAllText("$PSScriptRoot\$($_.Key)"), $_.Value).Groups[1].Value }
if (@($versoes | Select-Object -Unique).Count -ne 1) { throw "A versão não é a mesma nos três arquivos: $versoes" }

# Sem isto, o programa só abriria em processadores com AVX2, de 2013 para cá.
$env:BLOOD_CPU = 'generic'
blood build --release aplicativo.main -o aplicativo/DropGoblin.exe
if ($LASTEXITCODE -ne 0) { throw 'A compilação falhou.' }

# O Blood 0.0.28 não inclui ícone nem manifesto no programa: entram aqui.
Add-Type -Namespace Win -Name Recursos -MemberDefinition @"
[DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)] public static extern IntPtr BeginUpdateResourceW(string arquivo, bool apagar);
[DllImport("kernel32.dll", SetLastError=true)] public static extern bool UpdateResourceW(IntPtr h, IntPtr tipo, IntPtr nome, ushort idioma, byte[] dados, int tamanho);
[DllImport("kernel32.dll", SetLastError=true)] public static extern bool EndUpdateResourceW(IntPtr h, bool descartar);
"@
$h = [Win.Recursos]::BeginUpdateResourceW($exe, $false)
if ($h -eq [IntPtr]::Zero) { throw "Não consegui abrir $exe. O programa está aberto?" }
function Add-Recurso([int]$Tipo, [int]$Nome, [byte[]]$Dados) {
    if (-not [Win.Recursos]::UpdateResourceW($h, [IntPtr]$Tipo, [IntPtr]$Nome, 0, $Dados, $Dados.Length)) { throw "Falha no recurso $Tipo/$Nome." }
}
Add-Recurso 24 1 ([IO.File]::ReadAllBytes("$PSScriptRoot\aplicativo\manifesto.xml"))
# No arquivo .ico, cada imagem é indicada por posição. No programa, por número.
$script:imagem = 0
function Add-Icone([int]$Numero, [string]$Arquivo) {
    $ico = [IO.File]::ReadAllBytes($Arquivo)
    $n = [BitConverter]::ToUInt16($ico, 4)
    $grupo = New-Object Collections.Generic.List[byte]
    $grupo.AddRange([byte[]]$ico[0..5])
    for ($i = 0; $i -lt $n; $i++) {
        $p = 6 + 16 * $i
        $tamanho = [BitConverter]::ToInt32($ico, $p + 8)
        $inicio = [BitConverter]::ToInt32($ico, $p + 12)
        $script:imagem++
        Add-Recurso 3 $script:imagem ([byte[]]$ico[$inicio..($inicio + $tamanho - 1)])
        $grupo.AddRange([byte[]]$ico[$p..($p + 11)])
        $grupo.AddRange([BitConverter]::GetBytes([uint16]$script:imagem))
    }
    Add-Recurso 14 $Numero $grupo.ToArray()
}
Add-Icone 1 "$PSScriptRoot\aplicativo\icone.ico"
# As outras expressões do goblin. O número no nome do arquivo é o que o programa usa.
Get-ChildItem "$PSScriptRoot\aplicativo\rostos\*.ico" | ForEach-Object { Add-Icone ([int]$_.Name.Split('-')[0]) $_.FullName }
# As figuras da janela e os sons. O número também é o que o programa usa.
Get-ChildItem "$PSScriptRoot\aplicativo\arte\*.png" | ForEach-Object { Add-Recurso 10 ([int]$_.Name.Split('-')[0]) ([IO.File]::ReadAllBytes($_.FullName)) }
Get-ChildItem "$PSScriptRoot\aplicativo\som\*.wav" | ForEach-Object { Add-Recurso 10 ([int]$_.Name.Split('-')[0]) ([IO.File]::ReadAllBytes($_.FullName)) }
if (-not [Win.Recursos]::EndUpdateResourceW($h, $false)) { throw 'Não consegui gravar os recursos.' }
Copy-Item aplicativo\icone.png aplicativo\DropGoblin.png
if ($SoPrograma) { return }

# O programa usa a biblioteca do Visual C++, que nem todo Windows tem. Ela vai ao lado dele.
$visual = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -products * -latest -property installationPath
$pasta = Get-ChildItem "$visual\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT" -Directory | Sort-Object FullName | Select-Object -Last 1
if (-not $pasta) { throw 'Falta a biblioteca do Visual C++ (Build Tools do Visual Studio).' }
foreach ($nome in 'vcruntime140.dll', 'vcruntime140_1.dll') {
    $dll = Join-Path $pasta.FullName $nome
    $assinatura = Get-AuthenticodeSignature $dll
    if ($assinatura.Status -ne 'Valid' -or $assinatura.SignerCertificate.Subject -notmatch 'O=Microsoft Corporation') { throw "$nome sem a assinatura da Microsoft." }
    Copy-Item $dll aplicativo -Force
}

$iscc = "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw 'Falta o Inno Setup 6: winget install JRSoftware.InnoSetup' }
& $iscc /Q instalador\instalador.iss
if ($LASTEXITCODE -ne 0) { throw 'O instalador falhou.' }
Get-ChildItem instalador\saida\*.exe | Select-Object Name, Length
