package io.github.lorenzodonato.ovelhaseletricas

/**
 * Inspeciona as linhas recentes do terminal para detectar automaticamente:
 * - o modo atual (Menu, Mapa, Sala SQL, Cronos A/B, Devorador de Milissegundos);
 * - opções numeradas `[1] ...` visíveis no menu;
 * - tabelas e colunas da missão atual (ex.: `ovelhas(id, nome, carga)`, `/dados`, `/esquema`);
 * - sugestões inteligentes de autocomplete conforme o prefixo digitado.
 */
object TerminalContextParser {
    enum class ScreenMode { MENU, MAP, SQL, CRONOS, DEVOURER, GENERIC }

    enum class TokenKind { TABLE, COLUMN, KEYWORD, FUNCTION, COMMAND, ACTION }

    data class Suggestion(
        val label: String,
        val insertText: String,
        val kind: TokenKind,
        val immediate: Boolean = false,
    )

    data class Context(
        val mode: ScreenMode,
        val menuOptions: List<Pair<String, String>>,
        val tables: List<String>,
        val columns: List<String>,
        val hasDevorador: Boolean,
        val hasChefe: Boolean,
        val hasLobo: Boolean,
        val isEnglish: Boolean,
    )

    private val schemaRegex = Regex("""\b([a-z][a-z0-9_]{1,36})\s*\(([a-z0-9_,\s]+)\)""")
    private val menuItemRegex = Regex("""^\s*\[(\d+)]\s+(.+)$""")
    private val headerPipeRegex = Regex("""^\s*([a-z][a-z0-9_]*(?:\s*\|\s*[a-z][a-z0-9_]*)+)\s*$""")
    private val ignoredWords = setOf(
        "select", "from", "where", "count", "sum", "avg", "min", "max", "coalesce", "nullif",
        "lower", "upper", "btrim", "round", "values", "exists", "array", "date_trunc", "unnest",
        "include", "using", "over", "grouping", "regexp_match", "regexp_matches", "generate_series",
        "on", "in", "as", "and", "or", "not", "by", "set", "into", "table", "index", "create",
        "drop", "alter", "explain", "analyze", "buffers", "format", "json", "integer", "text",
        "boolean", "numeric", "date", "timestamp", "timestamptz", "bigint", "varchar",
        "vigilia", "eco", "aurora", "normal", "dificil", "pesadelo", "ok",
    )

    private val sqlKeywords = listOf(
        "SELECT ", "DISTINCT ", "FROM ", "WHERE ", "JOIN ", "LEFT JOIN ", "RIGHT JOIN ",
        "INNER JOIN ", "CROSS JOIN ", "ON ", "USING (", "GROUP BY ", "HAVING ", "ORDER BY ",
        "ASC", "DESC", "LIMIT ", "OFFSET ", "FETCH FIRST ", "ROWS WITH TIES", "AS ",
        "AND ", "OR ", "NOT ", "IS NULL", "IS NOT NULL", "IN (", "BETWEEN ", "LIKE '",
        "ILIKE '", "CASE WHEN ", "THEN ", "ELSE ", "END", "WITH ", "WITH RECURSIVE ",
        "UNION ", "UNION ALL ", "INTERSECT ", "EXCEPT ", "EXISTS (", "NOT EXISTS (",
        "INSERT INTO ", "VALUES (", "UPDATE ", "SET ", "DELETE FROM ", "RETURNING ",
        "ON CONFLICT (", "DO UPDATE SET ", "DO NOTHING", "CREATE TABLE ", "PRIMARY KEY",
        "FOREIGN KEY (", "REFERENCES ", "UNIQUE (", "CHECK (", "NOT NULL", "DEFAULT ",
        "CREATE INDEX ", "DROP INDEX ", "INCLUDE (", "ANALYZE ", "EXPLAIN (ANALYZE, BUFFERS) ",
        "GRANT ", "REVOKE ", "BEGIN;", "COMMIT;", "ROLLBACK;", "SAVEPOINT ", "ROLLBACK TO SAVEPOINT ",
        "ISOLATION LEVEL REPEATABLE READ", "ISOLATION LEVEL SERIALIZABLE",
    )

    private val sqlFunctions = listOf(
        "COUNT(*)", "COUNT(DISTINCT ", "SUM(", "AVG(", "MIN(", "MAX(",
        "COALESCE(", "NULLIF(", "LOWER(", "UPPER(", "BTRIM(", "ROUND(",
        "ROW_NUMBER() OVER (", "DENSE_RANK() OVER (", "LAG(", "LEAD(",
        "DATE_TRUNC('hour', ", "GENERATE_SERIES(", "REGEXP_MATCHES(", "UNNEST(",
    )

    fun parse(recentLines: List<String>): Context {
        val nonEmpty = recentLines.map { it.trimEnd() }.filter { it.isNotBlank() }
        val lastLine = nonEmpty.lastOrNull()?.trim().orEmpty()
        val lastLower = lastLine.lowercase()

        val mode = when {
            lastLower.startsWith("devorador>") || lastLower.startsWith("devourer>") -> ScreenMode.DEVOURER
            lastLower.startsWith("cronos [") -> ScreenMode.CRONOS
            lastLower.startsWith("sql") && lastLower.endsWith(">") -> ScreenMode.SQL
            lastLower.startsWith("editor") && lastLower.endsWith(">") -> ScreenMode.SQL
            lastLower.startsWith("estação>") || lastLower.startsWith("station>") -> ScreenMode.MENU
            lastLower.startsWith("pasto>") || lastLower.startsWith("pasture>") ||
                lastLower.startsWith("queries>") || lastLower.startsWith("ctf>") -> ScreenMode.MAP
            else -> {
                val joined = nonEmpty.takeLast(8).joinToString("\n").lowercase()
                when {
                    "devorador>" in joined || "devourer>" in joined -> ScreenMode.DEVOURER
                    "cronos [" in joined -> ScreenMode.CRONOS
                    "sql>" in joined || "sql*>" in joined || "sql->" in joined -> ScreenMode.SQL
                    "mapa da vigília" in joined || "vigil map" in joined -> ScreenMode.MAP
                    "a estação de vigília" in joined || "the vigil station" in joined -> ScreenMode.MENU
                    else -> ScreenMode.GENERIC
                }
            }
        }

        val joinedTail = nonEmpty.takeLast(35).joinToString("\n")
        val isEnglish = joinedTail.contains("New game") || joinedTail.contains("Vigil map") ||
            joinedTail.contains("Your goal") || joinedTail.contains("Query under attack")

        // Captura opções numeradas [1] ... visíveis no bloco mais recente.
        val menuOptions = ArrayList<Pair<String, String>>()
        for (line in nonEmpty.takeLast(22)) {
            val m = menuItemRegex.find(line) ?: continue
            val num = m.groupValues[1]
            val rawLabel = m.groupValues[2].substringBefore("·").substringBefore("[").trim()
            val shortLabel = if (rawLabel.length > 18) rawLabel.take(17) + "…" else rawLabel
            menuOptions.removeAll { it.first == num }
            menuOptions.add(num to shortLabel)
        }

        // Captura tabelas e colunas mencionadas na sala / /esquema / /dados.
        val tables = LinkedHashSet<String>()
        val columns = LinkedHashSet<String>()
        for (line in nonEmpty.takeLast(65)) {
            for (match in schemaRegex.findAll(line)) {
                val tbl = match.groupValues[1]
                if (tbl in ignoredWords) continue
                val rawCols = match.groupValues[2].split(',')
                    .map { it.trim().substringBefore(' ') }
                    .filter { it.matches(Regex("[a-z][a-z0-9_]{0,30}")) && it !in ignoredWords }
                if (rawCols.isNotEmpty()) {
                    tables.add(tbl)
                    columns.addAll(rawCols)
                }
            }
            val pipeMatch = headerPipeRegex.find(line)
            if (pipeMatch != null) {
                val headerCols = pipeMatch.groupValues[1].split('|')
                    .map { it.trim() }
                    .filter { it.matches(Regex("[a-z][a-z0-9_]{0,30}")) && it !in ignoredWords }
                if (headerCols.size >= 2) {
                    columns.addAll(headerCols)
                }
            }
        }

        val tailLower = joinedTail.lowercase()
        val hasDevorador = "devorador" in tailLower || "devourer" in tailLower
        val hasChefe = "chefe para entrar" in tailLower || "type boss to enter" in tailLower
        val hasLobo = "digite lobo" in tailLower || "type wolf" in tailLower

        return Context(
            mode = mode,
            menuOptions = menuOptions,
            tables = tables.toList().take(8),
            columns = columns.toList().take(18),
            hasDevorador = hasDevorador,
            hasChefe = hasChefe,
            hasLobo = hasLobo,
            isEnglish = isEnglish,
        )
    }

    fun activePrefix(text: String, cursor: Int): Pair<Int, String> {
        val safeCursor = cursor.coerceIn(0, text.length)
        var start = safeCursor
        while (start > 0) {
            val ch = text[start - 1]
            if (ch.isLetterOrDigit() || ch == '_' || ch == '/' || ch == '.') {
                start -= 1
            } else {
                break
            }
        }
        return start to text.substring(start, safeCursor)
    }

    fun autocomplete(ctx: Context, prefix: String): List<Suggestion> {
        val p = prefix.trim()
        if (p.isEmpty()) return emptyList()
        val pLow = p.lowercase()
        val results = ArrayList<Suggestion>()
        val seen = HashSet<String>()

        fun add(label: String, insertText: String, kind: TokenKind, immediate: Boolean = false) {
            val key = label.lowercase()
            if (seen.add(key)) {
                results.add(Suggestion(label, insertText, kind, immediate))
            }
        }

        // 1. Comandos com barra `/`
        if (pLow.startsWith("/")) {
            val cmds = when (ctx.mode) {
                ScreenMode.DEVOURER -> listOf("/atacar", "/checar", "/plano", "/indices", "/esquema", "/dados", "/dica", "/reset", "/voltar")
                ScreenMode.CRONOS -> listOf("/a", "/b", "/receitas", "/reset", "/voltar")
                else -> listOf("/dados", "/esquema", "/relacoes", "/dica", "/checar", "/plano", "/preencher", "/editor", "/guia", "/comandos", "/voltar")
            }
            for (cmd in cmds) {
                if (cmd.startsWith(pLow)) {
                    add(cmd, cmd, TokenKind.COMMAND, immediate = true)
                }
            }
            return results.take(10)
        }

        // 2. Tabelas e colunas detectadas na sala atual têm prioridade máxima!
        for (tbl in ctx.tables) {
            if (tbl.lowercase().startsWith(pLow)) {
                add(tbl, "$tbl ", TokenKind.TABLE)
            }
        }
        for (col in ctx.columns) {
            if (col.lowercase().startsWith(pLow)) {
                add(col, "$col ", TokenKind.COLUMN)
            }
        }

        // 3. Palavras-chave e funções SQL
        for (kw in sqlKeywords) {
            if (kw.lowercase().startsWith(pLow)) {
                add(kw.trim(), kw, TokenKind.KEYWORD)
            }
        }
        for (fn in sqlFunctions) {
            if (fn.lowercase().startsWith(pLow)) {
                add(fn.trim(), fn, TokenKind.FUNCTION)
            }
        }
        return results.take(12)
    }
}
