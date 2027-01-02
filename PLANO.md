# Plano: DropGoblin, radar de jogos grátis em Blood

> Até 30/12/2026 o projeto se chamava `resgate-jogos`. Os resultados das etapas 1 a 7 usam os nomes daquela época: `vistos.json` hoje é `seen.json`, e `ultima-checagem.txt` é `last-check.txt`.

Situação: **etapas 0 a 5 concluídas em 30/12/2026**. A 6 e a 7 foram refeitas dentro do [aplicativo](#aplicativo-resultado), que tem janela, ícone e instalador. Falta o uso no dia a dia. A 8, a Epic automática, espera esse uso. A [janela temática](#etapa-11-janela-temática-resultado) está pronta. O programa fala [cinco idiomas](#etapa-12-mais-idiomas-resultado) e fica neles.
Pesquisa de 30/12/2026. Sobre a linguagem, veja [BLOOD.md](BLOOD.md).

## O que você já decidiu

- O máximo possível em Blood, como experimento, ciente de que é pré-alfa.
- Windows primeiro, Linux depois.
- Checagem diária, com aviso no próprio computador. Telegram é opcional.
- Lojas: Epic, GOG, Prime/Luna e Steam.
- O programa vê a notícia, confirma na loja e então pede sua ação.
- **Semiautomático agora.** O automático fica para um teste posterior.
- Avisar sobre jogos completos e também sobre DLC, com o tipo sempre visível.
- Há assinatura Prime ativa, com conta do Brasil.
- Código aberto com licença MIT. O repositório no GitHub começou privado e ficou público em 31/12/2026.

## Resumo

| Parte | Avaliação |
|---|---|
| Radar, memória e checagem diária | **Viável** |
| Aviso na tela do Windows | **Feito com contorno**: Blood não tem notificação nem ícone de bandeja, e uma ponte em C cobre a falta |
| Abrir a página certa para você clicar | **Viável** em todas as lojas |
| Clique automático na Epic | **Arriscado**: regra contra bots e CAPTCHA frequente |
| Clique automático na GOG e na Luna | **Incerto**: não consegui ler os termos |
| Clique automático na Steam | **Fora do plano**: o contrato proíbe |
| Resgatar com o Blood Browser | **Inviável hoje**: não tem janela |

### O que dizem os termos

- **Steam:** o [contrato](https://store.steampowered.com/subscriber_agreement/english/) (10/09/2026, seção 4.C) proíbe scripts, bots e macros "in any manner".
- **Epic:** os [Termos de Serviço](https://legal.epicgames.com/epicgames/tos) (10/09/2026, seção 4) proíbem usar bots para automatizar o uso dos produtos e preveem suspensão. Há uma ambiguidade: a seção 1 diz que esses termos não se aplicam à Epic Games Store, mas o [contrato da loja](https://legal.epicgames.com/store/eula?lang=en-US) (15/01/2025) os incorpora. Trate como proibido.
- **Amazon:** **não confirmado.** O site estava bloqueado para mim, e a página de resgates da Luna também. Um [resumo de terceiros](https://conductatlas.com/platform/amazon/amazon-conditions-of-use/acceptable-use-and-prohibited-conduct/) diz que as condições gerais vetam robôs.
- **GOG:** **não confirmado.** A página dos termos exigiu verificação do navegador.

Não encontrei número confiável de contas punidas por resgate automático. O risco existe, mas não sei medi-lo.

## Arquitetura recomendada

```text
Ícone perto do relógio (todo dia)
        |
        v
  DropGoblin.exe (Blood)
   1. Notícias:     GamerPower e, para a Luna, Adrenaline
   2. Confirmação:  Epic, Steam, GOG
   3. Memória:      seen.json
   4. Aviso:        notificação e janela
        |
        +-- modo assistido:   abre a loja no seu Chrome normal, você clica
        +-- modo automático:  Chrome com perfil separado, só onde você ligar
```

**Modo assistido é o padrão.** Ele usa o navegador em que você já está logado, não depende de automação e serve para todas as lojas.

**Modo automático exige um perfil separado do Chrome.** Desde a versão 136, o Chrome [ignora o controle remoto no perfil padrão](https://developer.chrome.com/blog/remote-debugging-port). Você faria login uma vez nesse perfil. O programa em Blood conversaria com o Chrome por WebSocket local. Ao encontrar CAPTCHA, login ou tela desconhecida, ele para, mostra a janela e avisa você.

### Onde entra o Blood Browser

Na leitura de páginas públicas, sem login, com a versão para Windows. Nenhuma conta sua passa por ele.

Ele ficou de fora do programa. A etapa 5 leu a GOG dos dois jeitos, e o HTTP simples deu o mesmo resultado, mais rápido. O navegador passa a ser útil se alguma loja só mostrar a oferta depois de rodar JavaScript.

### Alternativa, se Blood falhar no Windows

1. **Blood no WSL ou no Linux**, com o Windows só exibindo o aviso. O WSL não está instalado neste PC.
2. **Rust** para o programa inteiro. O `cargo` já está instalado neste PC.

A etapa 0 passou, então a alternativa não é necessária por enquanto. Ela volta se uma etapa futura travar em um erro do Blood sem contorno.

## Fontes de promoções

Testei as consultas em 30/12/2026.

| Fonte | Papel | Resultado |
|---|---|---|
| [GamerPower](https://www.gamerpower.com/api-read) | Notícia | Funciona, em JSON e sem chave. Limite de 10 consultas por segundo. Exige crédito com link |
| Epic, `freeGamesPromotions` | Confirmação | Funciona. É usada pelo site, mas **não encontrei documentação pública** |
| Steam, busca e `IStoreBrowseService/GetItems` | Confirmação | Funciona, sem chave. Informa se é para sempre, o tipo e o prazo |
| GOG, `sections.gog.com` | Confirmação | Funciona, em JSON e sem login. É usada pela página inicial, mas **não encontrei documentação pública** |
| [Adrenaline](https://www.adrenaline.com.br/feed/), feed RSS | Notícia da Luna | Funciona. Publicou a lista do mês em todos os 14 meses até dezembro de 2026. Guarda cerca de dois dias de notícias |
| Luna | Nenhum | Exige Prime. Não pude acessar a página, e o GamerPower não cobre a Luna. O programa só abre a página |

### Como separar grátis para sempre de teste

| Loja | Regra |
|---|---|
| Epic | Oferta vigente agora, com `discountPercentage` igual a `0` (ali, 0 significa pagar zero) |
| Steam | `is_free_to_keep` verdadeiro e preço zero. "Fim de semana grátis" vira só aviso |
| GOG | Seção `GIVEAWAY_SECTION` da página inicial, dentro do prazo |
| Luna | Só itens de resgate. Jogos do catálogo por streaming ficam de fora |
| Sem confirmação | Aviso marcado como "não confirmado", sem ação automática |

O teste de hoje mostrou dois cuidados:

- O GamerPower listou vários jogos da Epic que não estão em `freeGamesPromotions`. São promoções de outras editoras e precisam de outra confirmação.
- Os dois itens da Steam com 100% de desconto eram **DLC**, não jogos. O programa precisa mostrar o tipo.

## Etapas

Cada etapa só começa quando a anterior passar no teste.

| # | Etapa | Como saber que deu certo |
|---|---|---|
| 0 | Experimento: compilar e acessar HTTPS | **Concluída**, com o resultado abaixo |
| 1 | Radar da Epic no terminal | **Concluída**, com o resultado abaixo. A lista bate com a página de jogos grátis da Epic |
| 2 | Memória em `vistos.json` | **Concluída.** A segunda execução não repete nada |
| 3 | Aviso com botões "Sim" e "Não" | **Concluída.** "Sim" abre a página certa no seu Chrome |
| 4 | GamerPower e Steam | **Concluída.** Cada item sai como confirmado ou não confirmado, com tipo e prazo |
| 5 | GOG por HTTP e, para comparar, pelo Blood Browser | **Concluída**, com uma ressalva abaixo. Os dois acham o giveaway quando houver e não inventam quando não houver |
| 6 | Checagem diária | **Pronta**, falta conferir no PC. Com o PC desligado no horário, roda depois que ele liga |
| 7 | Luna em modo assistido | **Pronta**, falta você conferir o "Sim". Avisa e abre a página. O código continua com você |
| 8 | Epic automática, desligada por padrão | Resgata um jogo e para corretamente em CAPTCHA e em login |
| 9 | GOG e Luna automáticas | Só depois de lermos os termos |
| 10 | Linux, Telegram e abertura do repositório | Um item por vez |
| 11 | Janela temática, a toca do goblin | **Concluída**, com uma ressalva abaixo. Funciona em 100%, 125% e 150%, e só com o teclado |
| 12 | Espanhol, italiano e francês | **Concluída em 30/12/2026.** Japonês, chinês e coreano saíram do plano |

As etapas 1 a 7 devem ter testes com respostas gravadas, sem internet. Se uma loja mudar o formato, o programa deve avisar que falhou, e não dizer que não há jogos.

### Detalhes que já dá para fixar

- **Horário:** a troca da Epic ocorreu às 16:00 UTC, 13:00 em Brasília. A checagem ficou às 14:00.
- **PC desligado, Windows:** ligar [`StartWhenAvailable`](https://learn.microsoft.com/en-us/windows/win32/taskschd/tasksettings-startwhenavailable), que vem desligado. O atraso padrão é de 10 minutos.
- **PC desligado, Linux:** `systemd timer` com [`Persistent=true`](https://www.freedesktop.org/software/systemd/man/latest/systemd.timer.html). O cron comum não recupera execuções perdidas.
- **Aviso:** começar com uma caixa de mensagem do Windows chamada por FFI. A notificação de canto pode vir depois. Este ponto precisa de teste.
- **TLS:** `tls.awslc`. O radar não envia senha nem cookie.
- **Versão:** fixar a v0.0.29 e atualizar só por escolha.
- **Telegram:** o token do bot fica fora do repositório.

## Etapa 0: resultado

Concluída em 30/12/2026, neste PC, com Blood 0.0.28 e LLVM 23.1.7. O código está em [experimentos/ola_https](experimentos/ola_https).

| Teste | Resultado |
|---|---|
| Compilar e rodar um programa simples | Passou, em terminal comum |
| HTTPS na Epic com `tls.Unaudited` | `status 200` |
| HTTPS em Epic, GamerPower, GOG e Steam com `tls.awslc` | `status 200` nas quatro |
| Testes sem internet, com respostas falsas | 2 de 2 passaram |

**Um problema encontrado:** no Git Bash, a AWS-LC falha com `failed to inspect native archive`. O Blood chama o programa `tar` esperando o do Windows, que abre zip, mas o Git Bash coloca na frente o GNU tar, que não abre. No PowerShell funciona. Não encontrei esse problema relatado no projeto.

Os problemas 8610 (Visual Studio não encontrado) e 13097 (certificado) não apareceram neste teste.

## Etapa 1: resultado

Concluída em 30/12/2026. O código está em [radar](radar).

| Conferência | Resultado |
|---|---|
| Comparação com a página de jogos grátis da Epic | Mesmo jogo, mesmo prazo e mesmo jogo misterioso |
| Link do jogo | Abre a página do produto |
| Testes sem internet | 17 de 17 passaram |
| Endereço da Epic trocado por um inexistente | Avisa a falha e sai com código 1 |

Decisões tomadas no código:

- **As datas mandam.** Uma promoção que já começou conta como "agora", mesmo que a Epic ainda a liste como futura.
- **Grátis exige duas coisas:** desconto igual a `0` na promoção e preço final igual a zero.
- **Lista vazia é falha**, porque a Epic sempre anuncia alguma oferta.
- **O link só aceita letras, números, `-` e `_`.** Pacotes e jogos misteriosos abrem a página geral de grátis.
- **O tipo vem da Epic.** Quando ela não informa, aparece "tipo não informado".

Limite conhecido: os "Extras da Epic", pacotes grátis para jogos gratuitos, não vêm nesta fonte. Desde a etapa 4, aparecem pelo GamerPower, como não confirmados.

## Etapas 2 a 4: resultado

Concluídas em 30/12/2026. São 44 testes sem acesso às lojas, todos passando.

| Etapa | Conferência com dados reais |
|---|---|
| 2 | A segunda execução respondeu "Nada de novo". Um `vistos.json` estragado gera um aviso e uma memória nova |
| 3 | A janela mostrou "Sim" e "Não". "Não" só registrou. "Sim" abriu a página certa no Chrome, na Epic e na Steam |
| 4 | 3 ofertas confirmadas, 1 futura e 31 não confirmadas. Tipo e prazo das duas da Steam bateram com as páginas da loja |

Decisões tomadas no código:

- **Só oferta confirmada vira janela.** As não confirmadas são muitas e ficam no terminal.
- **Cada resposta é gravada na hora.** Se a página não abrir, a pergunta volta na próxima vez.
- **Uma oferta reaparece** quando passa de "em breve" para "grátis agora", quando é confirmada ou quando o prazo muda.
- **A notícia e a loja são ligadas pelo nome completo**, na mesma loja. Na dúvida, fica como não confirmada.
- **O link só abre se for `https`**, sem espaços nem aspas.

**Um erro encontrado no uso real:** a gravação falhava porque `std.path.parent` do Blood só entende `/`, mesmo no Windows. A solução foi usar `parent_in` com o estilo do sistema.

Pontos em aberto:

- O programa não verifica se você tem o jogo que a DLC exige.
- O contrato da Steam é amplo ao falar de automação. O programa só lê dados públicos, sem conta, em até duas consultas por execução.

## Etapa 5: resultado

Concluída em 30/12/2026. São 52 testes sem acesso às lojas, todos passando.

Os dois caminhos acharam o mesmo jogo, Anna's Quest, com o mesmo tipo e prazo. Cinco leituras de cada:

| | HTTP | Blood Browser 0.1.13 |
|---|---|---|
| Tempo | cerca de 0,5 s | 4,1 a 4,5 s |
| Memória | não medida | 286 a 354 MB |
| Dados | 9 KB, em duas consultas | não medidos. Só o HTML da página tem 1,2 MB |
| Falhas | nenhuma | nenhuma |
| Vê o botão de resgate | não | sim |

O tempo do HTTP foi medido com `curl`, nas mesmas consultas que o programa faz.

**Decisão: o programa usa só HTTP.** O navegador acrescentaria um arquivo de 40 MB e mais 4 segundos para o mesmo resultado. O roteiro da comparação saiu do projeto em 31/12/2026, junto com a consulta à GOG.

**Ressalva:** havia um giveaway no ar, então não deu para ver a página inicial real sem nenhum. Esse caso foi testado com uma resposta alterada, no HTTP, e com outra página da GOG, no navegador. Nos dois, nada foi inventado.

O que descobrimos sobre a GOG:

- **A página do produto cobra o preço normal.** O resgate só existe na página inicial, então o link vai para lá.
- **Resgatar autoriza e-mails de marketing.** O texto está ao lado do botão, e a janela avisa.
- **Uma página inicial sem nenhuma seção conta como falha**, não como falta de giveaway.

## Etapa 6: resultado

> Substituída pelo [aplicativo](#aplicativo-resultado). O `diario.exe` e a tarefa agendada saíram do projeto. O texto fica como registro.

Pronta em 30/12/2026. São 59 testes sem acesso às lojas, todos passando.

| O que foi testado no Windows | Resultado |
|---|---|
| Tarefa temporária marcada para dali a 2 minutos | Rodou no horário e mostrou as quatro janelas |
| Segunda execução do programa diário | Nenhuma janela |
| Falha provocada | Uma janela explicou o problema, e o programa saiu com código 1 |
| Tarefa definitiva | Criada, com a primeira checagem em 31/12/2026 às 14:00 |
| **PC desligado no horário** | **Ainda não testado.** A opção `StartWhenAvailable` está ligada, mas a prova exige desligar o PC |

Decisões:

- **Dois programas, uma lógica.** O Windows abre um terminal para programas de terminal. O `diario.exe` é compilado sem isso, com `/SUBSYSTEM:WINDOWS`. O Blood exige que a parte comum seja uma biblioteca, daí as pastas `radar`, `terminal` e `diario`.
- **Itens não confirmados e futuros vão para `ultima-checagem.txt`**, sem janela. Eles continuam como novidade para quem abrir o `radar.exe`.
- **Falha nunca é silenciosa.** Depois de 3 tentativas, uma janela mostra o que não funcionou.
- **Uma janela sem resposta fecha em 20 horas** e volta na checagem seguinte.
- **A tarefa não acorda o PC** e roda sem privilégios de administrador.

## Etapa 7: resultado

> A regra continua a mesma, mas agora a Luna aparece na lista e na notificação, e não em janelas de pergunta.

Pronta em 30/12/2026. São 72 testes sem acesso às lojas, todos passando.

| O que foi testado | Resultado |
|---|---|
| Listas reais do Adrenaline, de janeiro a dezembro de 2026 | Leu as 12, com nomes, datas e lojas |
| Janela com a maior lista do ano, de 15 jogos | Apareceu inteira e não se repetiu |
| Janela do lembrete semanal | Apareceu e não se repetiu |
| **"Sim" abrindo a Luna** | **Ainda não testado na página real.** O acesso à Luna é bloqueado para mim |

Decisões:

- **O lembrete semanal é a base.** Os jogos saem aos poucos durante o mês, e ele não depende de nenhum site.
- **O Adrenaline é o complemento.** Se o texto da notícia mudar, a janela aparece sem os nomes. Se o título mudar, a lista não é reconhecida.
- **No máximo uma pergunta sobre a Luna por dia.** A lista nova vale pelo lembrete.
- **A primeira checagem só marca o começo**, a menos que caia em uma sexta.
- **O programa não lê nenhum site da Amazon.**

## Aplicativo: resultado

Pronto em 30/12/2026. São 74 testes sem acesso às lojas, todos passando.

| O que foi testado neste PC | Resultado |
|---|---|
| Consulta real ao abrir | 4 ofertas em cerca de 2 segundos, sem travar a janela |
| Notificação | Chegou à central do Windows, mesmo com "Não perturbe" ligado |
| Endereço que a notificação abre | Mostrou a janela |
| Abrir página, fechar no X, ícone, menu, segunda abertura, sair | Passaram |
| Iniciar com o Windows | Liga e desliga a entrada certa. **Falta conferir reiniciando o PC** |
| Instalar, atualizar com o programa aberto e desinstalar | Passaram, no modo silencioso |
| Memória e processador em espera | 13 a 18 MB e 0 ms em 15 segundos |

Decisões:

- **Janela comum do Windows**, escolhida por você. A do kit do Blood usava 83 MB quase vazia.
- **Um programa só, com dois papéis.** Para consultar, ele abre uma cópia de si mesmo, que grava o resultado e termina. A janela não trava, e a memória da consulta é devolvida.
- **Notificação moderna.** O aviso antigo da bandeja não chegava nem à central neste PC, inclusive quando feito por um programa .NET.
- **Uma ponte em C.** O Blood 0.0.28 não deixa a função que responde ao Windows chamar o próprio Windows. O kit oficial de janelas dele também usa C para isso.
- **Ícone e manifesto entram depois da compilação**, porque o Blood não os inclui.
- **O instalador apaga a tarefa agendada antiga**, para não haver dois avisos.

## Nome, ícone e idiomas: resultado

Pronto em 30/12/2026. São 84 testes sem acesso às lojas, todos passando.

| O que foi testado neste PC | Resultado |
|---|---|
| Instalador pelas telas, em inglês e depois em português por cima | Passou. O idioma escolhido aparece no programa |
| Os mesmos dados abertos nos dois idiomas | Lista, histórico e "Aberta" continuaram |
| Sem escolha gravada | Usou o idioma do Windows |
| Consulta real em inglês | 4 ofertas, com links em inglês |
| Consultas às lojas como EUA, Alemanha e Japão | Responderam com as mesmas ofertas do Brasil naquele momento |
| Instalar, atualizar com o programa aberto e desinstalar | Passaram. Não sobrou nada no Registro |

Decisões:

- **Nome DropGoblin**, escolhido por você. Em 30/12/2026, a busca no GitHub e na web não achou outro programa com esse nome. Não foi uma pesquisa de marca registrada.
- **Ícone desenhado ponto a ponto em 16, 20 e 24 pixels**, os tamanhos usados perto do relógio. Reduzir o desenho grande deixava o rosto borrado.
- **O que fica gravado não depende do idioma.** As datas vão em formato neutro, e das falhas fica só o nome da loja. A escolha só acontece na hora de mostrar.
- **O país vem do Windows** e vai nas consultas da Epic, Steam e GOG.
- **A checagem passou de 14:00 locais para 17:00 em UTC.** Em Brasília dá no mesmo, e nos outros países ela também fica depois da troca da Epic.

## Animação do goblin: resultado

Pronta em 30/12/2026, na versão 0.4.0. São 88 testes sem acesso às lojas, todos passando.

![Goblin olhando para os lados e sorrindo](aplicativo/goblin.gif)

| O que foi testado na barra de tarefas deste PC | Resultado |
|---|---|
| Jogo novo na lista | Pisca, sorri, olha para os lados, dá uma piscadela e continua sorrindo |
| Um minuto depois | Olhou para os lados, ainda sorrindo |
| Abrir a janela | Voltou ao rosto normal |
| Memória e processador | 17 MB e 47 ms em 2 minutos com a animação |
| Instalar, atualizar com o programa aberto e desinstalar | Passaram |

Decisões:

- **O sorriso fica até você abrir a janela.** Assim ele também serve de aviso.
- **O lembrete semanal da Luna não faz o goblin sorrir**, porque não é um jogo novo.
- **Ele olha em volta uma vez por minuto**, e fica parado se os efeitos de animação do Windows estiverem desligados.

## Etapa 11, janela temática: resultado

Pronta em 30/12/2026, na versão 0.5.0. São 106 testes sem acesso às lojas, todos passando.

![A toca do goblin, com os jogos grátis de 30/12/2026](aplicativo/janela.png)

O goblin espia por cima de um mapa, e os jogos são os tesouros. O [plano original](experimentos/janela_tematica/plano-da-janela.png) ficou guardado.

| O que foi testado neste PC | Resultado |
|---|---|
| Escalas de 100%, 125% e 150% | Tudo no lugar, com letras nítidas. As duas maiores foram simuladas com `--scale` |
| Só com o teclado | Tab, setas, Page Up, Page Down, Home, End, Enter e espaço funcionaram |
| Lista com 9 linhas e histórico com 12 | Rolam pela roda do mouse, pelas setas e arrastando a moeda |
| Lista vazia, falha em uma loja e primeira checagem | Cada caso tem a sua fala e o seu rosto |
| Consulta real, em português e inglês | 4 ofertas em menos de 2 segundos |
| Memória | 11,6 MB só com o ícone e 28 MB com a janela aberta. Em 150%, 32 MB |
| Processador, só com o ícone | Zero em 15 segundos |
| 200 redesenhos, e abrir e fechar 30 vezes | A memória não cresceu |
| Instalar, atualizar com o programa aberto e desinstalar | Passaram |

**O que não foi testado:** ligar o alto contraste do Windows de verdade, para não mexer na sua tela. A aparência comum que ele aciona foi testada em uma cópia do programa sem as figuras. Também falta ouvir a janela em um leitor de telas.

Decisões:

- **O Blood desenha e a ponte em C só copia** o desenho para a tela. As figuras vão dentro do programa.
- **Os botões continuam sendo do Windows**, só com outra aparência. O texto deles diz a ação, o jogo, a loja e o prazo, para quem usa leitor de telas.
- **O mapa só diz que não há jogo depois de ver todas as lojas.** Antes disso, ou se uma loja falhar, ele diz que ainda está em branco.
- **Quem está para acabar aparece primeiro.** O que acaba hoje ou amanhã fica em vermelho.
- **Se a janela não couber na tela, ela diminui.** Pedi 300% nesta tela, e ela se ajustou.
- **Os rostos sorrindo mudaram**, a seu pedido: saiu o risco no canto da boca, e as sobrancelhas subiram para não entrar nos olhos.

## Etapa 12, mais idiomas: resultado

**Decisão sua em 30/12/2026:** ficar com português, inglês, espanhol, italiano e francês. Japonês, chinês e coreano não serão feitos.

O que conferi antes de começar:

| Parte | Situação |
|---|---|
| Dados gravados | Já não dependem do idioma |
| Desenho das letras | O experimento desenhou francês, japonês, chinês e coreano, com fontes que já vêm neste Windows |
| Consulta à Epic e à Steam | As duas aceitaram os seis idiomas |
| Instalador | O Inno Setup daqui traz cinco dos seis. O chinês está no [repositório oficial](https://github.com/jrsoftware/issrc/tree/main/Files/Languages) |
| Textos do programa | São 112 frases, em uma tabela por idioma |
| Datas e horas | O formato fica na tabela de cada idioma |

Ordem:

1. ~~Trocar os pares por uma tabela, sem mudar nada na tela.~~ Pronto em 30/12/2026, veja abaixo.
2. ~~Espanhol, italiano e francês.~~ Pronto em 30/12/2026, veja abaixo.
3. ~~Japonês, chinês simplificado e coreano.~~ Cancelado em 30/12/2026.
4. ~~Revisar a gramática dos cinco idiomas.~~ Pronto em 30/12/2026, veja abaixo.

### Passo 1, a tabela de textos: resultado

- **Onde ficam os textos.** `radar/textos.blood` lista as 112 frases. `radar/textos_pt.blood` e `radar/textos_en.blood` têm uma linha para cada uma.
- **Não dá para esquecer uma tradução.** Tirei uma linha do inglês de propósito, e o programa não compilou, dizendo qual frase faltava.
- **O arquivo de dados guarda menos.** Antes, cada falha ficava gravada em português e em inglês. Agora fica só o nome da loja. Um arquivo da versão 0.5.0 continua sendo lido, sem perder o histórico.
- **Nada mudou na tela.** Comparei o programa antigo e o novo em 12 situações e nos dois idiomas: 36 imagens ponto a ponto e 24 listas de textos, sem nenhuma diferença. A saída do terminal, com consulta real às lojas, também saiu igual. Duas situações, as de jogo que acaba logo, tinham dados de teste errados e só foram comparadas de verdade no passo 2. Também saíram iguais.
- São 110 testes, todos passando.

### Passo 2, espanhol, italiano e francês: resultado

Pronto em 30/12/2026, na versão 0.6.0. São 119 testes sem acesso às lojas, todos passando.

![A janela em espanhol, italiano e francês, com os jogos grátis de 30/12/2026](aplicativo/idiomas.png)

| O que foi testado neste PC | Resultado |
|---|---|
| Tamanho dos textos, medido com as mesmas letras da janela | Todos cabem nos cinco idiomas |
| 13 situações da janela em cada idioma novo, mais a aparência comum e 150% | Nenhum texto cortado, fora nomes de jogos compridos |
| Consulta real nos três idiomas | As mesmas 4 ofertas nos três, com a notificação na língua certa |
| Links da Epic | A página do jogo abriu em espanhol, em italiano e em francês |
| Instalar em cada idioma, trocar de idioma, atualizar e desinstalar | Passaram |

Decisões:

- **Sem escolha gravada, vale a língua do Windows, em qualquer país.** Espanhol do México e francês do Canadá também contam. Outras línguas caem no inglês.
- **O goblin trata a pessoa por "tu"** nos três idiomas.
- **O espanhol serve para a Espanha e para a América Latina.** Por isso o botão diz "Obtener", e não "Coger". O link da Epic usa o espanhol da Espanha.
- **Cada língua cuida do que é dela.** O espanhol diz "a la 01:30", o italiano diz "all'08/01", e o francês escreve "13h00" e põe espaço antes de "!".

**O que não foi conferido:** nenhum falante nativo leu os textos. Outra IA revisou os três, e corrigi cerca de 30 trechos.

### Revisão da gramática nos cinco idiomas: resultado

Pronta em 30/12/2026, na versão 0.6.1. São 132 testes sem acesso às lojas, todos passando.

Montei 108 frases por idioma, já com número, data e nome no lugar, e li uma por uma. Outras duas leituras, feitas por IA sem ver a minha, conferiram o conjunto. Os erros que apareceram:

| Erro | Antes | Agora |
|---|---|---|
| Número, em português e inglês | "Farejei 3 tesouros! Está marcado no mapa." | "Dê uma olhada no mapa." |
| Número, nos cinco | "1 jogos na Luna", "0 grátis agora" | "1 jogo na Luna", "nenhum jogo grátis agora" |
| Vírgula antes do "e", em todos menos o inglês | "A (Epic), e o lembrete" | "A (Epic) e o lembrete" |
| Nome encaixado depois de "de", em todos menos o francês | "a página de Lista do mês" | "a página: Lista do mês" |
| Dois pontos depois de "com", nos cinco | "Tive problema com: Epic" | "Tive problema aqui: Epic" |
| Inglês | "It is gone tomorrow", "Ends: until", "I will not" | "It vanishes tomorrow", sem o rótulo, "I won't" |
| Italiano e francês, singular embaixo de uma lista | "Lo prendi", "Tu le récupères" | "Li prendi", "Tu les récupères" |
| Francês, espaço antes de ":" e zero na hora | "Epic: ", "01h30" | "Epic : ", "1h30" |
| Data que já passou, nos cinco | "a partir de 29/12", no dia 30 | "já disponível" |

- **Os testes da revisão** ficam em `radar/gramatica_tests.blood`. Todos falharam antes da correção.
- **As janelas foram fotografadas de novo**, em 13 situações nos cinco idiomas, com nenhum texto cortado.
- **O que continua sem conferência:** a leitura de quem fala inglês, espanhol, italiano ou francês desde criança.

Limites:

- **A lista da Luna vem de um site brasileiro.** Nos outros países, o lembrete semanal funciona, mas a lista de jogos pode não valer.
- **Cada texto novo custa cinco versões.** O programa não compila se faltar uma.

## Abertura sozinha, som e moedas: resultado

Pronto em 30/12/2026, na versão 0.7.0. São 135 testes sem acesso às lojas, todos passando.

| Situação | Janela | Som |
|---|---|---|
| O Windows liga | Fica escondida, só com o ícone | Não |
| Apareceu jogo novo | Abre por cima, sem tirar o teclado de quem digita | Baú abrindo |
| Jogo novo com "Não perturbe" ligado | Abre | Não |
| Jogo novo em tela cheia, apresentação ou tela bloqueada | Tenta a cada minuto, até você voltar | Quando a janela abrir |
| Só os jogos de ontem, ou só o lembrete da Luna | Não abre | Não |

- **Conferido no programa de verdade:** início escondido, abertura com jogo novo, lista repetida, tela cheia e volta. A tela bloqueada e a reinicialização do PC não foram testadas.
- **O som foi medido, não ouvido.** Neste PC, o "Não perturbe" está ligado; o teste do som usou uma cópia do programa que ignora esse ajuste.
- **O som é calculado** por `aplicativo/som/bau.py`, sem gravação de ninguém. Pode ir com a licença MIT.
- **A notificação de jogo novo ficou muda,** para não tocar dois sons. A de falha e a do lembrete continuam com o som do Windows.
- **O Windows 10 não informa o "Não perturbe".** Lá, o som toca mesmo com ele ligado.
- **O monte de moedas** foi redesenhado em fileiras, sem buraco, com uma taça de duas alças.

## Testes mais rápidos: resultado

Pronto em 31/12/2026. Os testes automáticos já levavam 3 segundos. A demora estava em abrir o programa de verdade: ele olha o relógio de minuto em minuto, e o teste esperava os minutos passarem.

| | Antes | Agora |
|---|---|---|
| Programa de verdade, três situações | Mais de 5 minutos | Cerca de 10 segundos |
| Cada foto da janela | 1,8 segundo | 0,2 segundo |
| Tudo, com `testar.ps1` | Vários comandos à mão | 18 a 26 segundos, ou 34 com 60 fotos |

- **`--minute 200`** abre o programa com minutos de 0,2 segundo. No uso normal, o minuto continua com 60 segundos.
- **O teste foi testado:** com defeitos colocados de propósito (roubar o teclado, tocar no "Não perturbe", ignorar a tela cheia, nunca abrir), ele acusou todos.
- **O que ainda depende da internet:** o jogo novo vem das lojas de verdade. Sem nenhum jogo grátis no dia, o teste avisa que não conferiu a abertura.
- **Em aberto:** em algumas rodadas vieram 2 jogos em vez de 4. Não se repetiu nas 12 consultas seguintes, e a causa não foi identificada. O teste agora mostra qual fonte não respondeu.

## Escolha de lojas, Ubisoft e itch.io: resultado

Pronto em 31/12/2026, na versão 0.8.0. São 159 testes sem acesso às lojas, todos passando.

- **Escolha de lojas:** o botão **Lojas**, na janela, e o mesmo item no menu do ícone. A escolha fica em `stores.json`. Loja desmarcada não é consultada, e quem não tem Prime pode desligar a Luna.
- **itch.io:** a loja não publica uma lista do que está de graça. O GamerPower conta quais são, e a página de cada jogo confirma o desconto de 100%, o prazo e o link. Em 31/12/2026, 15 dos 16 jogos foram confirmados. O outro só oferecia baixar, sem guardar na conta, e ficou de fora. Começa desmarcada.
- **Ubisoft:** o programa lê a [página de jogos grátis](https://www.ubisoft.com/en-us/games/free). Ela trazia 23 ofertas, todas de teste, demonstração ou jogo sempre grátis, e nenhuma entrou.
- **O que falta provar:** a leitura de um jogo dado de verdade pela Ubisoft. O tipo `Giveaway` foi achado no código da página, mas não havia nenhum no dia. Se a loja usar outro nome, o jogo não aparece na janela. Como apoio, o GamerPower também é consultado para a Ubisoft.
- **O prazo da Ubisoft vem sem fuso.** O programa supõe UTC, o que não foi confirmado. Na itch.io, UTC foi conferido.
- **Humble Bundle ficou de fora:** o site recusa consultas automáticas, e o programa não contorna isso.
- **Muitos jogos de uma vez:** a notificação cita três e diz quantos mais há.
- **Tempo da busca:** cerca de 7 segundos com todas as lojas marcadas.

## Último aviso: resultado

Pronto em 31/12/2026, na versão 0.9.0. São 166 testes sem acesso às lojas, todos passando.

- **Quando avisa:** falta menos de um dia, a página do jogo não foi aberta pelo programa e o jogo não apareceu hoje. Só vale para prazo com hora exata, informado pela loja.
- **Quem olha o prazo é a janela, a cada minuto.** A checagem diária não serve: ela roda às 14:00 de Brasília, e o jogo da Epic acaba às 13:00.
- **O que acontece:** a janela abre por cima, sem tirar o teclado, e sai uma notificação. O baú não toca. Em tela cheia ou com a tela bloqueada, espera. Com "Não perturbe", abre em silêncio.
- **Uma vez só:** o aviso fica anotado em `opened.json`, junto com o prazo. Se o jogo voltar em outra promoção, avisa de novo, a não ser que você já tenha aberto a página dele antes.
- **Vários jogos no mesmo momento** viram um aviso só.
- **Conferido no programa de verdade:** a janela, a notificação e a falta de repetição. O som não foi medido.
- **Limite:** se o PC ficar desligado no último dia inteiro, não há aviso.

## Hora da ronda diária: resultado

Pronto em 31/12/2026, na versão 0.10.0. São 171 testes sem acesso às lojas, todos passando.

- **Onde fica:** o botão "Lojas" virou **Ajustes**. O menu tem as lojas e, embaixo, a ronda diária, que desde a 0.13.0 abre uma plaquinha (veja no fim). A escolha fica em `schedule.json`.
- **Automático é o padrão:** 17:00 em UTC, 14:00 em Brasília, depois da troca de jogos da Epic.
- **A hora escolhida é a do relógio do PC.** Se ela for antes da troca, os jogos novos da Epic só aparecem na ronda do dia seguinte.
- **PC desligado na hora marcada:** a ronda acontece quando ele liga, uma vez só. Já era assim, e vale para qualquer hora.
- **Hora escolhida que já passou:** se a ronda de hoje, contada pela nova hora, ainda não foi feita, ela começa logo.
- **Conferido no programa de verdade:** a escolha pelo menu, a ronda atrasada ao abrir e a espera quando ela já foi feita. Não foi conferido reiniciando o PC.

## Aba Promoções: resultado

Pronta em 31/12/2026, na versão 0.11.0. São 206 testes sem acesso às lojas, todos passando.

- **O que faz:** vigia o desconto de até 50 jogos da Steam, achados pelo nome ou pelo link. Avisa quando o desconto chega ao pedido, que começa em 50%.
- **Preço e fim da promoção:** vêm da consulta `IStoreBrowseService/GetItems` da Steam, com todos os jogos de uma vez, na moeda do país. A busca por nome usa `api/storesearch`. Nenhuma das duas pede chave.
- **Menor preço já visto:** vem do [CheapShark](https://apidocs.cheapshark.com), em dólar. Eles pedem que a oferta seja aberta pelo endereço deles, e o botão **Ver** faz isso quando há desconto. O redirecionamento não foi testado por ferramenta, porque eles recusam acesso automático.
- **Onde fica guardado:** a lista em `watched.json`, gravada pela janela, e os preços em `prices.json`, gravados pela consulta.
- **Quando olha:** junto com a ronda diária, e logo depois de um jogo entrar na lista ou mudar de desconto.
- **Avisa uma vez por promoção.** Avisa de novo se o desconto aumentar, ou em outra promoção.
- **Um jogo grátis tem prioridade:** se os dois aparecem juntos, a janela abre na aba Grátis. O baú só toca para jogo grátis.
- **Conferido no programa de verdade, com a Steam:** busca, escolha no menu, mudança do desconto, parar de vigiar, janela e notificação de um bom negócio e a falta de repetição.
- **Para depois:** GOG e Epic, e o recorde em reais. O [pedido ao Open-SteamDB](https://github.com/LOVAHE/Open-SteamDB/issues/3) foi publicado em 31/12/2026.

## Revisão de design e de segurança: resultado

Pronta em 31/12/2026, na versão 0.12.0. São 216 testes sem acesso às lojas, todos passando.

**Design.** A crítica deu nota 26 de 40 e achou 31 problemas, todos corrigidos. O goblin, o mapa e as cores ficaram.

- **Leitura:** letras maiores e mais nítidas, e frases que cabem no balão nos cinco idiomas.
- **Retorno:** todo clique responde na hora, e as falhas dizem em palavras comuns o que houve.
- **Teclado e leitor de tela:** Ctrl+Tab, F5 e Esc, foco mais visível e balão marcado para ser lido quando muda. Não foi conferido com um leitor de tela de verdade.
- **Segundo monitor:** a janela muda de tamanho ao ir para um monitor com outra escala. Foi conferido com uma mensagem de teste, não com dois monitores.
- **Menor preço já visto:** virou comparação em porcentagem, em vez de um valor em dólar ao lado de um em reais.

**Segurança.** Foi uma revisão dirigida, não uma auditoria completa. Nenhuma falha grave foi achada.

- **Funciona em mais computadores:** o instalador leva a biblioteca do Visual C++, e o programa não exige mais processador com AVX2. Falta provar em outro PC.
- **Dados estranhos das lojas** não derrubam o programa: preços, descontos e números absurdos são recusados ou limitados.
- **Nomes de jogos** perdem letras invisíveis e as que invertem o texto, e são cortados em 120 letras.
- **Para depois:** publicar o código SHA-256 junto de cada instalador.

## Projetos de referência

| | [spin311/epic-free-games-claim](https://github.com/spin311/epic-free-games-claim) | [vogler/free-games-claimer](https://github.com/vogler/free-games-claimer) |
|---|---|---|
| Tipo | Extensão de navegador | Scripts com Playwright e Firefox |
| Lojas | Epic, Steam, GOG, Prime, IndieGala e Fab | Epic, Prime e GOG |
| Manutenção | Muito ativa, com mudanças em 30/12/2026 | Último commit no ramo principal em 15/05/2025. Houve atividade no repositório em 20/12/2026 |
| Licença | GPL-3.0 | AGPL-3.0 |

- **Não podemos copiar código deles**, porque o projeto será MIT. Podemos aprender com o comportamento documentado.
- O spin311 informa que a Epic bloqueia navegadores sem janela. Os dois têm relatos abertos de CAPTCHA.
- Se um dia você quiser apenas o resultado pronto, a extensão do spin311 já faz quase tudo isto.

## Perguntas em aberto

1. **Códigos:** o programa pode copiar um código de *jogo* para outra loja? Senhas e códigos de *verificação* continuam proibidos.
2. **Autor:** respondida em 31/12/2026. A licença MIT leva o nome Bnickbr.

A primeira pode esperar: só importa na etapa 7.

## Plaquinha da hora: resultado

Pronta em 31/12/2026, na versão 0.13.0. São 225 testes sem acesso às lojas, todos passando.

- **O que mudou:** o menu branco com as 24 horas deu lugar a uma plaquinha desenhada em Blood, que o goblin segura. Agora dá para escolher os minutos.
- **Como mexer:** roda do mouse, arrasto, clique no número vizinho, setas ou digitação. Digitar a hora completa passa para os minutos. Enter combina e Esc cancela.
- **Hora que não existe:** o algarismo que não daria uma hora é recusado, e o goblin avisa.
- **Em inglês,** há um botão AM/PM. Digitar 2 mantém a metade do dia que estava escolhida, e digitar 18 vira 6 PM.
- **Quem já tinha escolhido uma hora** continua com ela: `schedule.json` ganhou `minuto`, e sem ele vale zero.
- **Conferido no programa de verdade:** digitar, girar, arrastar, recusar, cancelar e combinar, e as fotos nos cinco idiomas.
- **Não conferido:** a plaquinha no alto contraste do Windows e com um leitor de telas.

## Plaquinhas das lojas e do desconto: resultado

Prontas em 31/12/2026, na versão 0.14.0. São 227 testes sem acesso às lojas, todos passando.

- **Lojas:** o botão **Ajustes** abre uma plaquinha com as lojas para marcar e o botão da ronda diária. Cada marca vale na hora. A busca por uma loja nova começa quando a plaquinha fecha.
- **Desconto:** clicar em um jogo vigiado abre sete etiquetas de preço, e a vermelha é a que vale. Um clique escolhe e fecha. **Parar de vigiar** fica embaixo.
- **Teclado:** Tab e setas andam, espaço ou Enter escolhe, Esc fecha.
- **Busca de jogo que termina com uma plaquinha aberta:** espera ela fechar para mostrar o resultado.
- **Continuava como menu do Windows:** o do ícone perto do relógio e a lista de jogos achados na busca. A lista mudou na 0.15.0.
- **Conferido no programa de verdade:** marcar e desmarcar loja, mudar o desconto e parar de vigiar, com fotos.
- **Não conferido:** as plaquinhas no alto contraste do Windows e com um leitor de telas.

## Plaquinha dos jogos achados: resultado

Pronta em 31/12/2026, na versão 0.15.0. São 227 testes sem acesso às lojas, todos passando.

- **Busca:** quando a Steam acha mais de um jogo, a lista abre em uma plaquinha, com nome, preço, preço cheio riscado e desconto. Um clique escolhe.
- **Lista comprida:** mostra cinco por vez e rola com a roda do mouse, as setas ou o teclado. Esc desiste e deixa o nome no campo.
- **DLC:** o tipo fica antes do preço, porque no fim de um nome comprido seria cortado.
- **Com outra janela em uso:** a plaquinha abre atrás e não toma o teclado. Foi visto em duas buscas à parte. O teste automático disso costuma ser pulado, porque o Windows nem sempre deixa o teste trocar a janela da frente.
- **Continua como menu do Windows:** só o do ícone perto do relógio.

## "Já peguei" e o baú: resultado

Pronto em 31/12/2026, na versão 0.16.0. São 239 testes sem acesso às lojas, todos passando.

- **"Já peguei":** um botão embaixo de "Pegar". O jogo sai do mapa, fica marcado em "Já farejados" e entra no baú. Ele não ganha último aviso, e não vira novidade se voltar de graça. Lembretes e jogos que ainda não começaram não têm o botão.
- **Baú:** aparece ao lado de "Já farejados" depois do primeiro jogo e mostra a soma. Clicar abre a plaquinha com a lista. Desmarcar um jogo devolve ele ao mapa, se a promoção ainda valer.
- **Clique duplo:** o segundo clique é ignorado. Sem isso, ele guardaria o jogo que subiu para o lugar do primeiro.
- **Preço normal:** a GOG manda o preço na resposta. Em 31/12/2026 a Epic mandou zero para o jogo grátis do dia, em três países. Por isso, quando falta o preço, o programa procura na Steam um jogo com o mesmo nome e usa o preço cheio. São no máximo 12 perguntas por ronda, e cada preço achado fica guardado.
- **Limite:** o nome tem de ser o mesmo, fora símbolos e maiúsculas. Uma edição com outro nome fica sem preço, em vez de mostrar um errado.
- **Arquivos:** `claimed.json`, gravado só pela janela. Em `state.json`, cada jogo ganhou `valor`, e os arquivos antigos continuam valendo.
- **Conferido no programa de verdade:** guardar com dois cliques, desfazer pela plaquinha e as fotos nos cinco idiomas.
- **Não conferido:** alto contraste do Windows e leitor de telas.

## Aviso de versão nova: resultado

Pronto em 31/12/2026, na versão 0.17.0. São 244 testes sem acesso às lojas, todos passando.

- **Como funciona:** junto com cada ronda, o programa pergunta à [API do GitHub](https://docs.github.com/en/rest/releases/releases#get-the-latest-release) qual é a última versão publicada. Se for mais nova, manda uma notificação, uma vez por versão, e o botão de baixar toma o lugar da linha "Última ronda".
- **Segurança:** da resposta, só entram os três números da versão. O endereço que se abre é fixo no programa. Nada é baixado nem instalado sozinho.
- **Com o repositório privado, não funciona:** o GitHub responde que não existe, e o programa fica quieto. Passa a valer quando o repositório for aberto e tiver uma versão publicada.
- **Conferido no programa de verdade:** o botão nos cinco idiomas e um clique, que abriu a página.
- **Não conferido:** a volta completa, com uma versão publicada de verdade.

### Para publicar uma versão

1. Mude o número em `radar/versao.blood`, `aplicativo/package.blood` e `instalador/instalador.iss`. O `empacotar.ps1` para se eles forem diferentes.
2. Rode `testar.ps1 -Completo` e depois `empacotar.ps1`.
3. No GitHub, crie uma versão (Release) com a etiqueta `v` e o número, como `v0.17.0`, e anexe o `DropGoblin-Setup.exe`. Sem a etiqueta nesse formato, ninguém é avisado. Rascunhos e versões de teste também não contam.
4. No `README.md` e no `README.pt-BR.md`, mude o número do selo da versão. Na primeira publicação, tire esse selo e ligue os de estrelas, downloads e última versão, que estão prontos em um comentário: eles só funcionam com o repositório aberto.

## Preço na Nuuvem: estudo

Pedido em 31/12/2026. **Não foi construído: falta a autorização da Nuuvem.**

- **As regras não deixam.** Os [termos de uso](https://www.nuuvem.com/br-pt/terms-of-use), na versão de 28/10/2025 para o Brasil, proíbem na cláusula 14.2 programas que atuem de modo automatizado, para qualquer finalidade. A 14.3 diz que o site é para ser usado por pessoas e que outro uso precisa de autorização prévia.
- **Não encontrei uma API pública.** O que existe é o [Nuuvem Co-Op](https://www.nuuvem.com/lp/pt/nuuvem-coop), um programa de afiliados. Não confirmei se ele fornece preços.
- **O CheapShark não tem a Nuuvem** na [lista de lojas](https://www.cheapshark.com/api/1.0/stores).
- **O IsThereAnyDeal** pede chave, e o cadastro de programas novos estava pausado, com volta prevista para o começo de 2027. Não confirmei se ele tem os preços da Nuuvem em reais.
- **Caminhos possíveis:** pedir autorização a support@nuuvem.com, ou pôr um botão que abra a loja no navegador, sem o programa ler nada.

## Melhor preço em três lojas: plano

Pedido em 31/12/2026. **É só o plano: nada foi construído.** A ideia é mostrar, para cada jogo vigiado, o preço na Steam, na Epic e na GOG, indicar o melhor e deixar a pessoa ir a qualquer uma.

![Desenho da aba Promoções com o preço de cada jogo nas três lojas e o melhor em verde](site/plano-tres-lojas.png)

O desenho é uma montagem com preços reais de 31/12/2026.

### Como vai funcionar

- **Três botões por jogo,** um por loja, com o preço. O melhor fica em verde. Clicar em qualquer um abre a página do jogo naquela loja.
- **O botão grande** vai para a loja mais barata e diz o nome dela.
- **Vence o menor preço final,** e não o maior desconto. As lojas têm preços cheios diferentes: Celeste custava R$ 59,99 na Steam e R$ 36,99 na Epic antes do desconto.
- **Empate:** todas as lojas empatadas ficam em verde, e o botão grande vai para a Steam, se ela estiver entre elas.
- **O aviso** passa a valer para as três: vem quando a loja mais barata chega ao desconto pedido, uma vez por promoção, e diz o nome da loja.
- **Só compara a mesma moeda.** Se uma loja responder em outra, o preço dela não entra.
- **Se uma loja não responder,** as outras continuam, e o botão dela mostra que o preço não veio.
- **O menor preço já visto,** do CheapShark, sai da lista e vai para a plaquinha que se abre ao clicar no jogo. O link da Steam continua passando por eles quando há desconto.

### Achar o mesmo jogo nas três lojas

É a parte mais arriscada: um preço de outra edição enganaria a pessoa.

- O nome precisa ser igual, sem contar maiúsculas, acentos, pontuação e símbolos como ®. DLC e trilhas sonoras ficam de fora.
- Na dúvida, o programa mostra "não achei". Ele não diz "não tem", porque não pode ter certeza.
- A loja e o endereço achados ficam guardados, para não procurar de novo todo dia.
- Na plaquinha do jogo, dá para colar o link certo de uma loja.

Testei 16 jogos conhecidos em 31/12/2026. O nome igual apareceu em 12 na Epic e em 8 na GOG. Não vi troca de jogo, mas não abri as páginas para conferir. "The Witcher 3: Wild Hunt" não foi achado em nenhuma, porque agora se chama "Remastered".

| Jogo | Steam | Epic | GOG |
|---|---|---|---|
| Control Ultimate Edition | **R$ 9,99** | R$ 13,39 | R$ 19,35 |
| Celeste | R$ 14,99 | **R$ 9,24** | não achei |
| Cyberpunk 2077 | R$ 59,97 | R$ 59,97 | **R$ 59,95** |
| Dead Cells | **R$ 23,74** | R$ 23,99 | R$ 47,49 |

### O que dizem as regras

- **GOG: proíbe.** O [contrato](https://support.gog.com/hc/en-us/articles/212632089-GOG-User-Agreement) (09/03/2026, regra 11.1, letra e) não permite criar nem distribuir robôs, scripts e programas de automação que interajam com os serviços dela "in any way". O [robots.txt](https://api.gog.com/robots.txt) do endereço de preços também recusa robôs. É o mesmo caso da Nuuvem: precisa de autorização.
- **Epic: não está claro.** O [contrato da loja](https://legal.epicgames.com/store/eula?lang=en-US) (15/01/2025) não fala em robôs nem em coleta de dados, mas inclui os [Termos de Serviço](https://legal.epicgames.com/epicgames/tos?lang=en-US) (10/09/2026). Estes proíbem robôs que automatizem o uso dos produtos e, ao mesmo tempo, dizem que não valem para a loja. O [robots.txt](https://store.epicgames.com/robots.txt) não bloqueia o endereço usado. Ele não é documentado e pode mudar.
- **Se a Epic pedir CAPTCHA,** o programa para de perguntar e avisa. Nunca tenta contornar.

**Resolvido na 0.20.0: a consulta saiu.** O texto a seguir é de antes. **O programa já consulta a GOG hoje,** na página inicial, para achar jogos grátis. Isso foi feito antes de eu conseguir ler o contrato e tem o mesmo problema. Sem autorização, o certo é tirar essa consulta antes de abrir o repositório. Os jogos grátis da GOG continuariam vindo do GamerPower, só que sem confirmação na loja.

### Etapas

1. **Comparação:** achar o mesmo jogo, comparar os preços e escolher o melhor, só com testes. Nada muda na tela.
2. **Epic:** a consulta de verdade, uma vez por dia e ao vigiar um jogo novo.
3. **Janela:** os botões das lojas, o aviso com o nome da loja e a plaquinha, nos cinco idiomas. O botão da GOG abre a loja no navegador, sem preço.
4. **GOG com preço:** só depois da autorização. O lugar dela já estará pronto.
5. **Versão final:** testes completos, documentação e instalador, na versão 0.18.0.

A Nuuvem pode entrar depois do mesmo jeito: um botão sem preço agora e com preço se ela autorizar.

### O que pode dar errado

| Risco | O que fazer |
|---|---|
| Comparar edições diferentes | Só nome igual e, na dúvida, "não achei" |
| A Epic mudar o endereço ou bloquear | Seguir com as outras lojas e avisar |
| A GOG não responder ao pedido | Ficar com o botão sem preço |
| Muita informação em cada linha | Conferir por foto nos cinco idiomas, com letras grandes e com leitor de telas |

### Texto para pedir autorização à GOG

Para support@gog.com:

> Hi! I'm the maker of DropGoblin, a free, open-source Windows app (MIT) that tells people about free games and deals. I'd like to show GOG prices next to Steam and Epic ones, with a link to each game's page on GOG, and to check your current giveaway. Each user's app would ask about once a day, only for the games that person chose. Rule 11.1(e) of your User Agreement restricts automated software, so I'd like to ask first: would you allow this, or is there an API or price feed I should use?

## Melhor preço em três lojas: resultado

Feito em 31/12/2026, na versão 0.18.0: as etapas 1 a 3 e a 5. A etapa 4, o preço da GOG, espera a autorização dela.

- **O que funciona:** o preço da Steam e o da Epic lado a lado, o verde no melhor, o botão grande e o aviso com o nome da loja, e o botão da GOG sem preço.
- **Nome em inglês:** pedido do dono do projeto. A Steam e a Epic são consultadas sempre em inglês, também para os jogos grátis. A janela continua nos cinco idiomas.
- **Consulta da Epic:** até 5 jogos por pergunta, que é o limite dela. O mesmo jogo não é perguntado de novo em menos de 4 horas, a não ser que a promoção acabe ou o link mude. Se ela não responder ou bloquear, o programa para e mostra "falhou" no botão.
- **Mudou em relação ao plano:** o link certo da loja não é digitado na plaquinha. Um botão lê o link que a pessoa copiou, e só na Epic, porque a Steam já vem da lista e a GOG não tem preço.
- **Moeda:** a Steam não diz o código da moeda, só o preço escrito. O programa reconhece 18 moedas pelo sinal. Nas outras, mostra os dois preços sem dizer qual é melhor.
- **Jogo sem preço cheio na Epic** conta como não achado: ela mostra zero tanto para o que ainda não saiu quanto para o que sempre foi de graça.
- **Busca da GOG:** o endereço em espanhol e em italiano perde o nome procurado. Fora do português, o botão abre a página em inglês.
- **Não testado:** alto contraste, leitor de telas, outro PC, e preços fora do Brasil dentro do programa.

## Aviso por preço: resultado

Feito em 31/12/2026, na versão 0.19.0.

- **O que funciona:** na plaquinha do desconto, um campo recebe o preço máximo. O jogo espera um desconto ou um preço, nunca os dois.
- **Por que:** com duas lojas, a porcentagem engana. Um jogo a R$ 20 com 75% de desconto na Steam pode estar a R$ 18 com 40% na Epic. O melhor preço é o da Epic, e quem pediu 50% ficava sem aviso.
- **Quando avisa:** uma vez, quando a loja mais barata cobra o valor pedido ou menos, mesmo sem desconto. Avisa de novo se ficar ainda mais barato, ou se subir e voltar a cair.
- **Como o preço é lido:** aceita 30, 29,90, 29.90, R$ 30 e 1.088,99. O que não entende, recusa e explica.
- **Moeda:** o pedido guarda a moeda das lojas. Quem muda de país precisa pedir de novo.
- **Corrigido junto:** ao escolher um desconto que o jogo já tinha, o goblin podia prometer um aviso em vez de dizer que o negócio já estava bom.
- **Não testado:** um jogo de verdade cruzando o preço pedido de um dia para o outro, alto contraste, leitor de telas, outro PC e outras moedas dentro do programa.

## GOG sem consulta e histórico em reais: resultado

Feito em 31/12/2026, na versão 0.20.0.

- **GOG:** o programa não consulta mais nenhum endereço dela. Os jogos grátis vêm do GamerPower e aparecem como "GOG, pelo GamerPower". O botão abre a página do GamerPower. Antes, a janela só mostrava o que a loja confirmava, então essa é a única exceção.
- **O que se perde:** a hora em que o jogo some, porque o GamerPower só diz o dia, e a certeza de que a oferta ainda está no ar. O preço normal passa a vir da Steam, quando ela vende o jogo.
- **Prazo corrigido pelo GamerPower** não conta como jogo novo, e o site fora do ar não apaga o que já estava na lista.
- **Histórico:** a cada rodada, o menor preço entre a Steam e a Epic é anotado em `prices.json`, só quando muda, até 400 mudanças por jogo.
- **Quando ele fala:** "É o menor preço em 3 meses" precisa de 7 dias e de um preço mais alto antes. Mais de 14 dias sem olhar reiniciam a contagem.
- **Junto com o recorde dos Estados Unidos:** se o preço é o menor daqui, mas já foi menor lá, a plaquinha diz os dois.
- **Parar de vigiar** não apaga o histórico. Quem volta a vigiar o jogo continua de onde parou.
- **A Epic sem resposta** não vira um aumento falso.
- **Não testado:** semanas de uso de verdade. Os testes e as fotos usam datas inventadas.

## Menu do ícone no estilo do goblin: resultado

Feito em 31/12/2026, na versão 0.21.0.

- **O que mudou:** o menu do botão direito deixou de ser branco. É uma tabuleta de madeira com um pergaminho, o goblin espiando por cima e a hora da última ronda.
- **Como funciona:** o menu continua sendo do Windows, que cuida das setas, do Enter, do Esc, de fechar ao clicar fora e de não sair da tela. Só o desenho é nosso, feito em Blood (`aplicativo/menu.blood`). O que há nele e as medidas estão em `radar/menu.blood`.
- **Enquanto o goblin fareja,** "Farejar agora" vira "Farejando..." e fica apagado.
- **Alto contraste:** volta o menu comum do Windows. O caminho existe, mas não foi testado.
- **Testado:** os cinco idiomas, 100% e 150% de escala, setas, Enter, Esc, primeira letra e os nomes que o leitor de telas recebe.
- **Não testado:** dois monitores com escalas diferentes, Windows 10 e um leitor de telas de verdade.

## Sobre e gestos do goblin: resultado

Feito em 31/12/2026, na versão 0.22.0.

- **Sobre:** uma plaquinha com a versão, quem fez, a linguagem, a licença e o endereço, e o botão "Ver no GitHub". Abre pelo menu do ícone e pelos Ajustes.
- **Gestos:** antes, o goblin perto do relógio olhava para os dois lados a cada minuto, sempre do mesmo jeito. Agora sorteia um de sete gestos, sem repetir o último, e descansa de 30 a 90 segundos entre eles. Quem desliga as animações no Windows não vê nenhum.
- **Menu:** quando dois itens começam com a mesma letra, como Sobre e Sair, a letra passa de um para o outro, e o Enter escolhe.
- **Não testado:** o clique em "Ver no GitHub", para não abrir o navegador durante os testes. Enquanto o repositório for privado, só o dono vê a página.
- **Ideia em aberto:** um balão do goblin perto do relógio, com piadas e perguntas sobre os jogos do baú. Perguntada em 31/12/2026, sem pedido para construir.

## Desligar sons e gestos: resultado

Feito em 31/12/2026, na versão 0.23.0.

- **Onde:** Ajustes, botão "Sons e gestos…". A escolha fica em `effects.json`.
- **Sons:** desligados, o baú não toca e as notificações chegam mudas.
- **O goblin se mexe:** desligado, ele fica parado na janela e perto do relógio. O sorriso de jogo novo continua, parado, porque é um aviso.
- **Teste corrigido:** o de "o goblin se mexe sozinho" passava sem provar nada, porque sem jogos ele dorme e a janela mudava por outro motivo. Agora há um jogo na lista e só o rosto é comparado.

## Balão perto do relógio: resultado

Feito em 31/12/2026, na versão 0.24.0.

- **Uma frase por dia, no total,** de assunto sorteado: cerca de 70% piada, 20% pergunta sobre um jogo do baú e 10% quanto já foi juntado. Se o assunto sorteado não existe, como com o baú vazio, sai uma piada.
- **503 piadas,** em `radar/piadas_pt.blood` e nos outros quatro idiomas. Foram escritas para o programa, a partir de temas pesquisados em 31/12/2026, sem copiar textos de sites. São leves: nada sexual, religioso ou pesado.
- **Revisão (0.24.1):** outro modelo, o Sonnet, leu as 503 em português e inglês, em busca de ofensa, erro de fato e digitação. Cada apontamento foi conferido, e os corrigidos valem para os outros idiomas quando o problema também estava lá. Espanhol, italiano e francês não passaram por essa leitura.
- **Para tirar ou somar uma piada:** mexa na mesma linha dos cinco arquivos. A última do português, a da SEGA, é um trocadilho que só existe nele (0.24.2). O total sai da própria lista, e não pode ser múltiplo de 191, o `SALTO` de `radar/conversa.blood`. Os testes acusam se os idiomas ficarem diferentes ou se alguma piada nunca aparecer.
- **Pergunta do baú:** só para jogos inteiros marcados há 14 dias ou mais.
- **Quando:** de 5 a 90 minutos depois de abrir o programa ou de o dia virar. Espera se a janela está aberta, há busca em curso, novidade, tela cheia ou "Não perturbe", ou se ninguém mexe no PC há 5 minutos.
- **O balão** não tira o teclado de ninguém, some em 8 segundos ou com um clique, e fica enquanto o mouse estiver em cima. O desenho é feito em Blood (`aplicativo/balao.blood`).
- **O que já foi dito** fica em `chat.json`. A caixa para desligar fica em Ajustes, "Sons, gestos e frases…".
- **Não testado:** barra do Windows em cima ou dos lados, ícone escondido na setinha `^`, alto contraste, dois monitores com escalas diferentes e um leitor de telas de verdade.

## Esconder as DLCs: resultado

Feito em 31/12/2026, na versão 0.25.0. A caixa "Mostrar DLCs" fica nos Ajustes, abaixo das lojas, e começa marcada. Desmarcada, as DLCs não aparecem, não geram aviso e não entram no histórico. Marcada de novo, elas voltam na hora, sem aviso atrasado. Um item de tipo desconhecido aparece sempre. A aba Promoções não muda.

## Mais lojas: estudo de 31/12/2026

**A IndieGala entrou na versão 0.26.0,** no mesmo dia, como descrito abaixo. As outras ficaram só no estudo. A regra é a de sempre: nenhuma consulta a um site que a proíba.

| Loja | Dá jogos para ficar? | Dá para incluir? |
| --- | --- | --- |
| IndieGala | Sim, cerca de dois por mês, quase todos pequenos | **Sim, pelo GamerPower,** sem tocar no site dela |
| STOVE | Às vezes. Havia um no GamerPower, o GigaBash | Dá, pelo GamerPower, mas é um jogo só |
| EA | O programa "On the House" acabou em julho de 2018, e não achei outro | Não vale a pena |
| Microsoft / Xbox | Não achei nenhum para ficar. O que aparece são extras e assinatura | Não. O contrato cita coleta não permitida |
| Battle.net | Não achei nenhum | Não. A licença proíbe coletar dados com programa não autorizado |
| Humble Bundle | Não achei nenhum em 2026 | Sem resposta: não consegui ler as regras |
| Fanatical | Não pesquisei a fundo | Sem resposta: não consegui ler as regras |

- **IndieGala:** as regras dela (atualizadas em 25/05/2020) proíbem coleta por programa. Mas o [GamerPower](https://www.gamerpower.com/api-read) permite o uso por programas, com crédito e link. Em 31/12/2026, ele listava sete jogos dela, com o filtro `drm-free` e "(IndieGala)" no título. Nenhum tinha prazo, então o último aviso não funcionaria. Pelas instruções dele, o jogo entra na biblioteca da conta.
- **Como ficou:** igual à GOG. O item vem do GamerPower, a lista diz isso, e o botão abre a página dele. A caixa começa desmarcada, como a da itch.io. Só entram os itens sem trava com "(IndieGala)" no título, não chaves da Steam. Conferido com a resposta real: vieram os sete jogos. O preço cheio é o do jogo de mesmo nome na Steam. Não testado: resgatar um deles.
- **Fontes, lidas em 31/12/2026:** [IndieGala](https://www.indiegala.com/terms-of-service), [EA](https://tos.ea.com/legalapp/WEBTERMS/US/en/PC/), [Microsoft](https://www.microsoft.com/en-us/servicesagreement/), [Blizzard](https://www.blizzard.com/en-us/legal/fba4d00f-c7e4-4883-b8b9-1b4500a402ea/blizzard-end-user-license-agreement) e [PC Gamer](https://www.pcgamer.com/origins-free-game-program-on-the-house-has-been-retired), sobre o fim do "On the House". As da EA, da Microsoft e da Blizzard foram lidas só em parte.

## Janela mais alta: resultado

Feito em 31/12/2026, na versão 0.27.0. A janela passou de 620 para 692 pontos de altura, e "Já farejados" mostra seis jogos por vez, não três. A largura não mudou. Em tela onde ela não cabe, a janela inteira diminui, como antes. Ela continua sem poder ser redimensionada: o fundo é um desenho só, e cada tamanho pediria outro.

## Aba Assinaturas: resultado

Feita em 31/12/2026, na versão 0.28.0. Mostra o que chegou ao Game Pass e à PS Plus e lembra do Humble Choice.

- **Tudo começa desmarcado,** e sem marcar nada o programa não faz nenhuma consulta. A escolha fica em `subscriptions.json`, a lista em `library.json` e as capas na pasta `covers`.
- **Game Pass:** vem do [feed oficial do Xbox](https://news.xbox.com/en-us/tag/xbox-game-pass/feed/). Se ele falhar ou mudar de formato, vale o [feed do Adrenaline](https://www.adrenaline.com.br/feed/). Se nenhum dos dois for entendido, aparece só o título da notícia, com um botão. O programa nunca inventa um jogo.
- **PS Plus:** só pelo Adrenaline. Os [termos do site da PlayStation](https://www.playstation.com/en-us/legal/website-terms-of-use/), seção 10, proíbem robôs, então o programa não lê nenhuma página dela. O feed guarda cerca de dois dias, por isso a lista se acumula no PC.
- **Humble Choice:** só um lembrete na primeira terça do mês, quando a lista costuma sair. O site recusou a leitura por programa, e o endereço do botão não pôde ser conferido.
- **Botões:** Steam e Epic só com o nome exato. Xbox e PS Store abrem a busca da loja no navegador; o programa não lê essas páginas. Conferidos no Chrome só em português do Brasil. Os outros quatro idiomas seguem o mesmo endereço, sem conferência.
- **Só texto nos botões.** A [Microsoft](https://www.microsoft.com/en-us/legal/intellectualproperty/trademarks) não permite usar nem redesenhar o logotipo sem licença. O nome escrito pode.
- **Capas:** baixadas da Steam e da Epic, só de endereços delas, só JPEG e até 400 KB. Não vão para o repositório nem para as fotos do README.
- **Conferido com os anúncios reais em 31/12/2026:** 23 jogos do Game Pass, todos com capa, e 4 da PS Plus, 3 com capa.
- **Não testado:** a notificação de um anúncio novo de verdade e a virada do mês do Humble Choice. Esses casos passam nos testes com textos guardados.
- **Fontes lidas em 31/12/2026.**

## Em breve: resultado

Feito em 31/12/2026, na versão 0.29.0. Foi a última função antes do polimento final.

- **De onde vem:** da mesma resposta da Epic que o programa já lia. Não há consulta nova. Fica em `state.json`, no campo `em_breve`.
- **Onde aparece:** no fim do mapa da aba Grátis, com um baú fechado e um relógio. Sem jogo grátis agora, o goblin conta a data do próximo.
- **O que não faz:** não notifica, não abre a janela, não conta como tesouro e não entra no histórico. O aviso vem quando a loja confirma que o jogo está grátis.
- **Depois da hora marcada,** a linha diz "já deve estar grátis" até a próxima ronda. A ronda continua na hora escolhida pela pessoa.
- **Some da lista** o que já está no baú, o que venceu e o que é de loja ou tipo desmarcado.
- **Testado com** uma resposta real guardada da Epic, de quando ela anunciava um "Mystery Game". Em 31/12/2026, depois da troca, a Epic não anunciava nenhum próximo, então a linha ainda não foi vista com dados ao vivo.

## Polimento final: visual

Feito em 31/12/2026, na versão 0.29.1, com o roteiro de polimento do Impeccable. As telas foram olhadas em fotos, com atenção maior ao português. O estilo não mudou.

- **Prazo nunca cortado:** em inglês e espanhol, a hora final dos jogos da GOG sumia no fim da linha. Agora a letra diminui e, se preciso, a linha vira duas. Nos itens que vêm do GamerPower, a palavra "jogo" saiu para dar espaço.
- **Abas:** "Grátis" não encosta mais na garra do goblin.
- **Promoções:** nome, preço e botões das lojas ganharam respiro.
- **Já farejados:** "no baú" fica alinhado à direita, longe da data.
- **Ajustes e hora:** botões e caixa alinhados com o resto da plaquinha.
- **Assinaturas:** "Só jogos de PC" fica apagado enquanto o Game Pass está desmarcado.
- **Contraste:** o marrom dos textos pequenos ficou mais escuro.
- **Não coberto:** leitor de telas de verdade, alto contraste e outro PC.

## Polimento final: segurança

Feito em 31/12/2026, na versão 0.29.2. Foi uma revisão do que entrou depois da 0.12.0, lendo o código e usando respostas falsas nos testes. Nenhum caso exigia só um clique seu: todos dependiam de um site consultado mandar algo malicioso ou estragado.

Corrigido, com teste que falhava antes:

- **Capas:** um endereço disfarçado, como `https://outro.site#.steamstatic.com/`, passava como se fosse da Steam.
- **Data absurda na notícia:** um ano gigante derrubava a leitura das assinaturas.
- **Textos da PS Plus:** nome e aparelhos chegavam sem limite de tamanho.
- **Notícia sem lista de jogos:** o botão "Xbox" abria qualquer endereço que viesse nela. Agora só abre news.xbox.com.
- **Lista de assinaturas:** agora para em 200 jogos.

Conferido e sem defeito achado: aviso de versão nova, link colado da Epic, botões das lojas, "Em breve", notificações, ponte em C, instalador e script de empacotar. O Blood limita cada resposta a 8 MB, só aceita https e o programa não segue desvios.

**Não coberto:** as partes antigas foram olhadas só onde repetiam estes erros. O instalador foi lido, não executado, e não tem assinatura digital.

### Segunda passada, com o roteiro da Cloudflare

Feita em 31/12/2026, na versão 0.29.3, com a skill `security-audit` no modo de revisão de mudanças: tudo o que mudou da 0.12.0 até a 0.29.2, em uma leitura só, sem executar o programa. O conferidor da skill não apontou nada que impedisse a publicação. Houve dois achados, os dois corrigidos, com teste que falhava antes:

- **Médio, prazo absurdo no GamerPower:** um jogo da GOG ou da IndieGala com prazo no ano 9999 fazia a ronda parar no meio, e nenhum aviso saía, de loja nenhuma. Veio com a 0.20.0, quando a GOG passou a depender só do GamerPower. Agora um prazo depois de 2200 vale como "não informado".
- **Baixo, lista sem fim:** os jogos anunciados não tinham limite. Agora a Epic e o GamerPower param em 200.

**Não coberto:** a auditoria completa da skill não reconhece arquivos `.blood`, por isso não foi usada. As imagens não foram abertas, e o que já existia antes da 0.12.0 não era o alvo.

## Polimento final: textos e página

Feito em 31/12/2026, na versão 0.29.4.

**Gramática.** Foram relidos todos os textos da janela e dos avisos nos cinco idiomas, os do instalador e as piadas em espanhol, italiano e francês. As piadas em português e inglês já tinham passado por revisão. Mudaram 21 textos da janela e 15 piadas:

- **Inglês:** misturava o britânico ("tick") com o americano ("License"). Ficou o americano, com teste.
- **Espanhol e italiano:** a pergunta das assinaturas supunha que a pessoa fosse homem. Agora é "¿Qué suscripciones tienes?" e "Quali abbonamenti hai?".
- **Francês:** "Quand je te préviens ?" não é pergunta. Ficou "Je te préviens quand ?". E "gobelin" virou "goblin", como no resto.
- **Piadas:** em italiano e francês, o fazendeiro tinha um milhão de tratores, e não um milhão em tratores.

**Página.** A imagem do topo mostra as três abas, e a aba Assinaturas ganhou foto. As fotos são do programa a 150%, para ficarem nítidas. Na foto das assinaturas, baús desenhados ocupam o lugar das capas, que são das empresas dos jogos.

**Teste dos gestos.** `testar.ps1` esperava 8 segundos por quatro caras do goblin, mas os gestos são sorteados, e em uma simulação isso falhava à toa em até 15% das vezes. Agora espera até 25.

**Não coberto:** nenhum falante nativo leu o espanhol, o italiano e o francês.

## Versão para Linux: resultado (0.30.0, 31/12/2026)

- **O que é igual:** a lógica, os textos e os desenhos em Blood são os mesmos do Windows. Só mudou a ponte em C: `aplicativo/linux/ponte.c` (GTK 3 e D-Bus) e `aplicativo/linux/desenho.c` (Cairo e Pango no lugar da GDI+).
- **Instalação por dois cliques:** `.deb` e `.rpm`. O sistema instala sozinho o que faltar. Fontes, vistas em 31/12/2026: [Ubuntu](https://ubuntuhandbook.org/index.php/tag/deb), [Ubuntu e Mint](https://itsfoss.com/install-deb-files-ubuntu/), [Fedora](https://docs.bleachbit.org/doc/install-on-linux.html). O clique duplo em si não foi testado.
- **Letras:** Selawik no lugar da Segoe UI e TeX Gyre Pagella no da Palatino, com as mesmas larguras. Entram no pacote na hora de gerar.
- **Início automático:** vem ligado, em `/etc/xdg/autostart`. Desmarcar na janela grava a escolha só para aquela pessoa.
- **Menu do ícone:** no KDE, o do goblin. Nos outros, os mesmos itens com a aparência do sistema, porque eles não deixam o programa desenhar.
- **Como foi testado:** no GitHub, com Ubuntu 22.04 e a área de trabalho Xfce, por painel, teclado, mouse e leitor de telas. Em Fedora, Ubuntu 24.04 e 26.04 e Debian 12: instalar, abrir, fazer uma ronda e desinstalar.
- **Não provado:** uso por uma pessoa, clique duplo no instalador, GNOME e KDE de verdade, Wayland, sons.

## Publicação (31/12/2026)

- O repositório ficou público, com a versão 0.30.0 para baixar: Windows, `.deb` e `.rpm`. O aviso de versão nova passa a valer a partir daqui.
- Antes de abrir, os 62 commits, as imagens e os instaladores foram conferidos: nenhum e-mail, nome real, senha ou pasta pessoal.
- Os instaladores levam as licenças do Blood, dos dados do Unicode e do AWS-LC, que vão dentro do programa (`THIRD-PARTY-LICENSES.txt`).
- **Para publicar a próxima:** mudar o número nos três arquivos (o da página se atualiza sozinho), rodar `empacotar.ps1`, enviar ao ramo `linux`, baixar de lá o `.deb` e o `.rpm` e criar a versão com os três arquivos e a etiqueta `v` mais o número.

## Versão 0.30.1 (01/01/2027)

- **Hora escolhida logo depois de uma ronda (01/01/2027):** a pausa de 15 minutos entre rondas segurava a hora nova. Quem mudava para 14:03 às 14:02, com uma ronda às 14:00, só tinha a próxima por volta das 14:15. Agora escolher a hora cancela a pausa. Conferido: compila e passa no estilo. Não foi testado com o programa aberto.

## Versão 0.30.2 (01/01/2027)

Feito em 01/01/2027, depois de comparar o programa com a lista ["60+ Signs of AI Slop in UI Design"](https://supercharge.design/blog/60-signs-of-ai-slop-in-ui-design), de 18/12/2026:

- **Aba Promoções:** mais espaço entre um jogo e outro. A dica de clicar no jogo saiu do mapa e foi para a tábua, que tinha lugar sobrando. A frase "Verde é o melhor preço" saiu, a pedido.
- **Sem o botão "Ver na Steam":** ele repetia o da loja mais barata. Os das lojas ficaram mais largos e ocupam a linha toda. No alto contraste, a linha do jogo continua abrindo a loja mais barata.
- **Página:** quatro plaquinhas no topo, e não oito. Na imagem, o que é só informação perdeu a moldura de botão. A versão do Blood no aviso final foi corrigida.
- **Conferido:** testes automáticos, e fotos da aba no Windows: o espaço novo nos cinco idiomas, e a aba sem o botão em português e inglês. A montagem e os testes no Linux rodam no GitHub antes de publicar. Não foi testado com cliques na janela.

## Versão 0.30.3 (02/01/2027)

- **Goblin do menu do ícone:** ele parecia flutuar, com as mãos acima da beirada do pergaminho. Agora o corpo encosta nela e as garras passam por cima, como na janela principal.
- **Conferido:** testes automáticos e foto ampliada do menu no Windows. O KDE usa o mesmo desenho, mas o menu não foi aberto no Linux.

## Depois da 0.30.3, ainda sem versão nova

- **Dica do ícone (02/01/2027):** o Windows 11 esconde os ícones novos atrás da setinha, e [só quem usa pode tirá-los de lá](https://learn.microsoft.com/en-us/windows/win32/shell/notification-area). Agora o goblin pede, uma única vez, em um balão que aponta para a setinha: "Ei, você está me vendo? Ou estou escondido? Clique na setinha e me arraste para perto do relógio." A última tela do instalador explica o mesmo.
- **Como ele sabe:** lê no Registro (`NotifyIconSettings`) se o ícone está à vista, sem mudar nada. A Microsoft não documenta esse lugar. Sem achá-lo, como no Windows 10, ele não diz nada, e fica a dica do instalador.
- **Conferido:** testes automáticos, e fotos do balão e da última tela do instalador nos cinco idiomas, no Windows 11. A tela foi vista em um instalador de mentira, com os mesmos textos.
