package io.github.lorenzodonato.ovelhaseletricas

/**
 * Inspeciona as linhas recentes do terminal para detectar automaticamente:
 * - o modo atual (Menu, Mapa, Sala SQL, Cronos A/B, Devorador de Milissegundos);
 * - opções numeradas `[1] ...` visíveis no menu;
 * - tabelas e colunas APENAS da sala/cena atual (cortando na última transição de tela);
 * - sugestões inteligentes de autocomplete, incluindo colunas qualificadas (`o.carga`).
 */
object TerminalContextParser {
    enum class ScreenMode { MENU, MAP, SQL, CRONOS, DEVOURER, CREATIVE, GENERIC }

    enum class SheepMood { IDLE, HAPPY, THINKING, ALERT }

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
        val roomBadge: String = "",
        val progressBadge: String = "",
        val mood: SheepMood = SheepMood.IDLE,
    )

    private val schemaRegex = Regex("""\b([a-z][a-z0-9_]{1,36})\s*\(([a-z0-9_,\s]+)\)""")
    private val menuItemRegex = Regex("""^\s*\[(\d+)]\s+(.+)$""")
    private val progressRegex = Regex("""(\d+/\d+)\s*(sinais|desafios|signals|challenges|história|story)""", RegexOption.IGNORE_CASE)
    private val separatorLineRegex = Regex("""^\s*[+\-|=\s]{5,}\s*$""")
    private val identifierRegex = Regex("""^[a-z][a-z0-9_]{0,30}$""")
    private val roomHeaderRegex = Regex(
        """^\s*([A-R]\s*/\s*(Vigília|Eco|Aurora|Vigil|Echo|Dawn)|Objetivo\s+\d+/\d+|Objective\s+\d+/\d+|Q\d+\s*·|C\d+\s*·|Fase\s+[IVX]+|Phase\s+[IVX]+)""",
        RegexOption.IGNORE_CASE,
    )
    private val ignoredWords = setOf(
        "select", "from", "where", "count", "sum", "avg", "min", "max", "coalesce", "nullif",
        "lower", "upper", "btrim", "round", "values", "exists", "array", "date_trunc", "unnest",
        "include", "using", "over", "grouping", "regexp_match", "regexp_matches", "generate_series",
        "on", "in", "as", "and", "or", "not", "by", "set", "into", "table", "index", "create",
        "drop", "alter", "explain", "analyze", "buffers", "format", "json", "integer", "text",
        "boolean", "numeric", "date", "timestamp", "timestamptz", "bigint", "varchar",
        "vigilia", "eco", "aurora", "normal", "dificil", "pesadelo", "ok",
        "coluna", "column", "tipo", "type", "nulo", "nullable", "padrao", "default", "chave", "key",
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

    private fun isSceneBoundary(line: String): Boolean {
        val t = line.trim()
        val low = t.lowercase()
        return low == "a estação de vigília" ||
            low == "the vigil station" ||
            low == "mapa da vigília" ||
            low == "vigil map" ||
            low.startsWith("o devorador de milissegundos") ||
            low.startsWith("the millisecond devourer") ||
            low.startsWith("cronos · bancada livre") ||
            low.startsWith("cronos · free console") ||
            low.startsWith("pasto livre") ||
            low.startsWith("free pasture") ||
            roomHeaderRegex.containsMatchIn(t)
    }

    private fun sliceCurrentScene(lines: List<String>): List<String> {
        val window = lines.takeLast(80)
        for (i in window.indices.reversed()) {
            if (isSceneBoundary(window[i])) {
                return window.subList(i, window.size)
            }
        }
        return window.takeLast(45)
    }

    private fun splitPipeCells(line: String): List<String> {
        if ('|' !in line) return emptyList()
        return line.trim().trim('|').split('|').map { it.trim() }
    }

    fun parse(recentLines: List<String>): Context {
        val nonEmpty = recentLines.map { it.trimEnd() }.filter { it.isNotBlank() }
        val lastLine = nonEmpty.lastOrNull()?.trim().orEmpty()
        val lastLower = lastLine.lowercase()

        val mode = when {
            lastLower.startsWith("devorador>") || lastLower.startsWith("devourer>") -> ScreenMode.DEVOURER
            lastLower.startsWith("cronos [") -> ScreenMode.CRONOS
            lastLower.startsWith("criativo>") || lastLower.startsWith("creative>") -> ScreenMode.CREATIVE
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
                    "criativo>" in joined || "creative>" in joined -> ScreenMode.CREATIVE
                    "sql>" in joined || "sql*>" in joined || "sql->" in joined -> ScreenMode.SQL
                    "mapa da vigília" in joined || "vigil map" in joined -> ScreenMode.MAP
                    "a estação de vigília" in joined || "the vigil station" in joined -> ScreenMode.MENU
                    else -> ScreenMode.GENERIC
                }
            }
        }

        val sceneLines = sliceCurrentScene(nonEmpty)
        val joinedTail = sceneLines.takeLast(35).joinToString("\n")
        val isEnglish = joinedTail.contains("New game") || joinedTail.contains("Vigil map") ||
            joinedTail.contains("Your goal") || joinedTail.contains("Your objective") ||
            joinedTail.contains("Query under attack")

        // Captura opções numeradas [1] ... visíveis no bloco da cena atual.
        val menuOptions = ArrayList<Pair<String, String>>()
        for (line in sceneLines.takeLast(24)) {
            val m = menuItemRegex.find(line) ?: continue
            val num = m.groupValues[1]
            val full = m.groupValues[2].trim()
            val locked = full.contains("[fechado", ignoreCase = true) || full.contains("[locked", ignoreCase = true)
            val baseLabel = full.substringBefore("·").substringBefore("[").trim()
                .replace("Ovelhas Elétricas ", "")
                .replace("Electric Sheep ", "")
            val prefix = if (locked) "🔒 " else ""
            val shortLabel = prefix + if (baseLabel.length > 22) baseLabel.take(21) + "…" else baseLabel
            menuOptions.removeAll { it.first == num }
            menuOptions.add(num to shortLabel)
        }

        // Captura tabelas e colunas APENAS da cena atual (evita vazar esquema de salas anteriores).
        val tables = LinkedHashSet<String>()
        val columns = LinkedHashSet<String>()
        if (mode == ScreenMode.SQL || mode == ScreenMode.CRONOS || mode == ScreenMode.DEVOURER) {
            var inSchemaTable = false
            for (idx in sceneLines.indices) {
                val line = sceneLines[idx]
                // 1) Assinaturas `tabela(col1, col2, ...)`
                for (match in schemaRegex.findAll(line)) {
                    val tbl = match.groupValues[1]
                    if (tbl in ignoredWords) continue
                    val rawCols = match.groupValues[2].split(',')
                        .map { it.trim().substringBefore(' ') }
                        .filter { identifierRegex.matches(it) && it !in ignoredWords }
                    if (rawCols.isNotEmpty()) {
                        tables.add(tbl)
                        columns.addAll(rawCols)
                    }
                }

                // 2) Cabeçalhos de tabela seguidos imediatamente por separador `---+---` / `+---+`
                val cells = splitPipeCells(line)
                val nextLine = sceneLines.getOrNull(idx + 1).orEmpty()
                val followedBySep = separatorLineRegex.matches(nextLine) && ('-' in nextLine)

                if (cells.size >= 2 && followedBySep) {
                    val c0 = cells[0].lowercase()
                    val c1 = cells[1].lowercase()
                    if ((c0 == "coluna" || c0 == "column") && (c1 == "tipo" || c1 == "type")) {
                        inSchemaTable = true
                    } else {
                        inSchemaTable = false
                        for (cell in cells) {
                            val clean = cell.lowercase()
                            if (identifierRegex.matches(clean) && clean !in ignoredWords) {
                                columns.add(clean)
                            }
                        }
                    }
                } else if (inSchemaTable) {
                    if (separatorLineRegex.matches(line)) {
                        continue
                    }
                    if (cells.size >= 2) {
                        val colName = cells[0].lowercase()
                        if (identifierRegex.matches(colName) && colName !in ignoredWords) {
                            columns.add(colName)
                        }
                    } else {
                        inSchemaTable = false
                    }
                }
            }
        }

        val tailLower = joinedTail.lowercase()
        val hasDevorador = "devorador" in tailLower || "devourer" in tailLower
        val hasChefe = "chefe para entrar" in tailLower || "type boss to enter" in tailLower
        val hasLobo = "digite lobo" in tailLower || "type wolf" in tailLower

        var roomBadge = ""
        for (line in sceneLines.asReversed()) {
            val trimmed = line.trim()
            val rm = roomHeaderRegex.find(trimmed)
            if (rm != null) {
                roomBadge = trimmed.substringBefore("·").trim().take(20)
                break
            }
        }
        if (roomBadge.isEmpty()) {
            roomBadge = when (mode) {
                ScreenMode.MENU -> if (isEnglish) "STATION" else "ESTAÇÃO"
                ScreenMode.MAP -> if (isEnglish) "VIGIL MAP" else "MAPA"
                ScreenMode.CRONOS -> "CRONOS A|B"
                ScreenMode.DEVOURER -> if (isEnglish) "DEVOURER" else "DEVORADOR"
                ScreenMode.CREATIVE -> if (isEnglish) "SANDBOX" else "PASTO LIVRE"
                ScreenMode.SQL -> "SQL"
                ScreenMode.GENERIC -> "PG 17"
            }
        }

        val progressBadge = progressRegex.findAll(joinedTail).lastOrNull()?.groupValues?.get(1).orEmpty()

        val recentTail = sceneLines.takeLast(12).joinToString("\n").lowercase()
        val mood = when {
            "sinal restaurado" in recentTail || "signal restored" in recentTail ||
                "conquista" in recentTail || "achievement" in recentTail ||
                "vitória" in recentTail || "victory" in recentTail ||
                "desafio concluído" in recentTail || "challenge complete" in recentTail -> SheepMood.HAPPY
            mode == ScreenMode.DEVOURER || hasLobo -> SheepMood.ALERT
            "error:" in recentTail || "erro:" in recentTail || "faltam" in recentTail ||
                "missing" in recentTail || mode == ScreenMode.SQL || mode == ScreenMode.CRONOS -> SheepMood.THINKING
            else -> SheepMood.IDLE
        }

        return Context(
            mode = mode,
            menuOptions = menuOptions,
            tables = tables.toList().take(8),
            columns = columns.toList().take(20),
            hasDevorador = hasDevorador,
            hasChefe = hasChefe,
            hasLobo = hasLobo,
            isEnglish = isEnglish,
            roomBadge = roomBadge,
            progressBadge = progressBadge,
            mood = mood,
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
                ScreenMode.DEVOURER -> listOf("/atacar", "/checar", "/plano", "/indices", "/esquema", "/dados", "/dica", "/limpar", "/reset", "/voltar")
                ScreenMode.CRONOS -> listOf("/a", "/b", "/locks", "/cancelar a", "/cancelar b", "/receitas", "/limpar", "/reset", "/voltar")
                ScreenMode.CREATIVE -> listOf("/modelo", "/dados", "/esquema", "/limpar", "/reset", "/voltar")
                else -> listOf("/dados", "/esquema", "/relacoes", "/dica", "/checar", "/explicacao", "/plano", "/preencher", "/editor", "/guia", "/limpar", "/cena", "/comandos", "/voltar")
            }
            for (cmd in cmds) {
                if (cmd.startsWith(pLow)) {
                    add(cmd, cmd, TokenKind.COMMAND, immediate = true)
                }
            }
            return results.take(10)
        }

        // 2. Qualificador de tabela/alias (`o.car` -> `o.carga `, `s.` -> todas colunas com `s.`)
        val dotIdx = p.lastIndexOf('.')
        if (dotIdx > 0) {
            val qualifier = p.substring(0, dotIdx + 1)
            val colPrefix = p.substring(dotIdx + 1).lowercase()
            for (col in ctx.columns) {
                if (colPrefix.isEmpty() || col.lowercase().startsWith(colPrefix)) {
                    add("$qualifier$col", "$qualifier$col ", TokenKind.COLUMN)
                }
            }
            if (colPrefix.isEmpty()) {
                add("$qualifier*", "$qualifier* ", TokenKind.COLUMN)
            }
            return results.take(12)
        }

        // 3. Tabelas e colunas detectadas na sala atual têm prioridade máxima!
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

        // 4. Palavras-chave e funções SQL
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
