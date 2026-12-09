package io.github.lorenzodonato.ovelhaseletricas

import android.graphics.Typeface
import android.text.Spannable
import android.text.SpannableStringBuilder
import android.text.TextPaint
import android.text.style.ForegroundColorSpan
import android.text.style.MetricAffectingSpan
import android.text.style.StyleSpan
import android.text.style.UnderlineSpan

/**
 * Emulador leve de saída ANSI voltado ao miniterminal portátil de Ovelhas Elétricas:
 * - Suporta SGR (cores 30-37, 90-97, negrito monoespaçado, esmaecido, sublinhado, reset),
 *   `\r`, `\033[K`, `\033[nA/B/G`, `\033[2J`, `\033[H`.
 * - Formata a saída para caber 100% dentro de `maxCols` colunas SEM scroll horizontal:
 *   * ajusta separadores (`===`, `---`, `~~~`, `───`);
 *   * preserva arte ASCII/mapa reduzindo margens excedentes para caber centralizado na tela;
 *   * compacta células de tabelas SQL largas sem quebrar a leitura;
 *   * aplica quebra por palavra com recuo pendente (hanging indent) em menus e diálogos.
 */
class AnsiTerminalBuffer(
    private val maxLines: Int = 1200,
    private val boldTypeface: Typeface? = null,
) {
    private class MonoBoldSpan(private val boldTf: Typeface) : MetricAffectingSpan() {
        override fun updateDrawState(tp: TextPaint) {
            tp.typeface = boldTf
        }

        override fun updateMeasureState(tp: TextPaint) {
            tp.typeface = boldTf
        }
    }

    internal data class Style(
        val color: Int = DEFAULT_FG,
        val bold: Boolean = false,
        val dim: Boolean = false,
        val underline: Boolean = false,
    )

    internal data class StyledSpan(val text: String, val style: Style)

    internal class TerminalLine {
        val chars = StringBuilder()
        val styles = ArrayList<Style>()

        fun put(col: Int, ch: Char, style: Style) {
            while (chars.length < col) {
                chars.append(' ')
                styles.add(Style())
            }
            if (col == chars.length) {
                chars.append(ch)
                styles.add(style)
            } else {
                chars.setCharAt(col, ch)
                styles[col] = style
            }
        }

        fun eraseFrom(col: Int) {
            if (col < chars.length) {
                chars.setLength(col)
                while (styles.size > col) {
                    styles.removeAt(styles.size - 1)
                }
            }
        }

        fun sliceSpans(from: Int, to: Int): List<StyledSpan> {
            val lo = from.coerceIn(0, chars.length)
            val hi = to.coerceIn(lo, chars.length)
            if (lo >= hi) return emptyList()
            val out = ArrayList<StyledSpan>()
            var start = lo
            var currentStyle = styles[lo]
            for (i in (lo + 1) until hi) {
                if (styles[i] != currentStyle) {
                    out.add(StyledSpan(chars.substring(start, i), currentStyle))
                    start = i
                    currentStyle = styles[i]
                }
            }
            out.add(StyledSpan(chars.substring(start, hi), currentStyle))
            return out
        }

        fun toSpans(): List<StyledSpan> = sliceSpans(0, chars.length)
    }

    private enum class ParseState { TEXT, ESC, CSI, OSC, OSC_ESC }

    private val lines = ArrayList<TerminalLine>().apply { add(TerminalLine()) }
    private var row = 0
    private var col = 0
    private var currentStyle = Style()
    private var parseState = ParseState.TEXT
    private val csiBuf = StringBuilder()
    private val oscBuf = StringBuilder()

    // Eventos estruturados do motor (OSC 7770): tipo de entrada, cena e retrato do chefe.
    private val events = EngineEvents()

    val engine: EngineEvents.Snapshot
        @Synchronized get() = events.snapshot

    // Quantas vezes a tela foi limpa (ESC[2J ou reinício): a revelação sabe que a cena é nova.
    @Volatile
    var clears: Int = 0
        private set

    @Synchronized
    fun clear() {
        clears += 1
        lines.clear()
        lines.add(TerminalLine())
        row = 0
        col = 0
        currentStyle = Style()
        parseState = ParseState.TEXT
        csiBuf.setLength(0)
        oscBuf.setLength(0)
        events.reset()
    }

    @Synchronized
    fun recentPlainLines(limit: Int = 80): List<String> {
        val start = (lines.size - limit).coerceAtLeast(0)
        val out = ArrayList<String>(lines.size - start)
        for (i in start until lines.size) {
            out.add(lines[i].chars.toString())
        }
        return out
    }

    @Synchronized
    fun append(chunk: String) {
        for (ch in chunk) {
            when (parseState) {
                ParseState.TEXT -> when (ch) {
                    '\u001B' -> parseState = ParseState.ESC
                    '\r' -> col = 0
                    '\n' -> {
                        col = 0
                        row += 1
                        while (row >= lines.size) {
                            lines.add(TerminalLine())
                        }
                        trimOldLines()
                    }
                    '\b' -> if (col > 0) col -= 1
                    '\t' -> {
                        val spaces = 4 - (col % 4)
                        repeat(spaces) {
                            lines[row].put(col, ' ', currentStyle)
                            col += 1
                        }
                    }
                    else -> {
                        if (ch >= ' ') {
                            lines[row].put(col, ch, currentStyle)
                            col += 1
                        }
                    }
                }
                ParseState.ESC, ParseState.OSC, ParseState.OSC_ESC -> escape(ch)
                ParseState.CSI -> {
                    if (ch in '@'..'~') {
                        handleCsi(csiBuf.toString(), ch)
                        parseState = ParseState.TEXT
                    } else if (csiBuf.length < 32) {
                        csiBuf.append(ch)
                    } else {
                        parseState = ParseState.TEXT
                    }
                }
            }
        }
    }

    // ESC [ abre CSI; ESC ] abre OSC, que termina em BEL ou em ESC \ e nunca vai para a tela.
    private fun escape(ch: Char) {
        when (parseState) {
            ParseState.ESC -> parseState = when (ch) {
                '[' -> ParseState.CSI.also { csiBuf.setLength(0) }
                ']' -> ParseState.OSC.also { oscBuf.setLength(0) }
                else -> ParseState.TEXT
            }
            ParseState.OSC -> when {
                ch == '\u0007' -> finishOsc()
                ch == '\u001B' -> parseState = ParseState.OSC_ESC
                oscBuf.length < MAX_OSC -> oscBuf.append(ch)
            }
            else -> if (ch == '\\') finishOsc() else parseState = ParseState.TEXT
        }
    }

    private fun finishOsc() {
        events.onOsc(oscBuf.toString())
        oscBuf.setLength(0)
        parseState = ParseState.TEXT
    }

    @Synchronized
    fun render(maxCols: Int = 0): SpannableStringBuilder {
        val ssb = SpannableStringBuilder()
        val widthLimit = if (maxCols >= 20) maxCols else 0
        var emittedLines = 0
        for (idx in lines.indices) {
            val wrapped = if (widthLimit > 0) {
                wrapLineForHandheld(lines[idx], widthLimit)
            } else {
                listOf(lines[idx].toSpans())
            }
            for (spanLine in wrapped) {
                if (emittedLines > 0) ssb.append('\n')
                emittedLines += 1
                for (span in spanLine) {
                    val start = ssb.length
                    ssb.append(span.text)
                    val end = ssb.length
                    val fg = if (span.style.dim) dimColor(span.style.color) else span.style.color
                    if (fg != DEFAULT_FG) {
                        ssb.setSpan(ForegroundColorSpan(fg), start, end, Spannable.SPAN_EXCLUSIVE_EXCLUSIVE)
                    }
                    if (span.style.bold) {
                        val boldSpan: Any = if (boldTypeface != null) MonoBoldSpan(boldTypeface) else StyleSpan(Typeface.BOLD)
                        ssb.setSpan(boldSpan, start, end, Spannable.SPAN_EXCLUSIVE_EXCLUSIVE)
                    }
                    if (span.style.underline) {
                        ssb.setSpan(UnderlineSpan(), start, end, Spannable.SPAN_EXCLUSIVE_EXCLUSIVE)
                    }
                }
            }
        }
        return ssb
    }

    @Synchronized
    internal fun renderPlainWrapped(maxCols: Int): List<String> {
        val widthLimit = maxCols.coerceAtLeast(20)
        val out = ArrayList<String>(lines.size)
        for (line in lines) {
            for (spanLine in wrapLineForHandheld(line, widthLimit)) {
                out.add(spanLine.joinToString("") { it.text })
            }
        }
        return out
    }

    private fun trimOldLines() {
        while (lines.size > maxLines) {
            lines.removeAt(0)
            row = (row - 1).coerceAtLeast(0)
        }
    }

    private fun handleCsi(paramsRaw: String, cmd: Char) {
        when (cmd) {
            'm' -> applySgr(paramsRaw)
            'K' -> {
                val mode = paramsRaw.toIntOrNull() ?: 0
                if (mode == 0 || mode == 2) {
                    lines[row].eraseFrom(if (mode == 2) 0 else col)
                }
            }
            'A' -> {
                val n = (paramsRaw.toIntOrNull() ?: 1).coerceAtLeast(1)
                row = (row - n).coerceAtLeast(0)
            }
            'B' -> {
                val n = (paramsRaw.toIntOrNull() ?: 1).coerceAtLeast(1)
                row += n
                while (row >= lines.size) {
                    lines.add(TerminalLine())
                }
                trimOldLines()
            }
            'G' -> {
                val target = (paramsRaw.toIntOrNull() ?: 1) - 1
                col = target.coerceAtLeast(0)
            }
            'J' -> {
                val mode = paramsRaw.toIntOrNull() ?: 0
                if (mode == 2) {
                    clear()
                }
            }
            'H', 'f' -> {
                row = 0
                col = 0
            }
        }
    }

    private fun applySgr(paramsRaw: String) {
        if (paramsRaw.isEmpty()) {
            currentStyle = Style()
            return
        }
        val codes = paramsRaw.split(';')
        for (raw in codes) {
            val code = raw.toIntOrNull() ?: continue
            currentStyle = when (code) {
                0 -> Style()
                1 -> currentStyle.copy(bold = true)
                2 -> currentStyle.copy(dim = true)
                4 -> currentStyle.copy(underline = true)
                22 -> currentStyle.copy(bold = false, dim = false)
                24 -> currentStyle.copy(underline = false)
                39 -> currentStyle.copy(color = DEFAULT_FG)
                in 30..37 -> currentStyle.copy(color = STANDARD_COLORS[code - 30])
                in 90..97 -> currentStyle.copy(color = BRIGHT_COLORS[code - 90])
                else -> currentStyle
            }
        }
    }

    private fun dimColor(color: Int): Int {
        val r = ((color shr 16) and 0xFF) * 65 / 100
        val g = ((color shr 8) and 0xFF) * 65 / 100
        val b = (color and 0xFF) * 65 / 100
        return (0xFF shl 24) or (r shl 16) or (g shl 8) or b
    }

    companion object {
        private const val DEFAULT_FG = 0xFFD9E6F2.toInt()
        private const val MAX_OSC = 4096
        private val STANDARD_COLORS = intArrayOf(
            0xFF475569.toInt(), // 30 preto
            0xFFF87171.toInt(), // 31 vermelho
            0xFF34D399.toInt(), // 32 verde
            0xFFFBBF24.toInt(), // 33 amarelo
            0xFF60A5FA.toInt(), // 34 azul
            0xFFC084FC.toInt(), // 35 magenta
            0xFF22D3EE.toInt(), // 36 ciano
            0xFFE2E8F0.toInt(), // 37 branco
        )
        private val BRIGHT_COLORS = intArrayOf(
            0xFF64748B.toInt(), // 90 cinza
            0xFFFCA5A5.toInt(), // 91 vermelho claro
            0xFF2EF2A5.toInt(), // 92 verde fósforo
            0xFFFDE047.toInt(), // 93 amarelo claro
            0xFF93C5FD.toInt(), // 94 azul claro
            0xFFD8B4FE.toInt(), // 95 magenta claro
            0xFF38BDF8.toInt(), // 96 ciano fósforo
            0xFFF8FAFC.toInt(), // 97 branco puro
        )

        private val menuPrefixRegex = Regex("""^(\s*\[[0-9A-Za-z*!+\-]{1,4}]\s+)""")
        private val bulletPrefixRegex = Regex("""^(\s*[•\-*]\s+)""")
        private val ruleChars = setOf('=', '-', '~', '_', '─', '═', '━', '·')

        internal fun wrapLineForHandheld(line: TerminalLine, maxCols: Int): List<List<StyledSpan>> {
            val raw = line.chars.toString()
            // Remove espaços à direita invisíveis para não disparar quebra falsa.
            var endIdx = raw.length
            while (endIdx > 0 && raw[endIdx - 1] == ' ') {
                endIdx -= 1
            }
            if (endIdx == 0) {
                return listOf(emptyList())
            }
            val trimmedRight = raw.substring(0, endIdx)
            val leadingSpaces = trimmedRight.indexOfFirst { it != ' ' }.coerceAtLeast(0)
            val contentLen = endIdx - leadingSpaces
            val content = trimmedRight.substring(leadingSpaces)

            // 1. Separadores/réguas (`===`, `---`, `~~~~`, `────`): nunca estouram para 2 linhas.
            if (contentLen >= 6 && isRuleLine(content)) {
                val targetLen = minOf(contentLen, maxCols)
                val pad = if (leadingSpaces > 0 && targetLen < maxCols) {
                    minOf(leadingSpaces, (maxCols - targetLen) / 2)
                } else {
                    0
                }
                val baseStyle = line.styles[leadingSpaces]
                val spans = ArrayList<StyledSpan>(2)
                if (pad > 0) spans.add(StyledSpan(" ".repeat(pad), Style()))
                spans.add(StyledSpan(content.substring(0, targetLen), baseStyle))
                return listOf(spans)
            }

            // 2. Já cabe inteiro na largura do visor portátil!
            if (endIdx <= maxCols) {
                return listOf(line.sliceSpans(0, endIdx))
            }

            // 3. Arte ASCII / títulos com margem esquerda larga (ex.: tela inicial): reduz a margem
            // esquerda para caber sem quebrar a ilustração.
            if (leadingSpaces >= 3 && contentLen <= maxCols) {
                val pad = ((maxCols - contentLen) / 2).coerceIn(0, leadingSpaces)
                val out = ArrayList<StyledSpan>()
                if (pad > 0) out.add(StyledSpan(" ".repeat(pad), Style()))
                out.addAll(line.sliceSpans(leadingSpaces, endIdx))
                return listOf(out)
            }

            // 4. Tabelas SQL largas (`| col | col |` ou `---+---`): compacta espaçamento excessivo primeiro.
            if (isTableLine(content)) {
                val compacted = compactTableLine(line, leadingSpaces, endIdx)
                val compactLen = compacted.sumOf { it.text.length }
                if (compactLen <= maxCols) {
                    return listOf(compacted)
                }
                return hardWrapSpans(compacted, maxCols, continuationPrefix = "  ↳ ")
            }

            // 5. Texto normal, diálogos, objetivos e itens `[1] ...`: word-wrap com recuo pendente!
            val hangingIndent = computeHangingIndent(trimmedRight, leadingSpaces, maxCols)
            val result = ArrayList<List<StyledSpan>>()
            var pos = 0
            var firstLine = true

            while (pos < endIdx) {
                val prefixLen = if (firstLine) 0 else hangingIndent
                val budget = (maxCols - prefixLen).coerceAtLeast(12)
                val remaining = endIdx - pos

                val sliceEnd = if (remaining <= budget) {
                    endIdx
                } else {
                    findWordBreak(trimmedRight, pos, pos + budget)
                }

                // Tira espaços finais da fatia quebrada (exceto se for tudo espaço).
                var visEnd = sliceEnd
                while (visEnd > pos && trimmedRight[visEnd - 1] == ' ') {
                    visEnd -= 1
                }
                if (visEnd == pos) visEnd = sliceEnd

                val rowSpans = ArrayList<StyledSpan>()
                if (!firstLine && hangingIndent > 0) {
                    rowSpans.add(StyledSpan(" ".repeat(hangingIndent), Style()))
                }
                rowSpans.addAll(line.sliceSpans(pos, visEnd))
                result.add(rowSpans)

                pos = sliceEnd
                while (pos < endIdx && trimmedRight[pos] == ' ') {
                    pos += 1
                }
                firstLine = false
            }

            return if (result.isEmpty()) listOf(emptyList()) else result
        }

        private fun isRuleLine(content: String): Boolean {
            var nonSpace = 0
            for (ch in content) {
                if (ch == ' ') continue
                if (ch !in ruleChars && ch != '+') return false
                nonSpace += 1
            }
            return nonSpace >= 6
        }

        private fun isTableLine(content: String): Boolean {
            val pipes = content.count { it == '|' }
            if (pipes >= 2) return true
            if (content.contains("-+-") || content.contains("─┼─")) return true
            return false
        }

        private fun computeHangingIndent(line: String, leadingSpaces: Int, maxCols: Int): Int {
            val cap = (maxCols / 4).coerceIn(2, 8)
            val menuMatch = menuPrefixRegex.find(line)
            if (menuMatch != null) {
                return menuMatch.groupValues[1].length.coerceAtMost(cap)
            }
            val bulletMatch = bulletPrefixRegex.find(line)
            if (bulletMatch != null) {
                return bulletMatch.groupValues[1].length.coerceAtMost(cap)
            }
            return leadingSpaces.coerceAtMost(cap)
        }

        private fun findWordBreak(text: String, start: Int, limit: Int): Int {
            // Procura espaço ou separador natural para trás dentro da janela [start, limit].
            for (i in limit downTo (start + 1)) {
                val ch = text[i - 1]
                if (ch == ' ') return i - 1
            }
            for (i in limit downTo (start + 6)) {
                val ch = text[i - 1]
                if (ch == ',' || ch == ';' || ch == ')' || ch == '·' || ch == '/' || ch == '-') {
                    return i
                }
            }
            return limit
        }

        private fun compactTableLine(line: TerminalLine, from: Int, to: Int): List<StyledSpan> {
            val raw = line.chars.substring(from, to)
            // Se for separador `----+----`, encolhe traços repetidos proporcionalmente.
            if (raw.all { it == '-' || it == '+' || it == '─' || it == '┼' || it == ' ' }) {
                val compact = raw.replace(Regex("-{4,}"), "---").replace(Regex("─{4,}"), "───")
                return listOf(StyledSpan(compact, line.styles[from]))
            }
            val out = ArrayList<StyledSpan>()
            var i = from
            while (i < to) {
                val ch = line.chars[i]
                if (ch == ' ') {
                    var j = i
                    while (j < to && line.chars[j] == ' ') j += 1
                    val runLen = j - i
                    if (runLen >= 2) {
                        out.add(StyledSpan(" ", line.styles[i]))
                    } else {
                        out.add(StyledSpan(" ", line.styles[i]))
                    }
                    i = j
                } else {
                    var j = i + 1
                    while (j < to && line.chars[j] != ' ' && line.styles[j] == line.styles[i]) j += 1
                    out.add(StyledSpan(line.chars.substring(i, j), line.styles[i]))
                    i = j
                }
            }
            return mergeAdjacentSpans(out)
        }

        private fun hardWrapSpans(
            spans: List<StyledSpan>,
            maxCols: Int,
            continuationPrefix: String,
        ): List<List<StyledSpan>> {
            val linesOut = ArrayList<List<StyledSpan>>()
            var current = ArrayList<StyledSpan>()
            var colCount = 0
            val contStyle = Style(color = BRIGHT_COLORS[0])

            for (span in spans) {
                var offset = 0
                while (offset < span.text.length) {
                    val budget = maxCols - colCount
                    if (budget <= 0) {
                        linesOut.add(mergeAdjacentSpans(current))
                        current = ArrayList()
                        current.add(StyledSpan(continuationPrefix, contStyle))
                        colCount = continuationPrefix.length
                        continue
                    }
                    val take = minOf(budget, span.text.length - offset)
                    current.add(StyledSpan(span.text.substring(offset, offset + take), span.style))
                    colCount += take
                    offset += take
                }
            }
            if (current.isNotEmpty()) {
                linesOut.add(mergeAdjacentSpans(current))
            }
            return linesOut
        }

        private fun mergeAdjacentSpans(spans: List<StyledSpan>): List<StyledSpan> {
            if (spans.size <= 1) return spans
            val merged = ArrayList<StyledSpan>(spans.size)
            for (s in spans) {
                if (s.text.isEmpty()) continue
                if (merged.isNotEmpty() && merged.last().style == s.style) {
                    val prev = merged.removeAt(merged.size - 1)
                    merged.add(StyledSpan(prev.text + s.text, prev.style))
                } else {
                    merged.add(s)
                }
            }
            return merged
        }
    }
}
