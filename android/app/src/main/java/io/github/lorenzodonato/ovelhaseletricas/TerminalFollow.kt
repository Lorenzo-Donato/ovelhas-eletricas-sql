package io.github.lorenzodonato.ovelhaseletricas

// Regras puras da tela do terminal, separadas da Activity para rodar nos testes da JVM.
internal object TerminalFollow {
    // Só o dedo do jogador tira a tela do presente; texto novo, teclado e troca de deck
    // mudam a altura e o scroll, mas não podem soltar a tela do fim.
    fun keepsFollowing(nearBottom: Boolean, wasFollowing: Boolean, msSinceTouch: Long): Boolean =
        nearBottom || (wasFollowing && msSinceTouch >= 1200)

    // O aviso "▼ agora" só aparece com texto de fato abaixo da tela, e nunca durante a
    // revelação (que tem o próprio ▼). Chegou ao fim, por rolagem ou porque a tela cresceu: some.
    fun showsMoreBelow(nearBottom: Boolean, revealing: Boolean): Boolean = !nearBottom && !revealing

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

// ScrollView que nunca rola sozinho para mostrar um filho focado. O terminal é um TextView
// selecionável e mais alto que a tela: ao ganhar foco ou trocar de texto, o ScrollView padrão
// rolava até o topo dele, e era isso que jogava a tela para cima depois de cada comando.
internal class StickyScrollView(context: android.content.Context) : android.widget.ScrollView(context) {
    override fun computeScrollDeltaToGetChildRectOnScreen(rect: android.graphics.Rect?): Int = 0
}
