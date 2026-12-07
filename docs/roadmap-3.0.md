# Ovelhas Elétricas 3.0 · plano de continuidade

A base é a `main` em `49303f7` com as alterações locais da Aurora 2.4. Na linha de base, as seis suítes CTest passaram no PostgreSQL 17.12 descartável. A divisão de QUERIES, a progressão das pistas, as conquistas corrigidas, os painéis da Tesoura e de L/M, o replay de bancada e o ajuste de `SET TRANSACTION` vieram da Aurora. A numeração de salas, os seis chefes, os lobos, os dossiês e os finais da Vigília continuam sendo a Campanha I.

**Validado** indica cobertura executada nesta fase. **Parcial** indica que existe um recorte funcional ou uma garantia limitada. **Pendente** indica trabalho novo. **Dependente** indica que o requisito espera um marco anterior. A versão 3.0 está em desenvolvimento.

## Marco 0 · Auditoria

| Prioridade | Requisito | Estado | Aceite e evidência |
| --- | --- | --- | --- |
| P0 | Preservar a Aurora e inventariar a implementação | Validado | README, ADRs e progressão revisados. Build de linha de base com os testes de jornada, campanha, Pesadelo, chefes e terminal |
| P0 | Consolidar requisitos e dependências | Validado | Este documento registra o estado, os arquivos de referência e os testes exigidos por entrega |

## Marco 1 · Vigia

| Requisito | Estado | Arquivos e dependências | Aceite e teste |
| --- | --- | --- | --- |
| 4.1 Modelo de ameaças | Validado por inspeção | [Segurança](seguranca.md), [ADR 0016](adr/0016-modelo-de-confianca-do-laboratorio-local.md) | Registrar ativos, entradas, identidades, processos, credenciais e diferenças de ambiente |
| 4.2 Preparador, executor e validador | Parcial, P0 | `src/sql/conexao.cpp`, `src/sql/laboratorio.cpp`, `src/sql/validacao.cpp`, `bootstrap.sql`, `db/guard.sql` e launchers | O jogo recusa login com associações indevidas. Falta provisionar credenciais distintas. Testar que o validador não executa objetos do jogador com privilégios de preparação |
| 4.3 Perfis de laboratório | Dependente, P0 | 4.2 e catálogo de missões | Autorizar operações por perfil. Verificar leitura, DDL, DML, DCL, TCL, CTF e desempenho. Usar sessões descartáveis específicas para concorrência e recuperação |
| 4.4 Isolamento por bancada e jornada | Pendente, P0 | 4.2, sessões e ACLs | Validar propriedade e permissões com duas bancadas simultâneas, inclusive acesso por nomes totalmente qualificados e uso de `TEMP` |
| 4.5 Datasets reservados à validação | Parcial, P0 | `src/sql/laboratorio.cpp`; depende de 4.2 e 4.4 | Comparação semântica em conjuntos distintos já roda. Falta executar cada conjunto em uma fronteira própria e verificar negação de acesso entre elas |
| 4.6 Funções e permissões administrativas | Parcial, P0 | `src/sql/conexao.cpp`, `db/guard.sql` | Verificação inicial de atributos e associações diretas ou indiretas. Falta testar permissões efetivas, extensões, funções, operadores, triggers, `PUBLIC` e objetos de sessão por perfil |
| 4.7 Recursos e falhas | Parcial, P0 | `src/sql/conexao.cpp`, `src/sql/limites.hpp`, `compose.yaml`, `tests/campanha_postgres.cpp` | O prazo monotônico vale por operação da libpq e pelo roteiro inteiro. Cancelamento e replay têm regressões dedicadas. Faltam limite de armazenamento, de objetos e coleta de esquemas após perda total da sessão |
| 4.8 Docker e execução local | Parcial, P0 | `compose.yaml`, `Dockerfile`, launchers, [Segurança](seguranca.md) | O banco e o atualizador subiram em um projeto descartável. A configuração efetiva confirmou 128 processos, `no-new-privileges` e zero portas publicadas. Falta exercitar a distribuição e auditar os launchers completos |
| 4.9 Saída não confiável | Validado em Linux; Windows a validar | `src/terminal/saida.cpp`, `src/terminal/entrada*.cpp`, `src/terminal/resultado.cpp`, `tests/terminal_pty.py` | Limpar controles e UTF-8 inválido em dados e rascunhos sem alterar SQL guardado. Repetir a verificação no console nativo |
| 4.10 Regressões de segurança | Parcial, P0 | `tests/campanha_postgres.cpp`, `tests/jornada.cpp`, `tests/terminal_pty.py` | Regressões locais de papéis, volume, caracteres de controle, sessão perdida e saves. Cobrir separação e limpeza após 4.2–4.8 |

## Marco 2 · Terminal e CTE

| Requisito | Estado | Arquivos e dependências | Aceite e teste |
| --- | --- | --- | --- |
| 5.1 Modos automático, psql e editor | Validado em Linux e com teste dirigido no Windows | `src/jogo/sala_console.cpp`, `src/jogo/sala_acoes.cpp`, `src/terminal/editor.cpp` | No modo psql, esperar `;` válido e manter entradas vazias no buffer. No automático, aceitar Enter. No editor, separar digitação e execução |
| 5.2–5.3 Estados e delimitação | Parcial | `src/sql/lexico.hpp`, `src/sql/tokenizacao.cpp`, `tests/terminal_pty.py` | Regressões de aspas, dollar quoting, comentário aninhado, histórico e multilinha. O cancelamento durante a execução é separado do descarte durante a digitação. Falta avaliar alterações das configurações léxicas da sessão |
| 5.4 Rascunhos, histórico e replay | Parcial | `src/motor/bancada.cpp`, `src/terminal/editor.cpp`, `src/terminal/entrada_windows.cpp` | A Aurora separa editar, guardar e rodar, e deduplica o envio idêntico. No console nativo do Windows, um literal multilinha devolveu o mesmo valor ao ser recuperado pela seta. Falta classificar falhas e efeitos de cada instrução para um replay mais preciso |
| 5.5 Cancelamento real no PostgreSQL | Implementado com libpq 17+ | `src/sql/conexao.cpp`, `src/sql/interrupcao.hpp`, `tests/terminal_pty.py`, [ADR 0017](adr/0017-prazo-e-cancelamento-da-bancada.md) | Ctrl+C sinaliza o laço da conexão. Ao cancelar um roteiro mesmo após `COMMIT`, reabrir a bancada deve reaplicar só os envios anteriores. A libpq antiga fecha a conexão sem pedido assíncrono ao servidor |
| 5.6 Estado da transação | Validado | `src/sql/laboratorio.cpp`, `src/jogo/painel.cpp`, `tests/terminal_pty.py` | Distinguir transação aberta, abortada e desconectada. Preservar `SET TRANSACTION` antes da primeira leitura |
| 5.7 Autocomplete contextual | Parcial | `src/terminal/completar.cpp`; catálogo de objetos depende de 4.4 | Completar prefixos já existe. Completar contexto de tabelas, colunas, aliases e CTEs sem expor objetos de outra bancada ou recursos de ajuda no Difícil/Pesadelo |
| 5.8 Resultados | Parcial | `src/terminal/resultado.cpp`, `src/sql/linhas.cpp` | Prévia e comparação completa já existem. Falta exibição expandida, paginação, tempo e posição estruturada dos erros |
| 5.9 Feedback por SQLSTATE | Parcial | `src/terminal/resultado.cpp`, `src/sql/validacao.cpp` | Explicações atuais cobrem sintaxe, nomes, agrupamento, tipos e constraints. Diferenciar timeout, cancelamento, serialização, deadlock e erro de infraestrutura |
| 5.10 Saves e replay | Parcial | `src/motor/formato.cpp`, `src/motor/arquivo.cpp`, `src/motor/bancada.cpp`; segurança depende de 4.2 e 4.7 | Preservar versões antigas e leitura limitada. Investigar efeitos voláteis e checkpoints estruturados antes de prometer reconstrução determinística |
| Explicar CTE no jogo | Validado | Sala N, ficha 20 em `src/campanha/guia_pratica.cpp`, testes de campanha e terminal | Definir escopo e granularidade, executar exemplo, conferir uma alternativa com dois datasets e conectar com recursão na sala R |

## Marco 3 · Pontes

| Requisito | Estado | Dependências e ponto de partida | Aceite e teste |
| --- | --- | --- | --- |
| 6.1–6.3 Trilha, relações e granularidade | Parcial | Estação D/E/F, ficha 18, Q8, ficha 20. A trilha nova depende de Vigia | Exercícios bilíngues sobre chaves compostas, junções externas, semijunção, anti-join e relações muitos-para-muitos. Dados devem discriminar contagem dobrada, filtros `ON`/`WHERE`, `NULL` e perda de linhas |
| 6.4 Hidra Cartesiana | Dependente | Trilha Pontes, motor de `src/jogo/encontro.cpp` | Distinguir junção correta de multiplicação acidental em objetivos sucessivos. Executar referências e alternativas em múltiplos conjuntos |
| 6.5 Validação estrutural | Parcial | `src/sql/validacao.cpp`, `src/sql/linhas.cpp` | Comparação de valores, duplicatas e ordem já existe. Cobrar técnica apenas onde for objetivo explícito e incluir boas soluções alternativas nos testes |

## Marcos 4–8 · Novas campanhas

| Marco | Escopo | Estado e dependências | Aceite e teste |
| --- | --- | --- | --- |
| 4 · Gênesis | Jardim, Cidade, Pântano, Catedral e Deus da Redundância. Modelagem, cardinalidade, chaves e integridade | Dependente de Vigia, Pontes e identificadores de conteúdo retrocompatíveis | Validar estruturas e comportamento com dados reais. Exercitar chaves compostas e anomalias de inserção, atualização e exclusão |
| 4 · Gênesis | Fecho, chaves candidatas, 1FN–BCNF, decomposição, álgebra, migrações e desnormalização. 4FN/5FN depois da fundação | Pendente | Provar fecho e chaves em conjuntos conhecidos. Testar junção sem perdas, preservação de dependências e migrações que preservam registros |
| 5 · Cronos | ACID, sessões simultâneas, MVCC, isolamento, locks, deadlocks, Pastor de Duas Realidades e Gêmeos do Impasse | Dependente de perfis e de isolamento por bancada. TCL de L/M e prazo externo já existem | Coordenar duas sessões reais em ordem reproduzível. Verificar visibilidade, resultados após finalizar transações e critérios do impasse |
| 6 · Leviatã | Páginas, estruturas, índices, planejador, recuperação, Árvore do Esquecimento e Escriba do Apocalipse | Parcial em índices e `EXPLAIN` nas salas P/Q. Falhas reais dependem de ambientes descartáveis | Comparar planos e resultados sem exigir um plano idêntico. Simular ou testar recuperação com invariantes e isolamento dedicados |
| 7 · Horizonte | NoSQL, modelos, replicação, particionamento, sharding, consistência, simuladores e Oráculo das Três Réplicas | Dependente dos fundamentos de Gênesis, Cronos e Leviatã | Simulações locais identificadas como tais, determinísticas e sem serviços externos. Testar quórum, atraso, falha e convergência com sequências reproduzíveis |
| 8 · Apoteose | Transferência, Cidade dos Sonhos, Deus dos Dados e Pastor da Eternidade | Dependente das campanhas anteriores e do modelo pedagógico | Resolver um problema inédito, preservar invariantes sob falhas e justificar escolhas com critérios transparentes. A conquista deriva do progresso |

## Marco 9 · Consolidação e requisitos transversais

| Requisito | Estado | Aceite e teste |
| --- | --- | --- |
| 12 Competências, espiral, dificuldade, revisão e Caderno do Pastor | Parcial | Dificuldades e agenda 1/3/7/14/30 já existem. Mapear competências por objetivo e retomar técnicas com variação. Validar as ajudas de cada modo e a revisão com jornadas antigas |
| 13, 16 e 17 Interface, arquitetura, idioma e acessibilidade | Parcial | Usar motores existentes, projeções confiáveis e simulações identificadas. Testar PT/EN, ASCII, sem cor, sem animação, terminal estreito, Windows e Linux |
| 14 Validação global | Parcial | A campanha compara consultas e estado; novas categorias de modelagem, concorrência e distribuição dependem de validadores próprios. Usar critérios explícitos para respostas abertas |
| 15 Geração e robustez | Parcial | O Pesadelo tem semente e versão. Cobrir vazios, duplicações, ciclos, empates, chaves compostas e falhas com seed reportada |
| 18 QA | Parcial | Executar CTest com PostgreSQL real em CI e local, complementar com sanitizers e testes de parser. Jogar jornadas Iniciante, Veterano, Modelador, Sistemas e Segurança quando seus conteúdos estiverem disponíveis |
| 20 Documentação e distribuição | Parcial | README, changelog e ADRs atualizados para o recorte. Atualizar os pacotes e testar os launchers depois dos marcos de isolamento e terminal |

### Evidência da etapa Vigia + Terminal

- PostgreSQL 18.7 descartável, build nativo Windows (GCC, `-Wall -Wextra -Wpedantic`): `teste_jornada`, `teste_campanha` (78/78 em PT, EN e Pesadelo, incluindo os 9 de CTF antes ignorados, mais isolamento entre bancadas, proteção de `_eco`/`_sonho`, validador contra Trojan e órfãos), `teste_chefes`, `teste_pesadelo` e `terminal_dificil.py` passaram. `terminal_pty.py` só roda com `pty` (Linux/CI).
- Implementado: papéis executor/validador separados do `pastor` (4.2, 4.4, 4.5), cota de objetos e coleta de órfãos (4.7 parcial), autocomplete contextual (5.7), exibição expandida, paginação, duração e posição de erro (5.8), SQLSTATEs adicionais (5.9) e fichas 21–22 do Caderno (6.1–6.3 parcial).
- Pendente: perfis de concorrência/recuperação em instâncias próprias (4.3), limite de armazenamento, auditoria dos launchers Docker/pacotes (4.8), Marcos 4–8.

### Evidência da etapa anterior

- Seis de seis suítes CTest passaram no PostgreSQL 17.12 descartável em Linux via WSL. Um teste adicional alterou uma associação do papel de treino e confirmou a recusa do jogo antes de abrir a bancada. A configuração esperada voltou a funcionar após a restauração.
- Duas partidas automatizadas pelo terminal terminaram a Vigília com 18 salas, seis lobos e seis chefes em cada uma. A partida Normal em inglês corrigiu erros de sintaxe e de consulta e escolheu Escutar. A partida Pesadelo em português usou o túnel, escolheu Acordar e completou os quatro dossiês e os 15 desafios de QUERIES.
- O executável nativo Windows rodou com PostgreSQL 18 local e descartável. A ficha 20, o modo psql e a primeira sala passaram com entrada redirecionada. Um teste no console recuperou uma instrução com literal multilinha e confirmou que o resultado se manteve. A renderização em diferentes terminais, os launchers distribuídos, o CTF completo e o Coliseu ainda precisam de validação de ponta a ponta.

Na rodada seguinte, as seis suítes CTest passaram com o prazo externo e o cancelamento. A regressão de prazo executa um roteiro que contém comandos curtos, um `COMMIT` e várias pausas. Ela verifica que o equipamento do sino volta ao último valor salvo ao reabrir a bancada. O console nativo do Windows com PostgreSQL 18.7 confirmou a mesma retomada após Ctrl+C. A compatibilidade com libpq anterior à 17 mantém a espera limitada pelo fechamento da conexão. Essa configuração antiga ainda carece de um teste dirigido.

O próximo marco de segurança é separar as identidades de preparação, execução e validação em um desenho que preserve as missões legítimas. Os primeiros testes de aceitação desse marco devem usar duas bancadas e impedir acesso cruzado tanto nas consultas quanto no replay e nos conjuntos de validação.
