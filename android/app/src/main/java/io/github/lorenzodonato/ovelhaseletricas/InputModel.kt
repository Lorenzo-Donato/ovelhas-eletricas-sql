package io.github.lorenzodonato.ovelhaseletricas

/**
 * Texto e cursor da linha de comando, com as regras de edição da bancada tátil:
 *
 * - peças que abrem parêntese (`COALESCE(`, `IN (`) ou aspas (`LIKE '`) já trazem o fechamento,
 *   e o cursor fica no meio: `COALESCE(|)`;
 * - tocar em `)` ou `'` quando o próximo caractere já é esse fechamento só pula por cima dele
 *   (e tira o espaço que sobrou antes: `COALESCE(s.nome, 'x')`);
 * - apagar um `(` ou `'` recém-aberto leva junto o par vazio;
 * - ao enviar, [balanced] fecha aspas e parênteses que ficaram abertos.
 *
 * Puro Kotlin: a Activity copia texto e seleção do EditText, chama a operação e devolve.
 */
internal data class InputModel(val text: String, val cursor: Int) {
    private val safeCursor: Int get() = cursor.coerceIn(0, text.length)
    private val before: String get() = text.substring(0, safeCursor)
    private val after: String get() = text.substring(safeCursor)

    /** Insere uma peça. Com [replacePrefix], troca a palavra em curso (autocompletar). */
    fun insert(snippet: String, replacePrefix: Boolean = false, autoPair: Boolean = true, raw: Boolean = false): InputModel {
        if (snippet.isEmpty()) return this
        if (raw) return InputModel(before + snippet + after, safeCursor + snippet.length)
        val closing = snippet.trim()
        if ((closing == ")" || closing == "'") && after.startsWith(closing)) return stepOver(closing)
        if (replacePrefix) {
            val (start, _) = TerminalContextParser.activePrefix(text, safeCursor)
            return withPair(text.substring(0, start), snippet, after, autoPair)
        }
        val ins = SqlSnippet.insertion(before, snippet)
        return withPair(before.substring(0, ins.start), ins.text, after, autoPair)
    }

    private fun withPair(head: String, piece: String, tail: String, autoPair: Boolean): InputModel {
        val pair = if (autoPair) pairFor(piece, tail) else null
        val body = head + piece
        return if (pair == null) InputModel(body + tail, body.length) else InputModel(body + pair + tail, body.length)
    }

    // O fechamento que uma peça pede: `(` no fim pede `)`, uma aspa sem par pede outra.
    private fun pairFor(piece: String, tail: String): String? {
        val trimmed = piece.trimEnd()
        val nextIsWord = tail.firstOrNull()?.let { it.isLetterOrDigit() || it == '_' } == true
        if (nextIsWord) return null
        return when {
            trimmed.endsWith("(") -> ")"
            trimmed.endsWith("'") && trimmed.count { it == '\'' } % 2 == 1 -> "'"
            else -> null
        }
    }

    // Pula o fechamento que já está à direita, sem deixar espaço sobrando antes dele.
    private fun stepOver(closing: String): InputModel {
        var head = before
        if (closing == ")") head = head.trimEnd()
        val tail = after.substring(closing.length)
        val body = head + closing
        return InputModel(body + tail, body.length)
    }

    /** Uma tecla do teclado numérico (algarismos colam; parênteses e aspas ganham par). */
    fun numKey(key: String, autoPair: Boolean = true): InputModel {
        if (key == NumPad.BACKSPACE) return backspace()
        if ((key == ")" || key == "'") && after.startsWith(key)) return stepOver(key)
        val ins = NumPad.insertion(before, key)
        return withPair(before.substring(0, ins.start), ins.text, after, autoPair && (key == "(" || key == "'"))
    }

    fun backspace(): InputModel {
        if (safeCursor == 0) return this
        val removed = text[safeCursor - 1]
        val next = text.getOrNull(safeCursor)
        val emptyPair = (removed == '(' && next == ')') || (removed == '\'' && next == '\'')
        val end = if (emptyPair) safeCursor + 1 else safeCursor
        return InputModel(text.removeRange(safeCursor - 1, end), safeCursor - 1)
    }

    /** Apaga a palavra antes do cursor (botão ⌫ Palavra), levando um par vazio junto. */
    fun deleteWord(): InputModel {
        if (text.isEmpty()) return this
        var pos = safeCursor
        if (pos == 0) pos = text.length
        var start = pos
        while (start > 0 && text[start - 1].isWhitespace()) start -= 1
        while (start > 0 && !text[start - 1].isWhitespace()) start -= 1
        var end = pos
        val removed = text.substring(start, pos)
        if ((removed.endsWith("(") && text.getOrNull(pos) == ')') || (removed.endsWith("'") && text.getOrNull(pos) == '\'')) end += 1
        return InputModel(text.removeRange(start, end), start)
    }

    companion object {
        /** Fecha aspas e parênteses abertos antes de enviar, mantendo o `;` final no fim. */
        fun balanced(sql: String): String {
            var depth = 0
            var inQuote = false
            for (ch in sql) {
                when {
                    ch == '\'' -> inQuote = !inQuote
                    inQuote -> Unit
                    ch == '(' -> depth += 1
                    ch == ')' -> depth = (depth - 1).coerceAtLeast(0)
                }
            }
            if (depth == 0 && !inQuote) return sql
            val trimmed = sql.trimEnd()
            // Um `;` final depois de aspas esquecidas abertas é o fim da instrução, não texto.
            val semicolon = trimmed.endsWith(";")
            val core = if (semicolon) trimmed.dropLast(1).trimEnd() else trimmed
            return buildString {
                append(core)
                if (inQuote) append('\'')
                repeat(depth) { append(')') }
                if (semicolon) append(';')
            }
        }
    }
}
