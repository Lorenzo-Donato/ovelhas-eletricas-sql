# Ovelhas Elétricas Sonham com SQL?

[![CI](https://github.com/Lorenzo-Donato/ovelhas-eletricas-sql/actions/workflows/testes.yml/badge.svg)](https://github.com/Lorenzo-Donato/ovelhas-eletricas-sql/actions/workflows/testes.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg)
![PostgreSQL 17](https://img.shields.io/badge/PostgreSQL-17-336791.svg)

Às cinco da manhã, o sino congela no meio da primeira batida. Oito acorda com o som preso na lã e encontra o rebanho inteiro sonhando junto. Você assume o turno e segue com ela até o Farol. Nas tabelas estão os caminhos que ainda funcionam e as mensagens de quem quer acordar.

Um RPG de terminal open source em português e inglês, escrito em C++20, com PostgreSQL 17 embutido, **18 salas, 5 graus por sala (90 desafios de campanha), seis chefes de distrito, seis lobos disfarçados**, **prólogo interativo para iniciantes (*Antes do Primeiro Sonho*)**, **15 consultas de pós-jogo**, **9 desafios de CTF**, **trilha científica 3.0** (Gênesis, Cronos, Leviatã, Horizonte e Apoteose), o chefe secreto de performance **O Devorador de Milissegundos** e o laboratório criativo **Pasto Livre**. Cada sala traz progressão suave em **Faísca** e **Pulso**, avança a história na **Vigília**, aprofunda a técnica no **Eco** e testa o domínio na **Aurora**. Em todas as dificuldades (`/Normal`, `Difícil` e `Pesadelo`), `/dados`, `/esquema`, `/tabelas`, `/relacoes` e `/guia` permanecem disponíveis para investigar o banco com autonomia.

> O jogo valida resultados de forma rígida no PostgreSQL real, mas incentiva **expressividade**: não existe uma única consulta certa. Ao vencer um exercício, use `/explicacao` para ver uma análise personalizada da sua solução e comparar abordagens alternativas, explore contratos opcionais e o **Diário de Segredos** (`explorar` / `diario`), e consulte o guia de [Boas Práticas SQL](docs/boas-praticas-sql.md) (ou `[B]` dentro do `guia`) e a [rastreabilidade da curadoria pedagógica](docs/curadoria-beecrowd.md).

## Jogar

Baixe o pacote do seu sistema na [página de releases](https://github.com/Lorenzo-Donato/ovelhas-eletricas-sql/releases). Os pacotes trazem o jogo compilado e um PostgreSQL 17 próprio — não é preciso instalar nada.

- **Windows 10 e 11:** extraia `ovelhas-eletricas-windows-x64.zip` e dê dois cliques em `jogar.cmd`.
- **Linux x86-64 e WSL:** extraia `ovelhas-eletricas-linux-x86_64.tar.gz` e rode `./jogar.sh` na pasta. Requer glibc 2.28 ou superior (Debian 10, Ubuntu 18.10, Fedora 29 e posteriores).
- **Android (arm64-v8a):** baixe `ovelhas-eletricas-android.apk` nas releases `mobile-v*`. O app fica em [`android/`](android) e é compilado pelo workflow `android.yml` — roda PostgreSQL 17 100% offline, sem nenhuma permissão de sistema.

O jogo cria um banco temporário só para a sessão, acessível apenas pelo próprio computador, e o apaga ao sair, mesmo se a janela for fechada no X. No Linux, o progresso fica em `.ovelhas-save`, na pasta do jogo. No Windows, fica em `%LOCALAPPDATA%\OvelhasEletricas`, então uma versão nova extraída em outra pasta continua a mesma jornada. No console do Windows, as setas editam a linha, ↑ e ↓ percorrem o histórico, Tab completa atalhos e palavras-chave SQL, Esc limpa a linha e Ctrl-C a descarta. Use `--sem-animacao` (ou `OVE_ANIMACAO=0`) para desligar as animações. Os pacotes incluem as licenças do PostgreSQL e das bibliotecas que acompanham o jogo.

Cada tag `v*` publica uma release nova pelo workflow `.github/workflows/release.yml`, que monta e testa os dois pacotes.

### A partir do código-fonte

```sh
docker compose run --build --rm jogo
```

No Windows, dê dois cliques em `jogar.cmd` com o Docker Desktop aberto: ele roda o mesmo comando e sempre compila a versão atual. O `jogar.sh` não roda no prompt de comando do Windows, só em Linux, macOS ou WSL.

O Docker Compose usa PostgreSQL 17, inclui Nano e Vim e salva a jornada no volume `progresso`. `docker compose down` para o banco sem remover o volume.

Para compilar sem Docker, instale Bash, CMake 3.18+, um compilador C++20, os headers de libedit e libpq e os binários do PostgreSQL 17+. Rode `./jogar.sh` como usuário comum. Se necessário, aponte `OVE_PG_BIN` para a pasta com `initdb`, `pg_ctl` e `psql`. Num clone ou ZIP do repositório, o `jogar.sh` sempre recompila a partir do código atual, então um `git pull` basta para jogar a versão nova, mesmo que exista um `runtime/` antigo na pasta. `OVE_USAR_PACOTE=1` força o uso do `runtime/`.

## Idioma

Use **Idioma / Language** no menu para escolher português ou inglês. A escolha fica salva para a próxima sessão. Também é possível iniciar diretamente com `OVE_LANG=en ./jogar.sh` ou `OVE_LANG=pt ./jogar.sh`. No modo inglês, o esquema e os valores de exemplo também são traduzidos. `baias(codigo, capacidade)` vira `pens(code, capacity)`, e `'pendente'` vira `'pending'`. Nos exercícios de permissões, use `guard`. Rascunhos guardados preservam o texto escrito pelo jogador.

## Modos de dificuldade (Normal, Difícil e Pesadelo)

Em **Novo jogo**, escolha **1. Normal**, **2. Difícil** ou **3. Pesadelo**. A dificuldade é gravada por jornada, e a progressão das 18 salas (90 desafios de campanha), chefes, lobos, QUERIES e CTF é a mesma em todas elas.

| Recurso | Normal | Difícil | Pesadelo |
| --- | :---: | :---: | :---: |
| `/dados`, `/esquema`, `/tabelas`, `/relacoes` e `/guia` | ✅ | ✅ | ✅ |
| Mensagens do PostgreSQL, histórico de linha e **Ctrl-C** | ✅ | ✅ | ✅ |
| Dicas progressivas (`/dica`) | 5 níveis | 1 dica conceitual por exercício | ❌ |
| Feedback por critérios e contraexemplos | Completo (com linha concreta) | Parcial por critérios (sem vazar linha oculta) | Reduzido |
| `/modelo`, `/explicacao`, `/etapas`, `/preencher`, `/editor`, `/plano` e autocompletar | ✅ | ❌ | ❌ |
| Dados procedurais determinísticos por semente | Opcional (pós-jogo) | ❌ | ✅ |

No **Difícil**, cada sala apresenta a fala do personagem e o objetivo da missão (use `conversar` no mapa ou `/conversar` na sala). Você investiga o banco com `/dados`, `/esquema`, `/tabelas` e `/guia`, dispõe de **1 dica conceitual por exercício** e vê o feedback parcial por critérios sem `/modelo` nem vazamento de linhas dos conjuntos ocultos. As mudanças no banco continuam sendo validadas com `/checar`, e `/reiniciar` restaura a bancada.

Em todos os modos, as Auroras **E, F, N e O** são investigações. Cada caso usa a técnica da sua sala: um `LEFT JOIN` acha os crachás que passaram sem autorização (E), `COUNT(DISTINCT …)` conta testemunhas independentes (F), uma CTE reúne quem entrou durante o incidente (N) e `ROW_NUMBER` escolhe o último relato elegível (O). No Normal, cada caso traz uma lição, dicas graduais e solução de referência com `/modelo`. No Pesadelo, um terceiro dossiê é gerado a partir da semente da jornada.

O **Eco C** soma dias a uma `DATE` para calcular a próxima revisão no Pasto e mostra que a conta com uma data ausente também fica `NULL`. O **Eco D** usa `NOW()` para conferir prazos na Estação, inclusive quem vence no instante da consulta. Na investigação **Aurora O**, use o fuso do registro para comparar um `TIMESTAMP` local com depoimentos em `TIMESTAMPTZ`. Depois da Vigília, **Q11** retoma as janelas de tempo em um relatório por hora.

### Modo Pesadelo

Em **Novo jogo**, escolha **3. Pesadelo**. As missões de consulta, incluindo chefes e QUERIES, conferem três conjuntos de dados. O terceiro conjunto acrescenta casos gerados deterministicamente pela semente da jornada, como empates, `NULL`, duplicatas, prefixos trocados e horas sem leituras. O save guarda a semente e a versão do gerador; reabrir ou reiniciar a sala reproduz o mesmo conjunto, e a semente aparece nas estatísticas. O Pesadelo mantém `/dados`, `/esquema`, `/tabelas`, `/relacoes` e `/guia`, desliga todas as dicas (`/dica`) e o `/modelo`, e mantém `/checar` nas missões de alteração.

## Chefes da Vigília

O chefe de cada distrito aparece após a terceira sala de Vigília e abre a passagem para o próximo. Cada confronto tem de dois a cinco objetivos e cobra as três salas do distrito, além do que veio antes. Uma decisão validada altera o banco do próximo objetivo. Na Estação, por exemplo, as rotas que você confirma viram a tabela usada para localizar os setores expostos. No Farol, escolher a crista ou o túnel muda a investigação e o ponto de partida do sinal.

O jogo salva a cada objetivo concluído. Entre objetivos, o rebanho reage ao que acabou de acontecer. Você pode tentar quantas vezes quiser. `/reiniciar` restaura o início do objetivo atual. `/menu` seguido de **Continuar** retoma o confronto. Depois de `/voltar`, selecione o distrito e digite `chefe` (ou `boss`). Os desafios de Eco e Aurora continuam acessíveis durante a pausa.

Os nomes das tabelas, as colunas e os valores dos chefes acompanham o idioma da jornada. No Pasto, por exemplo, `crachas(id, etiqueta, carga)` vira `badges(id, tag, charge)` em inglês. O objetivo lista as tabelas relevantes, e no modo Normal `/dados`, `/dica` e `/modelo` dão as mesmas ajudas das salas. O atlas mostra os objetivos concluídos por distrito. Jornadas anteriores conservam as passagens já abertas e podem enfrentar os chefes desses distritos pelo mapa.

## Coliseu dos sonhos

Ao vencer o sexto chefe, o mapa libera o coliseu. Digite `coliseu` (ou `colosseum`) no mapa para ver os seis chefes, o melhor grau vencido em cada um e o que falta para o próximo. Digite `N` ou `N G` para lutar, por exemplo `3 2` para o chefe da Estação no grau II.

| Grau | Para liberar | Como muda a luta |
| --- | --- | --- |
| I | Sempre aberto | Mesma dificuldade da jornada, com dados sorteados a cada luta |
| II | Grau I vencido e os 3 Ecos do distrito | Sem `/dica`, `/modelo` e `/preencher`, como no modo difícil |
| III | Grau II vencido e as 3 Auroras do distrito | Regras do Pesadelo, sem checkpoint e com 3 vidas: cada `/checar` ou envio rejeitado custa uma |

A luta não altera a campanha: o coliseu guarda só o maior grau vencido por chefe. Perder no grau III devolve você ao mapa, e a próxima tentativa começa do primeiro objetivo.

## Conquistas

As 18 conquistas são calculadas a partir das estatísticas e do progresso já gravados. O jogo anuncia novas conquistas com `[ * ] Conquista`. **Sem rede** exige concluir a Vigília no Difícil ou Pesadelo, incluindo o chefe do Farol. **Sonho lúcido** exige essa conclusão no Pesadelo. **Sem rede no coliseu** exige vencer os seis chefes no grau II ou superior.

O título do pastor começa em **Aprendiz** e sobe a **Vigia**, **Guia do rebanho**, **Sentinela dos Sonhos** e **Luz do Farol** com 3, 6, 10 e 15 conquistas. Digite `conquistas` no mapa ou nas estatísticas para ver seu título e o progresso de cada conquista.

## Lobos disfarçados de ovelha

Depois da sexta sala, o rebanho cresce o bastante para um lobo se esconder. Ao concluir 8, 10, 12, 14, 16 e 18 salas da Vigília, o jogo avisa **Infiltração detectada** e o mapa mostra `[!] Lobo infiltrado · digite lobo`. Prenda o lobo para avançar na história ou enfrentar o próximo chefe. Eco, Aurora e revisões continuam disponíveis.

Cada lobo é um encontro curto com checkpoint, como os chefes. Primeiro você descobre quem é só com consultas: quem não tem cadastro genético, quem usa um crachá clonado, quem tem a espécie em `NULL`, quem anda de madrugada, quem come demais ou quem falsificou a auditoria. Depois prende o lobo com uma correção no banco e `/checar`. O id do lobo muda em cada conjunto de dados, então a consulta precisa encontrá-lo, não adivinhá-lo. No fim, o tabuleiro das 24 fichas revela onde ele estava. As estatísticas mostram quantos lobos foram desmascarados. Jornadas anteriores aos lobos não são barradas pelos que já estariam soltos.

## Ovelhas Elétricas QUERIES

Concluir as 18 lições de **Vigília** e vencer o chefe do Farol abre o Arquivo de Ecos. Digite `queries` no mapa ou escolha **Ovelhas Elétricas QUERIES** no menu. Eco e Aurora continuam como desafios opcionais da campanha. Saves que já concluíram a Vigília recebem acesso direto à expansão.

**Casos do Farol (Q1–Q8)** e **Bancada de Bolso (Q9–Q15)** abrem juntas. Escolha `Q1` ou `Q9` para começar. Cada trilha libera seus próprios desafios em sequência, e `proxima` segue a trilha selecionada.

Nos Casos do Farol, você monta um feed com visibilidade e paginação por cursor, agrega interações em lote, recomenda ovelhas por interesses, atravessa amizades de segundo grau, organiza revisões e mede cotas diárias. O último caso combina pré-agregação e `LEFT JOIN LATERAL` para reunir o painel em uma consulta.

### Bancada de Bolso

De Q9 a Q15, você recupera etiquetas com expressões regulares, calcula taxas sem perder precisão, preenche horas sem registro, cruza listas, distingue subtotais de valores nulos, compara leituras vizinhas e localiza duplicatas. Saves anteriores mantêm os casos concluídos.

## Ovelhas Elétricas CTF

**Ovelhas Elétricas Security / CTF** aparece no menu desde o início. Complete as 18 salas da Vigília e vença o chefe do Farol para abrir o Quadro de Bandeiras. Depois, escolha a opção no menu ou digite `ctf` no mapa ou na lista de QUERIES. São nove desafios de segurança, em qualquer ordem. De C1 a C6, um lobo deixou uma `FLAG{...}` escondida entre flags falsas: você explora o esquema, explora uma função vulnerável a injeção de SQL, segue um crachá clonado, junta leituras órfãs e lê uma trilha de auditoria adulterada. De C7 a C9, na **Defesa do Rebanho**, você fecha a injeção, aplica privilégio mínimo e liga row level security.

Cada desafio de CTF cria um esquema de treino descartável e reserva um papel executor para a bancada. Ao sair, o jogo fecha a transação aberta e remove os esquemas. Se uma interrupção deixar esquemas órfãos, a abertura de uma nova bancada aciona a limpeza.

### Caderno SQL de Bolso e Boas Práticas SQL

Em qualquer dificuldade, digite `guia` no menu ou no mapa, ou `/guia` em uma sala. Além das 26 fichas executáveis com `r` e praticáveis com `p`, a entrada **`[B]` (`guia b` / `guide style`)** abre a folha de **Boas Práticas SQL** — também disponível em [docs/boas-praticas-sql.md](docs/boas-praticas-sql.md) — com convenções de legibilidade (`MAIÚSCULAS` em palavras-chave, `snake_case` em identificadores, quebras de linha, aliases claros e consultas amigáveis ao planejador). As 26 fichas explicam o papel de cada tabela, coluna e cláusula em exemplos executáveis com `r` (incluindo curingas `%` e `_` vs `?`, `<>` e `!=` com a pegadinha do `NULL`, `LEFT JOIN` em `ON` vs `WHERE`, expressões regulares, CTEs, fan-out e chaves compostas). Nas fichas 10–26, pressione `p` para resolver um exercício no PostgreSQL e ver o resultado da validação em dois conjuntos de dados. Use `/dados` para inspecionar as tabelas e `/dica` para uma pista. A prática fica disponível desde o menu inicial e roda separadamente das estatísticas da jornada.

| Fichas | Prática |
| --- | --- |
| 10–13 | `UNION`, `UNION ALL`, `INTERSECT` e `EXCEPT`, com duplicatas e ordenação |
| 14–15 | `DISTINCT` em várias colunas e padrões com `LIKE` e `ILIKE` |
| 16–18 | Subconsulta escalar, `EXISTS` e `NOT EXISTS`, `FULL OUTER JOIN` |
| 19 | `TIMESTAMP`, `TIMESTAMPTZ`, `AT TIME ZONE`, data local e o conceito de `Instant` |
| 20 | CTE com `WITH`, etapas intermediárias, pré-agregação e estações sem leituras |
| 21–22 | Contagens infladas por junções, pré-agregação e chaves compostas |
| 23–25 | Filtros de `LEFT JOIN` em `ON`, semijunção com `EXISTS` e relações muitos para muitos |

A Bancada e o Caderno foram inspirados por *SQL Pocket Guide*, de Alice Zhao (4ª edição, O’Reilly Media, 2021), em especial pelos capítulos sobre tipos, funções, funções de janela e casos de uso. As consultas, os dados e as cenas foram escritos para o jogo.

Na sala N, Cobre usa `WITH` para separar a lista da patrulha do total por setor. A ficha 20 fica disponível desde a estação e permite conferir a primeira etapa antes de executar a consulta inteira.

### Hidra Cartesiana

Depois de restaurar a Estação das Pontes e derrotar seu chefe, digite `pontes` (`bridges` em inglês) no mapa da Vigília. A luta tem três objetivos de consulta sobre inspeções e travessias. Cada resposta é conferida em dois conjuntos de dados. No Pesadelo, um terceiro conjunto varia com a semente da jornada. A luta é opcional e começa do primeiro objetivo a cada entrada.

### Gênesis e Cronos

Ao concluir a Vigília e derrotar o chefe do Farol, digite `genesis` no mapa da Vigília. Passe pelo Jardim, pela Cidade, pelo Pântano e pela Catedral até enfrentar o Deus da Redundância. Você vai decompor registros, descobrir chaves e testar se uma junção recupera os dados originais. Nos objetivos de modelagem, use `/checar` para conferir a estrutura e os registros migrados. A jornada guarda cada objetivo vencido.

Depois do Deus da Redundância, use `genesis` novamente para abrir o Arquivo de Íris (BCNF, preservação de dependências e junção de três projeções na 5FN) e a Oficina de Modelos (divisão em álgebra relacional, escolha de decomposição 3FN com chave estrangeira composta e desnormalização controlada com trigger).

Depois de Gênesis, digite `cronos`. Preveja o que aconteceria durante um rollback, entre duas leituras da mesma transação ou quando duas sessões disputam uma linha. O jogo executa as operações em duas sessões reais de uma bancada descartável e mostra o resultado do PostgreSQL.

Os quatro primeiros experimentos liberam Leviatã. Você pode voltar a Cronos para comparar os quatro níveis de isolamento, acompanhar a repetição de uma transação após o SQLSTATE `40001` e observar dois experimentos de recuperação (`SAVEPOINT` após `25P02` e durabilidade de `COMMIT` versus rollback automático em queda abrupta de sessão).

Depois de Cronos, `leviata` abre dois exercícios de B-tree. Use `/plano` para comparar a mesma busca antes e depois de criar um índice composto ou um índice de cobertura com `INCLUDE`.

Depois dos índices, volte a Leviatã para medir páginas reais de tabelas. Em seguida, reconstrua o estado de um arquivo a partir de um checkpoint e de um diário que representa o WAL em um modelo lógico simplificado.

Em `horizonte`, uma simulação local mostra como quórum, atraso de réplica e mudança de partições afetam as leituras. Os três primeiros experimentos liberam Apoteose. O quarto acompanha a conciliação de duas escritas com relógios vetoriais.

Depois da simulação, volte a Horizonte para trabalhar com documentos JSONB e com acesso por distrito em um modelo chave-valor representado em PostgreSQL.

Em `apoteose`, use PostgreSQL para reconstruir as leituras confirmadas da Cidade dos Sonhos e reaplicar o pacote de recuperação. Os exercícios SQL liberam a conquista Pastor da Eternidade. A defesa final pede que você justifique as decisões de quórum, ordem de versões e repetição segura.

### O Devorador de Milissegundos e Pasto Livre

- **O Devorador de Milissegundos (`devorador` no mapa):** chefe secreto de otimização desbloqueado após vencer o Deus Astronauta e concluir Vigília, Eco e Aurora das salas P, Q e R. Em quatro fases com dezenas de milhares de registros, a vitória depende do plano real (`EXPLAIN (ANALYZE, BUFFERS)`) e da redução efetiva de milissegundos — incluindo uma fase final onde vencer exige *remover* índices parasitas.
- **Pasto Livre (`criativo` ou `livre` no mapa; `creative` ou `sandbox` em inglês):** laboratório criativo (sandbox não oficial) para criar tabelas, testar consultas livres e montar desafios `.ovdesafio` com enunciado, seed e solução validados no PostgreSQL com o mesmo isolamento de papéis sem privilégios administrativos da campanha oficial. Desafios personalizados são validados contra **um único conjunto de dados** (o seed informado), podendo aceitar soluções coincidentemente corretas naquele conjunto.

## Controles

| Onde | Comando | O que faz |
| --- | --- | --- |
| Mapa | `w/a/s/d` e Enter, `e`, `proxima` | Anda, abre a sala ou vai ao próximo ponto da história. `w` e `s` mantêm a coluna |
| Mapa | `1`–`5`, `ir A 4`, `atlas` | Escolhe Faísca, Pulso, Vigília, Eco ou Aurora (90 desafios), vai a um grau liberado ou consulta o atlas das 18 salas |
| Mapa | `explorar`, `diario` | Abre os 6 contratos opcionais de exploração por distrito ou o Diário de Segredos |
| Menu | `passos` | Abre ou repete o prólogo adaptativo *Antes do Primeiro Sonho* |
| Mapa | `memorias` | Revê cenas dos distritos já liberadas na Vigília |
| Mapa | `chefe` | Abre ou retoma o confronto do distrito selecionado |
| Mapa | `lobo` | Caça o lobo solto ou retoma a caçada em andamento |
| Mapa | `pontes` | Enfrenta a Hidra Cartesiana após o chefe da Estação |
| Mapa | `genesis`, `cronos`, `leviata`, `horizonte`, `apoteose` | Abre os capítulos da 3.0 em sequência após o chefe do Farol |
| Mapa | `coliseu`, `conquistas` | Abre o coliseu dos sonhos, depois do sexto chefe, ou lista as conquistas |
| Mapa, menu e listas | `queries`, `ctf` | Abre a lista de QUERIES ou o Quadro de Bandeiras, depois da Vigília |
| Menu, mapa e QUERIES | `guia`, `guia join`, `guia 20` | Abre o Caderno SQL de Bolso, busca fichas por termo ou abre uma ficha pelo número. Na sala, use `/guia` |
| Mapa e QUERIES | `m` | Redesenha o mapa (ou a lista de QUERIES) quando ele sair da tela |
| Console SQL | **↑/↓**, **Tab**, `/modo vi` | Revê o histórico, completa prefixos de comandos ou usa as teclas de edição do vi |
| Console SQL | `/entrada psql`, `/entrada auto` | Alterna entre exigir `;` e enviar uma linha completa com Enter. A escolha vale durante a sessão. No modo psql, uma linha vazia mantém a instrução pendente |
| Qualquer prompt | **Ctrl-C** | Descarta a linha ou cancela a edição no editor interno. Para encerrar, use `sair` no mapa ou `/sair` na sala |
| SQL em execução | **Ctrl-C** | Interrompe o envio. Reabra a bancada pelo mapa para retomar o último estado registrado |
| Sala | `/editar`, `/editar nvim`, `/editar nano` | Abre um rascunho no editor externo. Ao salvar e sair do editor, use `/rodar` para executá-lo |
| Sala | `/editor`, `/guardar`, `/rodar`, `/limpar` | Abre o editor SQL interno. Em `rascunho>`, cole um roteiro com pontos e vírgulas. `/limpar` esvazia o conteúdo do editor antes de colar uma versão nova |
| Sala | `/tabelas`, `/relacoes`, `/esquema nome`, `/dados nome` | Lista as relações da bancada, inspeciona suas colunas e chaves ou exibe amostras paginadas (disponível em todas as dificuldades) |
| Sala | `/dados`, `/dados tudo`, `/etapas`, `/conversar`, `/dica`, `/modelo` | Mostra os dados da missão ou de todas as relações, decompõe etapas lógicas (`/etapas` no Normal), ouve o personagem ou consulta pistas/modelo |
| Sala | `/limpar`, `/cena` | Limpa o excesso de texto da tela mantendo o contexto da sala, ou reapresenta a cena e a arte da lição |
| Sala vencida | `/explicacao` | Analisa a última **solução aprovada** (incluindo o roteiro completo em missões de alteração), compara alternativas heurísticas e mostra o modelo no Normal |
| Sala | `/dica` de novo | No Normal, cinco pistas avançam do conceito ao modelo explicado. Quando há material relacionado, a primeira indica as fichas do Caderno |
| Sala | `/painel` (`/board` em inglês) | Exibe as cargas no Arquivo L e Subsolo M ou o rebanho na Tesoura de Íris, no modo Normal |
| Sala | SQL em várias linhas | Uma instrução em aberto (`SELECT nome,`) continua no prompt `...>`. Termine com `;`, linha vazia ou `/rodar`. Ctrl-C descarta a instrução |
| Sala | `/preencher`, `/checar`, `/plano` | Usa campos guiados nas primeiras lições, verifica alterações no banco ou compara planos de índices |
| Jornada | `/salvar`, `/sair`, `continuar`, `estatisticas` | Grava ou retoma a jornada e abre o caderno de tentativas |

`/editar` respeita `VISUAL` e `EDITOR`, nessa ordem. Na ausência deles, procura Neovim, Vim, vi, Nano e Pico. `OVE_MODO=vi` liga o modo vi desde a abertura. Use `/voltar` para voltar ao mapa e `/menu` para voltar à estação.

Em missões de alteração, `/rodar` reconhece um roteiro idêntico já enviado na bancada. Para repeti-lo intencionalmente, use `/rodar de novo` (`/run again`). Após `/reiniciar`, o mesmo rascunho pode ser executado porque a bancada já voltou ao estado inicial.

Os painéis se atualizam com os valores da bancada após alterações e distinguem mudanças pendentes de estado confirmado. Use `OVE_ASCII=1` para trocar caixas e ovelhas Unicode por marcadores ASCII. O painel de baias já usa ASCII em terminais estreitos e em saídas redirecionadas.

O medidor combina técnica, formato e resultado nas consultas. Nos desafios que alteram o banco, ele indica o que já foi executado e, após `/checar`, quanto do estado e do roteiro já foi confirmado. **100% significa que o desafio foi validado pelo PostgreSQL.**

O laboratório recebe os resultados linha a linha. O orçamento de cada execução é de 25.000 linhas e 4 MiB estimados para seus valores e estruturas em memória. O jogo sinaliza o excesso e descarta o resultado parcial. A libpq ainda recebe uma linha inteira antes de o jogo conferir seu tamanho. Os comandos de um roteiro compartilham o orçamento e um prazo de 12 segundos no cliente. Se o prazo vencer ou você pressionar **Ctrl-C** durante o envio, a bancada é encerrada. Ao reabrir, o jogo reaplica os envios que já estavam salvos, mesmo que o roteiro interrompido tenha completado algum comando no esquema anterior.

## Proteções do laboratório local

O jogo executa o SQL do jogador em um banco dedicado, com um papel sem privilégios administrativos. A inicialização verifica as associações de `pastor` e recusa papéis administrativos ou fora da configuração do jogo. Missões de leitura aceitam uma instrução por envio, usam uma transação somente leitura e a encerram com `ROLLBACK`. A conexão começa com `statement_timeout` de 4 s, `lock_timeout` de 2 s, 5 minutos de inatividade em transação e `work_mem` de 4 MiB.

Com libpq 17 ou posterior, o jogo solicita o cancelamento ao PostgreSQL e tenta limpar o esquema se a sessão responder. Com versões anteriores da biblioteca ou se a sessão deixar de responder, o cliente fecha a conexão. A limpeza e a interrupção no servidor dependem do estado do PostgreSQL.

O bootstrap e a atualização de papéis do Compose configuram `temp_file_limit` de 64 MiB por processo do PostgreSQL para as sessões de jogo. O limite vale para arquivos de execução, como os usados em ordenações, e o PostgreSQL contabiliza tabelas temporárias à parte. O Compose limita o PostgreSQL a 1 CPU, 512 MiB e 128 processos, e o jogo a 1 CPU, 256 MiB e 64 processos. O jogo e o serviço de atualização de papéis rodam com usuários sem root e sem capacidades extras.

As bancadas de escrita também têm uma cota medida de 64 MiB para tabelas, índices e demais relações próprias, incluindo as temporárias. Se um envio for recusado por armazenamento, reabra a bancada para recuperar o histórico anterior. Ao atualizar uma instância de treino que você conecta por `OVE_DB`, reaplique `db/guard.sql` com uma conta administradora.

Nas missões que alteram o banco, você pode experimentar à vontade, inclusive com `DROP TABLE ... CASCADE`. Se uma tabela do início do desafio sumir, o jogo avisa que o rebanho se dispersou e indica `/reiniciar`, que restaura os dados (num chefe, o início do objetivo atual). O `/checar` não roda o teste de estado enquanto faltar alguma dessas tabelas.

O laboratório local usa papéis e sessões separados para preparação, execução e validação em conjuntos reservados. Os requisitos para oferecer o jogo a vários usuários estão no [modelo de ameaças](docs/seguranca.md) e no [plano de continuidade da versão 3.0](docs/roadmap-3.0.md).

## Progresso e estatísticas

A jornada é salva automaticamente. Ela guarda a sala e o grau selecionados, os rascunhos, o último envio e o histórico de comandos de cada bancada em andamento. Ao retomar uma bancada, o jogo recria os dados iniciais e reaplica a sequência SQL salva. Se a conexão cair no meio de um envio, a bancada é encerrada. Ao entrar novamente, ela volta ao último histórico confirmado pelo jogo. Consultas contam uma tentativa por envio, e os exercícios de alteração contam uma por `/checar`. O caderno de estatísticas abre com os totais (envios, desafios resolvidos, acertos de primeira, erros do PostgreSQL e dicas), uma tabela por distrito com Vigília, Eco, Aurora, chefe e coliseu, e a contagem de conquistas. Digite `salas` para a tabela antiga sala por sala e `conquistas` para a lista completa.

**Novo jogo** escolhe a dificuldade e começa uma jornada separada a partir do prefácio. Use **Carregar jornada** para voltar a uma partida anterior. **Continuar** retoma a última selecionada. **Apagar save** remove a jornada ativa após a confirmação com `APAGAR`.

A primeira jornada fica em `.ovelhas-save`, e as adicionais ficam em `.ovelhas-save.jornadas/`. Defina `OVE_SAVE` para usar outro caminho base. O formato `ovelhas-17` guarda o progresso completo dos 90 desafios da campanha (5 graus por sala), a trilha 3.0 (Gênesis até Apoteose), o Devorador, o perfil inicial, os 6 contratos de exploração/segredos, o idioma de cada bancada e a última solução aprovada de cada missão concluída. Saves antigos (`ovelhas-1` a `ovelhas-16`) continuam abrindo normalmente. O caderno marca os primeiros acertos de versões antigas como **legado**.

### Revisão espaçada

Digite `revisao` no menu, no mapa ou em QUERIES. Quando uma tentativa falha, o desafio entra na fila para o dia seguinte. Ao acertar uma revisão disponível, o próximo intervalo passa para 3, 7, 14 e 30 dias até completar o ciclo. Um novo erro reinicia o intervalo. A fila também aproveita tentativas erradas registradas pelos saves mais antigos.

## A rota até o Farol

| Distrito | O que você pratica | Chefe |
| --- | --- | --- |
| Pasto de Espera | Projeção, `CASE`, filtros, ordenação, empates, `NULL`, `COALESCE` e `NULLIF` | A Ovelha Anômala |
| Estação das Pontes | Joins, autojunção, junção externa, anti-join, agregações e contagem distinta | O Pastor de Três Cabeças |
| Oficina de Lã | Chaves, `CHECK`, `DEFAULT`, colunas geradas, `CASCADE`, validação de constraints e DML com `RETURNING` | A Tesoura de Íris |
| Arquivo do Vigia | Upsert condicional, privilégios por coluna, views, transações e isolamento | O Arquivista |
| Subsolo da Hora | Savepoints, CTEs em etapas, classificação e janelas móveis | O Relojoeiro |
| Farol dos Sonhos | Índices compostos, de cobertura, parciais e por expressão, `EXPLAIN` e recursão com ciclos | O Deus Astronauta |

## Estrutura e testes

As decisões de arquitetura ficam em [docs/adr](docs/adr/README.md), e a revisão da curva de dificuldade, em [docs/progressao-dificuldade.md](docs/progressao-dificuldade.md).

`src/campanha` contém os dados e o roteiro de cada distrito e de QUERIES. `src/i18n` mantém o idioma e as mensagens de validação. `src/sql` executa e valida SQL; `src/motor` governa o progresso, a bancada e a persistência. `src/terminal` trata entrada, edição, apresentação e animações. `src/jogo` conecta esses módulos nas telas do jogo; cada tela declara seus comandos, com os apelidos em português e inglês, numa tabela (`src/jogo/comandos.hpp`). A arte em ASCII dos distritos fica em `src/campanha/distritos.cpp`, e a da abertura, dos chefes e do final, em `src/campanha/arte.cpp`.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Para repetir a comparação de balanceamento com o banco de testes configurado, rode `./build/teste_pesadelo 256 0 1 --sondas` e `./build/teste_pesadelo 256 0 2 --sondas`. A saída mostra a faixa de linhas, os resultados vazios, os resultados distintos e quantas respostas incompletas seriam identificadas nas missões selecionadas. Omita `--sondas` para percorrer as 42 consultas a cada semente.

O teste da jornada roda localmente. Para incluir as 78 soluções de sala, de QUERIES e de CTF, os 20 objetivos dos chefes e os 13 dos lobos nos dois idiomas e, em Unix com Python 3, os testes de terminal, defina `OVE_TEST_DB` com a conexão de um banco descartável preparado por `bootstrap.sql`. O launcher e o Compose preparam o papel `guard`. Em um banco de treino existente configurado diretamente com `OVE_DB`, aplique `db/guard.sql` com a conta administradora.

## Licença e contribuição

Este projeto é distribuído sob a **[Licença MIT](LICENSE)**. Veja o histórico de versões em [CHANGELOG.md](CHANGELOG.md). Contribuições via Pull Request são bem-vindas — veja [CONTRIBUTING.md](CONTRIBUTING.md) e o [modelo de ameaças](docs/seguranca.md) antes de abrir seu PR.

## Quick start in English

For CTE practice, open `guide`, choose card 20, and press `r` for the example or `p` for the exercise. Room N shows how a named result from `WITH` lets you check the patrol list before totaling its charge. In the SQL console, `/input psql` waits for a semicolon outside literals and comments. `/input auto` restores automatic submission.

Run `OVE_LANG=en ./jogar.sh`, or choose **Idioma / Language → English** in the title menu. The campaign, objectives, dialogue and feedback are available in English. The English lessons use English SQL identifiers, example values and the `guard` role.

Choose **New game → Hard** for the story, mission objectives and direct SQL with PostgreSQL output. Use `talk` on the campaign map or `/talk` in a room to hear the dialogue again. The difficulty is saved with your journey.

Choose **New game → Nightmare** to add a reproducible procedural dataset to every query challenge. Type `review` at the station or on a map to revisit challenges scheduled from incorrect attempts.

Use **w/a/s/d** to move, **e** to enter and **↑/↓** to recall input. Inside a room, `/help` lists the available commands. In Normal mode, `/data` shows the schema and sample rows, and repeated `/hint` requests reveal up to five levels of help. `/editor` opens the built-in SQL editor. `/board` shows the live circuits in L and M or the flock at Íris's Shears. A boss appears after every three Vigil rooms. Each cleared objective is saved, and you can resume a fight with `boss` on the map. Defeat the Lighthouse boss to open both QUERIES tracks, Lighthouse cases (Q1–Q8) and the Pocket Workshop (Q9–Q15). Type `queries` on the map to choose a track, or `ctf` for nine security challenges in disposable databases. After the sixth room, a wolf disguised as a sheep sneaks in every two Vigil rooms. Type `wolf` on the map, find it with queries and lock it up with `/check`. Type `guide` at the station or on a map, or `/guide` in a room, to try examples in the SQL Pocket Notebook. Your saved journeys and language preference are picked up on the next launch.
