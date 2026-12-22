# Changelog

Todas as mudanças relevantes de **Ovelhas Elétricas Sonham com SQL?** ficam registradas aqui.

## [Não lançado]

## [4.1.3] — 2026-12-22 (E Faísca no desktop e Android)

- Em *Uma caixa para a antena*, os conjuntos alternativo e procedural agora incluem peças RX da Brisa. A missão rejeita consultas que excluem a Cobre e acabam incluindo peças de outros fornecedores além da Lume.
- Um teste de regressão verifica o motivo da rejeição em português e inglês. O conjunto principal permanece igual.
- A curadoria de H Pulso agora mostra as médias do conjunto alternativo com a nova peça.

## [4.1.2] — 2026-12-22 (Estabilização no desktop e Android)

- A bancada preserva o roteiro aprovado completo, com até 384 KiB de comandos mais os separadores. O formato de save continua sendo `ovelhas-17` e mantém a leitura dos saves anteriores.
- A Oficina varia e compartilha tarifas entre categorias nos conjuntos alternativo e procedural. D Pulso e E Faísca agora rejeitam o uso de `tarifa = 3` para identificar a categoria RX.
- A matriz de testes das 90 missões exige o motivo exato de cada rejeição, inclusive com o terceiro conjunto de dados ativo.
- A documentação de progressão e os exemplos de médias da curadoria foram corrigidos.

## [4.1.1] — 2026-12-22 (Estabilização de Validação, `/explicacao` e Persistência)

### `/explicacao` e Persistência (`ovelhas-17`)
- **Separação entre `ultimoEnvio` e `solucaoAprovada`:** a última solução aprovada só é gravada após vitória (em consultas no `BancadaSql::enviar` e em missões de alteração no `BancadaSql::checar`, preservando o roteiro completo vencedor). Tentativas incorretas posteriores não sobrescrevem nem são apresentadas como solução válida em `/explicacao`.
- **Formato de save `ovelhas-17` retrocompatível:** persiste `solucaoAprovada` em bloco `solucoes` validado (rejeitando soluções injetadas em salas não vencidas) mantendo leitura integral de `ovelhas-1` até `ovelhas-16`.

### Auditoria dos Datasets Adversariais (56 Missões de Consulta)
- **Desacoplamento de prefixo e categoria na Oficina (`D Pulso`, `E Faísca`, `oficinaAlternativa` e `oficinaProcedural`):** peças da categoria `TX` passaram a incluir prefixo `RX` (`RX909`, `RX404`) e peças `RX` usam prefixos distintos (`KP208X`, `MD412`, `LT305`), impedindo que `codigo LIKE 'RX%'` passe por coincidência.
- **Limites exatos, empates e `''` adicionais:** corrigidos `B Eco` (restaurado `outroRebanho` com fronteiras `40`, `94`, `95` e empate em `94`), `C Vigília` (`sonho = ''`), `F Eco` (`SUM(carga) = 100`), `M Pulso` (`AVG(carga) = 73.0` exato), `N Eco` (setor com soma acordada exata `100` e setor com dormindo elevando total) e `O Vigília`/`O Eco` (empates intrassetoriais `94` e `81` com ordem de `id` inversa ao `nome`).

### Matriz Negativa 90/90 e Progressão
- **Cobertura completa de todas as 90 missões (`tests/negativos_postgres.cpp`):** expandida de 44 para **90/90 missões** em português e inglês (+ procedural nas 56 consultas), com classificação explícita de rejeição (`generalizacaoOculta`, `resultadoIncorreto`, `tecnicaAusente`, `estadoIncorreto` e `erroSql`) — **292 execuções alternativas aceitas** e **624 incorretas rejeitadas** (184 por generalização oculta).
- **Preferência do jogador experiente respeitada (`src/jogo/sala.cpp`):** quem iniciou pelo perfil 3 (*Já conheço SQL*) ou avançou direto pela Vigília sem passar por Faísca/Pulso segue para a **Vigília** na sala seguinte em vez de ser redirecionado automaticamente para Faísca.
- **Transições pedagógicas nas salas G, H, M e R:** adicionadas pontes didáticas bilíngues (PT/EN) entre Pulso e Vigília e exemplos/explicações de modelo em `G Vigília`, `H Vigília`, `M Vigília` e `R Vigília`.
- **Documentação atualizada:** `README.md` e `docs/curadoria-beecrowd.md` atualizados com a matriz exata de dificuldades (`/dados`, `/esquema`, `/tabelas` e `/guia` em todas), controles dos 5 graus (90 desafios) e formato `ovelhas-17`.

## [4.1.0] — 2026-12-21 (Estabilização Pedagógica e Validação Adversarial)

### Validação Semântica, Datasets e Testes Negativos
- **Datasets adversariais para toda a campanha de 90 desafios:** eliminadas brechas que permitiam respostas dependentes de dados visíveis em `D Faísca` (`fornecedor_id = 1`), `D Pulso` (`categoria_id = 1`), `E Faísca` (IDs fixos), `F Pulso` (exclusão do grupo `NULL`), `M Pulso` (média fixa), `P Faísca` (exclusão do limite inferior `40`) e `A Aurora` (`carga > 80`).
- **Gerador procedural da Oficina refeito (`oficinaProcedural`):** passa a embaralhar determinísticamente por semente IDs não sequenciais de fornecedores e categorias, mantendo fronteiras (`79`, `80`, `81`), fornecedor/categoria sem peças e divisão não exata.
- **Nova suíte `negativos_postgres` (`tests/negativos_postgres.cpp`):** cobre todos os 36 exercícios Faísca/Pulso em PT e EN (conjuntos principal, alternativo e procedural) mais amostra de Vigília/Eco/Aurora, validando **160 execuções alternativas aceitas** e **320 execuções incorretas/incompletas rejeitadas**.

### Pedagogia, `/etapas` e Diagnósticos
- **Analisador `/etapas` reescrito (`src/sql/etapas.cpp`):** passa a reutilizar o léxico PostgreSQL completo tratando `IS [NOT] DISTINCT FROM`, `UNION` / `UNION ALL` / `INTERSECT` / `EXCEPT`, `WITH` / `WITH RECURSIVE`, `DISTINCT ON`, `OFFSET` / `LIMIT` / `FETCH`, `CASE`, funções de janela `OVER`, comentários aninhados, identificadores delimitados e dollar-quoted strings, com mensagens honestas de limitação para instruções não suportadas.
- **Dicas progressivas em 5 níveis realmente distintos:** todos os 36 exercícios Faísca/Pulso agora possuem Nível 1 (Conceito), Nível 2 (Estratégia), Nível 3 (Estrutura), Nível 4 (Esqueleto) e Nível 5 (Modelo comentado) distintos em PT e EN. Mensagem do modo Difícil corrigida para *"1 dica conceitual por exercício"*.
- **Curva de aprendizagem reorganizada (`Faísca → Pulso → Vigília`):** eliminada a inversão da Sala K (agora `CASE` → `GRANT SELECT` preparando `GRANT/REVOKE`), o salto da Sala I (`INSERT` → `UPDATE/DELETE` antes de `I Vigília`, e `ON CONFLICT DO NOTHING` em `J Pulso`), e os saltos das Salas E, H, L, P e Q (agora com índice B-tree parcial em `Q Pulso`).
- **Contraexemplos concretos e diagnósticos aprimorados:** `validacao.cpp` e `linhas.cpp` agora exibem exemplos concretos enxutos no modo Normal (sem expor os conjuntos ocultos inteiros e respeitando restrições em Difícil/Pesadelo), detectam `= NULL`, mistura `AND`/`OR` sem parênteses e divergência de valores com contagem igual.
- **Explicações personalizadas pós-vitória (`/explicacao`):** análise local e determinística da consulta realmente enviada pelo jogador, valorizando estratégias alternativas equivalentes sem afirmações infundadas de performance.
- **Documentação de rastreabilidade:** criada [`docs/curadoria-beecrowd.md`](docs/curadoria-beecrowd.md) mapeando todas as 14 referências pedagógicas do Beecrowd.

### Acessibilidade, Exploração Persistente e Paridade Mobile
- **Prólogo adaptativo na primeira execução:** escolha explícita entre `[1] Nunca usei um terminal`, `[2] Conheço terminal, mas nunca estudei SQL` e `[3] Já conheço SQL`, com trilha completa (10 passos) ou direta ao SQL (7 passos), dataset alternativo realmente distinto e ensino explícito de prompt, comandos `/` vs SQL, `/voltar` e `/salvar`.
- **Exploração persistente e Diário de Segredos (`ovelhas-16`):** contratos opcionais dos 6 distritos agora são persistidos no save (retrocompatível com `ovelhas-1` a `ovelhas-15`), com contador `segredos X/6`, marca `★` nos distritos do mapa, comando `diario` (`journal`), reações exclusivas dos personagens em `conversar` e replay sem duplicação de recompensas.
- **Android (`mobile-v4.1.0`):** botões táteis para o onboarding de 3 perfis, bloqueio visual de contratos fechados, botão `★ Diário` no mapa e na tela de exploração, chips `ON CONFLICT`, `DO NOTHING`, `GRANT SELECT` e `IS DISTINCT FROM`, além de novos testes unitários JVM em `ScreenAndInputTest.kt`.

## [4.0.0] — 2026-12-21 (Sonhos Mais Profundos)

### Campanha e Pedagogia (Desktop e Mobile)
- **Expansão de 3 para 5 graus por sala (54 → 90 desafios de campanha):** cada uma das 18 salas agora oferece **Faísca (1)**, **Pulso (2)**, **Vigília (3)**, **Eco (4)** e **Aurora (5)**, somando **36 novos exercícios** bilíngues (PT/EN) — incluindo 14 adaptações inéditas inspiradas na curadoria pedagógica de exercícios clássicos (LENGTH, AVG/ROUND, JOIN com filtros, CASE, concatenação, porcentagem, SUBSTRING, média ponderada, SUM por categoria, agrupamento composto e bonificações) e 22 desafios de aprofundamento progressivo (`SELECT *`, projeção, `WHERE`, `IS NULL`, `LEFT JOIN`, granularidade de `GROUP BY`, `HAVING`, `DISTINCT`, precedência `AND/OR`, `ON CONFLICT`, transações, subconsultas, CTEs, `ROW_NUMBER`, `CREATE INDEX` e auto-junção).
- **Prólogo opcional para iniciantes (*Antes do Primeiro Sonho*):** tutorial interativo de 10 passos curtos (acessível por `passos` / `steps` no menu e pulável a qualquer instante) cobrindo o que é um terminal, como executar comandos, tabelas/linhas/colunas, `/dados`, primeiro `SELECT`, escolha de colunas, leitura de resultados, correção de erros no PostgreSQL e primeira missão independente.
- **Inspeção de dados e nova matriz de dificuldades:** `/dados`, `/esquema`, `/tabelas` (`/relacoes`) e o Caderno SQL (`guia` / `/guia`) funcionam em Normal, Difícil e Pesadelo. `/dados <tabela> [pagina]` agora informa a quantidade exata de registros e pagina tabelas maiores. No Difícil há 1 dica conceitual por sala e feedback parcial por critérios (sem `/modelo` nem spoilers); no Pesadelo permanecem zero dicas, feedback reduzido e dados procedurais.
- **Descoberta visual de tabelas e chaves:** ao entrar numa sala, o bloco *Banco desta sala* destaca automaticamente tabelas, colunas, chaves primárias (`[PK]`) e chaves estrangeiras (`[FK->tabela]`), acompanhado do lembrete permanente de `/dados`, `/esquema` e `/tabelas`.
- **Feedback parcial explicável, contraexemplos e `/etapas`:** abaixo da barra de progresso, tentativas incompletas exibem o checklist real do validador (`[ok]` / `[ x]`). Quando uma consulta acerta apenas nos dados visíveis (caso da Sala B), o validador apresenta um contraexemplo concreto no conjunto oculto. O novo comando `/etapas` (`/steps`) exibe o fluxo lógico da consulta (`FROM` → `WHERE` → `GROUP BY` → `HAVING` → `ORDER BY` → `LIMIT`) com prévia real das linhas intermediárias antes do agrupamento.
- **Diagnóstico de granularidade em `GROUP BY` e sugestões traduzidas:** `GROUP BY` excessivamente específico dispara diagnóstico pedagógico perguntando o que cada linha representa; a Ficha 1 do Caderno SQL e as salas de agregação reforçam o conceito; sugestões de colunas parecidas (`setores_id` → `setor_id`) agora aparecem em português mesmo quando o PostgreSQL emite `HINT:` em inglês.
- **Exploração do Pasto, reações das ovelhas e consequências no mundo:** novo comando `explorar` (`explore`) no mapa com 6 contratos opcionais fora da trilha principal (1 por distrito) que destravam diálogos extras e segredos das ovelhas; contador de *postes acesos* no mapa e nova animação ASCII da ovelha comemorando no primeiro sinal restaurado e ao completar os 5 graus de uma sala.
- **Diagnóstico automático de dependências:** adicionadas as opções `ovelhas --diagnostico` (`--doctor`) e `./jogar.sh --diagnostico` para verificar PostgreSQL, papéis, compilador e pasta de saves em qualquer máquina.
- **Experiência de saves reformulada:** `[1] Continuar` em destaque no menu, criação explícita de nova jornada separada sem sobrescrever saves anteriores, lista de `Carregar jornada` exibindo dificuldade, sala/grau atual, progresso (`X/18 história · Y/90 sinais`) e data/hora da última sessão, e confirmação detalhada ao apagar um save.
- **Compatibilidade total de saves (`ovelhas-15`):** saves antigos (`ovelhas-1` a `ovelhas-14`) continuam carregando intactos com migração automática para os 5 graus.
- **Renderização limpa:** corrigidas quebras de linha `\n` exibidas literalmente nas mensagens de pendência do validador; fase de CTF preservada integralmente.

### Android (`mobile-v4.0.0`)
- Seletor tátil de 5 graus no mapa (`1 Faísca` a `5 Aurora` / `1 Spark` a `5 Dawn`), botão `🧭 Explorar` no deck do mapa e folha de comandos atualizada com `passos`, `explorar`, `/tabelas` e `/etapas`.
- Parser de contexto atualizado para os cabeçalhos dos 5 graus, novas telas de prólogo/saves/exploração e assinaturas de esquema com `[PK]` e `[FK->tabela]`.
- Novos chips táteis (`||`, `SUBSTRING(`, `/tabelas`, `/etapas`) na bancada SQL para que todos os 90 desafios da 4.0 sejam jogáveis só com toques.
- Atalhos rápidos do menu localizados em português e inglês.

## [3.2.1] — 2026-12-12

### Windows
- Corrige os acentos no console aberto pelo `jogar.cmd` e pelo executável do pacote.
- O empacotamento agora testa a arte, os acentos e a digitação em um console interativo com a página de código inicial 850.

## [3.2.0] — 2026-12-09 (Operação Bancada Tátil)

### Android
- Tela dupla no estilo 3DS: a cena fica em cima e a bancada tátil embaixo, com o campo da consulta acima das peças, como num teclado de celular. O teclado do sistema não abre mais a cada toque no campo, só pelo botão ⌨ ABC. Com ele aberto, a bancada recolhe e o visor some para a cena continuar à vista.
- Texto revelado aos poucos: uma cena ou resposta maior que 40% da tela aparece a partir do começo dela, de cima para baixo, e para com ▼ a cada tela cheia. Um toque na cena completa a página ou segue para a próxima. Um comando novo ou arrastar o dedo mostra tudo. O botão ▶ / ▶▶ / ⏭ no topo troca a velocidade, e a escolha fica salva.
- Fileira do próximo passo: depois de FROM e JOIN vêm as tabelas da sala, depois da tabela vem o apelido (`AS s`), depois do JOIN vem `ON` com as colunas de cada apelido, e uma coluna qualificada ganha o apelido pronto (`s.nome` → `AS setores_nome`). `s.` completa só as colunas da tabela de `s`. Nada disso monta a condição, o filtro ou a consulta.
- Teclado numérico próprio (aba 123), que abre sozinho depois de `=`, `>`, `<`, `LIMIT`, `OFFSET` e `BETWEEN`.
- O leitor de contexto liga cada coluna à sua tabela (assinaturas `tabela(a, b)` e fichas `[TABELA]` do `/dados`) e guarda os nomes em snake_case citados na cena como candidatos a apelido.
- A bancada (`SqlBench`), os chips (`ChipRows`), o teclado numérico, o assistente (`SqlAssist`) e a revelação (`SceneReveal`) saíram da `MainActivity`, que caiu de 1616 para 1482 linhas.
- Jogável sem digitar: telas com `[1] [2] [3]`, perguntas `s/N`, confirmações como `Digite APAGAR`, a escolha de dificuldade, as memórias, o coliseu e o idioma viram botões. Opções trancadas aparecem apagadas, e o Enter ganha o nome do que faz (↵ Normal, ↵ Pular, ↵ Voltar). Campos de texto livre ficam com ⌨ Escrever.
- Painel da consulta embaixo da cena: a SQL em montagem aparece formatada (uma cláusula por linha, AND/OR recuados, subconsultas e CTEs indentadas, palavras-chave em maiúsculas) e colorida com as cores das peças. Mostra o cursor ▏, destaca o par de parênteses em volta dele e avisa o que falta fechar (`falta 1 ) · COALESCE( )`, `texto aberto`, `✓ pronta`). O campo continua como foi digitado: o painel só lê. Dá para desligá-lo nos ajustes.
- Parênteses e aspas se fecham sozinhos: `COALESCE(` entra como `COALESCE()` com o cursor no meio, e tocar `⇥ )` ou digitar `)` passa por cima do fechamento. Apagar um par vazio leva os dois. No envio, aspas e parênteses esquecidos são completados.
- Assistente mais esperto: entende CTEs (sugere nomes para a etapa e depois lê as colunas dela), subconsultas com o escopo da consulta de fora, argumentos de funções (COALESCE pede o rótulo depois da vírgula, COUNT oferece `*`), `OVER (...)`, `CAST ... AS` e literais. Os textos entre aspas da cena viram peças (`'sem registro'`), e um literal começado é completado. Antes do FROM, colunas com o apelido que virá depois (`o.nome`, `s.nome`). Depois de uma condição completa vêm `AND`, `GROUP BY` e `;`.
- O `/preencher` abre a bancada SQL em cada campo, com o começo da consulta já considerado pelo assistente.
- Sprites nas lutas: chefes, lobos, Devorador, Cronos, Leviatã, Horizonte e o Pastor Eterno ficam no visor durante todo o confronto, que cresce enquanto a luta dura.
- Ajustes (⚙): alvos de toque Normal, Grande (48 dp) ou Enorme (56 dp); teclado numérico automático liga e desliga; assistência completa, só palavras ou desligada; fechar parênteses e aspas sozinho liga e desliga. A escolha fica salva.
- As setas ▼ da tela de cima só aparecem com texto de fato abaixo: "▼ agora" some ao chegar no fim, inclusive quando a tela cresce e o texto passa a caber, e a revelação não para mais com ▼ quando faltam só uma ou duas linhas. Arrastar a cena durante a revelação mostra tudo, mesmo já no pé da tela.
- Botão ⌫ para apagar um caractere, ao lado do ⌫ Palavra.
- Testes de fluxo completo da bancada: consultas de sala (COALESCE, LEFT JOIN, CTE, subconsulta, `/preencher`) montadas só com toques nas peças sugeridas.
- As fileiras de contexto (`ContextDeck`), a leitura do campo (`InputModel`), os ajustes (`UiSettings`, `SettingsDialog`) e as escolhas (`Choices`) saíram da `MainActivity`, que caiu para 1251 linhas.

### Arquitetura
- O motor avisa o app pelo terminal com eventos OSC 7770 (prompt, cena, fragmento do `/preencher` e retrato), só quando `OVE_EVENTOS=1` (ADR 0021). O desktop não recebe nada.

### Jogo
- A Memória V acontece depois da derrota do Relojoeiro: o pêndulo para, o sino toca uma vez e Faísca apaga as marcas de giz. Antes ela narrava a subida como se a luta ainda viesse.
- O Relojoeiro abre com Faísca encontrando as marcas de giz que Oito deixou na escada, que ela de fato riscou no começo do Subsolo. Uma sala do Subsolo troca «o primeiro lugar na Oficina» por «o primeiro lugar na fila de recarga».

## [3.1.0] — 2026-12-09 (Operação Sonho Lúcido)

### Android
- A tela do celular fica presa no fim: a área de rolagem não pula mais para o topo quando o terminal ganha foco, e só o dedo do jogador a tira de lá. A barra das páginas de cena mostra voltar, seguir, pular e o número da página.
- Corrida no ciclo de vida do PostgreSQL embarcado corrigida: um `stop()` atrasado da Activity anterior não derruba mais o cluster da nova (causa do smoke do emulador falhando).
- Importação de backup interrompida pelo sistema é desfeita na abertura seguinte, devolvendo a jornada anterior.
- Sprites em pixel art da Oito e dos chefes no visor, tabuleiro tátil do mapa e páginas de cena com deslizar.
- A tela segue o fim só enquanto o jogador está lá; chips novos (ASC, OFFSET, DML, DDL, funções e janelas) e vírgula colada à palavra.
- O workflow Android roda em qualquer mudança do motor compartilhado (`src/**`, `db/**`, `bootstrap.sql`).

### Arquitetura
- Painéis HTML de arquitetura e de progresso (`docs/painel/`), gerados por `ferramentas/painel/gerar.py`, e fitness tests de arquitetura no ctest (teste `arquitetura`, ADR 0019).
- Camada `src/nucleo` para os cabeçalhos de vocabulário, eliminando 16 inclusões no sentido errado e dois ciclos entre módulos.
- As quatro maiores god functions foram desmontadas: `analisarPrefixo`, `aplicarSegredo`, `abrirBancadaLivreCronos` e `abrirDevorador`.

### Jogo
- Cenas longas em páginas (`‹ 1/3 ›`): o prefácio e as memórias dos distritos avançam com Enter ou `>`, voltam com `<` e aceitam `pular`. Sem terminal interativo, tudo sai de uma vez.
- Ficha prática 26 do Caderno SQL: `<>` e `!=`, com a armadilha do `NULL` e `IS DISTINCT FROM`.
- Pasto Livre como laboratório: `/conjunto` carrega os seis cenários do Caderno (também na versão alternativa), `/explicar` mostra o plano real e `/tempo` cronometra cada comando.
- Conquistas das trilhas do pós-jogo (Gênesis, Cronos, Leviatã e Horizonte), acrescentadas no fim da lista.
- `--version` mostra a versão do jogo.
- Hub do pós-jogo (`trilhas`) no lugar do rodapé de oito linhas do mapa.
- Ecos do Pasto: A pede `DISTINCT`, B pede `LIKE` com `BETWEEN` na view `bilhetes_trem` e C combina `DATE`, `NULL` e `IS NULL`.
- O coliseu e o caderno de estatísticas mostram o melhor grau em estrelas.
- Dicas de chefes e do primeiro lobo citam a ficha do Caderno pelo título.
- As linhas de ajuda da sala e as lições com quebras explícitas passaram a respeitar a largura do terminal.
- Na jornada em português, as tabelas e colunas do Gênesis também aparecem em português (`registro_entrada`, `setores`, `baias`...). Um jogador no meio de uma etapa do Gênesis com SQL salvo em inglês pode ver erros de replay ao retomar. `/reiniciar` resolve.
- `/modelo` separa o SQL da explicação com uma linha em branco.
- Badge de CI do README corrigido para `testes.yml`.

## [3.0.2] — 2026-12-08 (Consolidação Final pré-Code Freeze)

### Motor compartilhado (Desktop e Mobile)
- **Validação de datasets:** a mensagem de vitória agora informa a quantidade real de conjuntos validados (`1`, `2`, `3` ou `N`), evitando anunciar dois conjuntos em desafios personalizados de dataset único; documentada a limitação de dataset único no Pasto Livre e no `README.md`.
- **Estratégias alternativas de SQL (`/explicacao`):** removidas afirmações absolutas sobre desempenho e planos de execução, explicitado que o reconhecimento é heurístico (não prova de equivalência semântica) e removida atribuição artificial de estratégia quando nenhum padrão é identificado com confiança.
- **O Devorador de Milissegundos:** corrigido o anúncio de rodadas na fase de escrita (`3` rodadas em `ROLLBACK` + leitura crítica, em vez de `5`) e diferenciados blocos em cache (`Shared Hit Blocks`) de blocos lidos do armazenamento (`Shared Read Blocks`).
- **Recuperação de jornadas:** ao recuperar um índice `.ovelhas-save.jornadas/atual` corrompido, o motor agora valida integralmente cada jornada candidata com `lerJornada()` antes de selecioná-la e preserva arquivos corrompidos em disco sem sobrescrevê-los.
- **Validador CLI embutido:** adicionados `--validar-save <arquivo>` e `--validar-desafio <arquivo>` usando exatamente os parsers oficiais do motor C++.

### Android (`mobile-v3.0.3` / branch `mobile`)
- **Backup e restauração segura:** validação integral de todos os saves e desafios `.ovdesafio` importados pelo parser real do motor C++ (`libovelhas.so --validar-save` / `--validar-desafio`) em diretório de staging antes da substituição atômica, com rollback completo em caso de falha e limites unificados de exportação/importação compatíveis com o teto de 64 MiB por save do motor.
- **Ciclo de vida e responsividade:** encerramento de PTY, processo do jogo e PostgreSQL fora da thread principal da UI, timeouts efetivos em subprocessos auxiliares e leitura de saída, isolamento entre reinicializações rápidas e propriedade exclusiva / fechamento único do FD do PTY.
- **Revamp visual portátil (Tamagotchi × Nintendo DS/3DS × PSP):** remoção total do scroll horizontal, quebra inteligente de texto/menus/arte/tabelas no `AnsiTerminalBuffer`, visor Tamagotchi reativo e deck inferior tátil (grade 2 colunas no menu, D-Pad no mapa e grade envolvente no SQL).

## [3.0.1] — 2026-12-08 (Operação Code Freeze)

### Segurança e robustez
- **P0 · Pasto Livre isolado:** `seed` e `solucao` de desafios personalizados `.ovdesafio` executam exclusivamente sob papéis sem privilégio (`ovelhas_exec_*` / `ovelhas_val_*`), nunca como `pastor`.
- **P1 · Retomada fiel de SQL (`ovelhas-14`):** persistência do idioma de cada bancada, preservando literais e `$$...$$` sem reescrita silenciosa.
- **P1 · Sincronia de checkpoints:** rollback automático de `comandos_` em falhas de transações implícitas.
- **P1 · Sanitização:** `limpo()` aplicado a todo conteúdo customizado exibido no terminal.
- **P2 · Limite unificado (128 KiB)** para leitura/escrita de `.ovdesafio` e recuperação automática de índice corrompido.
- **Windows:** limpeza garantida do PostgreSQL embutido em falhas parciais e credenciais aleatórias por sessão (`pastor` + papéis de bancada).
- **Android:** backup `.zip` completo das jornadas, preservação de SQL multilinha, PTY thread-safe e shutdown seguro do PostgreSQL.
- **Open Source & Boas Práticas SQL:** Licença MIT (`LICENSE`), `CONTRIBUTING.md`, guia bilíngue `docs/boas-praticas-sql.md` e folha `[B]` no Caderno SQL.

## [3.0.0] — 2026-12-08

- Consolidação da campanha completa (18 salas × 3 graus, 6 chefes, 6 lobos, Coliseu, 15 QUERIES, 9 CTF, 25 fichas do Caderno SQL).
- Trilha científica 3.0 (Gênesis, Cronos A/B, Leviatã, Horizonte, Apoteose), chefe secreto **O Devorador de Milissegundos**, **Pasto Livre**, `/limpar`, `/cena`, expressividade SQL + `/explicacao` e APK Android 100% offline com PostgreSQL 17.
