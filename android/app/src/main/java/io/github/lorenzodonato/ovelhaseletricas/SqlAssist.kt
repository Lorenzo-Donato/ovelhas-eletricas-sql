package io.github.lorenzodonato.ovelhaseletricas

// Sugestões do "próximo passo" da bancada tátil, inspiradas na barra de atalhos do Swift
// Playgrounds e no botão "Apresentar" do Ace Attorney: o jogo mostra as peças que cabem
// naquele ponto da consulta, nunca a consulta pronta. Quem escolhe colunas, filtros e
// junções continua sendo o jogador; o assistente só poupa digitação no celular
// (apelidos de tabela, `s.nome AS setores_nome`, o teclado numérico na hora certa).
//
// A consulta é lida em escopos: cada parêntese abre um quadro (subconsulta, corpo de CTE,
// chamada de função ou lista). O quadro em que o cursor está decide as sugestões, e as
// tabelas visíveis são as dele e as dos quadros de fora (subconsulta correlacionada).
// Puro Kotlin: lê só o texto digitado e o contexto da cena, então roda nos testes da JVM.
internal object SqlAssist {
    enum class Kind { TABLE, ALIAS, COLUMN, KEYWORD, NAME, COMMAND, LITERAL, CLOSE }

    data class Step(val label: String, val insert: String, val kind: Kind)

    // `wantsNumber` pede à bancada que abra o teclado numérico (depois de `>`, LIMIT...).
    data class Advice(val steps: List<Step>, val wantsNumber: Boolean = false)

    data class Source(val table: String, val alias: String?, val joined: Boolean)

    // Uma CTE já fechada: o nome e as colunas que o SELECT dela devolve.
    data class Cte(val name: String, val columns: List<String>)

    enum class FrameKind { STATEMENT, SUBQUERY, CTE_BODY, CALL, LIST }

    class Frame(var kind: FrameKind, val opener: String?, val cteName: String? = null) {
        val toks = ArrayList<String>()
    }

    class Analysis(
        val frames: List<Frame>,
        val ctes: List<Cte>,
        // Texto de um literal ainda aberto (sem a aspa inicial), ou null.
        val openLiteral: String?,
    ) {
        val frame: Frame get() = frames.last()

        // Quadros de consulta do mais interno para fora: as tabelas deles são visíveis aqui.
        val queryFrames: List<Frame>
            get() = frames.asReversed().filter { it.kind == FrameKind.STATEMENT || it.kind == FrameKind.SUBQUERY || it.kind == FrameKind.CTE_BODY }
    }

    private val tokenRegex = Regex("""'(?:[^']|'')*'?|[A-Za-z_][A-Za-z0-9_]*(\.[A-Za-z_*][A-Za-z0-9_]*)?|\d+(\.\d+)?|<>|!=|<=|>=|::|\|\||[(),;=<>*+\-/%]""")

    private val reserved = setOf(
        "select", "from", "where", "join", "left", "right", "full", "inner", "outer", "cross", "on",
        "using", "group", "by", "order", "having", "limit", "offset", "as", "and", "or", "not",
        "union", "intersect", "except", "with", "distinct", "set", "values", "into", "returning",
        "asc", "desc", "nulls", "first", "last", "fetch", "is", "null", "in", "between", "like",
        "ilike", "exists", "case", "when", "then", "else", "end", "update", "delete", "insert", "natural",
        "recursive", "over", "partition", "filter", "window", "lateral",
    )
    private val numberSlots = setOf("=", "<>", "!=", "<", "<=", ">", ">=", "limit", "offset", "between", "fetch", "+", "-", "*", "/", "%")
    private val comparisonSlots = setOf("=", "<>", "!=", "<", "<=", ">", ">=", "between", "then", "else", "||")
    private val tableSlots = setOf("from", "join", "update", "into")
    private val filterSlots = setOf("where", "and", "or", "not", "having", "by", "on", "when")
    private val clauseWords = setOf("select", "from", "join", "on", "where", "group", "order", "having", "limit", "offset", "set", "values", "returning")
    // Palavras que, antes de um parêntese, abrem uma lista e não uma chamada de função.
    private val listOpeners = setOf("in", "exists", "values", "using", "any", "all", "lateral")

    fun tokens(text: String): List<String> = tokenRegex.findAll(text).map { it.value }.toList()

    // Só a instrução em curso conta: o que veio antes do último `;` já foi para o banco.
    // Um `;` dentro de aspas não encerra nada.
    fun currentStatement(beforeCursor: String): String {
        var inQuote = false
        var start = 0
        for ((i, ch) in beforeCursor.withIndex()) {
            if (ch == '\'') inQuote = !inQuote
            if (ch == ';' && !inQuote) start = i + 1
        }
        return beforeCursor.substring(start)
    }

    private fun isOpenLiteral(token: String): Boolean =
        token.startsWith("'") && (token.length == 1 || !token.endsWith("'") || token.count { it == '\'' } % 2 == 1)

    fun analyze(statement: String): Analysis {
        val toks = tokens(statement)
        val frames = arrayListOf(Frame(FrameKind.STATEMENT, null))
        val ctes = ArrayList<Cte>()
        for ((i, t) in toks.withIndex()) {
            val top = frames.last()
            if (i == toks.lastIndex && isOpenLiteral(t)) {
                return Analysis(frames, ctes, t.drop(1).replace("''", "'"))
            }
            when (t) {
                "(" -> frames.add(openFrame(top))
                ")" -> if (frames.size > 1) {
                    val closed = frames.removeAt(frames.lastIndex)
                    if (closed.kind == FrameKind.CTE_BODY && closed.cteName != null) {
                        ctes.add(Cte(closed.cteName, outputColumns(closed.toks)))
                    }
                    frames.last().toks.add(")")
                } else {
                    top.toks.add(")")
                }
                else -> {
                    top.toks.add(t)
                    if (top.kind == FrameKind.LIST && top.toks.size == 1 && t.lowercase() in setOf("select", "with")) {
                        top.kind = FrameKind.SUBQUERY
                    }
                }
            }
        }
        return Analysis(frames, ctes, null)
    }

    private fun openFrame(top: Frame): Frame {
        val prev = top.toks.lastOrNull()
        val prevLow = prev?.lowercase()
        if (prevLow == "as" && top.toks.firstOrNull()?.lowercase() == "with" && top.toks.none { it.equals("select", true) }) {
            // WITH nome AS ( ou WITH RECURSIVE nome(colunas) AS (
            val before = top.toks.getOrNull(top.toks.size - 2)
            val name = (if (before == ")") top.toks.getOrNull(top.toks.size - 3) else before)?.lowercase()
            return Frame(FrameKind.CTE_BODY, prev, cteName = name?.takeIf { isName(it) })
        }
        val call = prev != null && prev.first().isLetter() && '.' !in prev && (prevLow !in reserved || prevLow == "over" || prevLow == "filter")
        return if (call) Frame(FrameKind.CALL, prev.orEmpty().uppercase()) else Frame(FrameKind.LIST, prev?.uppercase())
    }

    // Colunas de saída de um SELECT: o apelido depois de AS, ou o nome da coluna.
    fun outputColumns(toks: List<String>): List<String> {
        val start = toks.indexOfFirst { it.equals("select", true) }
        if (start < 0) return emptyList()
        val end = toks.withIndex().indexOfFirst { (i, t) -> i > start && t.equals("from", true) }.let { if (it < 0) toks.size else it }
        val items = ArrayList<MutableList<String>>().apply { add(ArrayList()) }
        for (t in toks.subList(start + 1, end)) {
            if (t == ",") items.add(ArrayList()) else items.last().add(t)
        }
        return items.mapNotNull { item ->
            val asAt = item.indexOfLast { it.equals("as", true) }
            val name = if (asAt >= 0) item.getOrNull(asAt + 1) else item.lastOrNull()
            name?.substringAfterLast('.')?.lowercase()?.takeIf { isName(it) && it != "distinct" }
        }.distinct()
    }

    fun sources(tokens: List<String>): List<Source> {
        val out = ArrayList<Source>()
        var i = 0
        while (i < tokens.size) {
            val low = tokens[i].lowercase()
            val listContinues = low == "," && lastClause(tokens.subList(0, i)) == "from"
            if (low in tableSlots || listContinues) {
                readSource(tokens, i + 1, joined = low == "join")?.let { (src, next) ->
                    out.add(src)
                    i = next - 1
                }
            }
            i += 1
        }
        return out
    }

    private fun isName(token: String?): Boolean =
        token != null && token.isNotEmpty() && token.first().let { it.isLetter() || it == '_' } && '.' !in token && token.lowercase() !in reserved

    private fun readSource(tokens: List<String>, at: Int, joined: Boolean): Pair<Source, Int>? {
        val table = tokens.getOrNull(at)?.takeIf(::isName)?.lowercase() ?: return null
        var next = at + 1
        if (tokens.getOrNull(next).equals("as", ignoreCase = true)) next += 1
        val alias = tokens.getOrNull(next)?.takeIf(::isName)?.lowercase()
        if (alias != null) next += 1
        return Source(table, alias, joined) to next
    }

    fun lastClause(tokens: List<String>): String? =
        tokens.asReversed().map { it.lowercase() }.firstOrNull { it in clauseWords }

    // Apelido curto e único: iniciais das partes (prazos_patrulha → pp) ou a primeira letra,
    // crescendo letra a letra se já estiver em uso por outra tabela da consulta.
    fun aliasFor(table: String, taken: Collection<String>): String {
        val parts = table.split('_').filter { it.isNotEmpty() }
        val base = if (parts.size > 1) parts.joinToString("") { it.take(1) } else table.take(1)
        if (base !in taken && base.lowercase() !in reserved) return base
        for (len in 2..table.length) {
            val candidate = table.take(len)
            if (candidate !in taken && candidate.lowercase() !in reserved) return candidate
        }
        return table
    }

    // A qual tabela um apelido se refere: pela consulta, ou pela tabela da cena que começa com ele
    // (o jogador muitas vezes escreve `SELECT s.nome` antes de chegar ao FROM).
    fun tableOf(qualifier: String, sources: List<Source>, ctx: TerminalContextParser.Context): String? {
        val q = qualifier.lowercase()
        sources.firstOrNull { it.alias == q || it.table == q }?.let { return it.table }
        return ctx.tables.firstOrNull { aliasFor(it, emptyList()) == q } ?: ctx.tables.firstOrNull { it.startsWith(q) }
    }

    fun columnsOf(table: String?, ctx: TerminalContextParser.Context, ctes: List<Cte> = emptyList()): List<String> {
        ctes.firstOrNull { it.name == table }?.let { cte -> if (cte.columns.isNotEmpty()) return cte.columns }
        return table?.let { ctx.tableColumns[it] }?.takeIf { it.isNotEmpty() } ?: ctx.columns
    }

    // Nomes de saída para `expr AS ...`: tabela_coluna (setores_nome), a própria coluna e os
    // nomes em snake_case que a cena citou. Nenhum deles diz se a coluna é a certa.
    fun outputNames(expr: String, sources: List<Source>, ctx: TerminalContextParser.Context): List<String> {
        val out = LinkedHashSet<String>()
        val qualifier = expr.substringBefore('.', "")
        val column = expr.substringAfterLast('.').lowercase().takeIf { isName(it) }
        if (column != null) {
            val table = if (qualifier.isNotEmpty()) tableOf(qualifier, sources, ctx) else null
            if (table != null) out.add("${table}_$column")
            out.add(column)
        }
        if (expr == ")") out.addAll(listOf("total", "quantidade"))
        out.addAll(ctx.sceneNames)
        return out.filter { it != expr.lowercase() }.take(6)
    }

    private fun qualifiedColumns(sources: List<Source>, ctx: TerminalContextParser.Context, ctes: List<Cte>): List<Step> {
        val named = sources.filter { it.alias != null }
        if (named.isEmpty() && sources.isNotEmpty()) {
            val only = sources.singleOrNull()?.table
            return columnsOf(only, ctx, ctes).map { Step(it, "$it ", Kind.COLUMN) }
        }
        if (named.isEmpty()) return plainAndPredicted(ctx, ctes)
        return named.flatMap { src ->
            columnsOf(src.table, ctx, ctes).map { Step("${src.alias}.$it", "${src.alias}.$it ", Kind.COLUMN) }
        }
    }

    // Antes do FROM (SELECT vem primeiro): as colunas soltas e, com mais de uma tabela na cena,
    // as mesmas colunas com o apelido que o assistente vai sugerir depois (o.nome, s.nome).
    private fun plainAndPredicted(ctx: TerminalContextParser.Context, ctes: List<Cte>): List<Step> {
        val plain = (ctes.flatMap { it.columns } + ctx.columns).distinct().map { Step(it, "$it ", Kind.COLUMN) }
        val relations = ctes.map { it.name to it.columns } + ctx.tables.map { it to columnsOf(it, ctx) }
        if (relations.size < 2) return plain
        val taken = ArrayList<String>()
        val predicted = relations.flatMap { (table, cols) ->
            val alias = aliasFor(table, taken).also { taken.add(it) }
            cols.map { Step("$alias.$it", "$alias.$it ", Kind.COLUMN) }
        }
        return plain + predicted
    }

    private fun keywords(vararg words: String): List<Step> =
        words.map { Step(it.trim(), if (it.endsWith("(") || it.endsWith("'") || it == ";") it else "$it ", Kind.KEYWORD) }

    /** Literal SQL entre aspas simples, dobrando as aspas internas. */
    fun quote(text: String): String = QUOTE + text.replace(QUOTE, QUOTE + QUOTE) + QUOTE

    private const val QUOTE = "'"

    private fun literals(ctx: TerminalContextParser.Context): List<Step> =
        ctx.sceneLiterals.map { Step(quote(it), quote(it) + " ", Kind.LITERAL) }

    private fun close(symbol: String): Step = Step("⇥ $symbol", symbol, Kind.CLOSE)

    private fun afterTable(src: Source, sources: List<Source>): List<Step> {
        val alias = aliasFor(src.table, sources.mapNotNull { it.alias })
        return listOf(Step("AS $alias", "AS $alias ", Kind.ALIAS)) + afterAlias(src)
    }

    private fun afterAlias(src: Source): List<Step> =
        if (src.joined) keywords("ON", "USING (") else keywords("WHERE", "JOIN", "LEFT JOIN", "GROUP BY", "ORDER BY", ";")

    private fun afterAs(prev: String?, sources: List<Source>, ctx: TerminalContextParser.Context): List<Step> {
        val last = sources.lastOrNull()
        if (last != null && last.alias == null && prev.equals(last.table, ignoreCase = true)) {
            return listOf(aliasFor(last.table, sources.mapNotNull { it.alias })).map { Step(it, "$it ", Kind.ALIAS) }
        }
        return outputNames(prev.orEmpty(), sources, ctx).map { Step(it, "$it ", Kind.NAME) }
    }

    private fun afterExpression(clause: String?, expr: String, prev: String?, sources: List<Source>, ctx: TerminalContextParser.Context): List<Step> {
        val condition = clause == "where" || clause == "having" || clause == "on"
        val complete = prev?.lowercase().let { it in comparisonSlots || it == "like" || it == "ilike" }
        // Condição completa (a = b, carga >= 80): o que vem depois dela.
        if (condition && complete) {
            return when (clause) {
                "on" -> keywords("AND", "WHERE", "JOIN", "LEFT JOIN", "GROUP BY", "ORDER BY", ";")
                "having" -> keywords("AND", "OR", "ORDER BY", ";")
                else -> keywords("AND", "OR", "GROUP BY", "ORDER BY", "LIMIT", ";")
            }
        }
        return when (clause) {
            "select" -> outputNames(expr, sources, ctx).take(2).map { Step("AS $it", "AS $it ", Kind.NAME) } +
                keywords(",", "FROM")
            "where", "having", "on" -> keywords("=", "<>", ">", "<", "IS NULL", "IS NOT NULL", "LIKE '", "IN (", "AND", "OR")
            "order" -> keywords("ASC", "DESC", ",", "LIMIT", ";")
            "group" -> keywords(",", "HAVING", "ORDER BY", ";")
            "limit", "offset" -> keywords("OFFSET", ";")
            "set" -> keywords("=", ",", "WHERE", ";")
            else -> keywords(",", ";")
        }
    }

    private fun isExpressionEnd(token: String): Boolean =
        token == ")" || token == "*" || token.first().isDigit() || token.first() == '\'' ||
            (token.first().isLetter() && token.lowercase().substringAfterLast('.') !in reserved)

    private class Query(val toks: List<String>, val sources: List<Source>, val ctes: List<Cte>) {
        val last: String = toks.last()
        val low: String = last.lowercase()
        val prev: String? = toks.getOrNull(toks.size - 2)
        val clause: String? = lastClause(toks)
    }

    /** Dentro de aspas abertas: o texto digitado até agora no literal, ou null. */
    fun openLiteral(beforeCursor: String): String? = analyze(currentStatement(beforeCursor)).openLiteral

    fun advise(beforeCursor: String, ctx: TerminalContextParser.Context): Advice {
        val a = analyze(currentStatement(beforeCursor))
        a.openLiteral?.let { return literalAdvice(it, ctx) }
        val frame = a.frame
        return when (frame.kind) {
            FrameKind.CALL, FrameKind.LIST -> argumentAdvice(frame, a, ctx)
            else -> queryAdvice(frame, a, ctx)
        }
    }

    // Tabelas visíveis num quadro: as dele e as das consultas de fora.
    private fun visibleSources(a: Analysis): List<Source> = a.queryFrames.flatMap { sources(it.toks) }

    private fun queryAdvice(frame: Frame, a: Analysis, ctx: TerminalContextParser.Context): Advice {
        val toks = frame.toks
        if (toks.isEmpty()) {
            return if (frame.kind == FrameKind.STATEMENT) Advice(keywords("SELECT", "WITH", "INSERT INTO", "UPDATE", "DELETE FROM"))
            else Advice(keywords("SELECT"))
        }
        cteAdvice(toks, a, ctx)?.let { return it }
        val own = sources(toks)
        // As tabelas de fora vêm antes: a última fonte é sempre a da consulta em curso.
        val q = Query(toks, visibleSources(a).drop(own.size) + own, a.ctes)
        val advice = sourceAdvice(q, ctx) ?: valueAdvice(q, ctx)
        // Numa subconsulta ou CTE, ao fim de uma expressão o parêntese pode fechar.
        val closable = frame.kind != FrameKind.STATEMENT && (isExpressionEnd(q.last) || q.low in setOf("asc", "desc", "null"))
        return if (closable) advice.copy(steps = advice.steps.filter { it.label != ";" } + close(")")) else advice
    }

    // WITH nome AS ( ... ), outro AS ( ... ) SELECT ...
    private fun cteAdvice(toks: List<String>, a: Analysis, ctx: TerminalContextParser.Context): Advice? {
        if (!toks.first().equals("with", true) || toks.any { it.equals("select", true) }) return null
        val low = toks.last().lowercase()
        val names = (ctx.sceneNames.filter { it !in ctx.tables } + if (ctx.isEnglish) listOf("step", "base", "filtered") else listOf("etapa", "base", "filtro"))
            .filter { n -> a.ctes.none { it.name == n } }.distinct().take(5)
        val columnList = low == ")" && isName(toks.getOrNull(toks.size - 2)) &&
            toks.getOrNull(toks.size - 3)?.lowercase() in setOf("with", "recursive", ",")
        return when {
            low == "with" -> Advice(names.map { Step(it, "$it ", Kind.NAME) } + keywords("RECURSIVE"))
            low == "recursive" || low == "," -> Advice(names.map { Step(it, "$it ", Kind.NAME) })
            columnList -> Advice(keywords("AS ("))
            low == ")" -> Advice(keywords(",", "SELECT"))
            low == "as" -> Advice(keywords("("))
            isName(low) -> Advice(keywords("AS (", "("))
            else -> null
        }
    }

    // FROM / JOIN: tabelas (e CTEs), apelido sugerido e o que costuma vir depois da tabela.
    private fun sourceAdvice(q: Query, ctx: TerminalContextParser.Context): Advice? {
        val src = q.sources.lastOrNull()
        val inSource = q.clause == "from" || q.clause == "join"
        return when {
            q.low in tableSlots -> Advice(q.ctes.map { Step("▤ ${it.name}", "${it.name} ", Kind.TABLE) } + ctx.tables.map { Step("▤ $it", "$it ", Kind.TABLE) })
            q.low == "as" -> Advice(afterAs(q.prev, q.sources, ctx))
            src == null || !inSource -> null
            src.alias == null && q.low == src.table -> Advice(afterTable(src, q.sources))
            q.low == src.alias -> Advice(afterAlias(src))
            else -> null
        }
    }

    private val closingWords = setOf("null", "asc", "desc")

    private fun valueAdvice(q: Query, ctx: TerminalContextParser.Context): Advice {
        val listComma = q.low == ","
        val columns = qualifiedColumns(q.sources, ctx, q.ctes)
        // Do outro lado de um `=` costuma estar a outra tabela: a última junção vem primeiro.
        val otherSide = qualifiedColumns(q.sources.asReversed(), ctx, q.ctes)
        val listOf = if (listComma) q.clause else null
        return when {
            q.low in comparisonSlots -> Advice(literals(ctx) + keywords("'", "NULL", "(") + otherSide.take(8), wantsNumber = true)
            q.low in numberSlots -> Advice(keywords("'", "NULL", "(") + columns.take(6), wantsNumber = true)
            q.low == "like" || q.low == "ilike" -> Advice(literals(ctx) + keywords("'"))
            q.low in selectStarts || listOf == "select" -> Advice(columns + keywords("*", "COUNT(*)", "COUNT(", "SUM(", "AVG(", "COALESCE("))
            q.low in columnSlots || listOf in columnLists -> Advice(columns)
            q.low == "is" -> Advice(keywords("NULL", "NOT NULL", "DISTINCT FROM"))
            q.low in closingWords -> Advice(
                if (q.clause == "order") keywords(",", "LIMIT", ";") else keywords("AND", "OR", "GROUP BY", "ORDER BY", "LIMIT", ";"),
            )
            isExpressionEnd(q.last) -> Advice(afterExpression(q.clause, q.last, q.prev, q.sources, ctx))
            else -> Advice(emptyList())
        }
    }

    private val selectStarts = setOf("select", "distinct")
    private val columnSlots by lazy { filterSlots + "set" }
    private val columnLists = setOf("set", "group", "order")
    private val listOpenersOfValues = setOf("IN", "VALUES", "ANY", "ALL")

    // Dentro de COALESCE( ... ), IN ( ... ), OVER ( ... ): argumentos, vírgula e o fechamento.
    private fun argumentAdvice(frame: Frame, a: Analysis, ctx: TerminalContextParser.Context): Advice {
        val toks = frame.toks
        val fn = frame.opener.orEmpty()
        val sources = visibleSources(a)
        val columns = qualifiedColumns(sources, ctx, a.ctes)
        val last = toks.lastOrNull()
        val low = last?.lowercase()
        return when {
            fn == "OVER" -> overAdvice(toks, columns)
            last == null -> firstArgument(frame, columns, ctx)
            low == "," -> nextArgument(fn, columns, ctx)
            low == "distinct" -> Advice(columns)
            low == "as" && fn == "CAST" -> Advice(keywords("integer", "numeric", "text", "date", "timestamp").map { it.copy(insert = it.insert.trim()) })
            low in comparisonSlots || low in numberSlots -> Advice(literals(ctx) + keywords("'", "NULL") + columns.take(6), wantsNumber = true)
            low in filterSlots -> Advice(columns)
            low == "is" -> Advice(keywords("NULL", "NOT NULL"))
            isExpressionEnd(last) || low in closingWords -> {
                val operators = if (fn.isEmpty() || fn == "CASE") keywords("=", "AND", "OR") else emptyList()
                Advice(keywords(",") + close(")") + operators)
            }
            else -> Advice(columns)
        }
    }

    // Logo depois do "(": depende de quem abriu o parêntese.
    private fun firstArgument(frame: Frame, columns: List<Step>, ctx: TerminalContextParser.Context): Advice {
        val fn = frame.opener.orEmpty()
        return when {
            fn == "COUNT" -> Advice(keywords("*", "DISTINCT") + columns)
            fn == "EXISTS" || fn == "LATERAL" -> Advice(keywords("SELECT"))
            fn == "USING" -> Advice(columns.map { it.copy(label = it.label.substringAfter('.'), insert = it.insert.substringAfter('.')) }.distinct())
            fn in listOpenersOfValues -> Advice(keywords("SELECT") + literals(ctx) + keywords("'"), wantsNumber = true)
            // Parêntese depois de cláusula ou operador: expressão agrupada ou subconsulta.
            frame.opener == null || fn.lowercase() in reserved || !fn.first().isLetter() ->
                Advice(keywords("SELECT") + columns + literals(ctx))
            else -> Advice(columns + literals(ctx) + keywords("'", "("))
        }
    }

    // Depois da vírgula: COALESCE, NULLIF e listas de valores costumam seguir com um literal.
    private fun nextArgument(fn: String, columns: List<Step>, ctx: TerminalContextParser.Context): Advice {
        val values = literals(ctx) + keywords("'", "NULL")
        val valuesFirst = fn == "COALESCE" || fn == "NULLIF" || fn in listOpenersOfValues
        val number = fn in listOpenersOfValues || fn == "ROUND" || (!valuesFirst && (fn == "LAG" || fn == "LEAD"))
        return Advice(if (valuesFirst) values + columns else columns + values, wantsNumber = number)
    }

    private fun overAdvice(toks: List<String>, columns: List<Step>): Advice {
        val low = toks.lastOrNull()?.lowercase()
        return when {
            low == null -> Advice(keywords("PARTITION BY", "ORDER BY"))
            low == "by" || low == "," -> Advice(columns)
            low == "asc" || low == "desc" -> Advice(keywords(",") + close(")"))
            isExpressionEnd(toks.last()) -> {
                val ordering = toks.any { it.equals("order", true) }
                Advice(if (ordering) keywords("DESC", "ASC", ",") + close(")") else keywords("ORDER BY", ",") + close(")"))
            }
            else -> Advice(columns)
        }
    }

    // Literal aberto ('sem re...): os textos da cena que continuam o que foi digitado, % e a aspa final.
    private fun literalAdvice(typed: String, ctx: TerminalContextParser.Context): Advice {
        val matches = ctx.sceneLiterals.filter { it.startsWith(typed, ignoreCase = true) && it.length > typed.length }
            .map { Step(it, it.substring(typed.length), Kind.LITERAL) }
        return Advice(matches + Step("%", "%", Kind.KEYWORD) + close("'"))
    }

    // `s.` ou `s.no`: só as colunas da tabela daquele apelido (antes, todas as da sala).
    fun qualified(beforeCursor: String, prefix: String, ctx: TerminalContextParser.Context): List<Step>? {
        val dot = prefix.lastIndexOf('.')
        if (dot <= 0) return null
        val qualifier = prefix.substring(0, dot)
        val colPrefix = prefix.substring(dot + 1).lowercase()
        val a = analyze(currentStatement(beforeCursor))
        val table = tableOf(qualifier, visibleSources(a), ctx)
        val cols = columnsOf(table, ctx, a.ctes).filter { it.startsWith(colPrefix) }
            .map { Step("$qualifier.$it", "$qualifier.$it ", Kind.COLUMN) }
        return if (colPrefix.isEmpty()) cols + Step("$qualifier.*", "$qualifier.* ", Kind.COLUMN) else cols
    }
}
