# Ovelhas Elétricas Sonham com SQL?

Às cinco da manhã, o sino congela no meio da primeira batida. Oito acorda com o som preso na lã e encontra o rebanho inteiro sonhando junto. Você assume o turno e segue com ela até o Farol. Nas tabelas estão os caminhos que ainda funcionam e as mensagens de quem quer acordar.

Um RPG de terminal em português e inglês, escrito em C++20, com PostgreSQL 17, **18 salas e 54 desafios na campanha**, além de **15 consultas de pós-jogo**. A primeira passagem por cada sala, **Vigília**, conta a história. Apure a técnica no **Eco** e encare o desafio de **Aurora** depois. Os dois graus extras de uma sala ficam disponíveis conforme você conclui o anterior.

## Jogar

Na pasta do jogo:

```sh
./jogar.sh
```

O pacote Linux inclui o jogo e o PostgreSQL 17.12. Requer Linux x86-64 com glibc 2.44 ou superior e zlib. O launcher cria um banco temporário em um socket local e o encerra ao sair. Use `./jogar.sh --sem-animacao` para desligar as animações. O pacote inclui as licenças de PostgreSQL, libedit e ncurses.

### A partir do código-fonte

```sh
docker compose run --build --rm jogo
```

O Docker Compose usa PostgreSQL 17, inclui Nano e Vim e salva a jornada no volume `progresso`. `docker compose down` para o banco sem remover o volume.

Para compilar sem Docker, instale Bash, CMake 3.18+, um compilador C++20, os headers de libedit e libpq e os binários do PostgreSQL 17+. Rode `./jogar.sh` como usuário comum. Se necessário, aponte `OVE_PG_BIN` para a pasta com `initdb`, `pg_ctl` e `psql`.

## Idioma

Use **Idioma / Language** no menu para escolher português ou inglês. A escolha fica salva para a próxima sessão. Também é possível iniciar diretamente com `OVE_LANG=en ./jogar.sh` ou `OVE_LANG=pt ./jogar.sh`. No modo inglês, o esquema e os valores de exemplo também são traduzidos. `baias(codigo, capacidade)` vira `pens(code, capacity)`, e `'pendente'` vira `'pending'`. Nos exercícios de permissões, use `guard`. Rascunhos guardados preservam o texto escrito pelo jogador.

## Modo difícil

Em **Novo jogo**, escolha **2. Difícil**. A dificuldade é gravada por jornada. Saves de versões anteriores abrem no modo **Normal**. Vigília, Eco, Aurora e QUERIES seguem a mesma progressão nos dois modos.

No Difícil, cada sala apresenta a fala do personagem e o objetivo da missão. Use `conversar` no mapa ou `/conversar` na sala para ouvir a fala de novo. Você escreve SQL diretamente e vê as linhas retornadas, os erros do PostgreSQL e se cumpriu o objetivo. Dicas, lições, modelos, Caderno SQL, prévias de tabelas, preenchimento guiado, comparação automática de planos, rascunhos e autocompletar ficam desativados, assim como a barra e os detalhes da validação. O histórico de linha, **Ctrl-C**, o mapa e os saves continuam disponíveis.

Consulte o esquema pelo próprio SQL quando precisar. As mudanças no banco continuam sendo validadas com `/checar`. Use `/reiniciar` para restaurar a bancada e tentar de novo.

## Modo Pesadelo

Em **Novo jogo**, escolha **3. Pesadelo**. As missões de consulta, incluindo QUERIES, conferem três conjuntos de dados. O mapa e o Eco usam os dados fixos, e um terceiro conjunto acrescenta casos gerados para a missão, como empates, `NULL`, duplicatas e tabelas sem linhas. A semente fica gravada na jornada e aparece nas estatísticas. Reabrir ou reiniciar a sala reproduz o mesmo conjunto. O Pesadelo usa os controles do Difícil. Missões de alteração mantêm a verificação de estado com `/checar`.

## Ovelhas Elétricas QUERIES

Concluir as 18 lições de **Vigília** abre o Arquivo de Ecos. Digite `queries` no mapa ou escolha **Ovelhas Elétricas QUERIES** no menu. Eco e Aurora continuam como desafios opcionais da campanha. Saves que já concluíram a Vigília recebem acesso direto à expansão.

São oito casos baseados nos padrões de consulta do DISCO, com esquema e dados fictícios do Farol. Você monta um feed com visibilidade e paginação por cursor, agrega interações em lote, recomenda ovelhas por interesses, atravessa amizades de segundo grau, organiza revisões e mede cotas diárias. O caso final combina pré-agregação e `LEFT JOIN LATERAL` para reunir o painel em uma consulta. Esses casos vão de Q1 a Q8 e têm progresso próprio dentro da jornada.

### Bancada de Bolso

Ao concluir Q8, Íris abre uma gaveta com sete recados que o Farol não conseguiu ler. De Q9 a Q15, você recupera etiquetas com expressões regulares, calcula taxas sem perder precisão, preenche horas sem registro, cruza listas, distingue subtotais de valores nulos, compara leituras vizinhas e localiza duplicatas. Quem já concluiu Q8 pode entrar direto em Q9 com o save antigo.

### Caderno SQL de Bolso

Digite `guia` no menu ou no mapa, ou `/guia` em uma sala. As nove fichas explicam, entre outros temas, quando usar `WHERE` e `HAVING`, o que cada `COUNT` conta, e por que a posição de um filtro altera o resultado de um `LEFT JOIN`. Escolha uma ficha e pressione `r` para rodar o exemplo no PostgreSQL. Os exemplos usam seus próprios dados e não contam nas estatísticas da jornada.

A Bancada e o Caderno foram inspirados por *SQL Pocket Guide*, de Alice Zhao (4ª edição, O’Reilly Media, 2021), em especial pelos capítulos sobre tipos, funções, funções de janela e casos de uso. As consultas, os dados e as cenas foram escritos para o jogo.

## Controles

| Onde | Comando | O que faz |
| --- | --- | --- |
| Mapa | `w/a/s/d` e Enter, `e`, `proxima` | Anda, abre a sala ou vai ao próximo ponto da história. `w` e `s` mantêm a coluna |
| Mapa | `1`, `2`, `3`, `ir A 2`, `atlas` | Escolhe Vigília, Eco ou Aurora, vai a um desafio liberado ou consulta o mapa das lições |
| Menu, mapa e QUERIES | `guia` | Abre o Caderno SQL de Bolso. Na sala, use `/guia` |
| Mapa e QUERIES | `m` | Redesenha o mapa (ou a lista de QUERIES) quando ele sair da tela |
| Console SQL | **↑/↓**, **Tab**, `/modo vi` | Revê o histórico, completa prefixos de comandos ou usa as teclas de edição do vi |
| Qualquer prompt | **Ctrl-C** | Descarta a linha, como no psql. Para encerrar, use `sair` no mapa ou `/sair` na sala |
| Sala | `/editar`, `/editar nvim`, `/editar nano` | Abre um rascunho no editor externo. Ao salvar e sair do editor, use `/rodar` para executá-lo |
| Sala | `/editor`, `/guardar`, `/rodar` | Edita em várias linhas dentro do jogo, guarda ou envia o rascunho |
| Sala | `/dados`, `/dados tudo`, `/conversar`, `/dica`, `/modelo` | Inspeciona as tabelas da missão (ou todas), ouve o personagem ou consulta uma pista ou solução |
| Sala | `/dica` de novo | A segunda pista mostra o formato da solução (`SELECT ___, ___ FROM ___;`) sem entregar os nomes |
| Sala | SQL em várias linhas | Uma instrução em aberto (`SELECT nome,`) continua no prompt `...>` até o `;` ou uma linha vazia; Ctrl-C descarta tudo |
| Sala | `/preencher`, `/checar`, `/plano` | Usa campos guiados nas primeiras lições, verifica alterações no banco ou compara planos de índices |
| Jornada | `/salvar`, `/sair`, `continuar`, `estatisticas` | Grava ou retoma a jornada e abre o caderno de tentativas |

`/editar` respeita `VISUAL` e `EDITOR`, nessa ordem. Na ausência deles, procura Neovim, Vim, vi, Nano e Pico. `OVE_MODO=vi` liga o modo vi desde a abertura. Use `/voltar` para voltar ao mapa e `/menu` para voltar à estação.

O medidor combina técnica, formato e resultado nas consultas. Nos desafios que alteram o banco, ele indica o que já foi executado e, após `/checar`, quanto do estado e do roteiro já foi confirmado. **100% significa que o desafio foi validado pelo PostgreSQL.**

O laboratório recebe os resultados linha a linha. O orçamento de cada execução é de 25.000 linhas e 4 MiB estimados para seus valores e estruturas em memória. O jogo sinaliza o excesso e descarta o resultado parcial. A libpq ainda recebe uma linha inteira antes de o jogo conferir seu tamanho. Roteiros de alteração compartilham o orçamento entre os comandos do mesmo envio, que continuam sendo executados e salvos em ordem.

## Progresso e estatísticas

A jornada é salva automaticamente. Ela guarda a sala e o grau selecionados, os rascunhos, o último envio e o histórico de comandos de cada bancada em andamento. Ao retomar uma bancada, o jogo recria os dados iniciais e reaplica a sequência SQL salva. Consultas contam uma tentativa por envio, e os exercícios de alteração contam uma por `/checar`. O menu de estatísticas detalha envios, erros do PostgreSQL, dicas e tentativas até o primeiro acerto.

**Novo jogo** escolhe a dificuldade e começa uma jornada separada a partir do prefácio. Use **Carregar jornada** para voltar a uma partida anterior. **Continuar** retoma a última selecionada. **Apagar save** remove a jornada ativa após a confirmação com `APAGAR`.

A primeira jornada fica em `.ovelhas-save`, e as adicionais ficam em `.ovelhas-save.jornadas/`. Defina `OVE_SAVE` para usar outro caminho base. Saves antigos mantêm as salas concluídas e o final escolhido. O caderno marca os primeiros acertos daquela versão como **legado**.

### Revisão espaçada

Digite `revisao` no menu, no mapa ou em QUERIES. Quando uma tentativa falha, o desafio entra na fila para o dia seguinte. Ao acertar uma revisão disponível, o próximo intervalo passa para 3, 7, 14 e 30 dias até completar o ciclo. Um novo erro reinicia o intervalo. A fila também aproveita tentativas erradas registradas pelos saves mais antigos.

## A rota até o Farol

| Distrito | O que você pratica |
| --- | --- |
| Pasto de Espera | Projeção, `CASE`, filtros, ordenação, empates, `NULL`, `COALESCE` e `NULLIF` |
| Estação das Pontes | Joins, autojunção, junção externa, anti-join, agregações e `FILTER` |
| Oficina de Lã | Chaves, `CHECK`, `DEFAULT`, colunas geradas, `CASCADE`, validação de constraints e DML |
| Arquivo do Vigia | Upsert condicional, privilégios por coluna, views, transações e isolamento |
| Subsolo da Hora | Savepoints, CTEs em etapas, classificação e janelas móveis |
| Farol dos Sonhos | Índices compostos, de cobertura, parciais e por expressão, `EXPLAIN` e recursão com ciclos |

## Estrutura e testes

`src/campanha` contém os dados e o roteiro de cada distrito e de QUERIES. `src/i18n` mantém o idioma e as mensagens de validação. `src/sql` executa e valida SQL; `src/motor` governa o progresso, a bancada e a persistência. `src/terminal` trata entrada, edição e apresentação. `src/jogo` conecta esses módulos nas telas do jogo.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

O teste da jornada roda localmente. Para incluir as 69 soluções nos dois idiomas e, em Unix com Python 3, o teste de teclado em um pseudoterminal, defina `OVE_TEST_DB` com a conexão de um banco descartável preparado por `bootstrap.sql`. O launcher e o Compose preparam o papel `guard`. Em um banco de treino existente configurado diretamente com `OVE_DB`, aplique `db/guard.sql` com a conta administradora.

## Quick start in English

Run `OVE_LANG=en ./jogar.sh`, or choose **Idioma / Language → English** in the title menu. The campaign, objectives, dialogue and feedback are available in English. The English lessons use English SQL identifiers, example values and the `guard` role.

Choose **New game → Hard** for the story, mission objectives and direct SQL with PostgreSQL output. Use `talk` on the campaign map or `/talk` in a room to hear the dialogue again. The difficulty is saved with your journey.

Choose **New game → Nightmare** to add a reproducible procedural dataset to every query challenge. Type `review` at the station or on a map to revisit challenges scheduled from incorrect attempts.

Use **w/a/s/d** to move, **e** to enter and **↑/↓** to recall input. Inside a room, use `/help` for the available commands. In Normal mode, `/data` shows the schema and sample rows and `/hint` gives you a clue. Complete the 18 Vigil lessons to open **Electric Sheep QUERIES**. Type `queries` on the map to enter the 15 advanced cases. The Pocket Workshop opens after Q8. Type `guide` at the station or on a map, or `/guide` in a room, to try examples in the SQL Pocket Notebook. Your saved journeys and language preference are picked up on the next launch.
