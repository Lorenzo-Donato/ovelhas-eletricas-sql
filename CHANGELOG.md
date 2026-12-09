# Changelog

Todas as mudanças relevantes de **Ovelhas Elétricas Sonham com SQL?** ficam registradas aqui.

## [Não lançado]

## [3.0.3] — 2026-12-09 (Operação Sonho Lúcido) · Android mobile-v3.0.4

### Android
- A tela do terminal fica sempre no último ocorrido: a área de rolagem não pula mais para o topo quando o texto selecionável ganha foco, só o dedo do jogador a tira do fim e enviar um comando volta ao presente.
- Barra de páginas das cenas com voltar, página atual e seguir (fechar na última).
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
