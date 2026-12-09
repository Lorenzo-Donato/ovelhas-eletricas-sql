package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.text.SpannableStringBuilder
import android.text.Spanned
import android.text.method.ScrollingMovementMethod
import android.text.style.BackgroundColorSpan
import android.text.style.ForegroundColorSpan
import android.util.TypedValue
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.TextView

/** Campo de texto que avisa quando o cursor anda (toque no meio da consulta, setas). */
internal class CursorEditText(context: Context) : EditText(context) {
    var onCursor: (() -> Unit)? = null

    override fun onSelectionChanged(selStart: Int, selEnd: Int) {
        super.onSelectionChanged(selStart, selEnd)
        onCursor?.invoke()
    }
}

/**
 * Painel da consulta, embaixo da cena: mostra a SQL em montagem formatada (uma cláusula por
 * linha, subconsultas recuadas), com cores por papel, o cursor ▏, o par de parênteses em volta
 * do cursor e, no cabeçalho, o que falta fechar. Só lê o campo: nada aqui muda o que é enviado.
 */
internal class QueryPanel(
    context: Context,
    private val fonts: Pair<Typeface, Typeface>,
    private val dp: (Int) -> Int,
) {
    private val header = TextView(context).apply {
        typeface = fonts.second
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 9f)
        setTextColor(COLOR_MUTED)
        maxLines = 1
        layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
    }
    private val hint = TextView(context).apply {
        typeface = fonts.second
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 9f)
        maxLines = 1
        gravity = Gravity.END
    }
    private val body = TextView(context).apply {
        typeface = fonts.first
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f)
        setTextColor(COLOR_TEXT)
        setLineSpacing(0f, 1.08f)
        maxLines = MAX_LINES
        isVerticalScrollBarEnabled = true
        movementMethod = ScrollingMovementMethod()
    }

    val view: LinearLayout = LinearLayout(context).apply {
        orientation = LinearLayout.VERTICAL
        visibility = View.GONE
        setPadding(dp(10), dp(4), dp(10), dp(6))
        background = GradientDrawable().apply {
            setColor(COLOR_DRAWER_BG)
            setStroke(1, COLOR_BORDER)
        }
        layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
        addView(LinearLayout(context).apply {
            orientation = LinearLayout.HORIZONTAL
            addView(header)
            addView(hint)
        })
        addView(body)
    }

    private var lastKey = ""

    /**
     * [prefix] é o começo da consulta no /preencher (aparece apagado); [typed] e [cursor] vêm do
     * campo. Com [shown] falso, ou sem nada digitado, o painel some e a cena fica com a altura toda.
     */
    fun update(shown: Boolean, prefix: String, typed: String, cursor: Int, ctx: TerminalContextParser.Context) {
        val visible = shown && typed.isNotBlank() && !typed.trimStart().startsWith("/")
        val target = if (visible) View.VISIBLE else View.GONE
        if (view.visibility != target) view.visibility = target
        if (!visible) {
            lastKey = ""
            return
        }
        val key = "$prefix\u0000$typed\u0000$cursor\u0000${ctx.isEnglish}\u0000${ctx.tables}"
        if (key == lastKey) return
        lastKey = key

        val sql = prefix + typed
        val at = prefix.length + cursor.coerceIn(0, typed.length)
        val formatted = SqlHighlight.format(sql)
        val text = SpannableStringBuilder(formatted.text)
        for (span in SqlHighlight.spans(sql, ctx.tables + ctx.tableColumns.keys, ctx.columns)) {
            val color = colorOf(span.role) ?: continue
            paint(text, ForegroundColorSpan(color), formatted.at(span.start), formatted.at(span.end - 1) + 1)
        }
        if (prefix.isNotEmpty()) paint(text, ForegroundColorSpan(COLOR_MUTED), 0, formatted.at(prefix.length))
        SqlHighlight.enclosingPair(sql, at)?.let { pair ->
            val mark = 0x55FBBF24
            paint(text, BackgroundColorSpan(mark), formatted.at(pair.open), formatted.at(pair.open) + 1)
            if (pair.close >= 0) paint(text, BackgroundColorSpan(mark), formatted.at(pair.close), formatted.at(pair.close) + 1)
        }
        val caret = formatted.at(at).coerceIn(0, text.length)
        text.insert(caret, "▏")
        paint(text, ForegroundColorSpan(COLOR_PHOSPHOR), caret, caret + 1)
        body.text = text

        val en = ctx.isEnglish
        header.text = if (en) "▌ YOUR QUERY" else "▌ SUA CONSULTA"
        val note = SqlHighlight.hint(sql, at, en)
        hint.text = note
        hint.setTextColor(
            when {
                note.startsWith("✓") -> COLOR_PHOSPHOR
                note.isEmpty() || note.startsWith("dentro") || note.startsWith("inside") -> COLOR_MUTED
                else -> COLOR_AMBER
            },
        )
        body.post { scrollToCaret(caret) }
    }

    // Consultas maiores que o painel rolam até a linha do cursor.
    private fun scrollToCaret(caret: Int) {
        val layout = body.layout ?: return
        val line = layout.getLineForOffset(caret.coerceAtMost(body.text.length))
        val visible = body.height - body.paddingTop - body.paddingBottom
        val top = layout.getLineTop(line)
        val bottom = layout.getLineBottom(line)
        val y = when {
            top < body.scrollY -> top
            bottom > body.scrollY + visible -> bottom - visible
            else -> body.scrollY
        }
        body.scrollTo(0, y.coerceAtLeast(0))
    }

    private fun paint(text: SpannableStringBuilder, span: Any, start: Int, end: Int) {
        val s = start.coerceIn(0, text.length)
        val e = end.coerceIn(s, text.length)
        if (e > s) text.setSpan(span, s, e, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE)
    }

    // As mesmas cores das peças da bancada, para o jogador ligar peça e trecho.
    private fun colorOf(role: SqlHighlight.Role): Int? = when (role) {
        SqlHighlight.Role.KEYWORD -> COLOR_SQL_CHIP
        SqlHighlight.Role.FUNCTION -> COLOR_FUNC_CHIP
        SqlHighlight.Role.TABLE -> COLOR_TABLE_CHIP
        SqlHighlight.Role.COLUMN -> COLOR_TEXT_BRIGHT
        SqlHighlight.Role.LITERAL, SqlHighlight.Role.NUMBER -> COLOR_AMBER
        SqlHighlight.Role.OPERATOR, SqlHighlight.Role.PAREN -> COLOR_CMD_CHIP
        SqlHighlight.Role.COMMENT -> COLOR_MUTED
        SqlHighlight.Role.PLAIN -> null
    }

    private companion object {
        const val MAX_LINES = 6
    }
}
