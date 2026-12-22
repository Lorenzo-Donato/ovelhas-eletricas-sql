package io.github.lorenzodonato.ovelhaseletricas

/**
 * Inspeciona as linhas recentes do terminal para detectar automaticamente:
 * - o modo atual (Menu, Mapa, Sala SQL, Cronos A/B, Devorador de Milissegundos);
 * - opções numeradas `[1] ...` visíveis no menu;
 * - tabelas e colunas APENAS da sala/cena atual (cortando na última transição de tela);
 * - sugestões inteligentes de autocomplete, incluindo colunas qualificadas (`o.carga`).
 */
object TerminalContextParser {
    // CHOICE: o motor espera uma escolha ou um campo (prompt=campo), não uma consulta.
    enum class ScreenMode { MENU, MAP, SQL, CRONOS, DEVOURER, CREATIVE, CHOICE, GENERIC }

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
        // Sprite do chefe ou entidade em cena (pasta em assets/sprites), ou null.
        val portrait: String? = null,
        // Último mapa da Vigília desenhado na tela, para o tabuleiro tátil.
        val map: MapBoard? = null,
        // Cena em páginas esperando o jogador (prompt ‹ 1/3 ›): deslizar troca de página.
        val pager: Boolean = false,
        // Página atual e total da cena (0 quando não há cena paginada).
        val pagerPage: Int = 0,
        val pagerTotal: Int = 0,
        // Colunas de cada tabela da cena (assinaturas `tabela(a, b)` e fichas de /dados).
        val tableColumns: Map<String, List<String>> = emptyMap(),
        // Nomes em snake_case citados na cena (ex.: setor_nome no objetivo), candidatos a apelido.
        val sceneNames: List<String> = emptyList(),
        // Literais entre aspas simples citados na cena (ex.: 'sem setor'), para tocar em vez de digitar.
        val sceneLiterals: List<String> = emptyList(),
        // Botões da tela de escolha: opções [n], sim/não, Enter, voltar.
        val choices: List<Choices.Choice> = emptyList(),
        // O que o motor espera, quando ele avisa (sql, campo, mapa, editor, fragmento).
        val prompt: String? = null,
        // Começo da consulta quando o campo é um pedaço de SQL do /preencher.
        val fragmentPrefix: String = "",
        // O motor anunciou um chefe, lobo ou entidade em cena.
        val encounter: Boolean = false,
        // Última linha da tela (onde está o cursor).
        val promptLine: String = "",
    )

    private class Schema {
        val tables = LinkedHashSet<String>()
        val columns = LinkedHashSet<String>()
        val byTable = LinkedHashMap<String, LinkedHashSet<String>>()

        fun addColumn(table: String?, column: String) {
            columns.add(column)
            if (table != null) byTable.getOrPut(table) { LinkedHashSet() }.add(column)
        }
    }

    enum class BossState { NONE, OPEN, BLOCKED, DEFEATED }

    // Uma linha por distrito: três salas (letra e marca @ + > #) e o estado do chefe.
    data class MapRow(val rooms: List<Pair<Char, Char>>, val district: String, val boss: BossState)

    data class MapBoard(val rows: List<MapRow>) {
        val selected: Char? get() = rows.flatMap { it.rooms }.firstOrNull { it.second == '@' }?.first
    }

    private val schemaRegex = Regex("""\b([a-z][a-z0-9_]{1,36})\s*\(([a-z0-9_,\s]+(?:\s*\[(?:PK|FK->[a-z0-9_]+)\][a-z0-9_,\s]*)*)\)""")
    private val relationLabelRegex = Regex("""^\s*\[(TABELA|TABLE|VIEW|VIEW MATERIALIZADA|MATERIALIZED VIEW|TABELA PARTICIONADA|PARTITIONED TABLE)]\s+([a-z][a-z0-9_]{0,36})\s*$""")
    private val snakeNameRegex = Regex("""\b[a-z][a-z0-9]*_[a-z0-9_]*[a-z0-9]\b""")
    private val menuItemRegex = Regex("""^\s*\[(\d+)]\s+(.+)$""")
    private val progressRegex = Regex("""(\d+/\d+)\s*(sinais|desafios|signals|challenges|história|story)""", RegexOption.IGNORE_CASE)
    private val separatorLineRegex = Regex("""^\s*[+\-|=\s]{5,}\s*$""")
    private val identifierRegex = Regex("""^[a-z][a-z0-9_]{0,30}$""")
    private val roomHeaderRegex = Regex(
        """^\s*([A-R]\s*/\s*(Faísca|Pulso|Vigília|Eco|Aurora|Spark|Pulse|Vigil|Echo|Dawn)|Objetivo\s+\d+/\d+|Objective\s+\d+/\d+|Q\d+\s*·|C\d+\s*·|Fase\s+[IVX]+|Phase\s+[IVX]+)""",
        RegexOption.IGNORE_CASE,
    )
    private val ignoredWords = setOf(
        "select", "from", "where", "count", "sum", "avg", "min", "max", "coalesce", "nullif",
        "lower", "upper", "btrim", "round", "values", "exists", "array", "date_trunc", "unnest",
        "include", "using", "over", "grouping", "regexp_match", "regexp_matches", "generate_series",
        "on", "in", "as", "and", "or", "not", "by", "set", "into", "table", "index", "create",
        "drop", "alter", "explain", "analyze", "buffers", "format", "json", "integer", "text",
        "boolean", "numeric", "date", "timestamp", "timestamptz", "bigint", "varchar",
        "faisca", "pulso", "vigilia", "eco", "aurora", "spark", "pulse", "vigil", "echo", "dawn",
        "normal", "dificil", "pesadelo", "ok", "pk", "fk",
        "coluna", "column", "tipo", "type", "nulo", "nullable", "padrao", "default", "chave", "key",
    )

    private val sqlKeywords = listOf(
        "SELECT ", "DISTINCT ", "FROM ", "WHERE ", "JOIN ", "LEFT JOIN ", "RIGHT JOIN ",
        "INNER JOIN ", "CROSS JOIN ", "ON ", "USING (", "GROUP BY ", "HAVING ", "ORDER BY ",
        "ASC", "DESC", "LIMIT ", "OFFSET ", "FETCH FIRST ", "ROWS WITH TIES", "AS ",
        "AND ", "OR ", "NOT ", "IS NULL", "IS NOT NULL", "IS DISTINCT FROM ", "IS NOT DISTINCT FROM ",
        "IN (", "BETWEEN ", "LIKE '",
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
        "COALESCE(", "NULLIF(", "LOWER(", "UPPER(", "BTRIM(", "LENGTH(", "SUBSTRING(", "ROUND(",
        "ROW_NUMBER() OVER (", "DENSE_RANK() OVER (", "LAG(", "LEAD(",
        "DATE_TRUNC('hour', ", "GENERATE_SERIES(", "REGEXP_MATCHES(", "UNNEST(",
    )

    // Títulos que abrem uma tela nova: o contexto (tabelas, opções) recomeça neles.
    private val boundaryTitles = setOf(
        "a estação de vigília", "the vigil station", "mapa da vigília", "vigil map",
        "coliseu dos sonhos", "dream colosseum", "memórias da vigília", "vigil memories",
        "dificuldade da jornada", "journey difficulty",
    )
    private val boundaryPrefixes = listOf(
        "o devorador de milissegundos", "the millisecond devourer", "cronos · bancada livre",
        "cronos · free console", "pasto livre", "free pasture",
        "antes do primeiro sonho", "before the first dream",
        "jornadas salvas", "saved journeys",
        "exploração do pasto", "pasture exploration",
        "diário de segredos", "secrets journal",
    )

    private fun isSceneBoundary(line: String): Boolean {
        val t = line.trim()
        val low = t.lowercase()
        return low in boundaryTitles || boundaryPrefixes.any { low.startsWith(it) } || roomHeaderRegex.containsMatchIn(t)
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

    // Prompts que encerram a tela atual, na ordem em que são testados.
    private val promptModes: List<Pair<List<String>, ScreenMode>> = listOf(
        listOf("devorador>", "devourer>") to ScreenMode.DEVOURER,
        listOf("cronos [") to ScreenMode.CRONOS,
        listOf("criativo>", "creative>") to ScreenMode.CREATIVE,
        listOf("estação>", "station>") to ScreenMode.MENU,
        listOf("pasto>", "pasture>", "queries>", "ctf>", "trilhas>", "tracks>", "coliseu>", "colosseum>") to ScreenMode.MAP,
    )

    // Quando o prompt não decide, as últimas linhas dão a pista.
    private val tailModes: List<Pair<List<String>, ScreenMode>> = listOf(
        listOf("devorador>", "devourer>") to ScreenMode.DEVOURER,
        listOf("cronos [") to ScreenMode.CRONOS,
        listOf("criativo>", "creative>") to ScreenMode.CREATIVE,
        listOf("sql>", "sql*>", "sql->") to ScreenMode.SQL,
        listOf("mapa da vigília", "vigil map", "trilhas>", "tracks>") to ScreenMode.MAP,
        listOf("a estação de vigília", "the vigil station") to ScreenMode.MENU,
    )

    // Retratos em pixel art: o primeiro nome que aparece no fim da tela escolhe o sprite.
    private val portraitHints: List<Pair<List<String>, String>> = listOf(
        listOf("lobo desmascarado", "wolf unmasked") to "wolf-after",
        listOf("lobo infiltrado", "wolf in the flock", "digite lobo", "type wolf") to "wolf-before",
        listOf("ovelha anômala", "anomalous sheep") to "anomalous-sheep",
        listOf("pastor de três cabeças", "three-headed shepherd") to "three-headed-shepherd",
        listOf("tesoura de íris", "íris's shears") to "the-iris-shears",
        listOf("o arquivista", "the archivist") to "the-archivist",
        listOf("relojoeiro", "clockmaker") to "the-clockmaker",
        listOf("deus astronauta", "astronaut god") to "the-astronaut-god",
        listOf("hidra cartesiana", "cartesian hydra") to "cartesian-hydra",
        listOf("deus da redundância", "god of redundancy") to "god-of-redundancy",
        listOf("arquivo de íris", "iris's archive") to "the-iris-archive",
        listOf("devorador de milissegundos", "millisecond devourer") to "the-millisecond-devourer",
        listOf("leviatã ·", "leviathan ·") to "leviathan",
        listOf("horizonte ·", "horizon ·") to "horizon",
        listOf("apoteose ·", "apotheosis ·", "cidade dos sonhos", "city of dreams") to "the-eternal-shepherd",
    )

    private fun firstMatch(text: String, table: List<Pair<List<String>, ScreenMode>>, atStart: Boolean): ScreenMode? =
        table.firstOrNull { (needles, _) ->
            needles.any { if (atStart) text.startsWith(it) else it in text }
        }?.second

    internal fun detectMode(nonEmpty: List<String>): ScreenMode {
        val lastLower = nonEmpty.lastOrNull()?.trim().orEmpty().lowercase()
        firstMatch(lastLower, promptModes, atStart = true)?.let { return it }
        if ((lastLower.startsWith("sql") || lastLower.startsWith("editor")) && lastLower.endsWith(">")) {
            return ScreenMode.SQL
        }
        val joined = nonEmpty.takeLast(8).joinToString("\n").lowercase()
        return firstMatch(joined, tailModes, atStart = false) ?: ScreenMode.GENERIC
    }

    internal fun detectPortrait(mode: ScreenMode, recentTail: String): String? {
        portraitHints.firstOrNull { (needles, _) -> needles.any { it in recentTail } }?.let { return it.second }
        return when (mode) {
            ScreenMode.DEVOURER -> "the-millisecond-devourer"
            ScreenMode.CRONOS -> "cronos"
            else -> null
        }
    }

    // Opções numeradas [1] ... visíveis no bloco da cena atual.
    private fun menuOptionsOf(sceneLines: List<String>): List<Pair<String, String>> {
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
        return menuOptions
    }

    private fun identifierOrNull(raw: String): String? {
        val clean = raw.lowercase()
        return clean.takeIf { identifierRegex.matches(it) && it !in ignoredWords }
    }

    // Assinaturas `tabela(col1, col2, ...)`.
    private fun collectSignatures(line: String, schema: Schema) {
        for (match in schemaRegex.findAll(line)) {
            val tbl = match.groupValues[1]
            if (tbl in ignoredWords) continue
            val rawCols = match.groupValues[2].split(',')
                .map { it.trim().substringBefore(' ') }
                .filter { identifierRegex.matches(it) && it !in ignoredWords }
            if (rawCols.isNotEmpty()) {
                schema.tables.add(tbl)
                rawCols.forEach { schema.addColumn(tbl, it) }
            }
        }
    }

    private fun isSchemaHeader(cells: List<String>): Boolean {
        val c0 = cells[0].lowercase()
        val c1 = cells[1].lowercase()
        return (c0 == "coluna" || c0 == "column") && (c1 == "tipo" || c1 == "type")
    }

    // Tabelas e colunas APENAS da cena atual (evita vazar esquema de salas anteriores).
    // A ficha de /dados (`[TABELA] nome` seguida de `coluna | tipo`) liga cada coluna à sua tabela.
    private fun schemaOf(sceneLines: List<String>): Schema {
        val schema = Schema()
        var inSchemaTable = false
        var relation: String? = null
        for (idx in sceneLines.indices) {
            val line = sceneLines[idx]
            collectSignatures(line, schema)
            val label = relationLabelRegex.find(line)
            if (label != null) {
                relation = label.groupValues[2]
                schema.tables.add(label.groupValues[2])
            }
            val cells = splitPipeCells(line)
            val nextLine = sceneLines.getOrNull(idx + 1).orEmpty()
            val followedBySep = separatorLineRegex.matches(nextLine) && ('-' in nextLine)
            when {
                cells.size >= 2 && followedBySep -> {
                    inSchemaTable = isSchemaHeader(cells)
                    if (!inSchemaTable) cells.mapNotNull { identifierOrNull(it) }.forEach { schema.addColumn(null, it) }
                }
                !inSchemaTable || separatorLineRegex.matches(line) -> Unit
                cells.size >= 2 -> identifierOrNull(cells[0])?.let { schema.addColumn(relation, it) }
                else -> inSchemaTable = false
            }
        }
        return schema
    }

    private fun sceneNamesOf(sceneLines: List<String>, schema: Schema): List<String> {
        val out = LinkedHashSet<String>()
        for (line in sceneLines) {
            for (m in snakeNameRegex.findAll(line)) {
                val name = m.value
                if (name !in schema.columns && name !in schema.tables && name.length <= 30) out.add(name)
            }
        }
        return out.toList().takeLast(6)
    }

    private fun roomBadgeOf(sceneLines: List<String>, mode: ScreenMode, isEnglish: Boolean): String {
        for (line in sceneLines.asReversed()) {
            val trimmed = line.trim()
            if (roomHeaderRegex.find(trimmed) != null) {
                return trimmed.substringBefore("·").trim().take(20)
            }
        }
        return when (mode) {
            ScreenMode.MENU -> if (isEnglish) "STATION" else "ESTAÇÃO"
            ScreenMode.MAP -> if (isEnglish) "VIGIL MAP" else "MAPA"
            ScreenMode.CRONOS -> "CRONOS A|B"
            ScreenMode.DEVOURER -> if (isEnglish) "DEVOURER" else "DEVORADOR"
            ScreenMode.CREATIVE -> if (isEnglish) "SANDBOX" else "PASTO LIVRE"
            ScreenMode.SQL -> "SQL"
            ScreenMode.CHOICE -> if (isEnglish) "CHOOSE" else "ESCOLHA"
            ScreenMode.GENERIC -> "PG 17"
        }
    }

    private val happyWords = listOf(
        "sinal restaurado", "signal restored", "conquista", "achievement", "vitória", "victory",
        "desafio concluído", "challenge complete", "segredo do pasto descoberto", "pasture secret uncovered",
    )
    private val thinkingWords = listOf("error:", "erro:", "faltam", "missing")

    private fun moodOf(recentTail: String, mode: ScreenMode, hasLobo: Boolean, encounter: Boolean = false): SheepMood = when {
        happyWords.any { it in recentTail } -> SheepMood.HAPPY
        mode == ScreenMode.DEVOURER || hasLobo || encounter -> SheepMood.ALERT
        thinkingWords.any { it in recentTail } || mode == ScreenMode.SQL || mode == ScreenMode.CRONOS -> SheepMood.THINKING
        else -> SheepMood.IDLE
    }

    private val englishMarkers = listOf(
        "New game", "Vigil map", "Your goal", "Your objective", "Query under attack",
        "Before the First Dream", "Pasture Exploration", "Secrets Journal",
    )

    private val pagerRegex = Regex("""^‹ (\d+)/(\d+) ›""")

    internal fun isPagerPrompt(lastLine: String): Boolean = pagerRegex.containsMatchIn(lastLine.trim())

    internal fun pagerPosition(lastLine: String): Pair<Int, Int> =
        pagerRegex.find(lastLine.trim())?.let { it.groupValues[1].toInt() to it.groupValues[2].toInt() } ?: (0 to 0)

    private val mapCellRegex = Regex("""\[([@+>#])([A-R])]""")

    // Lê o mapa mais recente: linhas com três salas [xA]--[xB]--[xC], o nome do distrito e o chefe.
    internal fun parseMapBoard(lines: List<String>): MapBoard? {
        val rows = ArrayList<MapRow>()
        for (line in lines.takeLast(40).asReversed()) {
            val cells = mapCellRegex.findAll(line).map { it.groupValues[2][0] to it.groupValues[1][0] }.toList()
            if (cells.size != 3) {
                if (rows.isNotEmpty() && line.contains("||").not()) break
                continue
            }
            val after = line.substringAfterLast(']').trim()
            val district = after.substringBefore(" · ").trim()
            val low = after.lowercase()
            val boss = when {
                "chefe vencido" in low || "boss defeated" in low -> BossState.DEFEATED
                "lobo" in low || "wolf" in low -> BossState.BLOCKED
                "chefe" in low || "boss" in low -> BossState.OPEN
                else -> BossState.NONE
            }
            rows.add(0, MapRow(cells, district, boss))
            if (rows.size == 6) break
        }
        return if (rows.size == 6) MapBoard(rows) else null
    }

    private val literalRegex = Regex("""'([^'\n]{1,40})'""")

    private fun sceneLiteralsOf(sceneLines: List<String>): List<String> {
        val out = LinkedHashSet<String>()
        for (line in sceneLines.dropLast(1)) {
            if ('|' in line) continue
            for (m in literalRegex.findAll(line)) {
                val value = m.groupValues[1]
                if (value.isNotBlank() && !value.contains("--")) {
                    out.remove(value)
                    out.add(value)
                }
            }
        }
        return out.toList().takeLast(8)
    }

    // O motor diz o tipo de entrada; o texto continua decidindo as telas especiais.
    internal fun resolveMode(textMode: ScreenMode, engine: EngineEvents.Snapshot, lastLine: String): ScreenMode {
        val special = textMode == ScreenMode.DEVOURER || textMode == ScreenMode.CRONOS
        val low = lastLine.trim().lowercase()
        return when (engine.prompt) {
            "sql", "editor", EngineEvents.PROMPT_FRAGMENT -> if (special) textMode else ScreenMode.SQL
            "campo" -> if (low.startsWith("criativo>") || low.startsWith("creative>")) ScreenMode.CREATIVE else ScreenMode.CHOICE
            "mapa" -> if (textMode == ScreenMode.SQL) ScreenMode.GENERIC else textMode
            else -> textMode
        }
    }

    // Telas de escolha: campo do motor, tela genérica, ou lista no mapa sem tabuleiro (coliseu).
    private fun choicesOf(mode: ScreenMode, map: MapBoard?, pager: Boolean, sceneLines: List<String>, english: Boolean): List<Choices.Choice> {
        val wanted = !pager && (mode == ScreenMode.CHOICE || mode == ScreenMode.GENERIC || (mode == ScreenMode.MAP && map == null))
        return if (wanted) Choices.detect(sceneLines, sceneLines.lastOrNull().orEmpty(), english) else emptyList()
    }

    fun parse(recentLines: List<String>, engine: EngineEvents.Snapshot = EngineEvents.Snapshot()): Context {
        val nonEmpty = recentLines.map { it.trimEnd() }.filter { it.isNotBlank() }
        val lastLine = nonEmpty.lastOrNull().orEmpty()
        val mode = resolveMode(detectMode(nonEmpty), engine, lastLine)
        val sceneLines = sliceCurrentScene(nonEmpty)
        val joinedTail = sceneLines.takeLast(35).joinToString("\n")
        val isEnglish = englishMarkers.any { it in joinedTail }
        val schemaMode = mode == ScreenMode.SQL || mode == ScreenMode.CRONOS || mode == ScreenMode.DEVOURER
        val schema = if (schemaMode) schemaOf(sceneLines) else Schema()

        val tailLower = joinedTail.lowercase()
        val hasLobo = "digite lobo" in tailLower || "type wolf" in tailLower
        val recentTail = sceneLines.takeLast(12).joinToString("\n").lowercase()
        val portrait = if (engine.portraitKnown) engine.portrait else detectPortrait(mode, recentTail)
        val encounter = engine.portraitKnown && engine.portrait != null
        val map = if (mode == ScreenMode.MAP) parseMapBoard(sceneLines) else null
        val pager = isPagerPrompt(lastLine)
        return Context(
            mode = mode,
            menuOptions = menuOptionsOf(sceneLines),
            tables = schema.tables.toList().take(8),
            columns = schema.columns.toList().take(20),
            hasDevorador = "devorador" in tailLower || "devourer" in tailLower,
            hasChefe = "chefe para entrar" in tailLower || "type boss to enter" in tailLower,
            hasLobo = hasLobo,
            isEnglish = isEnglish,
            roomBadge = roomBadgeOf(sceneLines, mode, isEnglish),
            progressBadge = progressRegex.findAll(joinedTail).lastOrNull()?.groupValues?.get(1).orEmpty(),
            mood = moodOf(recentTail, mode, hasLobo, encounter),
            portrait = portrait,
            map = map,
            pager = pager,
            pagerPage = pagerPosition(lastLine).first,
            pagerTotal = pagerPosition(lastLine).second,
            tableColumns = schema.byTable.mapValues { it.value.toList() },
            sceneNames = if (schemaMode) sceneNamesOf(sceneLines, schema) else emptyList(),
            sceneLiterals = if (schemaMode) sceneLiteralsOf(sceneLines) else emptyList(),
            choices = choicesOf(mode, map, pager, sceneLines, isEnglish),
            prompt = engine.prompt,
            fragmentPrefix = engine.fragmentPrefix.takeIf { engine.prompt == EngineEvents.PROMPT_FRAGMENT }.orEmpty(),
            encounter = encounter,
            promptLine = lastLine.trim(),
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
                else -> listOf("/dados", "/esquema", "/tabelas", "/relacoes", "/etapas", "/dica", "/checar", "/explicacao", "/plano", "/preencher", "/editor", "/guia", "/limpar", "/cena", "/comandos", "/voltar")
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
