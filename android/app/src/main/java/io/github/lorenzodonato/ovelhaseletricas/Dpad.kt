package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Typeface
import android.graphics.drawable.Drawable
import android.util.TypedValue
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.LinearLayout

// D-Pad cruzado 3x3 do mapa, estilo Nintendo DS / PSP. Cada tecla manda um comando de uma letra.
internal object Dpad {
    fun interface Frame {
        fun of(fill: Int, accent: Int, radius: Int): Drawable
    }

    private data class Key(val label: String, val accent: Int, val fill: Int, val cmd: String)

    private val grid: List<List<Key?>> = listOf(
        listOf(null, Key("▲", COLOR_CMD_CHIP, COLOR_CHIP_BG, "w"), null),
        listOf(
            Key("◀", COLOR_CMD_CHIP, COLOR_CHIP_BG, "a"),
            Key("●", COLOR_LCD_BG, COLOR_PHOSPHOR, "e"),
            Key("▶", COLOR_CMD_CHIP, COLOR_CHIP_BG, "d"),
        ),
        listOf(null, Key("▼", COLOR_CMD_CHIP, COLOR_CHIP_BG, "s"), null),
    )

    fun build(
        ctx: Context,
        font: Typeface,
        dp: (Int) -> Int,
        frame: Frame,
        send: (String) -> Unit,
    ): LinearLayout {
        val size = dp(Touch.h(36))
        val box = LinearLayout(ctx).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setPadding(dp(4), dp(2), dp(8), dp(2))
            layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT)
        }
        for (row in grid) {
            val line = LinearLayout(ctx).apply { orientation = LinearLayout.HORIZONTAL }
            for (key in row) {
                val params = LinearLayout.LayoutParams(size, size).apply { setMargins(dp(1), dp(1), dp(1), dp(1)) }
                line.addView(if (key == null) View(ctx).apply { layoutParams = params } else button(ctx, font, key, frame.of(key.fill, key.accent, dp(8)), params, send))
            }
            box.addView(line)
        }
        return box
    }

    private fun button(
        ctx: Context,
        font: Typeface,
        key: Key,
        bg: Drawable,
        params: LinearLayout.LayoutParams,
        send: (String) -> Unit,
    ): Button = Button(ctx).apply {
        text = key.label
        setTextColor(key.accent)
        typeface = font
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
        isAllCaps = false
        minWidth = 0
        minimumWidth = 0
        minHeight = 0
        minimumHeight = 0
        setPadding(0, 0, 0, 0)
        background = bg
        layoutParams = params
        setOnClickListener { send(key.cmd) }
    }
}
