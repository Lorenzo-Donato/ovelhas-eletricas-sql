# Ovelhas Elétricas 3.0 · plano de continuidade

A base de Pontes é a `main` em `51169a7`, que incorporou Vigia e Terminal no PR #32. A divisão de QUERIES, a progressão das pistas, as conquistas corrigidas, os painéis da Tesoura e de L/M, o replay de bancada e o ajuste de `SET TRANSACTION` vieram da Aurora 2.4. A numeração de salas, os seis chefes, os lobos, os dossiês e os finais da Vigília continuam sendo a Campanha I.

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
| 4.2 Preparador, executor e validador | Validado no laboratório local | [ADR 0018](adr/0018-separacao-de-papeis-e-isolamento-de-bancadas.md), `src/sql/laboratorio.cpp`, `db/guard.sql` | Preparação, execução e validação usam sessões separadas. Os testes conferem os privilégios do validador e a configuração dos papéis |
| 4.3 Perfis de laboratório | Validado no laboratório local | 4.2 e catálogo de missões | Os sete perfis das missões existentes e as sessões descartáveis de concorrência/recuperação (`BancadaCronos` e experimentos de Cronos) são exercitados com `ovelhas_exec_*` e limites de recurso |
| 4.4 Isolamento por bancada e jornada | Validado no laboratório local | 4.2, sessões e ACLs | Testes com duas bancadas simultâneas conferem a negação de acesso cruzado e as permissões de objetos de sessão |
| 4.5 Datasets reservados à validação | Validado no laboratório local | `src/sql/laboratorio.cpp` | Os testes conferem a validação separada dos conjuntos alternativo e procedural, com acesso limitado ao papel validador |
| 4.6 Funções e permissões administrativas | Cobertura dos sete perfis | `src/sql/conexao.cpp`, `db/guard.sql`, `tests/campanha_postgres.cpp` | Verifica permissões efetivas de leitura, escrita, criação, papéis de treino e objetos grandes, além da proteção dos datasets de validação. Extensões instaladas por administradores seguem a configuração da instância |
| 4.7 Recursos e falhas | Limites da aplicação e regressões | `src/sql/conexao.cpp`, `src/nucleo/limites.hpp`, `compose.yaml`, `tests/campanha_postgres.cpp` | Cota de 64 MiB medida nas relações da bancada, inclusive temporárias. A ultrapassagem descarta o esquema e preserva o histórico anterior. O servidor continua responsável por picos de escrita, WAL e limites físicos |
| 4.8 Docker e execução local | Validado | `compose.yaml`, `Dockerfile`, `jogar.cmd`, `jogar.sh`, `src/servidor_embutido.cpp`, `.github/workflows/release.yml`, [Segurança](seguranca.md) | Docker confirmado com 128 processos, `no-new-privileges` e zero portas publicadas. Pacote Windows validado em instalação limpa (`PATH` mínimo, `%LOCALAPPDATA%` isolado, Sala A resolvida, retomada do save e remoção do banco temporário) e smoke tests de ponta a ponta adicionados para Windows e Linux no workflow de release |
| 4.9 Saída não confiável | Validado em Linux e Windows | `src/terminal/saida.cpp`, `src/terminal/entrada*.cpp`, `src/terminal/resultado.cpp`, `tests/jornada.cpp`, `tests/terminal_pty.py` | Limpa controles, surrogates e UTF-8 inválido em dados e rascunhos sem alterar SQL guardado. Console nativo do Windows auditado (`SetConsoleOutputCP(CP_UTF8)` com entrada redirecionada, limite de buffer, `\a`, `Ctrl-K`/`Ctrl-W`, proteção de conversão UTF-8/UTF-16) |
| 4.10 Regressões de segurança | Validado | `src/sql/laboratorio.cpp`, `tests/campanha_postgres.cpp`, `tests/jornada.cpp`, `tests/terminal_pty.py` | Regressões automatizadas cobrindo papéis por perfil, isolamento cruzado, proteção de datasets ocultos, defesa contra trojan/sombreamento de catálogo, coleta de órfãos, cota centralizada de 64 MiB e 64 objetos em todas as bancadas (`Laboratorio`, `BancadaCronos` e `BatalhaDevorador`), caracteres de controle, sessão perdida e saves |

## Marco 2 · Terminal e CTE

| Requisito | Estado | Arquivos e dependências | Aceite e teste |
| --- | --- | --- | --- |
| 5.1 Modos automático, psql e editor | Validado em Linux e com teste dirigido no Windows | `src/jogo/sala_console.cpp`, `src/jogo/sala_acoes.cpp`, `src/terminal/editor.cpp` | No modo psql, esperar `;` válido e manter entradas vazias no buffer. No automático, aceitar Enter. No editor, separar digitação e execução |
| 5.2–5.3 Estados e delimitação | Validado | `src/nucleo/lexico.hpp`, `src/sql/tokenizacao.cpp`, `src/sql/laboratorio.cpp`, `tests/jornada.cpp`, `tests/campanha_postgres.cpp` | Regressões de aspas, dollar quoting, comentário aninhado, histórico, multilinha e alterações de `standard_conforming_strings` / `backslash_quote` acompanhadas via `PQparameterStatus` no parser, prompt, editor e autocompletar |
| 5.4 Rascunhos, histórico e replay | Validado | `src/motor/bancada.cpp`, `src/jogo/sala.cpp`, `src/terminal/editor.cpp`, `src/terminal/entrada_windows.cpp` | Separa editar, guardar e rodar, deduplica envio idêntico, omite falhas isoladas fora de transação do histórico e alerta efeitos parciais (fora ou dentro de transação abortada) tanto no envio quanto na retomada |
| 5.5 Cancelamento no PostgreSQL | Verificado com libpq moderna e 16.11 | `src/sql/conexao.cpp`, `src/nucleo/interrupcao.hpp`, `tests/terminal_pty.py`, [ADR 0017](adr/0017-prazo-e-cancelamento-da-bancada.md) | O teste de Ctrl+C após `COMMIT` com libpq 16.11 e PostgreSQL 17.12 fechou a bancada e retomou só o histórico anterior. A partir da libpq 17, o cliente também envia um pedido assíncrono de cancelamento |
| 5.6 Estado da transação | Validado | `src/sql/laboratorio.cpp`, `src/jogo/painel.cpp`, `tests/terminal_pty.py` | Distinguir transação aberta, abortada e desconectada. Preservar `SET TRANSACTION` antes da primeira leitura |
| 5.7 Autocomplete contextual | Validado | `src/terminal/completar.cpp`, `tests/jornada.cpp`, `tests/terminal_pty.py` | Completa tabelas, colunas, aliases e CTEs da bancada atual. As ajudas seguem a dificuldade da jornada |
| 5.8 Resultados | Validado | `src/terminal/resultado.cpp`, `src/sql/linhas.cpp`, `tests/terminal_dificil.py` | Prévia, exibição expandida, paginação, duração e posição do erro estão disponíveis no console |
| 5.9 Feedback por SQLSTATE | Validado | `src/terminal/resultado.cpp`, `src/sql/validacao.cpp`, `tests/jornada.cpp` | Explicações cobrem sintaxe, nomes, agrupamento, tipos, constraints, `22P06` (escape/strings), `25001`, serialização, deadlock, lock timeout, diferenciação de `57014` (timeout vs cancelamento) e códigos de infraestrutura (`08000`/`08003`/`08006`/`57P01`–`57P03`) |
| 5.10 Saves e replay | Validado | `src/motor/formato.cpp`, `src/motor/arquivo.cpp`, `src/motor/bancada.cpp`, `src/jogo/sala.cpp` | Preserva versões antigas e leitura limitada. Classifica falhas puras, efeitos parciais e funções voláteis (`random()`, relógio, `gen_random_uuid()`, etc.), avisando honestamente na retomada quando valores podem variar entre execuções |
| Explicar CTE no jogo | Validado | Sala N, ficha 20 em `src/campanha/guia_pratica.cpp`, testes de campanha e terminal | Definir escopo e granularidade, executar exemplo, conferir uma alternativa com dois datasets e conectar com recursão na sala R |

## Marco 3 · Pontes

| Requisito | Estado | Dependências e ponto de partida | Aceite e teste |
| --- | --- | --- | --- |
| 6.1–6.3 Trilha, relações e granularidade | Validado | Estação D/E/F, fichas 17–18 e 20–25, Q8 | As práticas bilíngues cobrem chaves compostas, junções externas, semijunção, antijunção, relações muitos para muitos e contagens infladas |
| 6.4 Hidra Cartesiana | Validado | `src/campanha/pontes.cpp`, `src/jogo/encontro.cpp` | `pontes` ou `bridges` abre a luta após a Estação. Os três objetivos usam dois conjuntos de dados, com um terceiro no Pesadelo |
| 6.5 Validação estrutural | Validado em Pontes | `src/sql/validacao.cpp`, `tests/campanha_postgres.cpp` | As fichas cobram a técnica ensinada quando faz parte do enunciado. A Hidra confere os resultados e aceita estratégias equivalentes |

As seis suítes CTest passaram em Linux com PostgreSQL 17.12 descartável. Os testes de Pontes executaram as fichas novas e as soluções da Hidra em português e inglês. No terminal, o teste conferiu o bloqueio antes da vitória sobre o chefe da Estação, o reinício ao reentrar e a conclusão da Hidra no Pesadelo.

## Marcos 4–8 · Novas campanhas

| Marco | Escopo | Estado e dependências | Aceite e teste |
| --- | --- | --- | --- |
| 4 · Gênesis | Jardim, Cidade, Pântano, Catedral e Deus da Redundância. Modelagem, cardinalidade, chaves e integridade | Cinco capítulos jogáveis, com sete objetivos | Bancadas verificam chaves simples e compostas, integridade referencial, a reconstrução do livro de entrada e a identificação de junções que inventam linhas |
| 4 · Gênesis | Fecho, chaves candidatas, 1FN–BCNF, decomposição, álgebra, migrações e desnormalização. 4FN/5FN depois da fundação | Cinco capítulos, Arquivo de Íris e Oficina de Modelos (12 objetivos) | Inclui fecho simples e composto, chaves candidatas, migração, dependências transitivas, multivalores, perda de preservação em BCNF, 5FN, divisão em álgebra relacional, escolha de decomposição 3FN com chave estrangeira composta e desnormalização controlada mantida por trigger |
| 5 · Cronos | ACID, sessões simultâneas, MVCC, isolamento, locks, deadlocks, recuperação, Pastor de Duas Realidades, Gêmeos do Impasse e Bancada livre A/B | Oito experimentos guiados + bancada manual livre assíncrona A/B com PostgreSQL real | Compara os quatro níveis de isolamento, verifica rollback, timeout `55P03`, deadlock `40P01` (inclusive deadlock manual assíncrono A/B), serialização `40001`, `SAVEPOINT`/`25P02`, queda de sessão (`pg_terminate_backend`), inspeção de bloqueios (`/locks`), cancelamento individual (`/cancelar a|b`) e `/reset` completo do esquema |
| 6 · Leviatã & Farol | Páginas, estruturas, índices, planejador, recuperação, Árvore do Esquecimento, Escriba do Apocalipse e chefe secreto O Devorador de Milissegundos | Quatro exercícios + teste WAL no CI + batalha secreta de 4 fases com `EXPLAIN (ANALYZE, BUFFERS, FORMAT JSON)` | Valida índices e páginas, executa [teste de recuperação WAL](../tests/recuperacao_wal.sh) no CI e mede desempenho real no PostgreSQL contra 25k–60k registros em sessão de medição isolada, com parser JSON estrutural, assinatura integral MD5 das tabelas, separação de buffers lidos/modificados/escritos e detecção de manipulação do planejador |
| 7 · Horizonte | NoSQL, modelos, replicação, particionamento, sharding, consistência, simuladores e Oráculo das Três Réplicas | Quatro simulações e dois exercícios de modelagem no PostgreSQL | Quórum, atraso de réplica, partições e relógios vetoriais. Pratica documentos JSONB e um modelo chave-valor com acesso por distrito |
| 8 · Apoteose | Transferência, Cidade dos Sonhos, Deus dos Dados e Pastor da Eternidade | Dois objetivos SQL, defesa da recuperação e conquista vinculada às 3 etapas | Consolida votos de réplicas distintas, reaplica a recuperação idempotente e exige aprovação na defesa (quórum, ordem de versões e repetição segura) para conceder a conquista Pastor da Eternidade |

No Jardim, as seis suítes CTest passaram em Linux com PostgreSQL 17.12. Os testes verificaram a reconstrução dos registros, a chave estrangeira composta e a retomada do segundo objetivo após fechar o jogo.

## Marco 9 · Consolidação e requisitos transversais

A [Operação Didática](operacao-didatica.md) registra as quatro entregas pedagógicas da campanha, QUERIES, chefes, lobos e Caderno SQL.

| Requisito | Estado | Aceite e teste |
| --- | --- | --- |
| 12 Competências, espiral, dificuldade, revisão e Caderno do Pastor | Validado | Dificuldades Normal/Difícil/Pesadelo, revisão espaçada 1/3/7/14/30, 25 fichas densas no Caderno SQL (com exemplos executáveis e 16 práticas) e matriz automatizada de dependências pedagógicas verificada em `teste_jornada` nos dois idiomas |
| 13, 16 e 17 Interface, arquitetura, idioma e acessibilidade | Validado | Motores unificados, paridade PT/EN validada por `esquemaEmIngles`, suporte a ASCII, `NO_COLOR`, `--sem-animacao`, terminal estreito, libedit (Linux) e console nativo (Windows) |
| 14 Validação global | Validado | Consultas em 2–3 conjuntos, checagens de estado DDL/DML/DCL/TCL, validadores estruturais de modelagem (12 etapas de Gênesis), sessões reais de concorrência/recuperação (8 experimentos de Cronos), índices/páginas/WAL (Leviatã), simulações e NoSQL (Horizonte) e quórum/defesa (Apoteose) |
| 15 Geração e robustez | Validado | Pesadelo determinístico com semente e versão cobrindo empates, `NULL`, duplicatas, ciclos, chaves compostas e sondas negativas em `teste_pesadelo` |
| 18 QA | Validado (CI + local) | A suíte de terminal cruza dois idiomas, três dificuldades e os dois abrigos, além de percorrer QUERIES, Hidra, Coliseu e a defesa do CTF. Verificações locais com UBSan (`-fsanitize=undefined -fsanitize-trap=undefined -D_GLIBCXX_ASSERTIONS`) passaram nas 5 suítes Windows, e o CI executa job dedicado com ASan + UBSan em Ubuntu contra PostgreSQL 17 |
| 20 Documentação e distribuição | Validado | README, changelog e ADRs atualizados. Pacote portátil Windows validado em ambiente limpo com `PATH` mínimo e smoke tests de ponta a ponta (Sala A + persistência + limpeza do PostgreSQL) nos dois pacotes no workflow `release.yml` |

### Evidência consolidada da versão 3.0

- **CI (Ubuntu 26.04 + PostgreSQL 17)**: suíte `testes` (compilação `-Wall -Wextra -Wpedantic` sem warnings + todas as 7 suítes CTest incluindo `terminal_pty`, `terminal_dificil` e `terminal_rotas`), job dedicado `sanitizers` (ASan + UBSan + `_GLIBCXX_ASSERTIONS`) e job `recuperacao-wal` (redo real de WAL após queda imediata) verdes.
- **Release (Windows `windows-latest` + Linux `manylinux_2_28_x86_64`)**: ambos os pacotes portáteis sobem o PostgreSQL embutido, aplicam `bootstrap.sql` + `db/guard.sql`, restauram o sinal da Sala A, persistem e retomam o save (`1/54 sinais`) e encerram o servidor temporário sem sobras.
- **Windows nativo local (GCC 16.2 + PostgreSQL 18.7)**: `teste_jornada`, `teste_campanha` (78/78 em PT, EN e Pesadelo + 25 fichas/16 práticas + Pontes, 12 etapas de Gênesis, 8 experimentos de Cronos, Apoteose, isolamento, storage 64 MiB, parser de sessão e retomada de roteiros), `teste_chefes`, `teste_pesadelo` e `terminal_dificil.py` validados tanto em build Release quanto com UBSan-trap + `_GLIBCXX_ASSERTIONS`.
