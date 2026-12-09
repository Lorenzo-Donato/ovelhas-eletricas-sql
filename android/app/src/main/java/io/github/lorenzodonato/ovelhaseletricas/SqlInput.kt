package io.github.lorenzodonato.ovelhaseletricas

// Regras de digitação dos chips: a pontuação gruda na palavra anterior (", " e não " , ")
// e uma palavra nova ganha espaço quando encosta em outra. Kotlin puro, testável na JVM.
internal object SqlInput {
    data class Edicao(val texto: String, val cursor: Int)

    private val grudaNaAnterior = setOf(',', ')', ';', '.')
    private val abreSemEspaco = setOf('(', '.', ' ', '\n', '\'', ':')

    fun inserir(texto: String, inicio: Int, fim: Int, trecho: String): Edicao {
        var lo = minOf(inicio, fim).coerceIn(0, texto.length)
        val hi = maxOf(inicio, fim).coerceIn(0, texto.length)
        var novo = trecho
        val primeiro = trecho.firstOrNull() ?: return Edicao(texto, lo)
        val dentroDeTexto = texto.substring(0, lo).count { it == '\'' } % 2 == 1
        if (dentroDeTexto) {
            // Dentro de um literal ('L_m%'), cada caractere conta: nada de espaço automático.
        } else if (primeiro in grudaNaAnterior) {
            while (lo > 0 && texto[lo - 1] == ' ') lo--
        } else if (lo > 0 && texto[lo - 1] !in abreSemEspaco && primeiro.isLetterOrDigit()) {
            novo = " $trecho"
        }
        val resultado = texto.substring(0, lo) + novo + texto.substring(hi)
        return Edicao(resultado, lo + novo.length)
    }
}
