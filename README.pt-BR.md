<p align="center"><img src="site/banner.pt-BR.png" alt="DropGoblin: o goblin que fareja jogo grátis. Três janelas do programa: jogos grátis, promoções e assinaturas"></p>

<h1 align="center">DropGoblin</h1>

<p align="center">
  <a href="https://github.com/Bnickbr/DropGoblin/releases/latest"><b>Baixar para Windows ou Linux</b></a> ·
  <a href="#como-usar">Como usar</a> ·
  <a href="https://github.com/Bnickbr/DropGoblin/issues">Relatar um problema</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Windows-10%20%7C%2011-6FDB4C?labelColor=3A2A1E" alt="Windows: 10 | 11">
  <img src="https://img.shields.io/badge/Linux-.deb%20%7C%20.rpm-6FDB4C?labelColor=3A2A1E" alt="Linux: .deb | .rpm">
  <img src="https://img.shields.io/badge/Versão-0.30.1-6FDB4C?labelColor=3A2A1E" alt="Versão: 0.30.1">
  <img src="https://img.shields.io/badge/Licença-MIT-6FDB4C?labelColor=3A2A1E" alt="Licença: MIT">
  <img src="https://img.shields.io/badge/Idiomas-EN%20%7C%20ES%20%7C%20FR%20%7C%20IT%20%7C%20PT-6FDB4C?labelColor=3A2A1E" alt="Idiomas: EN | ES | FR | IT | PT">
</p>

<p align="center">
  <img src="https://img.shields.io/github/stars/Bnickbr/DropGoblin?color=6FDB4C&labelColor=3A2A1E" alt="Stars">
  <img src="https://img.shields.io/github/downloads/Bnickbr/DropGoblin/total?color=6FDB4C&labelColor=3A2A1E" alt="Downloads">
  <img src="https://img.shields.io/github/v/release/Bnickbr/DropGoblin?color=6FDB4C&labelColor=3A2A1E" alt="Latest">
</p>

<p align="center"><a href="README.md">English</a> · <b>Português</b></p>

<p align="center">Escrito por <a href="#créditos"><b>Claude</b></a>, a IA da Anthropic, com ideia e direção de <a href="https://github.com/Bnickbr"><b>Bnickbr</b></a></p>

**O goblin que fareja jogo grátis.** Um programa pequeno para Windows e Linux que fica perto do relógio, avisa quando um jogo pago fica grátis na Epic, na GOG, na Steam, na Ubisoft, na itch.io ou na IndieGala e abre a página certa para você resgatar. Também compara o preço dos jogos que você escolher na Steam e na Epic, lembra você dos jogos do Prime na Luna e conta o que chegou ao Game Pass e à PS Plus. Em português, inglês, espanhol, francês e italiano.

Também é um experimento com [Blood](https://github.com/anomalyco/blood), uma linguagem nova, pensada para ser escrita por IA.

> **Primeira versão pública, de 31/12/2026.** O programa e o instalador funcionam nos testes em um PC com Windows. A versão do Linux foi testada nas máquinas de teste do GitHub, e ainda não no computador de uma pessoa. Se algo der errado, [conte aqui](https://github.com/Bnickbr/DropGoblin/issues).

<p align="center"><img src="aplicativo/janela.png" width="576" alt="Janela do programa: o goblin espia por cima de um mapa do tesouro com os jogos grátis agora, e o histórico fica embaixo"></p>

## Como usar

No Linux, veja [Como instalar no Linux](#como-instalar-no-linux). No Windows:

1. Abra o `DropGoblin-Setup.exe`. Não precisa ser administrador.
2. O Windows pode mostrar "O Windows protegeu o computador", porque o instalador não tem assinatura paga. Clique em **Mais informações** e em **Executar assim mesmo**.
3. Escolha o idioma: português, inglês, espanhol, francês ou italiano. Ele vale para o instalador e para o programa.
4. Pronto. O programa verifica as lojas uma vez por dia e manda uma notificação quando há novidade.

**Ele não atrapalha.** Quando o Windows liga, só o goblin aparece, perto do relógio. A janela abre quando você clica nele ou quando surge um jogo novo, com um som de baú abrindo. Ela fica por cima das outras, mas não interrompe o que você está digitando. Em tela cheia ou com a tela bloqueada, espera você voltar.

**Último aviso.** Se um jogo acaba em menos de um dia e você ainda não abriu a página dele pelo programa, a janela aparece mais uma vez, com uma notificação. É uma vez só por promoção. Marque **Já peguei** nos jogos que você resgatou por outro caminho, e ele não avisa. Jogos da Luna não têm último aviso, porque o programa não sabe quando eles acabam.

| Você quer | Faça |
|---|---|
| Ver a lista | Clique no goblin ou na notificação |
| Resgatar | Clique em **Pegar**, ao lado do jogo. O resgate é na página da loja, com a sua conta |
| Guardar o que já resgatou | Clique em **Já peguei**. O jogo sai do mapa e vai para o baú |
| Desfazer, ou ver o que já pegou | Clique em **Baú**, ao lado de **Já farejados**, e desmarque o jogo |
| Rever um jogo antigo | Clique em uma linha de **Já farejados** para abrir a página |
| Verificar na hora | Clique em **Farejar agora** |
| Escolher as lojas | Clique em **Ajustes** e marque só as que você usa. Também está no menu do botão direito no ícone |
| Esconder as DLCs | Em **Ajustes**, desmarque **Mostrar DLCs** |
| Escolher a hora da ronda diária | Clique em **Ajustes** e depois em **Ronda diária**. Gire os números, arraste ou digite |
| Guardar a janela | Feche no X. O programa continua perto do relógio |
| Abrir o menu do goblin | Clique com o botão direito no ícone. Ele tem **Abrir**, **Farejar agora**, **Ajustes**, **Sobre** e **Sair**, e mostra quando foi a última ronda |
| Desligar os sons, os movimentos ou as frases do goblin | Em **Ajustes**, clique em **Sons, gestos e frases…** e desmarque o que não quiser |
| Ver a versão e quem fez | Clique em **Sobre**, no menu do ícone ou em **Ajustes**. Há um botão para esta página |
| Encerrar de vez | Clique com o botão direito no ícone e depois em **Sair** |
| Ligar ou desligar o início automático | Marque ou desmarque **Iniciar com o Windows** na janela |
| Trocar o idioma | Abra o instalador de novo e escolha outro. A lista e o histórico continuam |

## Como instalar no Linux

1. Baixe o arquivo do seu sistema: `DropGoblin-Linux.deb` para Ubuntu, Linux Mint e Debian, ou `DropGoblin-Linux.rpm` para Fedora.
2. Dê dois cliques nele e escolha **Instalar**. O sistema pode avisar que o arquivo não veio da loja dele, e pede a sua senha.
3. Abra o **DropGoblin** no menu de aplicativos. Daí em diante, ele inicia com o computador. Para mudar isso, desmarque **Iniciar com o computador** na janela.

Você precisa de um computador Intel ou AMD de 64 bits com Ubuntu 22.04, Linux Mint 21, Debian 12, um Fedora atual ou algo mais novo. O programa usa o idioma do sistema, ou inglês, se ele não for um dos cinco.

**O ícone não apareceu perto do relógio?** A área de trabalho padrão do Fedora e do Debian (GNOME) não mostra esses ícones. O programa funciona e manda as notificações do mesmo jeito. Para ver a janela, abra o DropGoblin no menu de aplicativos. Para fechar de vez, clique nele com o botão direito, ali mesmo, e escolha **Sair**. Se quiser o ícone, instale a [extensão AppIndicator](https://extensions.gnome.org/extension/615/appindicator-support/).

**O que muda em relação ao Windows:** na maioria dos sistemas, o menu do ícone tem os mesmos itens, mas com a aparência do sistema. O menu do goblin aparece no KDE.

Para desinstalar, use a loja ou o gerenciador de programas do sistema. Os seus dados continuam em `~/.local/share/DropGoblin`: apague essa pasta se não quiser guardá-los.

## O que sai em breve

Quando a Epic já anunciou o próximo jogo grátis, ele aparece no fim do mapa da aba **Grátis**, com um baú fechado e a data. O botão **Ver** abre a página, mas ainda não dá para resgatar.

- **O goblin só avisa quando o jogo ficar grátis,** na ronda diária. O anúncio não vira notificação nem entra na conta dos tesouros.
- **"Já deve estar grátis"** quer dizer que a hora marcada passou e o programa ainda não confirmou. Clique em **Farejar agora**.
- **"Mystery Game"** é o nome que a própria Epic usa quando esconde qual é o jogo.
- **Só a Epic** informa isso ao programa, e nem sempre há algo anunciado.

## O baú

O baú soma o preço normal dos jogos que você marcou com **Já peguei**. O programa não vê a sua conta: ele só sabe o que você marca.

- **De onde vem o preço:** da própria loja, quando ela informa. Senão, vale o preço cheio da Steam no seu país, se ela vender um jogo com o mesmo nome.
- **Sem preço conhecido,** o jogo entra no baú, mas não na soma. É comum em jogos pequenos.
- **Moedas diferentes** aparecem separadas, sem conversão.
- **Se um jogo do baú ficar grátis de novo,** o programa não avisa.

## Vigiar uma promoção

<p align="center"><img src="aplicativo/promocoes.png" width="576" alt="Aba Promoções: o goblin olha por uma lupa, e cada jogo tem uma etiqueta com o desconto"></p>

Na aba **Promoções**, o goblin pega uma lupa e compara o preço dos jogos que você escolher. Cada jogo tem um botão para a Steam, um para a Epic e um para a GOG, e **o verde é o melhor preço**.

1. Escreva o nome do jogo, ou cole o link da Steam, e clique em **Vigiar**.
2. Se houver mais de um jogo com esse nome, escolha na lista que se abre.
3. Pronto. Ele avisa quando o desconto chegar a 50%.

**Quer outro desconto?** Clique no jogo e escolha de 25% a 90%. É também ali que você para de vigiar.

**Prefere um preço?** No mesmo lugar, escreva quanto quer pagar, como 30 ou 29,90, e clique em **Avisar**. O aviso vem quando a loja mais barata cobrar esse valor ou menos, seja qual for o desconto. Escolher um desconto de novo desfaz o preço.

- **A etiqueta fica vermelha** quando o jogo chega ao desconto ou ao preço que você pediu. Os bons negócios sobem para o começo da lista.
- **O aviso vem uma vez por promoção,** com notificação e a janela aberta nessa aba. Se o desconto aumentar, ou se o preço cair mais quando você pediu um preço, ele avisa de novo.
- **O menor preço final ganha,** e não o maior desconto. O botão grande abre a loja mais barata, e o aviso diz qual é. No empate, a Steam vem primeiro.
- **O nome do jogo é sempre o inglês,** em qualquer idioma do programa, porque é o mesmo em todas as lojas. Só o preço muda com o país.
- **Quando a Epic diz "não achei",** o jogo pode não estar lá ou ter outro nome. Clique no botão dela para procurar, copie o link da página do jogo, clique no jogo aqui e escolha **Colar o link do jogo na Epic**. O programa só lê o que você copiou nesse momento.
- **Na GOG, o botão só abre a loja,** sem preço. As regras dela proíbem a consulta por programas.
- **O preço** é o do país configurado no Windows. O programa olha junto com a ronda diária. Uma promoção que comece e acabe entre duas rondas passa sem aviso.
- **Histórico de preços em reais:** desde o dia em que você põe um jogo na lista, o programa anota o menor preço dele entre a Steam e a Epic. Quando você clica no jogo, ele pode dizer "É o menor preço em 3 meses" ou "Já esteve a R$ 18,49 na Steam, em 12/01". Para dizer que um preço é o menor, ele precisa de pelo menos 7 dias e de uma mudança de preço. O histórico fica no seu PC e só conhece os dias em que o programa olhou.
- **Enquanto não há histórico,** o menor preço já visto vem do [CheapShark](https://www.cheapshark.com) e considera várias lojas de PC nos Estados Unidos. Aparece quando você clica no jogo. O programa mostra quanto ele foi menor que o preço de hoje lá. No Brasil, a diferença pode ser outra.
- **O botão da Steam** abre a oferta pelo endereço do CheapShark quando há desconto. É a condição deles para fornecer os dados.
- **Cabem 50 jogos.** Eles são escolhidos na Steam, então um jogo que só a Epic vende ainda não entra na lista.

## O que chegou às suas assinaturas

<p align="center"><img src="aplicativo/assinaturas.png" width="576" alt="Aba Assinaturas: os jogos que chegaram, com um botão para cada loja, e embaixo a escolha do que você assina"></p>

<p align="center"><sub>Nesta foto, baús desenhados ocupam o lugar das capas dos jogos. No programa, as capas aparecem.</sub></p>

Na aba **Assinaturas**, você marca o que assina, e o goblin conta o que chegou. Ela começa toda desmarcada, e nada é baixado antes de você marcar.

| Marque | O goblin mostra |
|---|---|
| **Game Pass** | Os jogos anunciados pelo Xbox, com a data, a capa e onde jogar. "Agora no Premium" é um jogo que só um plano mais caro tinha |
| **PS Plus** | Os jogos do mês e os do catálogo, como o site Adrenaline publica |
| **Humble Choice** | Um lembrete por mês, com um botão para a página oficial. Ele não lista os jogos |

- **Os botões** abrem o jogo em cada loja: Xbox ou PS Store sempre, Steam e Epic só quando o programa achou lá um jogo com o mesmo nome. Os do Xbox e da PS Store abrem a busca da loja, já com o nome escrito.
- **Só jogos de PC** esconde os jogos do Game Pass que não rodam no PC.
- **O aviso** vem junto com a ronda diária, só por notificação. A janela não se abre sozinha, e nada disso entra no baú: jogo de assinatura não é seu para sempre.
- **Cada jogo fica na lista por 45 dias,** contados da data em que ele chega.
- **As capas** pertencem às empresas dos jogos. O programa as busca na Steam e na Epic e guarda só no seu PC. Sem uma capa, ele diz que não achou.
- **Jogos da PS Plus podem escapar** se o PC ficar mais de dois dias desligado, porque o feed do Adrenaline é curto. A lista é a do Brasil.

## O goblin

![O goblin olha em volta e sorri quando aparece um jogo](aplicativo/goblin.gif)

**Ele reage.** Mais ou menos uma vez por minuto, ao acaso, o goblin espia para um lado, pisca, dá uma piscadela ou uma risadinha. Quando aparece um jogo novo, ele abre um sorriso esperto e continua sorrindo até a janela abrir. Se os efeitos de animação do Windows estiverem desligados, ele fica parado.

**Ele puxa conversa.** Uma vez por dia, no máximo, um balão aparece perto do relógio e some em 8 segundos. Pode ser uma piada leve sobre jogos, uma pergunta sobre um jogo que está no baú há duas semanas ou mais, ou quanto vocês já juntaram. São 504 piadas, e nenhuma se repete antes de todas passarem. O balão não faz som, não tira o teclado de você e não aparece em tela cheia nem com o "Não perturbe" ligado. Um clique nele fecha antes da hora.

**Achou uma tradução estranha?** Os textos em espanhol, francês e italiano foram escritos por IA e ainda não passaram por quem fala essas línguas. Correções são bem-vindas.

**Não achou o ícone?** O Windows 11 guarda ícones novos atrás da setinha `^`. Arraste o goblin para perto do relógio.

**Com "Não perturbe" ligado,** a notificação não salta na tela. Ela fica na central de notificações, que abre com um clique no relógio. A janela abre do mesmo jeito, mas sem som.

**Quer mais sossego?** Abra **Ajustes** e clique em **Sons, gestos e frases…**. Dá para desligar os sons, os movimentos do goblin, as frases, ou tudo.

**Quando ele verifica:** uma vez por dia. No modo automático, às 14:00 de Brasília (17:00 UTC), porque a Epic troca os jogos pouco antes. Em **Ajustes** você escolhe outra hora, pelo relógio do PC. Se ela for antes da troca, os jogos novos da Epic só aparecem na ronda do dia seguinte. Se o PC estiver desligado na hora marcada, o programa verifica quando você ligar. Se uma loja não responde, tenta de novo a cada 15 minutos e avisa na terceira falha seguida.

**Teclado:** Tab passa de um botão a outro. As setas, Page Up, Page Down, Home e End andam pelas listas. Enter ou espaço aperta o botão. Ctrl+Tab troca de aba, F5 procura na hora e Esc fecha a janela.

**Alto contraste:** se ele estiver ligado no Windows, a janela deixa o desenho de lado e usa a aparência comum.

**Peso:** cerca de 12 MB de memória perto do relógio e 28 MB com a janela aberta. Não usa o processador enquanto espera. Medido neste PC.

**Segurança:** ele só abre links `https` que passaram por uma conferência, corta nomes estranhos vindos das lojas e não pede senha, conta nem permissão de administrador.

**Versão nova:** junto com a ronda diária, o programa pergunta ao GitHub qual é a última versão. Se houver uma mais nova, manda uma notificação e mostra **Baixar a versão** embaixo de "Iniciar com o Windows". O botão abre a página de download. Ele nunca baixa nem instala nada sozinho.

O programa não usa suas contas. Os dados ficam em `%LOCALAPPDATA%\DropGoblin`, e a desinstalação pergunta se você quer apagá-los.

## O que ele mostra

O programa só avisa o que confirmou na própria loja. As exceções são a GOG e a IndieGala: as regras delas proíbem a consulta por programas, então os jogos grátis delas vêm do GamerPower, e a lista diz isso. Na Epic e na Steam, vale o país configurado no Windows.

| Loja | Começa marcada? | Observação |
|---|---|---|
| Epic e Steam | Sim | |
| GOG | Sim | Divulgado pelo GamerPower e não confirmado na loja. O botão abre a página do GamerPower, que leva à GOG |
| Ubisoft | Sim | Dá jogos poucas vezes por ano. Teste, demonstração e jogo que é sempre grátis não entram |
| itch.io | Não | São muitos jogos pequenos, quase todo dia. Só entra jogo pago com 100% de desconto, que fica na sua conta |
| IndieGala | Não | Quase tudo é jogo pequeno. Divulgado pelo GamerPower, como na GOG, e quase sempre sem prazo. Sem prazo, não há último aviso |
| Prime Gaming (Luna) | Sim | Só lembrete e lista do mês, como explicado abaixo. Sem assinatura Prime, desmarque |

**Marcou uma loja?** O programa busca na hora. **Desmarcou?** Os jogos dela somem da lista, mas o histórico continua.

**Só quer jogos completos?** Desmarque **Mostrar DLCs** em **Ajustes**. As DLCs somem da lista e não geram aviso. Se a fonte não disser o que o item é, ele aparece assim mesmo. Os jogos que você vigia em Promoções não mudam.

**A Ubisoft ainda não foi provada com um jogo de verdade.** Em 31/12/2026 não havia nenhum sendo dado. O programa procura o tipo "Giveaway", que aparece no código da página da loja.

**O que é "não confirmado":** o GamerPower divulgou a oferta, mas o programa não conseguiu confirmar na loja. Não aparece na janela: fica em `%LOCALAPPDATA%\DropGoblin\last-check.txt`. Pode ser uma chave distribuída por outro site, um item sempre gratuito ou uma promoção que a loja não lista.

**Na GOG, resgatar autoriza e-mails de marketing.** Estava escrito no botão da loja em 30/12/2026, e a janela lembra você disso quando você abre a página.

**DLC precisa do jogo.** O programa ainda não verifica se você tem o jogo principal.

### Jogos do Prime na Luna

O programa **não confirma nada na Luna**. Ele faz duas coisas:

- **Lembrete semanal:** toda sexta, avisa e põe na lista o link da [página de resgate](https://luna.amazon.com/claims/home). Se o PC ficar desligado na sexta, avisa na checagem seguinte.
- **Lista do mês:** quando o site [Adrenaline](https://www.adrenaline.com.br) publica a lista, os jogos entram na janela, com as datas e onde resgatar cada um.

O programa lê o feed público do Adrenaline, que guarda só cerca de dois dias de notícias. Com o PC desligado por mais tempo, ele pode perder a lista, e o lembrete semanal cobre essa falta.

O resgate exige uma assinatura Prime. Alguns jogos dão um código para usar em outra loja, e essa parte é com você.

## Resgate automático

O resgate automático fica para um teste futuro e virá desligado. Os termos da Epic têm uma regra contra bots, e os da Steam proíbem automação. Os detalhes estão no [plano](PLANO.md#o-que-dizem-os-termos).

### Limites que o programa respeita

- Não guarda nem digita senhas ou códigos de verificação.
- Não contorna CAPTCHA nem proteção contra robôs.
- Fim de semana grátis não conta como jogo grátis, porque o jogo não fica na conta.

## Como compilar

Esta parte é só para quem quer mexer no código. Você precisa do Windows 10 ou 11 de 64 bits, de um processador com AVX2 e do Visual Studio Build Tools com C++ e o SDK do Windows.

**1. Instale o LLVM:**

```powershell
winget install --id LLVM.LLVM --exact
```

**2. Baixe o instalador do Blood 0.0.29:**

```powershell
Invoke-WebRequest https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.ps1 -OutFile install-blood.ps1
```

**3. Leia o arquivo e depois execute:**

```powershell
powershell -ExecutionPolicy RemoteSigned -File .\install-blood.ps1 -Version 0.0.29
```

**4. Abra um PowerShell novo na pasta do projeto.**

**5. Rode os testes, que não usam a internet depois da primeira compilação:**

```powershell
blood test
```

**6. Instale o criador de instaladores:**

```powershell
winget install --id JRSoftware.InnoSetup --exact
```

**7. Gere o programa e o instalador, que fica em `instalador\saida`:**

```powershell
powershell -ExecutionPolicy Bypass -File .\empacotar.ps1
```

**No Linux,** o `empacotar.sh` gera o programa e os dois instaladores, e o `testar.sh` instala o `.deb`, usa o programa e tira fotos. A lista do que instalar antes está em [linux.yml](.github/workflows/linux.yml), que faz tudo isso no GitHub.

**Para conferir o programa,** feche o DropGoblin e rode o comando abaixo. Ele testa a lógica, compila, abre o programa de verdade e confere quando a janela aparece. Leva pouco mais de um minuto. Deixe o PC livre enquanto isso: com outra janela em uso, alguns testes são pulados. Ele abre janelas na tela e consulta as lojas. Com `-Fotos`, fotografa a janela em português, em `testes\fotos`. Com `-Completo`, confere tudo nos cinco idiomas, inclusive a espera com um programa em tela cheia, que deixa a tela preta por alguns segundos. Use antes de publicar uma versão.

```powershell
powershell -ExecutionPolicy Bypass -File .\testar.ps1
```

Para ver a janela em outra escala de tela, rode `aplicativo\DropGoblin.exe --scale 150`.

Há também uma versão de terminal, que pergunta sobre cada oferta. Ela usa a mesma memória: o que você vir nela não vira notificação nem entra no histórico da janela.

```powershell
blood run terminal.main
```

Com `blood run terminal.main -- --tudo`, ela lista tudo sem mexer na memória.

O teste de conexão roda com `blood run`, na pasta `experimentos\ola_https`.

### Se der erro

| Mensagem | Causa | Solução |
|---|---|---|
| `failed to inspect native archive` | O comando foi rodado no Git Bash, cujo `tar` não abre zip | Use o PowerShell |
| `UnknownIssuer` | O Windows ainda não baixou o certificado do site ([issue 13097](https://github.com/anomalyco/blood/issues/13097)) | Abra o site uma vez no navegador e tente de novo |
| O programa não termina de compilar | Falta o `lld-link` ou o Visual Studio não foi encontrado | Confira o LLVM e use o "x64 Native Tools Command Prompt" |

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| [PLANO.md](PLANO.md) | Decisões, riscos, arquitetura e etapas |
| [BLOOD.md](BLOOD.md) | O que é a linguagem, para que serve e onde ainda falha |
| [radar](radar) | A lógica e os testes. Tudo que o programa diz está listado em `textos.blood`, com um arquivo por idioma, como `textos_es.blood` |
| [terminal](terminal) | O programa que você abre no terminal |
| [aplicativo](aplicativo) | A janela, o ícone e as notificações. A janela é desenhada em `desenho.blood`. `ponte.c` é a única parte do programa que não é em Blood. O som do baú é calculado por `som/bau.py` |
| [instalador](instalador) | A receita do instalador |
| [empacotar.ps1](empacotar.ps1) | Compila o programa e gera o instalador |
| [testar.ps1](testar.ps1) | Confere a lógica e o programa aberto |
| [aplicativo/linux](aplicativo/linux) | A parte que conversa com o Linux |
| [empacotar.sh](empacotar.sh), [testar.sh](testar.sh) | Os mesmos dois passos no Linux |
| [experimentos/ola_https](experimentos/ola_https) | O teste de compilação e HTTPS |
| [experimentos/janela_tematica](experimentos/janela_tematica) | O primeiro desenho da janela, feito antes de construí-la |

## Créditos

| Quem | O que fez |
|---|---|
| [Claude](https://claude.com/claude-code), a IA da Anthropic | Autor do projeto: escreveu o código, os testes, os textos nos cinco idiomas e a documentação, e fez os desenhos e o som |
| [Bnickbr](https://github.com/Bnickbr) | Teve a ideia, dirigiu o projeto, tomou as decisões, usou o programa e apontou o que corrigir |

O programa também depende do trabalho destas pessoas e empresas, que não participaram dele diretamente:

| Quem | Como ajuda |
|---|---|
| [GamerPower](https://www.gamerpower.com) | As notícias de jogos grátis |
| [CheapShark](https://www.cheapshark.com) | O menor preço já visto |
| [Adrenaline](https://www.adrenaline.com.br) | A lista mensal de jogos da Luna, os jogos da PS Plus e, se o Xbox não responder, os do Game Pass |
| [Xbox Wire](https://news.xbox.com) | Os anúncios do Game Pass |
| Epic, Steam, Ubisoft e itch.io | A confirmação das ofertas e os preços |
| [Blood](https://github.com/anomalyco/blood) | A linguagem do programa |
| [Inno Setup](https://jrsoftware.org/isinfo.php) | O instalador do Windows |
| [GTK](https://www.gtk.org) | A janela no Linux |
| [Selawik](https://github.com/microsoft/Selawik), da Microsoft, e [TeX Gyre Pagella](https://www.gust.org.pl/projects/e-foundry/tex-gyre/pagella), do GUST | As letras no Linux |
| [Impeccable](https://github.com/pbakaus/impeccable) | O guia usado na revisão do visual |
| [security-audit-skill](https://github.com/cloudflare/security-audit-skill), da Cloudflare | O guia usado na revisão de segurança |

## Aviso

Projeto pessoal e experimental, sem ligação com as lojas, os sites e as empresas citados, nem com a Anthropic. Blood é pré-alfa e muda quase todo dia, por isso a versão está fixada em 0.0.28.

## Licença

[MIT](LICENSE). As duas letras que vão nos instaladores do Linux têm licenças livres próprias, incluídas neles. O código de outros projetos que vai dentro do programa está em [THIRD-PARTY-LICENSES.txt](THIRD-PARTY-LICENSES.txt).
