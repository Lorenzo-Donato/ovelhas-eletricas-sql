package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.util.TypedValue
import android.view.Gravity
import android.view.ViewGroup
import android.widget.Button
import android.widget.LinearLayout
import android.widget.TextView

// Barra de virar página das cenas (prompt ‹ 1/3 ›), como num livro de bolso: voltar à
// esquerda, a página no meio, seguir à direita. Na primeira página não há para onde voltar;
// na última, seguir vira "fechar" e pular some.
internal object PagerDeck {
    class Style(val font: Typeface, val dp: (Int) -> Int)

    fun build(ctx: Context, style: Style, page: Int, total: Int, english: Boolean, send: (String) -> Unit): LinearLayout {
        val first = page <= 1
        val last = total in 1..page
        val row = LinearLayout(ctx).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(style.dp(6), style.dp(4), style.dp(6), style.dp(4))
            layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
        }
        val back = button(ctx, style, if (english) "‹ back" else "‹ volta", if (first) COLOR_BORDER else COLOR_CMD_CHIP, 1f, filled = false)
        back.isEnabled = !first
        back.setOnClickListener { send("<") }
        row.addView(back)
        row.addView(counter(ctx, style, page, total))
        val nextLabel = when {
            last -> if (english) "close ✓" else "fechar ✓"
            else -> if (english) "next ›" else "segue ›"
        }
        row.addView(button(ctx, style, nextLabel, COLOR_PHOSPHOR, 1.6f, filled = true).apply { setOnClickListener { send(">") } })
        if (!last) {
            row.addView(
                button(ctx, style, if (english) "skip »" else "pular »", COLOR_MUTED, 0.9f, filled = false).apply {
                    setOnClickListener { send(if (english) "skip" else "pular") }
                },
            )
        }
        return row
    }

    private fun counter(ctx: Context, style: Style, page: Int, total: Int) = TextView(ctx).apply {
        text = if (total > 0) "$page/$total" else "…"
        setTextColor(COLOR_TEXT_BRIGHT)
        typeface = style.font
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
        gravity = Gravity.CENTER
        layoutParams = LinearLayout.LayoutParams(0, style.dp(Touch.h(44)), 0.7f)
    }

    private fun button(ctx: Context, style: Style, label: String, accent: Int, weight: Float, filled: Boolean) = Button(ctx).apply {
        text = label
        setTextColor(if (filled) COLOR_LCD_BG else accent)
        typeface = style.font
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
        isAllCaps = false
        maxLines = 1
        minHeight = 0
        minimumHeight = 0
        setPadding(style.dp(6), 0, style.dp(6), 0)
        background = GradientDrawable().apply {
            setColor(if (filled) accent else COLOR_CHIP_BG)
            setStroke(style.dp(1), accent)
            cornerRadius = style.dp(10).toFloat()
        }
        layoutParams = LinearLayout.LayoutParams(0, style.dp(Touch.h(44)), weight).apply { marginEnd = style.dp(4) }
    }
}
