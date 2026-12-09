package io.github.lorenzodonato.ovelhaseletricas

/**
 * Inspeciona as linhas recentes do terminal para detectar automaticamente:
 * - o modo atual (Menu, Mapa, Sala SQL, Cronos A/B, Devorador de Milissegundos);
 * - opções numeradas `[1] ...` visíveis no menu;
 * - tabelas e colunas APENAS da sala/cena atual (cortando na última transição de tela);
 * - sugestões inteligentes de autocomplete, incluindo colunas qualificadas (`o.carga`).
 */
object TerminalContextParser {
    enum class ScreenMode { MENU, MAP, SQL, CRONOS, DEVOURER, CREATIVE, SCENE, GENERIC }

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
        "ASC ", "DESC ", "LIMIT ", "OFFSET ", "FETCH FIRST ", "ROWS WITH TIES", "AS ",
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

    // Prompt da última linha → tela. A ordem importa: o primeiro prefixo que casar vence.
    private val promptModes = listOf(
        listOf("devorador>", "devourer>") to ScreenMode.DEVOURER,
        listOf("cronos [") to ScreenMode.CRONOS,
        listOf("criativo>", "creative>") to ScreenMode.CREATIVE,
        listOf("cena>", "scene>") to ScreenMode.SCENE,
        listOf("estação>", "station>", "trilhas>", "tracks>") to ScreenMode.MENU,
        listOf("pasto>", "pasture>", "queries>", "ctf>") to ScreenMode.MAP,
    )

    // Quando a última linha não é um prompt conhecido, procura pistas nas linhas anteriores.
    private val sceneHints = listOf(
        listOf("devorador>", "devourer>") to ScreenMode.DEVOURER,
        listOf("cronos [") to ScreenMode.CRONOS,
        listOf("criativo>", "creative>") to ScreenMode.CREATIVE,
        listOf("sql>", "sql*>", "sql->") to ScreenMode.SQL,
        listOf("trilhas>", "tracks>", "trilhas do pós-jogo", "post-game tracks") to ScreenMode.MENU,
        listOf("mapa da vigília", "vigil map") to ScreenMode.MAP,
        listOf("a estação de vigília", "the vigil station") to ScreenMode.MENU,
    )

    private val trackItemRegex = Regex("""^\s{1,3}(\d{1,2})\s{1,2}([a-z]+)\s{2,}(.+)$""")

    internal fun detectMode(nonEmpty: List<String>): ScreenMode {
        val last = nonEmpty.lastOrNull()?.trim().orEmpty().lowercase()
        promptModes.firstOrNull { (prefixes, _) -> prefixes.any { last.startsWith(it) } }?.let { return it.second }
        if ((last.startsWith("sql") || last.startsWith("editor")) && last.endsWith(">")) return ScreenMode.SQL
        val joined = nonEmpty.takeLast(8).joinToString("\n").lowercase()
        return sceneHints.firstOrNull { (hints, _) -> hints.any { it in joined } }?.second ?: ScreenMode.GENERIC
    }

    private fun detectEnglish(tail: String): Boolean =
        listOf("New game", "Vigil map", "Your goal", "Your objective", "Query under attack", "Post-game tracks")
            .any { it in tail }

    private fun shortMenuLabel(full: String): String {
        val locked = full.contains("[fechado", ignoreCase = true) || full.contains("[locked", ignoreCase = true) ||
            full.contains("trancada", ignoreCase = true) || full.contains("locked:", ignoreCase = true)
        val base = full.substringBefore("·").substringBefore("[").trim()
            .replace("Ovelhas Elétricas ", "")
            .replace("Electric Sheep ", "")
        val prefix = if (locked) "🔒 " else ""
        return prefix + if (base.length > 22) base.take(21) + "…" else base
    }

    // Opções numeradas da cena atual: "[1] Continuar" no menu e "  5  genesis    Gênesis" no hub.
    private fun captureMenuOptions(sceneLines: List<String>): List<Pair<String, String>> {
        val options = LinkedHashMap<String, String>()
        for (line in sceneLines.takeLast(24)) {
            val menu = menuItemRegex.find(line)
            val track = if (menu == null) trackItemRegex.find(line) else null
            val num = menu?.groupValues?.get(1) ?: track?.groupValues?.get(1) ?: continue
            val full = menu?.groupValues?.get(2) ?: track!!.groupValues[3]
            options.remove(num)
            options[num] = shortMenuLabel(full.trim())
        }
        return options.toList()
    }

    private fun addIdentifier(columns: MutableSet<String>, raw: String) {
        val clean = raw.lowercase()
        if (identifierRegex.matches(clean) && clean !in ignoredWords) columns.add(clean)
    }

    private fun captureSignatures(line: String, tables: MutableSet<String>, columns: MutableSet<String>) {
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
    }

    // Tabelas e colunas só da cena atual, para não vazar o esquema de salas anteriores:
    // assinaturas tabela(col, ...), cabeçalhos de resultado e a listagem coluna | tipo de /esquema.
    private fun captureSchema(sceneLines: List<String>): Pair<List<String>, List<String>> {
        val tables = LinkedHashSet<String>()
        val columns = LinkedHashSet<String>()
        var inSchemaTable = false
        for ((idx, line) in sceneLines.withIndex()) {
            captureSignatures(line, tables, columns)
            val cells = splitPipeCells(line)
            val next = sceneLines.getOrNull(idx + 1).orEmpty()
            val isHeader = cells.size >= 2 && separatorLineRegex.matches(next) && '-' in next
            when {
                isHeader -> {
                    inSchemaTable = cells[0].lowercase() in setOf("coluna", "column") &&
                        cells[1].lowercase() in setOf("tipo", "type")
                    if (!inSchemaTable) cells.forEach { addIdentifier(columns, it) }
                }
                inSchemaTable && separatorLineRegex.matches(line) -> Unit
                inSchemaTable && cells.size >= 2 -> addIdentifier(columns, cells[0])
                inSchemaTable -> inSchemaTable = false
            }
        }
        return tables.toList().take(8) to columns.toList().take(20)
    }

    private fun roomBadgeFor(sceneLines: List<String>, mode: ScreenMode, isEnglish: Boolean): String {
        sceneLines.asReversed().map { it.trim() }.firstOrNull { roomHeaderRegex.find(it) != null }
            ?.let { return it.substringBefore("·").trim().take(20) }
        return when (mode) {
            ScreenMode.MENU -> if (isEnglish) "STATION" else "ESTAÇÃO"
            ScreenMode.MAP -> if (isEnglish) "VIGIL MAP" else "MAPA"
            ScreenMode.CRONOS -> "CRONOS A|B"
            ScreenMode.DEVOURER -> if (isEnglish) "DEVOURER" else "DEVORADOR"
            ScreenMode.CREATIVE -> if (isEnglish) "SANDBOX" else "PASTO LIVRE"
            ScreenMode.SQL -> "SQL"
            ScreenMode.SCENE -> if (isEnglish) "SCENE" else "CENA"
            ScreenMode.GENERIC -> "PG 17"
        }
    }

    private val happyHints = listOf(
        "sinal restaurado", "signal restored", "conquista", "achievement", "vitória", "victory",
        "desafio concluído", "challenge complete",
    )
    private val thinkingHints = listOf("error:", "erro:", "faltam", "missing")

    private fun moodFor(sceneLines: List<String>, mode: ScreenMode, hasLobo: Boolean): SheepMood {
        val recent = sceneLines.takeLast(12).joinToString("\n").lowercase()
        return when {
            happyHints.any { it in recent } -> SheepMood.HAPPY
            mode == ScreenMode.DEVOURER || hasLobo -> SheepMood.ALERT
            thinkingHints.any { it in recent } || mode == ScreenMode.SQL || mode == ScreenMode.CRONOS -> SheepMood.THINKING
            else -> SheepMood.IDLE
        }
    }

    fun parse(recentLines: List<String>): Context {
        val nonEmpty = recentLines.map { it.trimEnd() }.filter { it.isNotBlank() }
        val mode = detectMode(nonEmpty)
        val sceneLines = sliceCurrentScene(nonEmpty)
        val joinedTail = sceneLines.takeLast(35).joinToString("\n")
        val isEnglish = detectEnglish(joinedTail)
        val readsSchema = mode == ScreenMode.SQL || mode == ScreenMode.CRONOS || mode == ScreenMode.DEVOURER
        val (tables, columns) = if (readsSchema) captureSchema(sceneLines) else emptyList<String>() to emptyList()
        val tailLower = joinedTail.lowercase()
        val hasLobo = "digite lobo" in tailLower || "type wolf" in tailLower
        return Context(
            mode = mode,
            menuOptions = captureMenuOptions(sceneLines),
            tables = tables,
            columns = columns,
            hasDevorador = "devorador" in tailLower || "devourer" in tailLower,
            hasChefe = "chefe para entrar" in tailLower || "type boss to enter" in tailLower,
            hasLobo = hasLobo,
            isEnglish = isEnglish,
            roomBadge = roomBadgeFor(sceneLines, mode, isEnglish),
            progressBadge = progressRegex.findAll(joinedTail).lastOrNull()?.groupValues?.get(1).orEmpty(),
            mood = moodFor(sceneLines, mode, hasLobo),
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
