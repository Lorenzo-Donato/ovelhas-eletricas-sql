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
 * Emulador leve de saída ANSI voltado ao motor de terminal de Ovelhas Elétricas:
 * suporta SGR (cores 30-37, 90-97, negrito com fonte monoespaçada embutida, esmaecido,
 * sublinhado, reset), retorno de carro (`\r`), limpeza de linha (`\033[K`) e subida de cursor (`\033[nA`).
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

    private data class Style(
        val color: Int = DEFAULT_FG,
        val bold: Boolean = false,
        val dim: Boolean = false,
        val underline: Boolean = false,
    )

    private data class StyledSpan(val text: String, val style: Style)

    private class TerminalLine {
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

        fun toSpans(): List<StyledSpan> {
            if (chars.isEmpty()) return emptyList()
            val out = ArrayList<StyledSpan>()
            var start = 0
            var currentStyle = styles[0]
            for (i in 1 until chars.length) {
                if (styles[i] != currentStyle) {
                    out.add(StyledSpan(chars.substring(start, i), currentStyle))
                    start = i
                    currentStyle = styles[i]
                }
            }
            out.add(StyledSpan(chars.substring(start), currentStyle))
            return out
        }
    }

    private enum class ParseState { TEXT, ESC, CSI }

    private val lines = ArrayList<TerminalLine>().apply { add(TerminalLine()) }
    private var row = 0
    private var col = 0
    private var currentStyle = Style()
    private var parseState = ParseState.TEXT
    private val csiBuf = StringBuilder()

    @Synchronized
    fun clear() {
        lines.clear()
        lines.add(TerminalLine())
        row = 0
        col = 0
        currentStyle = Style()
        parseState = ParseState.TEXT
        csiBuf.setLength(0)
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
                ParseState.ESC -> when (ch) {
                    '[' -> {
                        csiBuf.setLength(0)
                        parseState = ParseState.CSI
                    }
                    else -> parseState = ParseState.TEXT
                }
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

    @Synchronized
    fun render(): SpannableStringBuilder {
        val ssb = SpannableStringBuilder()
        for (idx in lines.indices) {
            if (idx > 0) ssb.append('\n')
            for (span in lines[idx].toSpans()) {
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
        return ssb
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
    }
}
