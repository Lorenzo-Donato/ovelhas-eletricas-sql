# Changelog

## Ciência dos Sonhos 3.0 · Narrativa dos chefes, Caderno SQL denso e limpeza do repositório

- Cada um dos seis chefes da Vigília ganhou introdução narrativa própria em português e inglês ligando a terceira sala do distrito ao confronto, e os textos `Entre distritos` deixaram de repetir o que as Memórias I–V acabaram de narrar.
- As 25 fichas do Caderno SQL (`guia` / `guide`) foram reescritas com tabelas explícitas em CTEs nomeadas (sem apelidos opacos de uma letra), explicações densas passo a passo e cobertura clara dos curingas `%` e `_` de `LIKE`/`ILIKE` em contraste com `?` em expressões regulares (`regexp_match` / `regexp_matches`).
- Atualização de versão em `CMakeLists.txt` para `3.0`, limpeza de referências defasadas em `README.md` e `docs/`, e adição de `__pycache__/` / `*.pyc` ao `.gitignore`.

## Ciência dos Sonhos 3.0 · QA de console nativo, sanitizers e pacotes

- O console nativo do Windows (`entrada_windows.cpp`) ganha proteção contra erros de conversão UTF-8/UTF-16, limite de buffer em colagens, atalhos `Ctrl-K` e `Ctrl-W`, substituição do byte literal BEL por `\a` e `SetConsoleOutputCP(CP_UTF8)` mesmo com entrada redirecionada.
- O workflow de testes passa a executar um job dedicado com AddressSanitizer e UndefinedBehaviorSanitizer (`ASan`/`UBSan` + `_GLIBCXX_ASSERTIONS`) contra PostgreSQL 17.
- Os smoke tests dos pacotes Windows (`jogar.cmd`) e Linux (`jogar.sh`) no workflow de release passam a executar a Sala A de ponta a ponta, validar a persistência do save na retomada e confirmar o encerramento limpo do PostgreSQL temporário.

## Ciência dos Sonhos 3.0 · Oficina de Modelos e recuperação em Cronos

- Gênesis ganha a Oficina de Modelos após o Arquivo de Íris, com três exercícios opcionais bilíngues: divisão na álgebra relacional, escolha de decomposição 3FN preservando dependências via chave estrangeira composta e desnormalização controlada sincronizada por trigger em `INSERT`, `UPDATE` e `DELETE`.
- Cronos ganha dois experimentos de recuperação com sessões reais do PostgreSQL: recuperação parcial de transação abortada (`23505`/`25P02`) com `SAVEPOINT` e `ROLLBACK TO`, e contraste entre durabilidade do `COMMIT` e rollback automático após encerramento abrupto da sessão (`pg_terminate_backend`).

## Ciência dos Sonhos 3.0 · Parser de sessão e retomada de roteiros

- O parser léxico, o prompt multilinha, o editor interno e o autocompletar passam a acompanhar alterações de `standard_conforming_strings` na sessão via `PQparameterStatus`, com testes reais para `standard_conforming_strings` e `backslash_quote`.
- Erros `57014` distinguem `statement_timeout` de cancelamento pelo usuário, além de explicações dedicadas para `22P06`, `22021`, `25001` e códigos de conexão/servidor (`08000`/`08003`/`08006`/`57P01`–`57P03`).
- A retomada de roteiros ignora falhas isoladas fora de transação no histórico, alerta efeitos parciais (inclusive com transação abortada) e informa honestamente quando o roteiro reaplicado usa funções voláteis (`random()`, relógio, UUID etc.) cujos valores podem variar entre execuções.

## Ciência dos Sonhos 3.0 · Limites do laboratório

- As bancadas de escrita fecham ao ultrapassar 64 MiB de armazenamento medido. Reabrir recupera o histórico anterior ao envio recusado.
- Os testes conferem permissões efetivas dos sete perfis. `db/guard.sql` desativa a criação e ampliação de objetos grandes para os papéis de treino.

## Ciência dos Sonhos 3.0 · Validação das rotas didáticas

- A suíte de terminal percorre os dois abrigos e os dois finais da Vigília em português e inglês, nos modos Normal, Difícil e Pesadelo. Também verifica os 54 sinais, QUERIES, Hidra, Coliseu e a Defesa do Rebanho.
- As lições de privilégio por coluna, savepoints e recursão ganharam exemplos e explicações nos dois idiomas.
- O terminal mantém os avisos do SQL do jogador na bancada. Avisos das sessões internas de preparação e validação deixam de aparecer fora do resultado.
- Os atalhos de QA preservam as capturas de lobos já registradas. Saves usados para testar o Coliseu podem ser reabertos preservando o progresso.

## Ciência dos Sonhos 3.0 · Páginas, recuperação e modelos de dados

- Leviatã mede páginas reais e pede a reconstrução de um arquivo a partir de um checkpoint e de um diário simplificado. Horizonte permanece disponível depois dos exercícios de índices.
- Horizonte ganha dois objetivos opcionais sobre documentos JSONB e um índice secundário para dados chave-valor. Os saves preservam o acesso a Apoteose.

## Ciência dos Sonhos 3.0 · Conciliação e defesa da recuperação

- Horizonte simula uma partição com dois escritores. Relógios vetoriais preservam as duas versões concorrentes até a resolução.
- Apoteose encerra com três decisões sobre quórum, ordem de versões e repetição segura. Saves antigos retomam a defesa depois dos objetivos já vencidos.

## Ciência dos Sonhos 3.0 · Modelagem e isolamento

- Dois experimentos opcionais com PostgreSQL comparam os quatro níveis de isolamento e repetem uma transação rejeitada com `40001`. Leviatã segue disponível após os quatro experimentos iniciais.
- A Cidade de Gênesis ensina o fecho de dependências compostas e valida regras que exigem vários atributos.
- O Arquivo de Íris ganha exercícios de BCNF, preservação de dependências e 5FN depois do Deus da Redundância.

## Ciência dos Sonhos 3.0 · Memórias da Vigília

- Chefes e lobos apresentam lições e exemplos bilíngues antes do objetivo no modo Normal. As dicas do Caderno mostram número e título das fichas sugeridas.
- O Caderno SQL aceita busca por termo ou número. A revisão de uma sala vencida pode mostrar o último envio e comparar seu esqueleto com o modelo.
- O mapa abre seis memórias da Vigília. A cena do Farol é exibida após a vitória contra o último chefe.

## Ciência dos Sonhos 3.0 · Cidade dos Sonhos

- Gênesis avança do Jardim à Cidade, ao Pântano, à Catedral e ao Deus da Redundância. Os objetivos trabalham fecho, chaves candidatas, decomposição e reconstrução de registros.
- Cronos executa quatro experimentos em duas sessões PostgreSQL, com rollback, snapshots, bloqueios e deadlocks. Leviatã acrescenta dois exercícios de B-tree e comparação de planos.
- Horizonte simula quórum, réplicas atrasadas e roteamento de chaves. Apoteose pede conciliação por quórum e recuperação idempotente, com a conquista Pastor da Eternidade. O formato `ovelhas-12` guarda o progresso e lê os saves anteriores.
- O Pasto, a Estação, o Farol e QUERIES ganham explicações e exemplos independentes. Os esqueletos preservam funções de tempo, regex e agregação. A quinta pista mostra o modelo quando a jornada permite.
- O CI propaga o código de saída do build e do CTest através de `tee`, para que uma falha interrompa a validação.

## Ciência dos Sonhos 3.0 · Gênesis — Jardim

- O Jardim abre no mapa após a Vigília com `genesis`. São dois objetivos bilíngues de modelagem. O jogador migra setores e baias, depois liga as ovelhas à baia pela chave composta. A checagem verifica as restrições e a reconstrução do livro de entrada.
- O save `ovelhas-11` guarda o próximo objetivo do Jardim. Saves legados abrem com o progresso original da Vigília e começam Gênesis pelo primeiro objetivo.

## Ciência dos Sonhos 3.0 · Pontes

- As fichas 23–25 do Caderno praticam filtros de junção externa, semijunção e relações muitos para muitos em português e inglês. A validação em dois conjuntos distingue linhas perdidas, correspondências duplicadas e equipes distintas com o mesmo nome.
- A Hidra Cartesiana abre após a Estação, pelo comando `pontes` ou `bridges`. São três objetivos sobre laudos, travessias sem aval e somas infladas. A luta segue a dificuldade da jornada e inclui um terceiro conjunto de dados no Pesadelo.

## Operação Didática · Eco A

- O Eco A ensina a ler uma view e apresenta um exemplo independente de soma e `DATE`. O objetivo indica `agenda_revisoes` e um erro de coluna pode indicar onde encontrá-la.
- `/dados` passa a reconhecer views. `/relacoes` lista o que pode ser consultado, `/esquema nome` mostra tipos, padrões e chaves, e `/dados nome` acrescenta uma amostra limitada.

## Ciência dos Sonhos 3.0 — Operações Vigia e Terminal

### Vigia · separação de privilégios ([ADR 0018](docs/adr/0018-separacao-de-papeis-e-isolamento-de-bancadas.md))

- O SQL do jogador deixou de rodar como `pastor`. Cada bancada reserva (por advisory lock) um papel executor próprio (`ovelhas_exec_1..16`; `ovelhas_sec_1..4` nas missões de DCL/RLS), e a validação nos datasets `_eco` e `_sonho` usa uma conexão separada (`ovelhas_val_1..16`) com acesso concedido e revogado a cada checagem. O `pastor` só prepara, restaura e limpa.
- O `/checar` abre uma conexão limpa com o papel executor (sem `pg_temp` nem `SET ROLE` herdados), e o `search_path` deixou de preceder `pg_catalog`, o que impedia sombrear funções e operadores internos.
- Consultas de catálogo usam parâmetros e `PQescapeIdentifier`. Bancadas têm perfil (`PerfilLaboratorio`), limite de 64 objetos e coleta de esquemas órfãos de sessões mortas, preservando as de sessões vivas.
- Correção de teste: `tests/campanha_postgres.cpp` não executava os 9 desafios de CTF apesar de imprimir 78/78.
- Novos testes: isolamento entre bancadas, negação de acesso a `_eco`/`_sonho`, defesa do validador contra funções falsas e tabelas temporárias, objetos do jogador sem privilégio de `pastor`, cota de objetos e limpeza de órfãos.

### Terminal

- Autocompletar contextual (tabelas, colunas, `apelido.coluna` e CTEs da bancada atual), desativado no Difícil e no Pesadelo e sem expor outros esquemas. Atalhos novos e do editor completam em PT/EN.
- Resultados: `""` distinto de `<NULL>`, duração por instrução, `/expandir` (`/expand`, `/x`) para registros verticais e `/mais` (`/more`) para paginar além das 12 linhas. Erros mostram a linha do SQL com `^` na posição reportada e novas explicações por SQLSTATE (divisão por zero, overflow, datas, serialização, deadlock, lock timeout, recursos, `DISTINCT`/`ORDER BY`, tipo indeterminado).
- Largura real de emojis no alinhamento, Unicode Tag neutralizado, operadores binários e casts no fim da linha mantêm a instrução aberta.

### Caderno SQL

- Fichas 21 (granularidade e fan-out) e 22 (chaves compostas e `USING`), com exemplos executáveis e exercícios em dois datasets; sondas negativas provam que soma inflada e `JOIN` por chave parcial são rejeitados.

### Verificação

- PostgreSQL 18.7 descartável, build nativo Windows (GCC, `-Wall -Wextra -Wpedantic`): `teste_jornada`, `teste_campanha`, `teste_chefes`, `teste_pesadelo` e `terminal_dificil.py`. `terminal_pty.py` depende de `pty` e não roda no Windows nativo; ficou para o CI Linux.
- `handoff-antigravity/` está no `.gitignore`.

## Ciência dos Sonhos 3.0 — prazo e cancelamento de SQL

- Um prazo monotônico de 12 segundos cobre o envio e a leitura da resposta de cada operação da libpq. Um roteiro compartilha esse prazo do começo ao fim, além do `statement_timeout` por comando do PostgreSQL.
- Ctrl+C durante SQL interrompe a execução e volta ao mapa. A libpq 17+ permite enviar o pedido de cancelamento sem bloquear. A bancada tenta limpar os esquemas quando a sessão responde e fecha a conexão quando não consegue recuperá-la.
- Envios interrompidos ficam fora do histórico, das tentativas e das vidas. Ao reabrir a bancada, o jogo recompõe os dados a partir dos envios registrados. A regressão cobre um roteiro que chegou a executar `COMMIT` antes de ser interrompido.
- Seis suítes CTest passaram no PostgreSQL 17.12 em Linux via WSL. No console nativo do Windows com PostgreSQL 18.7, Ctrl+C interrompeu um roteiro e a bancada voltou com o valor que estava salvo antes dele. O teste foi realizado com o servidor em um processo separado do console do jogo.
- A [ADR 0017](docs/adr/0017-prazo-e-cancelamento-da-bancada.md) registra o transporte, a compatibilidade com clientes mais antigos e a recuperação da bancada. O [plano 3.0](docs/roadmap-3.0.md) acompanha a separação de credenciais, o isolamento de datasets e a limpeza após perda total da conexão.

## Ciência dos Sonhos 3.0 — primeira etapa em desenvolvimento

- A sala N explica a finalidade de uma CTE e como conferir um resultado intermediário. A ficha 20 do Caderno SQL oferece um exemplo e uma prática com dois conjuntos de dados.
- `/entrada psql` e `/input psql` esperam um `;` fora de strings e comentários. `/entrada auto` e `/input auto` voltam ao envio automático. O histórico do Windows mantém as quebras de linha do SQL.
- A inicialização valida as associações de papéis do laboratório. O Compose limita processos por serviço, e a sessão encerra transações ociosas após cinco minutos na configuração inicial.
- A interface sanitiza conteúdo não confiável antes de exibi-lo. A bancada limita avisos por envio e abrevia diagnósticos extensos. A leitura do save limita cada campo SQL antes de carregar o conteúdo completo, preservando `ovelhas-10`.
- A suíte passou na linha de base. Adicionar a ficha 20 revelou um teste que dependia da última posição do Caderno para identificar a ficha de fusos. A regressão passa a selecionar a ficha pela técnica.
- A versão desta etapa passou nas seis suítes do PostgreSQL 17.12, em duas Vigílias automatizadas pelo terminal e em testes dirigidos do executável nativo Windows com PostgreSQL 18. O Compose descartável confirmou o teto de processos e a ausência de portas publicadas no banco.
- O [modelo de ameaças](docs/seguranca.md) delimita a execução local. A [matriz 3.0](docs/roadmap-3.0.md) registra os marcos, os critérios de aceite, os testes e a dependência de isolamento antes das novas campanhas.

| Área | Arquivos desta etapa |
| --- | --- |
| Raiz e documentação | `README.md`, `CHANGELOG.md`, `compose.yaml`, `docs/seguranca.md`, `docs/roadmap-3.0.md`, `docs/progressao-dificuldade.md`, `docs/adr/README.md` e ADRs 0004 e 0016 |
| `src/campanha/` | `guia_pratica.cpp`, `subsolo.cpp`, `ingles/subsolo.cpp` |
| `src/jogo/` e entrada do jogo | `encontro.cpp`, `guia.cpp`, `partida.hpp`, `sala.cpp`, `sala_acoes.cpp`, `sala_console.cpp`, `sala_console.hpp`, `src/main.cpp` |
| `src/motor/` e `src/sql/` | `formato.cpp`, `conexao.cpp`, `laboratorio.cpp`, `laboratorio.hpp`, `limites.hpp` |
| `src/terminal/` | `editor.cpp`, `entrada.cpp`, `entrada_windows.cpp`, `resultado.cpp`, `saida.cpp`, `terminal.hpp` |
| `tests/` | `campanha_postgres.cpp`, `jornada.cpp`, `pesadelo_postgres.cpp`, `terminal_pty.py` |

## Operação Aurora 2.4 — alterações em desenvolvimento

### Campanha e ensino

- **Sem rede** é concedida após as 18 salas e a vitória no Farol em Difícil ou Pesadelo. As conquistas continuam derivadas do progresso salvo.
- As pistas do modo Normal avançam por conceito, estratégia, dados e formato. Chefes e salas receberam explicações em português e inglês sobre ausência em junções, subconsultas, mudanças no banco e recursão. O Q8 agora orienta o jogador a testar cada parte do painel antes de combinar os resultados.
- Os Casos do Farol (Q1–Q8) e a Bancada de Bolso (Q9–Q15) abrem juntas e avançam em sequência dentro de cada trilha. A numeração e o progresso de saves anteriores são preservados.
- A Tesoura de Íris mostra a ocupação real das baias. As salas L e M exibem as cargas pendentes ou confirmadas. Os painéis funcionam em saídas sem cor e podem usar marcadores ASCII.

### Entrada e retomada

- Os comandos da interface ficam fora de uma instrução pendente ou do editor SQL, salvo quando fazem parte de texto SQL entre aspas ou de um comentário. Ctrl+C cancela a edição interna e mantém o rascunho salvo. O histórico mantém as quebras das instruções multilinha.
- Rascunhos idênticos já enviados em missões de alteração pedem uma repetição explícita com `/rodar de novo` ou `/run again`.
- A perda da conexão interrompe a bancada. Ao reabrir, o jogo recompõe o estado pelo histórico salvo. Um envio interrompido fica fora da contagem de tentativas e do replay. A leitura rejeita saves truncados, texto excedente em saves legados e bytes nulos no SQL persistido. O formato continua em `ovelhas-10`.

### Verificação e trabalho restante

- A linha de base e as regressões passaram nas seis suítes CTest com PostgreSQL 17.12 descartável. As regressões cobrem o requisito do Farol, perda de conexão e replay transacional, editor e `ROLLBACK`, isolamento na Aurora de L, movimentação das baias e as duas trilhas de QUERIES.
- Duas partidas automatizadas pelo terminal completaram a Vigília, cada uma com 18 salas, seis lobos e seis chefes. A partida Normal em inglês introduziu erros de sintaxe, `NULL`, agregação e direção da junção antes de corrigir as consultas. A partida Pesadelo em português passou pelo túnel, escolheu Acordar e concluiu também os quatro dossiês e os 15 desafios de QUERIES. A partida Normal seguiu pela crista e escolheu Escutar.
- A auditoria confirmou que os limites de resultados, o modo de leitura, os timeouts e os limites de CPU, memória e arquivos de execução já estavam na base. O motor cria esquemas com um papel compartilhado para treino local. O isolamento entre jogadores, a limpeza de esquemas após interrupção e os testes de restrição nos ambientes empacotados continuam pendentes.
- A revisão manual da curva das 54 missões, as visualizações de outras técnicas, o painel de evidências do blecaute e as melhorias restantes dos seis chefes e lobos ficaram em aberto. Também seguem pendentes as explicações após o CTF, as estatísticas do Coliseu, o perfil técnico, a revisão espaçada, a expansão do Caderno e a validação nativa em Windows.

### Arquivos alterados

| Diretório | Arquivos |
| --- | --- |
| Raiz e `docs/` | `CMakeLists.txt`, `README.md`, `CHANGELOG.md`, `docs/progressao-dificuldade.md` |
| `src/campanha/` | `arquivo.cpp`, `chefes.cpp`, `estacao.cpp`, `farol.cpp`, `modelo.hpp`, `oficina.cpp`, `pasto.cpp`, `subsolo.cpp`, `queries/revisao.cpp` |
| `src/campanha/ingles/` | `arquivo.cpp`, `estacao.cpp`, `farol.cpp`, `oficina.cpp`, `pasto.cpp`, `queries.cpp` |
| `src/jogo/` | `encontro.cpp`, `mapa_expansao.cpp`, `painel.cpp`, `painel.hpp`, `sala.cpp`, `sala_acoes.cpp`, `sala_acoes.hpp`, `sala_console.cpp`, `sala_console.hpp` |
| `src/motor/` | `bancada.cpp`, `bancada.hpp`, `conquistas.cpp`, `formato.cpp`, `jornada.cpp` |
| `src/sql/` | `laboratorio.cpp`, `laboratorio.hpp`, `lexico.hpp`, `tokenizacao.cpp` |
| `src/terminal/` | `editor.cpp`, `editor.hpp`, `entrada_windows.cpp` |
| `tests/` | `campanha_postgres.cpp`, `jornada.cpp`, `terminal_dificil.py`, `terminal_pty.py` |
