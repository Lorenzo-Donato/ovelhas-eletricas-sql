package io.github.lorenzodonato.ovelhaseletricas

// Regras puras da tela do terminal, separadas da Activity para rodar nos testes da JVM.
internal object TerminalFollow {
    // A tela está "no presente" quando o fim do texto aparece, com uma folga para o dedo.
    fun isNearBottom(scrollY: Int, viewportHeight: Int, contentHeight: Int, slackPx: Int): Boolean =
        contentHeight <= viewportHeight || scrollY + viewportHeight >= contentHeight - slackPx
}

// Junta um trecho de SQL ao que já está digitado, como uma pessoa escreveria:
// vírgula, ponto e vírgula, ponto e parêntese de fechamento colam na palavra anterior
// ("nome, carga" e não "nome , carga"), e palavras nunca grudam umas nas outras.
internal object SqlSnippet {
    private val gluesLeft = setOf(',', ';', ')', '.')

    data class Insertion(val start: Int, val text: String)

    fun insertion(before: String, snippet: String): Insertion {
        if (snippet.isEmpty()) return Insertion(before.length, snippet)
        val first = snippet.first()
        if (first in gluesLeft || (first == ' ' && snippet.trimStart().firstOrNull() in gluesLeft)) {
            var start = before.length
            while (start > 0 && before[start - 1] == ' ') start -= 1
            return Insertion(start, snippet.trimStart())
        }
        val last = before.lastOrNull()
        val needsSpace = last != null && (last.isLetterOrDigit() || last == '_' || last == ')' || last == '*') &&
            (first.isLetterOrDigit() || first == '_' || first == '*')
        return Insertion(before.length, if (needsSpace) " $snippet" else snippet)
    }
}
