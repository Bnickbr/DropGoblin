# Resgate de jogos grátis, em Blood

Um programa para Windows que vai avisar quando um jogo pago ficar grátis na Epic, GOG, Steam ou Prime Gaming/Luna, e abrir a página certa para você resgatar.

Também é um experimento com [Blood](https://github.com/anomalyco/blood), uma linguagem nova, pensada para ser escrita por IA.

> **Situação em 30/12/2026:** o programa consulta Epic, Steam, GOG e GamerPower, lembra o que já mostrou e pergunta se deve abrir a página. Ainda faltam a checagem diária e a Luna.

## O que já funciona

O [`radar`](radar) mostra só o que há de novo desde a última vez:

```text
Grátis agora, confirmado na loja:
  Another Crab's Treasure
    Epic, jogo, até 31/12/2026 às 13:00
    https://store.epicgames.com/pt-BR/p/another-crabs-treasure-643c46
  The Holiday Express
    Steam, DLC, até 04/01/2027 às 15:00
    https://store.steampowered.com/app/222621
  Anna's Quest
    GOG, jogo, até 02/01/2027 às 11:00
    https://www.gog.com/en/#giveaway

Não confirmado, segundo o GamerPower (https://www.gamerpower.com):
  Dwarven Realms (Steam) Key
    Steam, jogo, prazo não informado
    https://www.gamerpower.com/dwarven-realms-steam-key-giveaway
```

Para cada oferta confirmada, abre uma janela com **Sim** e **Não**:

- **Sim** abre a página no Chrome, ou no navegador padrão se não houver Chrome. O resgate é com você.
- **Não** só registra a resposta. O aviso não volta.

| Comando | O que faz |
|---|---|
| `radar.exe` | Mostra as novidades e pergunta sobre cada oferta confirmada |
| `radar.exe --tudo` | Lista tudo no terminal, sem perguntar e sem mexer na memória |

**O que é "não confirmado":** o GamerPower divulgou, mas o programa não conseguiu verificar na loja. Aparece só no terminal. Pode ser uma chave distribuída por outro site, um item sempre gratuito ou uma promoção que a loja não lista.

**Na GOG, resgatar autoriza e-mails de marketing.** Está escrito no botão da loja, e a janela lembra você disso.

**DLC precisa do jogo.** O programa ainda não verifica se você tem o jogo principal.

O programa não usa suas contas. Se uma fonte falhar, ele avisa qual foi, mostra as outras e sai com código 1.

A memória fica em `%LOCALAPPDATA%\resgate-jogos\vistos.json`. Apagar o arquivo faz tudo aparecer de novo.

### Teste de conexão

O teste em [`experimentos/ola_https`](experimentos/ola_https) compila no Windows 11 e acessa por HTTPS as quatro fontes que o programa vai usar:

```text
Epic: status 200
GamerPower: status 200
GOG: status 200
Steam: status 200
```

Isso prova que a linguagem compila e que a conexão funciona com as quatro.

## Como vai funcionar

1. Uma vez por dia, o programa consulta as promoções.
2. Confirma na própria loja se o item está mesmo grátis.
3. Ignora o que você já viu.
4. Mostra um aviso com o nome, o tipo (jogo ou DLC) e o prazo.
5. Se você aceitar, abre a página no seu navegador. **O clique final é seu.**

O resgate automático fica para um teste futuro e virá desligado. Os termos da Epic têm regra contra bots e os da Steam proíbem automação. Os detalhes estão no [plano](PLANO.md#o-que-dizem-os-termos).

### Limites que o programa respeita

- Não guarda nem digita senhas ou códigos de verificação.
- Não contorna CAPTCHA nem proteção contra robôs.
- Fim de semana grátis é só aviso, porque o jogo não fica na conta.

## Como rodar

Você precisa do Windows 10 ou 11 de 64 bits, de um processador com AVX2 e do Visual Studio Build Tools com C++ e o SDK do Windows.

**1. Instale o LLVM:**

```powershell
winget install --id LLVM.LLVM --exact
```

**2. Baixe o instalador do Blood 0.0.28:**

```powershell
Invoke-WebRequest https://raw.githubusercontent.com/anomalyco/blood/v0.0.28/tools/install/install.ps1 -OutFile install-blood.ps1
```

**3. Leia o arquivo e depois execute:**

```powershell
powershell -ExecutionPolicy RemoteSigned -File .\install-blood.ps1 -Version 0.0.28
```

**4. Abra um PowerShell novo e entre na pasta do radar:**

```powershell
cd radar
```

**5. Rode os testes, que não usam a internet depois da primeira compilação:**

```powershell
blood test
```

**6. Veja os jogos grátis:**

```powershell
blood run
```

Para gerar um programa que abre sem o Blood, use `blood build --release -o radar.exe`.

O teste de conexão roda do mesmo jeito, na pasta `experimentos\ola_https`.

### Se der erro

| Mensagem | Causa | Solução |
|---|---|---|
| `failed to inspect native archive` | O comando foi rodado no Git Bash, cujo `tar` não abre zip | Use o PowerShell |
| `UnknownIssuer` | O Windows ainda não baixou o certificado do site ([issue 13097](https://github.com/anomalyco/blood/issues/13097)) | Abra o site uma vez no navegador e tente de novo |
| Falha ao ligar o programa | Falta o `lld-link` ou o Visual Studio não foi encontrado | Confira o LLVM e use o "x64 Native Tools Command Prompt" |

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| [PLANO.md](PLANO.md) | Decisões, riscos, arquitetura e etapas |
| [BLOOD.md](BLOOD.md) | O que é a linguagem, para que serve e onde ainda falha |
| [radar](radar) | O programa e os testes |
| [experimentos/ola_https](experimentos/ola_https) | O teste de compilação e HTTPS |

## Aviso

Projeto pessoal e experimental, sem ligação com as lojas citadas. Blood é pré-alfa e muda quase todo dia, por isso a versão está fixada em 0.0.28.

As notícias de promoções vêm do [GamerPower](https://www.gamerpower.com).

## Licença

[MIT](LICENSE).
