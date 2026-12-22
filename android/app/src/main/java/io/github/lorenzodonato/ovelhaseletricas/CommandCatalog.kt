package io.github.lorenzodonato.ovelhaseletricas

// Comandos listados na folha "Comandos da tela atual", por tela.
internal object CommandCatalog {
    fun entries(mode: TerminalContextParser.ScreenMode): List<Pair<String, String>> = when (mode) {
        TerminalContextParser.ScreenMode.MENU -> listOf(
            "1" to "Continuar / Novo jogo",
            "passos" to "Antes do Primeiro Sonho · tutorial para iniciantes",
            "guia" to "Abrir o Caderno SQL (26 fichas + [B] Boas Práticas)",
            "revisao" to "Abrir revisão espaçada",
            "4" to "Estatísticas e conquistas",
        )
        TerminalContextParser.ScreenMode.MAP -> buildList {
            add("proxima" to "Seguir a história (próxima sala / chefe / lobo)")
            add("e" to "Entrar na sala selecionada")
            add("1" to "Selecionar grau 1 · Faísca")
            add("2" to "Selecionar grau 2 · Pulso")
            add("3" to "Selecionar grau 3 · Vigília")
            add("4" to "Selecionar grau 4 · Eco")
            add("5" to "Selecionar grau 5 · Aurora")
            add("chefe" to "Abrir confronto do chefe do distrito")
            add("trilhas" to "Hub do pós-jogo: queries, ctf, coliseu, pontes, genesis…")
            add("devorador" to "Chefe secreto · O Devorador de Milissegundos")
            add("cronos" to "Cronos · Experimentos e bancada livre A/B")
            add("genesis" to "Gênesis · Campanha de modelagem")
            add("leviata" to "Leviatã · Índices, páginas e WAL")
            add("horizonte" to "Horizonte · Réplicas e NoSQL")
            add("apoteose" to "Apoteose · Cidade dos Sonhos")
            add("queries" to "Ovelhas Elétricas QUERIES")
            add("ctf" to "Ovelhas Elétricas Security / CTF")
            add("criativo" to "Pasto Livre · Modo Criativo (bancada + desafios custom)")
            add("explorar" to "Exploração do Pasto · contratos opcionais e segredos das ovelhas")
            add("diario" to "Diário de Segredos · reler segredos e diálogos desbloqueados")
            add("limpar" to "Limpar a tela mantendo o mapa")
            add("cena" to "Repetir a arte do distrito atual")
            add("guia" to "Caderno SQL + [B] Boas Práticas SQL")
            add("atlas" to "Atlas das salas")
            add("conquistas" to "Ver conquistas")
            add("menu" to "Voltar ao menu principal")
        }
        TerminalContextParser.ScreenMode.DEVOURER -> listOf(
            "/atacar" to "Executar benchmark real (leitura: 5 rodadas; escrita: 3 rodadas em ROLLBACK)",
            "/plano" to "Ver EXPLAIN (ANALYZE, BUFFERS) da consulta alvo",
            "/indices" to "Listar índices atuais e tamanho em disco",
            "/esquema" to "Ver colunas e tipos da tabela",
            "/dados" to "Ver amostra de linhas da tabela",
            "/dica" to "Ver dica da fase atual (modo Normal)",
            "/reset" to "Reiniciar a fase atual",
            "/voltar" to "Voltar ao mapa",
        )
        TerminalContextParser.ScreenMode.CRONOS -> listOf(
            "/a" to "Alternar para Sessão A",
            "/b" to "Alternar para Sessão B",
            "/locks" to "Inspecionar bloqueios ativos (pg_stat_activity)",
            "/cancelar a" to "Cancelar consulta bloqueada na Sessão A",
            "/cancelar b" to "Cancelar consulta bloqueada na Sessão B",
            "/receitas" to "Ver receitas prontas (MVCC, Lock, Savepoint, Write Skew, Deadlock)",
            "/reset" to "Recriar esquema, tabela reserves e sessões A/B do zero",
            "/voltar" to "Voltar para Cronos",
        )
        else -> listOf(
            "/dados" to "Ver tabelas e amostra de linhas da sala",
            "/esquema" to "Ver colunas, tipos e chaves das tabelas",
            "/tabelas" to "Listar tabelas e views disponíveis nesta sala",
            "/etapas" to "Ver etapas intermediárias da consulta (FROM → WHERE → GROUP BY)",
            "/expandir" to "Alternar tabelas em fichas verticais (ideal no celular)",
            "/dica" to "Pedir dica progressiva (modo Normal)",
            "/checar" to "Validar o estado da bancada (DDL/DML/índices)",
            "/explicacao" to "Ver outras formas de resolver e trade-offs (após concluir)",
            "/limpar" to "Limpar a tela mantendo resumo da sala",
            "/cena" to "Repetir a arte e a fala da lição atual",
            "/preencher" to "Preencher lacunas do exercício (quando disponível)",
            "/plano" to "Ver EXPLAIN da consulta de referência",
            "/guia" to "Abrir o Caderno SQL sem sair da sala",
            "/editor" to "Abrir editor multilinha do jogo",
            "/voltar" to "Voltar ao mapa",
        )
    }
}
