# Blood: o que é, para que serve e onde ainda falha

Pesquisa feita em 30/12/2026, com base na documentação da versão **v0.0.28**, publicada no mesmo dia. Em 31/12/2026 o projeto passou para a [v0.0.29](https://github.com/anomalyco/blood/releases/tag/v0.0.29), sem mudar nenhuma linha do código.
O texto resume o que as fontes dizem. O que foi testado neste PC está indicado.

## Em poucas palavras

Blood é uma linguagem de programação de uso geral, criada pela Anomaly (a equipe do OpenCode). Ela gera programas nativos, sem máquina virtual e sem coletor de lixo, e também WebAssembly. O compilador é escrito na própria linguagem.

| Item | Situação em 30/12/2026 |
|---|---|
| Versão | [v0.0.28](https://github.com/anomalyco/blood/releases/tag/v0.0.28) |
| Maturidade | Pré-alfa. Sem compatibilidade garantida entre versões antes da 1.0 |
| Ritmo | 5 versões entre 26 e 30/12 |
| Licença | MIT |
| Repositório | Criado em 12/12/2026, cerca de 28 mil estrelas e 4,2 mil itens abertos (issues e PRs) |
| Contribuições | Aceita relatos de erro, não aceita pull requests de fora |

## Por que dizem que é pensada para IA

- **Verificação rápida.** `blood check` reaproveita resultados. O projeto afirma levar cerca de 0,2 s para verificar uma mudança de uma linha em 3,6 milhões de linhas.
- **Dependências declaradas.** Cada função diz na assinatura o que usa (`needs`) e como pode falhar (`fails`).
- **Testes sem internet.** Rede, disco e relógio podem ser trocados por versões falsas.
- **Permissões por pacote.** O `package.blood` limita o que cada biblioteca acessa: rede, arquivos, processos.
- **Manual para agentes.** O repositório traz uma [skill oficial](https://github.com/anomalyco/blood/blob/v0.0.28/skills/blood/SKILL.md) e guias que funcionam offline (`blood guide`).

## Como é o código

Exemplo da documentação oficial do pacote `http`, resumido:

```blood
@derive(std.Json)
struct Repo { full_name: str, stargazers_count: u64 }

fn fetch_repo(name: str) -> Repo needs { http.Client } fails { http.ClientError } {
    let req = http.ClientRequest.get("https://api.github.com/repos/$name")
    http.Client.execute(req)?.filter_status_ok()?.json<Repo>()?
}
```

| Você vê | Significa |
|---|---|
| `needs { http.Client }` | A função usa a rede, e quem chama precisa fornecê-la |
| `fails { http.ClientError }` | Os erros que ela pode devolver |
| `?` | Se falhar, repassa o erro |
| `??` | Se falhar, usa um valor padrão |
| `provide { ... }` | Entrega o serviço real no programa ou o falso no teste |
| `mut` e `move` | Emprestar para alterar e entregar de vez |

Estranhezas para quem vem de outras linguagens: não há `import` (escreve-se o caminho completo), não há `;`, todo `let` pode ser alterado e só existem comentários com `//`.

## O que ela oferece para o nosso projeto

| Necessidade | Existe? | Observação |
|---|---|---|
| HTTP | Sim, pacote `http` | HTTP/1.1 e HTTP/2, redirecionamento e novas tentativas |
| HTTPS | Sim, só TLS 1.3 | Todas as lojas testadas aceitam TLS 1.3 |
| JSON | Sim, na biblioteca padrão | `@derive(std.Json)` |
| Gravar arquivos | Sim, na biblioteca padrão | Há código próprio para Windows |
| Abrir outros programas | Sim, na biblioteca padrão | Falta uma opção pronta para esconder a janela de console ([issue 3224](https://github.com/anomalyco/blood/issues/3224)) |
| WebSocket | Sim, cliente no pacote `http` | Conexões locais e sem TLS precisam ser liberadas |
| Janelas | Sim, pacote `ui` | No Windows, os testes completos não foram refeitos no compilador atual |
| Notificação do Windows | **Não** | `notify` devolve "não suportado" ([issue 350](https://github.com/anomalyco/blood/issues/350)) |
| Chamar funções do Windows | Sim, por FFI | É a saída para o aviso na tela |

### As duas opções de TLS

- **`tls.awslc`** usa a AWS-LC, biblioteca que o projeto descreve como auditada. A camada que a liga a Blood é nova e não foi auditada. Há arquivo pronto para Windows x64.
- **`tls.Unaudited`** é toda em Blood e não foi auditada. O projeto a recomenda só para testes.

## Windows

O suporte é nativo, mas [oficialmente experimental](https://github.com/anomalyco/blood/blob/v0.0.28/docs/windows-bootstrap.md). O projeto informa que, em 22/12/2026, sua integração contínua construiu o compilador no Windows, instalou o pacote e rodou um programa novo.

**Testado neste PC em 30/12/2026:** a v0.0.28 instalou, compilou e acessou quatro sites por HTTPS.

O que é preciso e o que há neste PC:

| Requisito | Neste PC |
|---|---|
| Windows 10/11 de 64 bits | Windows 11 |
| Processador com AVX2 | i7-11390H, da 11ª geração |
| Visual Studio Build Tools com C++ | Instalado (MSVC 14.44) |
| SDK do Windows | Instalado (10.0.26100) |
| Clang 16+ e `lld-link` | Instalado (LLVM 23.1.7) |
| Blood | Instalado (0.0.29, desde 31/12/2026) |

### Problemas conhecidos que podem nos atingir

| Problema | Efeito | Como lidar |
|---|---|---|
| [13097](https://github.com/anomalyco/blood/issues/13097) | Um site válido pode falhar com `UnknownIssuer` se o Windows ainda não baixou o certificado raiz | Abrir o site uma vez no `curl` do Windows (o do sistema, em `System32`) e tentar de novo |
| [8610](https://github.com/anomalyco/blood/issues/8610) | A compilação não acha o Visual Studio fora do terminal de desenvolvedor | Usar o "x64 Native Tools Command Prompt" |
| [12492](https://github.com/anomalyco/blood/issues/12492) | Sem `lld-link`, o erro não diz o que falta | Conferir o `lld-link` antes |
| [4298](https://github.com/anomalyco/blood/issues/4298) | Não recompila com o programa aberto | Fechar antes |
| Encontrado por nós | `std.path.parent` só separa por `/`, mesmo no Windows. Está na documentação, mas é fácil de errar | Usar `std.path.parent_in(std.path.host_flavor(), caminho)` |
| Encontrado por nós | Um pacote usado por outro no mesmo espaço de trabalho não pode ter um `main` com acesso à máquina | Deixar a lógica em uma biblioteca e cada programa em um pacote |
| Encontrado por nós | No Git Bash, pacotes com arquivo nativo falham, porque o `tar` dele não abre zip | Usar o PowerShell |

No Windows também não há `blood update`: para atualizar, roda-se o instalador de novo.

O relato 13097 traz uma boa notícia: nele, a v0.0.28 acessou sites por HTTPS em um Windows 11.

### O que faltou para fazer um aplicativo de janela

Descoberto neste projeto, com a v0.0.28, em 30/12/2026:

| Falta | Contorno usado |
|---|---|
| Ícone perto do relógio e notificações | Funções do Windows, chamadas por uma [ponte em C](aplicativo/ponte.c) |
| Função que o Windows chama de volta não pode chamar o Windows | A mesma ponte guarda os eventos em uma fila, e o Blood os lê |
| Ícone e manifesto dentro do programa | O [empacotar.ps1](empacotar.ps1) os acrescenta depois |
| Janela com desenho próprio | O Blood chama direto o GDI+, o desenhista do Windows ([gdi.blood](aplicativo/gdi.blood)). A ponte copia o resultado para a tela |
| Instalador | Inno Setup |

O kit de janelas do Blood existe e funciona, mas uma janela quase vazia usou 83 MB.

## Blood Browser

[Blood Browser](https://github.com/context-dot-dev/blood-browser) é um navegador escrito do zero em Blood pela Context.dev. A versão atual é a 0.1.13, de 30/12/2026, com licença MIT.

**Ele não tem janela.** Foi feito para programas lerem páginas, não para uma pessoa navegar.

| Pergunta | Resposta |
|---|---|
| Roda no Windows? | Sim, em versão experimental de linha de comando (40 MB) |
| O que faz no Windows? | HTML, texto, Markdown, JavaScript, capturas e PDF |
| O que não faz no Windows? | Servidor, CDP, WebDriver, MCP e scripts salvos. Para isso, a documentação indica WSL ou Docker |
| Há WSL neste PC? | Não está instalado |
| Mantém login? | Só cookies, com `--cookie-jar`. Não é um perfil completo |
| O TLS foi auditado? | **Não**, e o navegador também não |
| Passa por proteção contra robôs? | Não. Ele se identifica e não se esconde |

A própria [página de segurança](https://github.com/context-dot-dev/blood-browser/blob/main/SECURITY.md) pede para não usá-lo em máquina com segredos que você não pode perder.

**Testado neste PC em 30/12/2026:** abriu a página da GOG, rodou o JavaScript e achou o jogo grátis em cinco de cinco leituras. Levou de 4,1 a 4,5 segundos e usou até 354 MB de memória. A [comparação com HTTP](PLANO.md#etapa-5-resultado) está no plano. O SHA-256 do arquivo baixado bateu com o publicado pelo GitHub.

O roteiro usado saiu do projeto em 31/12/2026, porque o contrato da GOG proíbe programas automáticos no site dela.

**Conclusão para o projeto:** serve para ler páginas públicas, sem login. Não serve para o resgate semiautomático, porque não há janela onde você possa resolver um CAPTCHA.

## Vale a pena?

**Para este experimento, sim.** O projeto é pequeno, pessoal e usa quase tudo o que a linguagem oferece.

**Para algo de que você dependa, ainda não.** Espere erros do compilador e código que para de funcionar entre versões. Por isso o plano fixa uma versão e só atualiza por escolha.

## Fontes

Consultadas em 30/12/2026.

- [README](https://github.com/anomalyco/blood/blob/v0.0.28/README.md), [guias](https://github.com/anomalyco/blood/tree/v0.0.28/docs/guide) e [alvos de compilação](https://github.com/anomalyco/blood/blob/v0.0.28/docs/targets.md)
- Pacotes [http](https://github.com/anomalyco/blood/blob/v0.0.28/pkg/http/README.md), [tls](https://github.com/anomalyco/blood/blob/v0.0.28/pkg/tls/README.md) e [tls.awslc](https://github.com/anomalyco/blood/blob/v0.0.28/pkg/tls/awslc/README.md)
- A comparação entre as duas opções de TLS vem do [README do ramo de desenvolvimento](https://github.com/anomalyco/blood), mais novo que a v0.0.28
- Blood Browser: [instalação](https://github.com/context-dot-dev/blood-browser/blob/main/apps/web/content/docs/install.mdx), [limitações](https://github.com/context-dot-dev/blood-browser/blob/main/apps/web/content/docs/about/limitations.mdx) e [sessões](https://github.com/context-dot-dev/blood-browser/blob/main/apps/web/content/docs/guides/sessions.mdx)
