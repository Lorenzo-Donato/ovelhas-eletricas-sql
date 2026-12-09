package io.github.lorenzodonato.ovelhaseletricas

// Sugestões do "próximo passo" da bancada tátil, inspiradas na barra de atalhos do Swift
// Playgrounds e no botão "Apresentar" do Ace Attorney: o jogo mostra as peças que cabem
// naquele ponto da consulta, nunca a consulta pronta. Quem escolhe colunas, filtros e
// junções continua sendo o jogador; o assistente só poupa digitação no celular
// (apelidos de tabela, `s.nome AS setores_nome`, o teclado numérico na hora certa).
// Puro Kotlin: lê só o texto digitado e o contexto da cena, então roda nos testes da JVM.
internal object SqlAssist {
    enum class Kind { TABLE, ALIAS, COLUMN, KEYWORD, NAME, COMMAND }

    data class Step(val label: String, val insert: String, val kind: Kind)

    // `wantsNumber` pede à bancada que abra o teclado numérico (depois de `>`, LIMIT...).
    data class Advice(val steps: List<Step>, val wantsNumber: Boolean = false)

    data class Source(val table: String, val alias: String?, val joined: Boolean)

    private val tokenRegex = Regex("""'[^']*'?|[A-Za-z_][A-Za-z0-9_]*(\.[A-Za-z_*][A-Za-z0-9_]*)?|\d+(\.\d+)?|<>|!=|<=|>=|::|[(),;=<>*+\-/]""")

    private val reserved = setOf(
        "select", "from", "where", "join", "left", "right", "full", "inner", "outer", "cross", "on",
        "using", "group", "by", "order", "having", "limit", "offset", "as", "and", "or", "not",
        "union", "intersect", "except", "with", "distinct", "set", "values", "into", "returning",
        "asc", "desc", "nulls", "first", "last", "fetch", "is", "null", "in", "between", "like",
        "ilike", "exists", "case", "when", "then", "else", "end", "update", "delete", "insert", "natural",
    )
    private val numberSlots = setOf("=", "<>", "!=", "<", "<=", ">", ">=", "limit", "offset", "between", "fetch", "+", "-", "*", "/")
    private val tableSlots = setOf("from", "join", "update", "into")
    private val filterSlots = setOf("where", "and", "or", "not", "having", "by", "on")
    private val clauseWords = setOf("select", "from", "join", "on", "where", "group", "order", "having", "limit", "offset", "set", "values")

    fun tokens(text: String): List<String> = tokenRegex.findAll(text).map { it.value }.toList()

    // Só a instrução em curso conta: o que veio antes do último `;` já foi para o banco.
    fun currentStatement(beforeCursor: String): String = beforeCursor.substringAfterLast(';')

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
        token != null && token.first().let { it.isLetter() || it == '_' } && '.' !in token && token.lowercase() !in reserved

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

    fun columnsOf(table: String?, ctx: TerminalContextParser.Context): List<String> =
        table?.let { ctx.tableColumns[it] }?.takeIf { it.isNotEmpty() } ?: ctx.columns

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

    private fun qualifiedColumns(sources: List<Source>, ctx: TerminalContextParser.Context): List<Step> {
        val named = sources.filter { it.alias != null }
        if (named.isEmpty()) return ctx.columns.map { Step(it, "$it ", Kind.COLUMN) }
        return named.flatMap { src ->
            columnsOf(src.table, ctx).map { Step("${src.alias}.$it", "${src.alias}.$it ", Kind.COLUMN) }
        }
    }

    private fun keywords(vararg words: String): List<Step> =
        words.map { Step(it.trim(), if (it.endsWith("(") || it.endsWith("'") || it == ";") it else "$it ", Kind.KEYWORD) }

    private fun afterTable(src: Source, sources: List<Source>): List<Step> {
        val alias = aliasFor(src.table, sources.mapNotNull { it.alias })
        val next = if (src.joined) keywords("ON", "USING (") else keywords("WHERE", "JOIN", "LEFT JOIN", "GROUP BY", "ORDER BY", ";")
        return listOf(Step("AS $alias", "AS $alias ", Kind.ALIAS)) + next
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

    private fun afterExpression(clause: String?, expr: String, sources: List<Source>, ctx: TerminalContextParser.Context): List<Step> =
        when (clause) {
            "select" -> outputNames(expr, sources, ctx).take(2).map { Step("AS $it", "AS $it ", Kind.NAME) } +
                keywords(",", "FROM")
            "where", "having", "on" -> keywords("=", "<>", ">", "<", "IS NULL", "IS NOT NULL", "LIKE '", "IN (", "AND", "OR")
            "order" -> keywords("ASC", "DESC", ",", "LIMIT", ";")
            "group" -> keywords(",", "HAVING", "ORDER BY", ";")
            "limit", "offset" -> keywords("OFFSET", ";")
            else -> keywords(",", ";")
        }

    private fun isExpressionEnd(token: String): Boolean =
        token == ")" || token == "*" || token.first().isDigit() || token.first() == '\'' ||
            (token.first().isLetter() && token.lowercase().substringAfterLast('.') !in reserved)

    private class Query(val toks: List<String>, val sources: List<Source>) {
        val last: String = toks.last()
        val low: String = last.lowercase()
        val prev: String? = toks.getOrNull(toks.size - 2)
        val clause: String? = lastClause(toks)
    }

    fun advise(beforeCursor: String, ctx: TerminalContextParser.Context): Advice {
        val toks = tokens(currentStatement(beforeCursor))
        if (toks.isEmpty()) return Advice(keywords("SELECT", "WITH", "INSERT INTO", "UPDATE", "DELETE FROM"))
        val q = Query(toks, sources(toks))
        return sourceAdvice(q, ctx) ?: valueAdvice(q, ctx)
    }

    // FROM / JOIN: tabelas, apelido sugerido e o que costuma vir depois da tabela.
    private fun sourceAdvice(q: Query, ctx: TerminalContextParser.Context): Advice? {
        val src = q.sources.lastOrNull()
        val inSource = q.clause == "from" || q.clause == "join"
        return when {
            q.low in tableSlots -> Advice(ctx.tables.map { Step("▤ $it", "$it ", Kind.TABLE) })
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
        return when {
            q.low in numberSlots -> Advice(keywords("'", "NULL", "(") + qualifiedColumns(q.sources, ctx).take(6), wantsNumber = true)
            q.low == "select" || q.low == "distinct" || (listComma && q.clause == "select") ->
                Advice(qualifiedColumns(q.sources, ctx) + keywords("*", "COUNT(*)", "COUNT(", "SUM(", "AVG(", "COALESCE("))
            q.low in filterSlots || (listComma && q.clause in setOf("group", "order")) -> Advice(qualifiedColumns(q.sources, ctx))
            q.low == "(" -> Advice(qualifiedColumns(q.sources, ctx) + keywords("*", "SELECT"))
            q.low == "is" -> Advice(keywords("NULL", "NOT NULL", "DISTINCT FROM"))
            q.low in closingWords -> Advice(keywords("AND", "OR", ",", "ORDER BY", "LIMIT", ";"))
            isExpressionEnd(q.last) -> Advice(afterExpression(q.clause, q.last, q.sources, ctx))
            else -> Advice(emptyList())
        }
    }

    // `s.` ou `s.no`: só as colunas da tabela daquele apelido (antes, todas as da sala).
    fun qualified(beforeCursor: String, prefix: String, ctx: TerminalContextParser.Context): List<Step>? {
        val dot = prefix.lastIndexOf('.')
        if (dot <= 0) return null
        val qualifier = prefix.substring(0, dot)
        val colPrefix = prefix.substring(dot + 1).lowercase()
        val table = tableOf(qualifier, sources(tokens(currentStatement(beforeCursor))), ctx)
        val cols = columnsOf(table, ctx).filter { it.startsWith(colPrefix) }
            .map { Step("$qualifier.$it", "$qualifier.$it ", Kind.COLUMN) }
        return if (colPrefix.isEmpty()) cols + Step("$qualifier.*", "$qualifier.* ", Kind.COLUMN) else cols
    }
}
