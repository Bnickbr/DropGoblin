# Cria a checagem diária no Agendador de Tarefas do Windows. Não precisa de administrador.
#   .\agendar.ps1              cria ou atualiza a tarefa, às 14:00
#   .\agendar.ps1 -Hora 19:30  escolhe outro horário
#   .\agendar.ps1 -Remover     apaga a tarefa
param(
    [datetime]$Hora = '14:00',
    [string]$Nome = 'Resgate de jogos',
    [switch]$Remover
)
$ErrorActionPreference = 'Stop'

if ($Remover) {
    Unregister-ScheduledTask -TaskName $Nome -Confirm:$false
    "Tarefa '$Nome' removida."
    return
}

$programa = Join-Path $PSScriptRoot 'diario\diario.exe'
if (-not (Test-Path $programa)) {
    throw "Falta $programa. Compile antes com: blood build --release diario.main -o diario/diario.exe"
}

# Se a hora de hoje já passou, começa amanhã.
$inicio = [datetime]::Today + $Hora.TimeOfDay
if ($inicio -le (Get-Date)) { $inicio = $inicio.AddDays(1) }

# StartWhenAvailable: se o PC estava desligado no horário, roda depois que ele liga.
# Limite de 20 horas: uma janela sem resposta não atrapalha a checagem do dia seguinte.
$opcoes = New-ScheduledTaskSettingsSet -StartWhenAvailable -RunOnlyIfNetworkAvailable `
    -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries `
    -MultipleInstances IgnoreNew -ExecutionTimeLimit (New-TimeSpan -Hours 20)

# Interactive: a janela só aparece se rodar na sua sessão. Limited: sem privilégios extras.
$conta = [Security.Principal.WindowsIdentity]::GetCurrent().Name
Register-ScheduledTask -TaskName $Nome -Force `
    -Description 'Procura jogos grátis uma vez por dia e pergunta se deve abrir a página.' `
    -Action (New-ScheduledTaskAction -Execute "`"$programa`"") `
    -Trigger (New-ScheduledTaskTrigger -Daily -At $inicio) `
    -Settings $opcoes `
    -Principal (New-ScheduledTaskPrincipal -UserId $conta -LogonType Interactive -RunLevel Limited) | Out-Null

"Tarefa '$Nome' criada. Próxima checagem: {0:dd/MM/yyyy HH:mm}" -f (Get-ScheduledTaskInfo -TaskName $Nome).NextRunTime
