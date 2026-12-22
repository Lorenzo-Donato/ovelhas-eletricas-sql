package io.github.lorenzodonato.ovelhaseletricas

internal data class ChipSpec(
    val label: String,
    val payload: String,
    val accentColor: Int,
    val immediate: Boolean = false,
    val isInterrupt: Boolean = false,
    val replacePrefix: Boolean = false,
    // Entra exatamente como está, sem espaço automático (continuação de um literal aberto).
    val raw: Boolean = false,
)

// Catálogo dos chips do construtor de SQL e das barras de ação, separado da Activity.
// Depende só do contexto lido do terminal, então é testável na JVM.
internal object ChipCatalog {
    val keywords: List<ChipSpec> = listOf(
        ChipSpec("SELECT", "SELECT ", COLOR_SQL_CHIP),
        ChipSpec("DISTINCT", "DISTINCT ", COLOR_SQL_CHIP),
        ChipSpec("FROM", "FROM ", COLOR_SQL_CHIP),
        ChipSpec("WHERE", "WHERE ", COLOR_SQL_CHIP),
        ChipSpec("JOIN", "JOIN ", COLOR_SQL_CHIP),
        ChipSpec("LEFT JOIN", "LEFT JOIN ", COLOR_SQL_CHIP),
        ChipSpec("RIGHT JOIN", "RIGHT JOIN ", COLOR_SQL_CHIP),
        ChipSpec("FULL JOIN", "FULL JOIN ", COLOR_SQL_CHIP),
        ChipSpec("CROSS JOIN", "CROSS JOIN ", COLOR_SQL_CHIP),
        ChipSpec("ON", "ON ", COLOR_SQL_CHIP),
        ChipSpec("USING", "USING (", COLOR_SQL_CHIP),
        ChipSpec("GROUP BY", "GROUP BY ", COLOR_SQL_CHIP),
        ChipSpec("HAVING", "HAVING ", COLOR_SQL_CHIP),
        ChipSpec("ORDER BY", "ORDER BY ", COLOR_SQL_CHIP),
        ChipSpec("ASC", "ASC ", COLOR_SQL_CHIP),
        ChipSpec("DESC", "DESC ", COLOR_SQL_CHIP),
        ChipSpec("NULLS FIRST", "NULLS FIRST ", COLOR_SQL_CHIP),
        ChipSpec("NULLS LAST", "NULLS LAST ", COLOR_SQL_CHIP),
        ChipSpec("LIMIT", "LIMIT ", COLOR_SQL_CHIP),
        ChipSpec("OFFSET", "OFFSET ", COLOR_SQL_CHIP),
        ChipSpec("WITH", "WITH ", COLOR_SQL_CHIP),
        ChipSpec("AS", "AS ", COLOR_SQL_CHIP),
        ChipSpec("UNION", "UNION ", COLOR_SQL_CHIP),
        ChipSpec("UNION ALL", "UNION ALL ", COLOR_SQL_CHIP),
        ChipSpec("INTERSECT", "INTERSECT ", COLOR_SQL_CHIP),
        ChipSpec("EXCEPT", "EXCEPT ", COLOR_SQL_CHIP),
        ChipSpec("INSERT INTO", "INSERT INTO ", COLOR_TABLE_CHIP),
        ChipSpec("VALUES (", "VALUES (", COLOR_TABLE_CHIP),
        ChipSpec("UPDATE", "UPDATE ", COLOR_TABLE_CHIP),
        ChipSpec("SET", "SET ", COLOR_TABLE_CHIP),
        ChipSpec("DELETE FROM", "DELETE FROM ", COLOR_DANGER_CHIP),
        ChipSpec("RETURNING", "RETURNING ", COLOR_TABLE_CHIP),
        ChipSpec("CREATE TABLE", "CREATE TABLE ", COLOR_TABLE_CHIP),
        ChipSpec("ALTER TABLE", "ALTER TABLE ", COLOR_TABLE_CHIP),
        ChipSpec("PRIMARY KEY", "PRIMARY KEY ", COLOR_TABLE_CHIP),
        ChipSpec("REFERENCES", "REFERENCES ", COLOR_TABLE_CHIP),
        ChipSpec("NOT NULL", "NOT NULL ", COLOR_TABLE_CHIP),
        ChipSpec("FETCH TIES", "FETCH FIRST 1 ROW WITH TIES ", COLOR_SQL_CHIP),
        ChipSpec("RECURSIVE", "RECURSIVE ", COLOR_SQL_CHIP),
        ChipSpec("ON CONFLICT", "ON CONFLICT (", COLOR_TABLE_CHIP),
        ChipSpec("DO NOTHING", "DO NOTHING", COLOR_TABLE_CHIP),
        ChipSpec("GRANT SELECT", "GRANT SELECT ON ", COLOR_TABLE_CHIP),
    )

    val operators: List<ChipSpec> = listOf(
        ChipSpec("*", "* ", COLOR_AMBER),
        ChipSpec(",", ", ", COLOR_AMBER),
        ChipSpec(";", ";", COLOR_AMBER),
        ChipSpec("(", "(", COLOR_AMBER),
        ChipSpec(")", ")", COLOR_AMBER),
        ChipSpec("'", "'", COLOR_AMBER),
        ChipSpec("=", " = ", COLOR_AMBER),
        ChipSpec("<>", " <> ", COLOR_AMBER),
        ChipSpec("!=", " != ", COLOR_AMBER),
        ChipSpec("<", " < ", COLOR_AMBER),
        ChipSpec("<=", " <= ", COLOR_AMBER),
        ChipSpec(">", " > ", COLOR_AMBER),
        ChipSpec(">=", " >= ", COLOR_AMBER),
        ChipSpec("AND", "AND ", COLOR_SQL_CHIP),
        ChipSpec("OR", "OR ", COLOR_SQL_CHIP),
        ChipSpec("NOT", "NOT ", COLOR_SQL_CHIP),
        ChipSpec("IS NULL", "IS NULL ", COLOR_SQL_CHIP),
        ChipSpec("IS NOT NULL", "IS NOT NULL ", COLOR_SQL_CHIP),
        ChipSpec("BETWEEN", "BETWEEN ", COLOR_SQL_CHIP),
        ChipSpec("IN (", "IN (", COLOR_SQL_CHIP),
        ChipSpec("NOT IN (", "NOT IN (", COLOR_SQL_CHIP),
        ChipSpec("EXISTS (", "EXISTS (", COLOR_SQL_CHIP),
        ChipSpec("NOT EXISTS (", "NOT EXISTS (", COLOR_SQL_CHIP),
        ChipSpec("LIKE '", "LIKE '", COLOR_SQL_CHIP),
        ChipSpec("ILIKE '", "ILIKE '", COLOR_SQL_CHIP),
        ChipSpec("%", "%", COLOR_AMBER),
        ChipSpec("_", "_", COLOR_AMBER),
        ChipSpec("IS DISTINCT FROM", "IS DISTINCT FROM ", COLOR_SQL_CHIP),
        ChipSpec("||", " || ", COLOR_AMBER),
        ChipSpec("::", "::", COLOR_AMBER),
        ChipSpec(".", ".", COLOR_AMBER),
    )

    val functions: List<ChipSpec> = listOf(
        ChipSpec("COUNT(*)", "COUNT(*) ", COLOR_FUNC_CHIP),
        ChipSpec("COUNT(", "COUNT(", COLOR_FUNC_CHIP),
        ChipSpec("COUNT(DISTINCT", "COUNT(DISTINCT ", COLOR_FUNC_CHIP),
        ChipSpec("SUM(", "SUM(", COLOR_FUNC_CHIP),
        ChipSpec("AVG(", "AVG(", COLOR_FUNC_CHIP),
        ChipSpec("MIN(", "MIN(", COLOR_FUNC_CHIP),
        ChipSpec("MAX(", "MAX(", COLOR_FUNC_CHIP),
        ChipSpec("COALESCE(", "COALESCE(", COLOR_FUNC_CHIP),
        ChipSpec("NULLIF(", "NULLIF(", COLOR_FUNC_CHIP),
        ChipSpec("LOWER(", "LOWER(", COLOR_FUNC_CHIP),
        ChipSpec("UPPER(", "UPPER(", COLOR_FUNC_CHIP),
        ChipSpec("BTRIM(", "BTRIM(", COLOR_FUNC_CHIP),
        ChipSpec("LENGTH(", "LENGTH(", COLOR_FUNC_CHIP),
        ChipSpec("SUBSTRING(", "SUBSTRING(", COLOR_FUNC_CHIP),
        ChipSpec("ROUND(", "ROUND(", COLOR_FUNC_CHIP),
        ChipSpec("CAST(", "CAST(", COLOR_FUNC_CHIP),
        ChipSpec("STRING_AGG(", "STRING_AGG(", COLOR_FUNC_CHIP),
        ChipSpec("OVER (", "OVER (", COLOR_FUNC_CHIP),
        ChipSpec("PARTITION BY", "PARTITION BY ", COLOR_FUNC_CHIP),
        ChipSpec("ROW_NUMBER()", "ROW_NUMBER() ", COLOR_FUNC_CHIP),
        ChipSpec("RANK()", "RANK() ", COLOR_FUNC_CHIP),
        ChipSpec("LAG(", "LAG(", COLOR_FUNC_CHIP),
        ChipSpec("DATE '", "DATE '", COLOR_FUNC_CHIP),
        ChipSpec("INTERVAL '", "INTERVAL '", COLOR_FUNC_CHIP),
        ChipSpec("CURRENT_DATE", "CURRENT_DATE ", COLOR_FUNC_CHIP),
        ChipSpec("CASE WHEN", "CASE WHEN ", COLOR_FUNC_CHIP),
        ChipSpec("THEN", "THEN ", COLOR_FUNC_CHIP),
        ChipSpec("ELSE", "ELSE ", COLOR_FUNC_CHIP),
        ChipSpec("END", "END ", COLOR_FUNC_CHIP),
        ChipSpec("CREATE INDEX", "CREATE INDEX ", COLOR_TABLE_CHIP),
        ChipSpec("INCLUDE (", "INCLUDE (", COLOR_TABLE_CHIP),
        ChipSpec("DROP INDEX", "DROP INDEX ", COLOR_DANGER_CHIP),
        ChipSpec("EXPLAIN", "EXPLAIN (ANALYZE, BUFFERS) ", COLOR_CMD_CHIP),
        ChipSpec("BEGIN;", "BEGIN; ", COLOR_CMD_CHIP),
        ChipSpec("COMMIT;", "COMMIT;", COLOR_CMD_CHIP),
        ChipSpec("ROLLBACK;", "ROLLBACK;", COLOR_DANGER_CHIP),
    )

    fun schema(context: TerminalContextParser.Context): List<ChipSpec> {
        val out = ArrayList<ChipSpec>()
        for (tbl in context.tables) {
            out.add(ChipSpec("▤ $tbl", "$tbl ", COLOR_TABLE_CHIP))
        }
        for (col in context.columns) {
            out.add(ChipSpec(col, "$col ", COLOR_AMBER))
        }
        // Textos citados na cena ('sem setor', 'pendente'): tocar em vez de digitar.
        for (lit in context.sceneLiterals) {
            out.add(ChipSpec(SqlAssist.quote(lit), SqlAssist.quote(lit) + " ", COLOR_FUNC_CHIP))
        }
        if (out.isEmpty()) {
            out.add(ChipSpec("/dados", "/dados", COLOR_CMD_CHIP, immediate = true))
            out.add(ChipSpec("/esquema", "/esquema", COLOR_CMD_CHIP, immediate = true))
        }
        out.add(ChipSpec("*", "* ", COLOR_SQL_CHIP))
        out.add(ChipSpec(",", ", ", COLOR_SQL_CHIP))
        out.add(ChipSpec("AS", "AS ", COLOR_SQL_CHIP))
        out.add(ChipSpec(";", ";", COLOR_SQL_CHIP))
        return out
    }

    fun commands(mode: TerminalContextParser.ScreenMode): List<ChipSpec> = when (mode) {
        TerminalContextParser.ScreenMode.DEVOURER -> listOf(
            ChipSpec("/atacar", "/atacar", COLOR_PHOSPHOR, immediate = true),
            ChipSpec("/plano", "/plano", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/indices", "/indices", COLOR_TABLE_CHIP, immediate = true),
            ChipSpec("/esquema", "/esquema", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/dados", "/dados", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/dica", "/dica", COLOR_AMBER, immediate = true),
            ChipSpec("/reset", "/reset", COLOR_DANGER_CHIP, immediate = true),
            ChipSpec("/voltar", "/voltar", COLOR_MUTED, immediate = true),
            ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true),
        )
        TerminalContextParser.ScreenMode.CRONOS -> listOf(
            ChipSpec("a: ", "a: ", COLOR_PHOSPHOR),
            ChipSpec("b: ", "b: ", COLOR_CMD_CHIP),
            ChipSpec("/a", "/a", COLOR_PHOSPHOR, immediate = true),
            ChipSpec("/b", "/b", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/locks", "/locks", COLOR_TABLE_CHIP, immediate = true),
            ChipSpec("/cancelar a", "/cancelar a", COLOR_DANGER_CHIP, immediate = true),
            ChipSpec("/cancelar b", "/cancelar b", COLOR_DANGER_CHIP, immediate = true),
            ChipSpec("/receitas", "/receitas", COLOR_AMBER, immediate = true),
            ChipSpec("/reset", "/reset", COLOR_DANGER_CHIP, immediate = true),
            ChipSpec("/voltar", "/voltar", COLOR_MUTED, immediate = true),
            ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true),
        )
        else -> listOf(
            ChipSpec("/dados", "/dados", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/esquema", "/esquema", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/tabelas", "/tabelas", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/etapas", "/etapas", COLOR_FUNC_CHIP, immediate = true),
            ChipSpec("/dica", "/dica", COLOR_AMBER, immediate = true),
            ChipSpec("/checar", "/checar", COLOR_PHOSPHOR, immediate = true),
            ChipSpec("/explicacao", "/explicacao", COLOR_FUNC_CHIP, immediate = true),
            ChipSpec("/expandir", "/expandir", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/preencher", "/preencher", COLOR_TABLE_CHIP, immediate = true),
            ChipSpec("/plano", "/plano", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/guia", "/guia", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/editor", "/editor", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/limpar", "/limpar", COLOR_AMBER, immediate = true),
            ChipSpec("/cena", "/cena", COLOR_TABLE_CHIP, immediate = true),
            ChipSpec("/comandos", "/comandos", COLOR_MUTED, immediate = true),
            ChipSpec("/voltar", "/voltar", COLOR_MUTED, immediate = true),
            ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true),
        )
    }

    fun sqlCompact(context: TerminalContextParser.Context): List<ChipSpec> {
        val chips = ArrayList<ChipSpec>()
        chips.add(ChipSpec("/dados", "/dados", COLOR_CMD_CHIP, immediate = true))
        chips.add(ChipSpec("/esquema", "/esquema", COLOR_CMD_CHIP, immediate = true))
        chips.add(ChipSpec("/dica", "/dica", COLOR_AMBER, immediate = true))
        chips.add(ChipSpec("/checar", "/checar", COLOR_PHOSPHOR, immediate = true))
        chips.add(ChipSpec("/limpar", "/limpar", COLOR_AMBER, immediate = true))
        chips.add(ChipSpec("/cena", "/cena", COLOR_TABLE_CHIP, immediate = true))
        chips.add(ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true))
        for (tbl in context.tables.take(2)) {
            chips.add(ChipSpec("▤ $tbl", "$tbl ", COLOR_TABLE_CHIP))
        }
        for (col in context.columns.take(4)) {
            chips.add(ChipSpec(col, "$col ", COLOR_AMBER))
        }
        if (context.tables.isEmpty()) {
            chips.add(ChipSpec("SELECT", "SELECT ", COLOR_SQL_CHIP))
            chips.add(ChipSpec("FROM", "FROM ", COLOR_SQL_CHIP))
            chips.add(ChipSpec("WHERE", "WHERE ", COLOR_SQL_CHIP))
            chips.add(ChipSpec(";", ";", COLOR_AMBER))
        }
        return chips
    }

    private fun colorOf(kind: SqlAssist.Kind): Int = when (kind) {
        SqlAssist.Kind.TABLE, SqlAssist.Kind.ALIAS -> COLOR_TABLE_CHIP
        SqlAssist.Kind.COLUMN -> COLOR_AMBER
        SqlAssist.Kind.KEYWORD -> COLOR_SQL_CHIP
        SqlAssist.Kind.NAME, SqlAssist.Kind.LITERAL -> COLOR_FUNC_CHIP
        SqlAssist.Kind.COMMAND -> COLOR_CMD_CHIP
        SqlAssist.Kind.CLOSE -> COLOR_PHOSPHOR
    }

    fun fromSteps(steps: List<SqlAssist.Step>, replacePrefix: Boolean = false): List<ChipSpec> =
        steps.map {
            val raw = it.kind == SqlAssist.Kind.LITERAL && !it.insert.startsWith("'")
            ChipSpec(it.label, it.insert, colorOf(it.kind), replacePrefix = replacePrefix, raw = raw)
        }

    // Fileira do "próximo passo". Com a linha vazia, os comandos da sala vêm primeiro.
    fun nextSteps(advice: SqlAssist.Advice, inputEmpty: Boolean, context: TerminalContextParser.Context): List<ChipSpec> {
        val head = if (inputEmpty) sqlCompact(context).filter { it.immediate || it.isInterrupt } else emptyList()
        return head + fromSteps(advice.steps)
    }

    private fun kindColor(kind: TerminalContextParser.TokenKind): Int = when (kind) {
        TerminalContextParser.TokenKind.TABLE -> COLOR_TABLE_CHIP
        TerminalContextParser.TokenKind.COLUMN -> COLOR_AMBER
        TerminalContextParser.TokenKind.KEYWORD -> COLOR_SQL_CHIP
        TerminalContextParser.TokenKind.FUNCTION -> COLOR_FUNC_CHIP
        TerminalContextParser.TokenKind.COMMAND -> COLOR_CMD_CHIP
        TerminalContextParser.TokenKind.ACTION -> COLOR_ACTION_CHIP
    }

    // Autocompletar da palavra em curso; `apelido.` usa só as colunas da tabela do apelido.
    fun completions(context: TerminalContextParser.Context, beforeCursor: String, prefix: String): List<ChipSpec> {
        SqlAssist.qualified(beforeCursor, prefix, context)?.let { return fromSteps(it, replacePrefix = true) }
        return TerminalContextParser.autocomplete(context, prefix).take(8).map { s ->
            val label = if (s.kind == TerminalContextParser.TokenKind.TABLE) "▤ ${s.label}" else s.label
            ChipSpec(label, s.insertText, kindColor(s.kind), immediate = s.immediate, replacePrefix = !s.immediate)
        }
    }
}
