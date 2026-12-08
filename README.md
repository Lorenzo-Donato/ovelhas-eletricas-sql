# Ovelhas Elétricas Sonham com SQL?

Às cinco da manhã, o sino congela no meio da primeira batida. Oito acorda com o som preso na lã e encontra o rebanho inteiro sonhando junto. Você assume o turno e segue com ela até o Farol. Nas tabelas estão os caminhos que ainda funcionam e as mensagens de quem quer acordar.

Um RPG de terminal em português e inglês, escrito em C++20, com PostgreSQL 17, **18 salas, 54 desafios de sala, seis chefes, seis lobos disfarçados**, **15 consultas de pós-jogo** e **9 desafios de CTF**. A primeira passagem por cada sala, **Vigília**, conta a história. Apure a técnica no **Eco** e encare o desafio de **Aurora** depois. Os dois graus extras de uma sala ficam disponíveis conforme você conclui o anterior.

## Jogar

Baixe o pacote do seu sistema na [página de releases](https://github.com/Lorenzo-Donato/ovelhas-eletricas-sql/releases). Os dois pacotes trazem o jogo compilado e um PostgreSQL próprio, então não é preciso instalar nada.

- **Windows 10 e 11:** extraia `ovelhas-eletricas-windows-x64.zip` e dê dois cliques em `jogar.cmd`.
- **Linux x86-64 e WSL:** extraia `ovelhas-eletricas-linux-x86_64.tar.gz` e rode `./jogar.sh` na pasta. Requer glibc 2.28 ou superior (Debian 10, Ubuntu 18.10, Fedora 29 e posteriores).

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

## Modo difícil

Em **Novo jogo**, escolha **2. Difícil**. A dificuldade é gravada por jornada. Saves anteriores à escolha de dificuldade abrem no modo **Normal**. A progressão da campanha e de QUERIES é a mesma em todas as dificuldades.

No Difícil, cada sala apresenta a fala do personagem e o objetivo da missão. Use `conversar` no mapa ou `/conversar` na sala para ouvir a fala de novo. Você escreve SQL diretamente e vê as linhas retornadas, os erros do PostgreSQL e se cumpriu o objetivo. Dicas, lições, modelos, Caderno SQL, prévias de tabelas, preenchimento guiado, comparação automática de planos, rascunhos e autocompletar ficam desativados, assim como a barra e os detalhes da validação. O histórico de linha, **Ctrl-C**, o mapa e os saves continuam disponíveis.

Consulte o esquema pelo próprio SQL quando precisar. As mudanças no banco continuam sendo validadas com `/checar`. Use `/reiniciar` para restaurar a bancada e tentar de novo.

Em todos os modos, as Auroras **E, F, N e O** são investigações. Cada caso usa a técnica da sua sala: um `LEFT JOIN` acha os crachás que passaram sem autorização (E), `COUNT(DISTINCT …)` conta testemunhas independentes (F), uma CTE reúne quem entrou durante o incidente (N) e `ROW_NUMBER` escolhe o último relato elegível (O). No Normal, cada caso traz uma lição, prévia das tabelas com `/dados`, dicas graduais e uma solução de referência com `/modelo`. No Pesadelo, um terceiro dossiê é gerado a partir da semente da jornada.

O **Eco A** soma dias a uma `DATE` para calcular a próxima revisão no Pasto, ainda sem `WHERE`. O **Eco D** usa `NOW()` para conferir prazos na Estação, inclusive quem vence no instante da consulta. Na investigação **Aurora O**, use o fuso do registro para comparar um `TIMESTAMP` local com depoimentos em `TIMESTAMPTZ`. Depois da Vigília, **Q11** retoma as janelas de tempo em um relatório por hora.

## Modo Pesadelo

Em **Novo jogo**, escolha **3. Pesadelo**. As missões de consulta, incluindo chefes e QUERIES, conferem três conjuntos de dados. O mapa e o Eco usam os dados fixos, e um terceiro conjunto acrescenta casos gerados para a missão, como empates, `NULL`, duplicatas e horas sem leituras. O save guarda a semente e a versão do gerador. Reabrir ou reiniciar a sala reproduz o mesmo conjunto, inclusive em jornadas anteriores ao ajuste de balanceamento. A semente aparece nas estatísticas. O Pesadelo usa os controles do Difícil. Missões de alteração mantêm a verificação de estado com `/checar`.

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

As 18 conquistas são calculadas a partir das estatísticas e do progresso já gravados, então saves antigos ganham as que merecem ao abrir. O jogo anuncia cada nova conquista com `[ * ] Conquista` assim que ela é obtida. Elas premiam os graus acima da Vigília (Ressonância, Aurora boreal, Distrito luminoso), o estilo de jogo (De primeira, Sem muletas, Mão limpa, Memória longa, Sem rede) e as expansões (Arquivo de Ecos, Todas as bandeiras, Gladiador, Campeão do coliseu, Equilibrista), além do Sonho lúcido, a Vigília inteira no Pesadelo. Digite `conquistas` no mapa ou nas estatísticas para ver a lista com o progresso de cada uma. O total de conquistas define o título do pastor, de Aprendiz a Vigia, Guia do rebanho, Sentinela dos Sonhos e Luz do Farol, mostrado no resumo e na lista.

## Lobos disfarçados de ovelha

Depois da sexta sala, o rebanho cresce o bastante para um lobo se esconder. Ao concluir 8, 10, 12, 14, 16 e 18 salas da Vigília, o jogo avisa **Infiltração detectada** e o mapa mostra `[!] Lobo infiltrado · digite lobo`. Prenda o lobo para avançar na história ou enfrentar o próximo chefe. Eco, Aurora e revisões continuam disponíveis.

Cada lobo é um encontro curto com checkpoint, como os chefes. Primeiro você descobre quem é só com consultas: quem não tem cadastro genético, quem usa um crachá clonado, quem tem a espécie em `NULL`, quem anda de madrugada, quem come demais ou quem falsificou a auditoria. Depois prende o lobo com uma correção no banco e `/checar`. O id do lobo muda em cada conjunto de dados, então a consulta precisa encontrá-lo, não adivinhá-lo. No fim, o tabuleiro das 24 fichas revela onde ele estava. As estatísticas mostram quantos lobos foram desmascarados. Jornadas anteriores aos lobos não são barradas pelos que já estariam soltos.

## Ovelhas Elétricas QUERIES

Concluir as 18 lições de **Vigília** e vencer o chefe do Farol abre o Arquivo de Ecos. Digite `queries` no mapa ou escolha **Ovelhas Elétricas QUERIES** no menu. Eco e Aurora continuam como desafios opcionais da campanha. Saves que já concluíram a Vigília recebem acesso direto à expansão.

Os oito primeiros casos usam esquema e dados fictícios do Farol. Você monta um feed com visibilidade e paginação por cursor, agrega interações em lote, recomenda ovelhas por interesses, atravessa amizades de segundo grau, organiza revisões e mede cotas diárias. O caso final combina pré-agregação e `LEFT JOIN LATERAL` para reunir o painel em uma consulta. Esses casos vão de Q1 a Q8 e têm progresso próprio dentro da jornada.

### Bancada de Bolso

Ao concluir Q8, Íris abre uma gaveta com sete recados que o Farol não conseguiu ler. De Q9 a Q15, você recupera etiquetas com expressões regulares, calcula taxas sem perder precisão, preenche horas sem registro, cruza listas, distingue subtotais de valores nulos, compara leituras vizinhas e localiza duplicatas. Quem já concluiu Q8 pode entrar direto em Q9 com o save antigo.

## Ovelhas Elétricas CTF

**Ovelhas Elétricas Security / CTF** aparece no menu desde o início. Complete as 18 salas da Vigília e vença o chefe do Farol para abrir o Quadro de Bandeiras. Depois, escolha a opção no menu ou digite `ctf` no mapa ou na lista de QUERIES. São nove desafios de segurança, em qualquer ordem. De C1 a C6, um lobo deixou uma `FLAG{...}` escondida entre flags falsas: você explora o esquema, explora uma função vulnerável a injeção de SQL, segue um crachá clonado, junta leituras órfãs e lê uma trilha de auditoria adulterada. De C7 a C9, na **Defesa do Rebanho**, você fecha a injeção, aplica privilégio mínimo e liga row level security.

Todo desafio de CTF roda na bancada descartável, com papel de privilégio mínimo e transação desfeita ao sair. Nada do que você cria ali toca o banco do jogo.

### Caderno SQL de Bolso

No modo Normal, digite `guia` no menu ou no mapa, ou `/guia` em uma sala. As 19 fichas trazem exemplos executáveis com `r`. Nas fichas 10–19, pressione `p` para resolver um exercício no PostgreSQL e ver o resultado da validação em dois conjuntos de dados. Use `/dados` para inspecionar as tabelas e `/dica` para uma pista. A prática fica disponível desde o menu inicial e roda separadamente das estatísticas da jornada.

| Fichas | Prática |
| --- | --- |
| 10–13 | `UNION`, `UNION ALL`, `INTERSECT` e `EXCEPT`, com duplicatas e ordenação |
| 14–15 | `DISTINCT` em várias colunas e padrões com `LIKE` e `ILIKE` |
| 16–18 | Subconsulta escalar, `EXISTS` e `NOT EXISTS`, `FULL OUTER JOIN` |
| 19 | `TIMESTAMP`, `TIMESTAMPTZ`, `AT TIME ZONE`, data local e o conceito de `Instant` |

A Bancada e o Caderno foram inspirados por *SQL Pocket Guide*, de Alice Zhao (4ª edição, O’Reilly Media, 2021), em especial pelos capítulos sobre tipos, funções, funções de janela e casos de uso. As consultas, os dados e as cenas foram escritos para o jogo.

## Controles

| Onde | Comando | O que faz |
| --- | --- | --- |
| Mapa | `w/a/s/d` e Enter, `e`, `proxima` | Anda, abre a sala ou vai ao próximo ponto da história. `w` e `s` mantêm a coluna |
| Mapa | `1`, `2`, `3`, `ir A 2`, `atlas` | Escolhe Vigília, Eco ou Aurora, vai a um desafio liberado ou consulta o mapa das lições |
| Mapa | `chefe` | Abre ou retoma o confronto do distrito selecionado |
| Mapa | `lobo` | Caça o lobo solto ou retoma a caçada em andamento |
| Mapa | `coliseu`, `conquistas` | Abre o coliseu dos sonhos, depois do sexto chefe, ou lista as conquistas |
| Mapa, menu e listas | `queries`, `ctf` | Abre a lista de QUERIES ou o Quadro de Bandeiras, depois da Vigília |
| Menu, mapa e QUERIES | `guia` | Abre o Caderno SQL de Bolso. Na sala, use `/guia` |
| Mapa e QUERIES | `m` | Redesenha o mapa (ou a lista de QUERIES) quando ele sair da tela |
| Console SQL | **↑/↓**, **Tab**, `/modo vi` | Revê o histórico, completa prefixos de comandos ou usa as teclas de edição do vi |
| Qualquer prompt | **Ctrl-C** | Descarta a linha, como no psql. Para encerrar, use `sair` no mapa ou `/sair` na sala |
| Sala | `/editar`, `/editar nvim`, `/editar nano` | Abre um rascunho no editor externo. Ao salvar e sair do editor, use `/rodar` para executá-lo |
| Sala | `/editor`, `/guardar`, `/rodar` | Abre o editor de rascunho SQL. Em `rascunho>`, cole um roteiro separado por ponto e vírgula e guarde ou execute |
| Sala | `/dados`, `/dados tudo`, `/conversar`, `/dica`, `/modelo` | Inspeciona as tabelas da missão (ou todas), ouve o personagem ou consulta uma pista ou solução |
| Sala | `/dica` de novo | A segunda pista mostra o formato da solução (`SELECT ___, ___ FROM ___;`) sem entregar os nomes |
| Sala | SQL em várias linhas | Uma instrução em aberto (`SELECT nome,`) continua no prompt `...>`. Termine com `;`, linha vazia ou `/rodar`. Ctrl-C descarta a instrução |
| Sala | `/preencher`, `/checar`, `/plano` | Usa campos guiados nas primeiras lições, verifica alterações no banco ou compara planos de índices |
| Jornada | `/salvar`, `/sair`, `continuar`, `estatisticas` | Grava ou retoma a jornada e abre o caderno de tentativas |

`/editar` respeita `VISUAL` e `EDITOR`, nessa ordem. Na ausência deles, procura Neovim, Vim, vi, Nano e Pico. `OVE_MODO=vi` liga o modo vi desde a abertura. Use `/voltar` para voltar ao mapa e `/menu` para voltar à estação.

O medidor combina técnica, formato e resultado nas consultas. Nos desafios que alteram o banco, ele indica o que já foi executado e, após `/checar`, quanto do estado e do roteiro já foi confirmado. **100% significa que o desafio foi validado pelo PostgreSQL.**

O laboratório recebe os resultados linha a linha. O orçamento de cada execução é de 25.000 linhas e 4 MiB estimados para seus valores e estruturas em memória. O jogo sinaliza o excesso e descarta o resultado parcial. A libpq ainda recebe uma linha inteira antes de o jogo conferir seu tamanho. Roteiros de alteração compartilham o orçamento entre os comandos do mesmo envio, que continuam sendo executados e salvos em ordem.

## Proteções do laboratório local

O jogo executa o SQL do jogador em um banco dedicado, com um papel sem privilégios administrativos. Missões de leitura aceitam uma instrução por envio, usam uma transação somente leitura e a encerram com `ROLLBACK`. A conexão começa com `statement_timeout` de 4 s, `lock_timeout` de 2 s e `work_mem` de 4 MiB.

O bootstrap e a atualização de papéis do Compose configuram `temp_file_limit` de 64 MiB por processo do PostgreSQL para as sessões de jogo. O limite vale para arquivos de execução, como os usados em ordenações, e o PostgreSQL contabiliza tabelas temporárias à parte. O Compose limita o PostgreSQL a 1 CPU e 512 MiB e o jogo a 1 CPU e 256 MiB. O jogo e o serviço de atualização de papéis rodam com usuários sem root e sem capacidades extras.

Nas missões que alteram o banco, você pode experimentar à vontade, inclusive com `DROP TABLE ... CASCADE`. Se uma tabela do início do desafio sumir, o jogo avisa que o rebanho se dispersou e indica `/reiniciar`, que restaura os dados (num chefe, o início do objetivo atual). O `/checar` não roda o teste de estado enquanto faltar alguma dessas tabelas.

O laboratório foi projetado para execução local. Uma implantação para receber SQL de usuários não confiáveis precisa separar a preparação da execução e isolar cada ambiente de treino.

## Progresso e estatísticas

A jornada é salva automaticamente. Ela guarda a sala e o grau selecionados, os rascunhos, o último envio e o histórico de comandos de cada bancada em andamento. Ao retomar uma bancada, o jogo recria os dados iniciais e reaplica a sequência SQL salva. Consultas contam uma tentativa por envio, e os exercícios de alteração contam uma por `/checar`. O caderno de estatísticas abre com os totais (envios, desafios resolvidos, acertos de primeira, erros do PostgreSQL e dicas), uma tabela por distrito com Vigília, Eco, Aurora, chefe e coliseu, e a contagem de conquistas. Digite `salas` para a tabela antiga sala por sala e `conquistas` para a lista completa.

**Novo jogo** escolhe a dificuldade e começa uma jornada separada a partir do prefácio. Use **Carregar jornada** para voltar a uma partida anterior. **Continuar** retoma a última selecionada. **Apagar save** remove a jornada ativa após a confirmação com `APAGAR`.

A primeira jornada fica em `.ovelhas-save`, e as adicionais ficam em `.ovelhas-save.jornadas/`. Defina `OVE_SAVE` para usar outro caminho base. O formato atual é `ovelhas-10`, que acrescenta uma linha com o grau do coliseu de cada chefe. Saves antigos mantêm as salas concluídas e o final escolhido. O caderno marca os primeiros acertos daquela versão como **legado**.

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

## Quick start in English

Run `OVE_LANG=en ./jogar.sh`, or choose **Idioma / Language → English** in the title menu. The campaign, objectives, dialogue and feedback are available in English. The English lessons use English SQL identifiers, example values and the `guard` role.

Choose **New game → Hard** for the story, mission objectives and direct SQL with PostgreSQL output. Use `talk` on the campaign map or `/talk` in a room to hear the dialogue again. The difficulty is saved with your journey.

Choose **New game → Nightmare** to add a reproducible procedural dataset to every query challenge. Type `review` at the station or on a map to revisit challenges scheduled from incorrect attempts.

Use **w/a/s/d** to move, **e** to enter and **↑/↓** to recall input. Inside a room, use `/help` for the available commands. In Normal mode, `/data` shows the schema and sample rows and `/hint` gives you a clue. A boss appears after every three Vigil rooms. Each cleared objective is saved, and you can resume a fight with `boss` on the map. Defeat the Lighthouse boss to open **Electric Sheep QUERIES**. Type `queries` on the map to enter the 15 advanced cases, or `ctf` for nine security challenges that run in disposable databases. After the sixth room, a wolf disguised as a sheep sneaks in every two Vigil rooms: type `wolf` on the map, find it with queries and lock it up with `/check`. The Pocket Workshop opens after Q8. Type `guide` at the station or on a map, or `/guide` in a room, to try examples in the SQL Pocket Notebook. Your saved journeys and language preference are picked up on the next launch.
