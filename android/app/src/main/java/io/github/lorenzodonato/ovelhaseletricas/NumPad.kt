package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.util.TypedValue
import android.view.ViewGroup
import android.widget.Button
import android.widget.LinearLayout

// Teclado numérico da bancada, como o teclado de calculadora dos jogos de DS: números,
// sinais e aspas sem abrir o teclado do sistema, que cobria a cena.
internal object NumPad {
    const val BACKSPACE = "⌫"
    const val SPACE = "␣"

    val rows: List<List<String>> = listOf(
        listOf("7", "8", "9", BACKSPACE),
        listOf("4", "5", "6", "("),
        listOf("1", "2", "3", ")"),
        listOf("0", ".", "-", "'"),
        listOf(SPACE, ",", "%", ";"),
    )

    private val operatorChars = setOf('=', '<', '>', '!')

    // Onde e como um toque do teclado numérico entra no texto. Algarismos seguidos colam
    // ("120", "3.5", "-4"); depois de palavra, parêntese fechado ou operador ganham um espaço.
    fun insertion(before: String, key: String): SqlSnippet.Insertion {
        if (key == SPACE) return SqlSnippet.Insertion(before.length, " ")
        val numeric = key.first().isDigit() || key == "."
        if (!numeric) return SqlSnippet.insertion(before, if (key == ",") ", " else key)
        val last = before.lastOrNull() ?: return SqlSnippet.Insertion(0, key)
        val spaced = last.isLetter() || last == ')' || last == '_' || last in operatorChars
        return SqlSnippet.Insertion(before.length, if (spaced) " $key" else key)
    }

    class Style(val font: Typeface, val dp: (Int) -> Int)

    fun build(ctx: Context, style: Style, onKey: (String) -> Unit): LinearLayout {
        val pad = LinearLayout(ctx).apply {
            orientation = LinearLayout.VERTICAL
            layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
        }
        for (row in rows) {
            val line = LinearLayout(ctx).apply {
                orientation = LinearLayout.HORIZONTAL
                layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
                    .apply { bottomMargin = style.dp(4) }
            }
            row.forEach { key -> line.addView(key(ctx, style, key, onKey)) }
            pad.addView(line)
        }
        return pad
    }

    private fun accentOf(key: String): Int = when {
        key.first().isDigit() -> COLOR_TEXT_BRIGHT
        key == BACKSPACE -> COLOR_DANGER_CHIP
        key == SPACE -> COLOR_CMD_CHIP
        else -> COLOR_AMBER
    }

    private fun key(ctx: Context, style: Style, key: String, onKey: (String) -> Unit) = Button(ctx).apply {
        val accent = accentOf(key)
        text = key
        setTextColor(accent)
        typeface = style.font
        setTextSize(TypedValue.COMPLEX_UNIT_SP, if (key.first().isDigit()) 17f else 15f)
        isAllCaps = false
        minHeight = 0
        minimumHeight = 0
        setPadding(0, 0, 0, 0)
        background = GradientDrawable().apply {
            setColor(if (key.first().isDigit()) COLOR_CHIP_BG else COLOR_DRAWER_BG)
            setStroke(style.dp(1), if (key.first().isDigit()) COLOR_BORDER else accent)
            cornerRadius = style.dp(9).toFloat()
        }
        layoutParams = LinearLayout.LayoutParams(0, style.dp(Touch.h(40)), 1f).apply { marginEnd = style.dp(4) }
        setOnClickListener { onKey(key) }
    }
}
