package io.github.lorenzodonato.ovelhaseletricas

/**
 * Realce da consulta em montagem, para o painel abaixo da cena. Puro Kotlin: diz o papel de
 * cada trecho (palavra-chave, função, tabela, coluna, texto, número), qual par de parênteses
 * envolve o cursor e o que ainda falta fechar. Quem desenha é o [QueryPanel].
 */
internal object SqlHighlight {
    enum class Role { KEYWORD, FUNCTION, TABLE, COLUMN, LITERAL, NUMBER, OPERATOR, PAREN, COMMENT, PLAIN }

    data class Span(val start: Int, val end: Int, val role: Role)

    /** O que ainda falta na consulta: parênteses abertos, aspas abertas ou um `)` sobrando. */
    data class Status(val openParens: Int, val openQuote: Boolean, val strayClose: Boolean, val complete: Boolean)

    /** Par de parênteses em volta do cursor; [close] é -1 enquanto ainda não foi fechado. */
    data class Enclosing(val open: Int, val close: Int, val opener: String?)

    private val keywords = setOf(
        "select", "from", "where", "and", "or", "not", "null", "is", "in", "as", "on", "join", "left", "right",
        "inner", "outer", "full", "cross", "natural", "lateral", "using", "group", "by", "order", "having",
        "limit", "offset", "distinct", "with", "recursive", "union", "all", "except", "intersect", "insert",
        "into", "values", "update", "set", "delete", "returning", "create", "table", "view", "index", "drop",
        "alter", "add", "column", "primary", "key", "references", "foreign", "unique", "check", "default",
        "begin", "commit", "rollback", "savepoint", "release", "transaction", "case", "when", "then", "else",
        "end", "like", "ilike", "between", "exists", "asc", "desc", "nulls", "first", "last", "true", "false",
        "over", "partition", "window", "filter", "any", "some", "conflict", "do", "nothing", "if",
    )

    private val namedOpeners = setOf("IN", "EXISTS", "VALUES", "OVER", "FILTER")

    private enum class Raw { WORD, QUOTED_NAME, STRING, NUMBER, COMMENT, OPEN, CLOSE, DOT, SYMBOL }

    private data class Tok(val start: Int, val end: Int, val raw: Raw)

    fun spans(sql: String, tables: Collection<String>, columns: Collection<String>): List<Span> {
        val toks = tokenize(sql)
        val tableNames = tables.map { it.lowercase() }.toMutableSet()
        val columnNames = columns.map { it.lowercase() }.toSet()
        // Nomes de CTE (`etapa AS (`) e apelidos (`ovelhas AS o`, `setores s`) contam como tabela.
        val words = toks.withIndex().filter { it.value.raw == Raw.WORD }
        for ((i, t) in words) {
            val low = sql.substring(t.start, t.end).lowercase()
            val next = toks.getOrNull(i + 1)
            val afterNext = toks.getOrNull(i + 2)
            if (next != null && afterNext?.raw == Raw.OPEN && sql.substring(next.start, next.end).equals("as", true)) {
                tableNames.add(low)
            }
        }
        for ((i, t) in words) {
            if (sql.substring(t.start, t.end).lowercase() !in tableNames) continue
            val alias = aliasAfter(sql, toks, i) ?: continue
            tableNames.add(alias)
        }
        return toks.mapIndexed { i, t -> Span(t.start, t.end, roleOf(sql, toks, i, tableNames, columnNames)) }
    }

    private fun aliasAfter(sql: String, toks: List<Tok>, i: Int): String? {
        var j = i + 1
        if (toks.getOrNull(j)?.let { it.raw == Raw.WORD && sql.substring(it.start, it.end).equals("as", true) } == true) j++
        val t = toks.getOrNull(j)?.takeIf { it.raw == Raw.WORD } ?: return null
        val low = sql.substring(t.start, t.end).lowercase()
        return low.takeIf { it !in keywords && toks.getOrNull(j + 1)?.raw != Raw.OPEN }
    }

    private fun roleOf(sql: String, toks: List<Tok>, i: Int, tables: Set<String>, columns: Set<String>): Role {
        val t = toks[i]
        return when (t.raw) {
            Raw.STRING -> Role.LITERAL
            Raw.NUMBER -> Role.NUMBER
            Raw.COMMENT -> Role.COMMENT
            Raw.OPEN, Raw.CLOSE -> Role.PAREN
            Raw.SYMBOL -> Role.OPERATOR
            Raw.DOT -> Role.PLAIN
            Raw.QUOTED_NAME -> Role.COLUMN
            Raw.WORD -> wordRole(sql.substring(t.start, t.end).lowercase(), toks.getOrNull(i - 1), toks.getOrNull(i + 1), tables, columns)
        }
    }

    private fun wordRole(low: String, prev: Tok?, next: Tok?, tables: Set<String>, columns: Set<String>): Role = when {
        next?.raw == Raw.DOT -> Role.TABLE
        prev?.raw == Raw.DOT -> Role.COLUMN
        low in keywords -> Role.KEYWORD
        next?.raw == Raw.OPEN -> Role.FUNCTION
        low in tables -> Role.TABLE
        low in columns -> Role.COLUMN
        else -> Role.PLAIN
    }

    /**
     * Consulta formatada só para leitura: cláusulas em linhas próprias, AND/OR recuados e
     * subconsultas e CTEs indentadas. [map] leva cada posição do texto digitado (inclusive o
     * fim) à posição no texto formatado, para o cursor e o realce caírem no lugar certo.
     */
    class Formatted(val text: String, private val map: IntArray) {
        fun at(original: Int): Int = map[original.coerceIn(0, map.size - 1)]
    }

    private val clauseBreaks = setOf(
        "from", "where", "group", "order", "having", "limit", "offset", "union", "except", "intersect",
        "returning", "set", "values", "window",
    )
    private val joinModifiers = setOf("left", "right", "inner", "full", "cross", "natural", "outer")
    private val conditionClauses = setOf("where", "having", "on")

    private class Frame(val query: Boolean, val indent: Int) {
        var clause: String? = null
        var betweenPending = false
    }

    fun format(sql: String): Formatted = Formatter(sql, tokenize(sql)).run()

    private class Formatter(private val sql: String, private val toks: List<Tok>) {
        private val out = StringBuilder()
        private val map = IntArray(sql.length + 1)
        private val frames = arrayListOf(Frame(query = true, indent = 0))

        fun run(): Formatted {
            toks.indices.forEach(::emit)
            val lastEnd = toks.lastOrNull()?.end ?: 0
            for (g in lastEnd..sql.length) map[g] = if (g == lastEnd || toks.isEmpty()) out.length else out.length + 1
            if (sql.length > lastEnd && toks.isNotEmpty()) out.append(' ')
            return Formatted(out.toString(), map)
        }

        private fun wordAt(i: Int): String? =
            toks.getOrNull(i)?.takeIf { it.raw == Raw.WORD }?.let { sql.substring(it.start, it.end).lowercase() }

        private fun lineEmpty() = out.substring(out.lastIndexOf('\n') + 1).isBlank()

        private fun newline(indent: Int) {
            while (out.isNotEmpty() && out.last() == ' ') out.setLength(out.length - 1)
            if (out.isNotEmpty() && out.last() != '\n') out.append('\n')
            repeat(indent) { out.append("  ") }
        }

        private fun emit(i: Int) {
            val t = toks[i]
            val word = wordAt(i)
            separate(i, word)
            word?.let { track(frames.last(), it) }
            // Posições entre tokens: logo depois do anterior, ou logo antes deste.
            val prev = toks.getOrNull(i - 1)
            val gapStart = prev?.end ?: 0
            for (g in gapStart until t.start) map[g] = if (g == gapStart && prev != null) map[prev.end - 1] + 1 else out.length
            for (k in t.start until t.end) map[k] = out.length + (k - t.start)
            // Palavras-chave em maiúsculas (mesmo tamanho, o mapa de posições continua valendo).
            if (word != null && word in keywords) out.append(word.uppercase()) else out.append(sql, t.start, t.end)
            if (t.raw == Raw.OPEN) open(i) else if (t.raw == Raw.CLOSE && frames.size > 1) frames.removeAt(frames.size - 1)
        }

        // Antes do token: quebra de linha (cláusula, AND/OR, fim de subconsulta) ou um espaço.
        private fun separate(i: Int, word: String?) {
            val t = toks[i]
            val prev = toks.getOrNull(i - 1) ?: return
            val frame = frames.last()
            when {
                prev.raw == Raw.COMMENT -> newline(frame.indent)
                t.raw == Raw.CLOSE && frame.query && frames.size > 1 -> newline(frames[frames.size - 2].indent)
                lineEmpty() -> Unit
                word != null && frame.query && breaksBefore(word, wordAt(i - 1), wordAt(i + 1), prev.raw, frame) ->
                    newline(frame.indent + if (word == "and" || word == "or") 1 else 0)
                spaced(sql, prev, t) -> out.append(' ')
            }
        }

        private fun open(i: Int) {
            val next = wordAt(i + 1)
            val query = next == "select" || next == "with"
            val indent = frames.last().indent
            frames.add(Frame(query, if (query) indent + 1 else indent))
            if (query) newline(indent + 1)
        }
    }

    private fun breaksBefore(word: String, prevWord: String?, nextWord: String?, prevRaw: Raw, frame: Frame): Boolean {
        return when (word) {
            "select" -> prevRaw != Raw.OPEN && prevWord != "all" && prevWord != "union"
            "join" -> prevWord !in joinModifiers
            in joinModifiers -> prevWord !in joinModifiers && (nextWord == "join" || nextWord == "outer")
            "and", "or" -> frame.clause in conditionClauses && !(word == "and" && frame.betweenPending)
            in clauseBreaks -> !(word == "set" && prevWord == "update") && !(word == "values" && prevWord == "default")
            else -> false
        }
    }

    private fun track(frame: Frame, word: String) {
        when (word) {
            "between" -> frame.betweenPending = true
            "and" -> frame.betweenPending = false
            "where", "having", "on", "select", "from", "group", "order", "limit", "set" -> frame.clause = word
            "join" -> frame.clause = "join"
        }
    }

    // Espaço entre dois tokens: nada depois de "(" e ".", antes de ")", ",", ";" e "."; função
    // colada ao "("; operadores que já vinham juntos (>=, <>, ::, ||) continuam juntos.
    private val glueAfter = setOf(Raw.OPEN, Raw.DOT)
    private val glueBefore = setOf(Raw.CLOSE, Raw.DOT)

    private fun spaced(sql: String, a: Tok, b: Tok): Boolean {
        if (a.raw in glueAfter || b.raw in glueBefore) return false
        if (b.raw == Raw.SYMBOL && sql[b.start] in ",;") return false
        if (b.raw == Raw.OPEN && a.raw == Raw.WORD) return sql.substring(a.start, a.end).lowercase() in keywords
        return a.end != b.start || !(gluedSymbols(sql, a, b))
    }

    // >=, <>, ::, || e x::int continuam juntos como foram digitados.
    private fun gluedSymbols(sql: String, a: Tok, b: Tok): Boolean =
        (a.raw == Raw.SYMBOL && b.raw == Raw.SYMBOL) || sql[a.end - 1] == ':' || sql[b.start] == ':'

    private fun tokenize(sql: String): List<Tok> {
        val out = ArrayList<Tok>()
        var i = 0
        while (i < sql.length) {
            val c = sql[i]
            val start = i
            val raw = when {
                c.isWhitespace() -> null.also { i++ }
                c == '-' && sql.startsWith("--", i) -> Raw.COMMENT.also { i = sql.indexOf('\n', i).let { e -> if (e < 0) sql.length else e } }
                c == '\'' -> Raw.STRING.also { i = endOfQuoted(sql, i, '\'') }
                c == '"' -> Raw.QUOTED_NAME.also { i = endOfQuoted(sql, i, '"') }
                c.isDigit() -> Raw.NUMBER.also { while (i < sql.length && (sql[i].isDigit() || sql[i] == '.')) i++ }
                c.isLetter() || c == '_' -> Raw.WORD.also { while (i < sql.length && (sql[i].isLetterOrDigit() || sql[i] == '_')) i++ }
                c == '(' -> Raw.OPEN.also { i++ }
                c == ')' -> Raw.CLOSE.also { i++ }
                c == '.' -> Raw.DOT.also { i++ }
                else -> Raw.SYMBOL.also { i++ }
            }
            if (raw != null) out.add(Tok(start, i, raw))
        }
        return out
    }

    // Fim de um texto ou nome entre aspas, com '' dobrada; sem fechamento, vai até o fim.
    private fun endOfQuoted(sql: String, from: Int, quote: Char): Int {
        var i = from + 1
        while (i < sql.length) {
            if (sql[i] == quote) {
                if (i + 1 < sql.length && sql[i + 1] == quote) i += 2 else return i + 1
            } else {
                i++
            }
        }
        return sql.length
    }

    private fun quoteIsOpen(sql: String, tok: Tok): Boolean {
        val q = sql[tok.start]
        if (tok.end - tok.start < 2 || sql[tok.end - 1] != q) return true
        // 'abc'' termina numa aspa dobrada: continua aberto.
        var run = 0
        var k = tok.end - 1
        while (k > tok.start && sql[k] == q) { run++; k-- }
        return run % 2 == 0
    }

    fun status(sql: String): Status {
        var depth = 0
        var stray = false
        var openQuote = false
        for (t in tokenize(sql)) {
            when (t.raw) {
                Raw.OPEN -> depth++
                Raw.CLOSE -> if (depth == 0) stray = true else depth--
                Raw.STRING -> if (quoteIsOpen(sql, t)) openQuote = true
                else -> Unit
            }
        }
        val complete = !openQuote && !stray && depth == 0 && sql.trimEnd().endsWith(";")
        return Status(depth, openQuote, stray, complete)
    }

    /** Uma linha curta para o cabeçalho do painel: o que falta fechar ou onde está o cursor. */
    fun hint(sql: String, cursor: Int, english: Boolean): String {
        val st = status(sql)
        val inside = enclosingPair(sql, cursor)?.opener?.takeIf { it.lowercase() !in keywords || it in namedOpeners }
        return when {
            st.openQuote -> if (english) "text open · close it with '" else "texto aberto · feche com '"
            st.strayClose -> if (english) "one ) too many" else ") sobrando"
            st.openParens > 0 -> {
                val n = st.openParens
                val missing = if (english) "missing $n )" else if (n == 1) "falta 1 )" else "faltam $n )"
                if (inside != null) "$missing · $inside( )" else missing
            }
            inside != null -> if (english) "inside $inside( … )" else "dentro de $inside( … )"
            st.complete -> if (english) "✓ ready · ↵ sends" else "✓ pronta · ↵ envia"
            else -> ""
        }
    }

    /** O par de parênteses mais interno em volta de [cursor], e quem o abriu (COALESCE, IN...). */
    fun enclosingPair(sql: String, cursor: Int): Enclosing? {
        val toks = tokenize(sql)
        val stack = ArrayList<Int>()
        val pairs = ArrayList<Enclosing>()
        toks.forEachIndexed { i, t ->
            when (t.raw) {
                Raw.OPEN -> stack.add(i)
                Raw.CLOSE -> stack.removeLastOrNull()?.let { o -> pairs.add(pairOf(sql, toks, o, t.start)) }
                else -> Unit
            }
        }
        stack.forEach { o -> pairs.add(pairOf(sql, toks, o, -1)) }
        return pairs.filter { it.open < cursor && (it.close == -1 || it.close >= cursor) }.maxByOrNull { it.open }
    }

    private fun pairOf(sql: String, toks: List<Tok>, openIdx: Int, close: Int): Enclosing {
        val before = toks.getOrNull(openIdx - 1)?.takeIf { it.raw == Raw.WORD }
        return Enclosing(toks[openIdx].start, close, before?.let { sql.substring(it.start, it.end).uppercase() })
    }
}
