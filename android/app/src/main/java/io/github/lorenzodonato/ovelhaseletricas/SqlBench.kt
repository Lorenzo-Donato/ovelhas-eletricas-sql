package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Typeface
import android.util.TypedValue
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.HorizontalScrollView
import android.widget.LinearLayout
import android.widget.ScrollView

// Bancada tátil: a tela de baixo do "3DS". Abas de peças (esquema, cláusulas, operadores,
// teclado numérico, funções, comandos) e um rodapé fixo com apagar, teclado do sistema,
// editor e enviar. Saiu da MainActivity para que a Activity só costure as telas.
internal class SqlBench(
    private val ctx: Context,
    private val font: Typeface,
    private val dp: (Int) -> Int,
    private val host: Host,
) {
    enum class Footer { BACKSPACE, WORD_BACK, EDITOR, CLEAR, KEYBOARD, SEND }

    interface Host {
        val context: TerminalContextParser.Context
        fun onChip(spec: ChipSpec)
        fun onNumKey(key: String)
        fun onFooter(action: Footer)
        fun widthPx(): Int
        fun landscape(): Boolean
        // Altura máxima da grade, para a tela de cima nunca ficar espremida.
        fun maxGridPx(): Int
    }

    private val rows = ChipRows(ctx, font, dp)
    private val tabRow = LinearLayout(ctx).apply {
        orientation = LinearLayout.HORIZONTAL
        gravity = Gravity.CENTER_VERTICAL
    }
    private val grid = LinearLayout(ctx).apply {
        orientation = LinearLayout.VERTICAL
        layoutParams = ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
    }
    private val gridScroll = ScrollView(ctx).apply { addView(grid) }
    private val sizeButton = button("⇕", COLOR_AMBER, weight = 0f) { cycleSize() }

    var visible = false
        private set
    private var sizeLevel = 0
    private var activeTab = TAB_TABLES

    val view: LinearLayout = LinearLayout(ctx).apply {
        orientation = LinearLayout.VERTICAL
        setBackgroundColor(COLOR_DRAWER_BG)
        setPadding(dp(6), dp(5), dp(6), dp(5))
        visibility = View.GONE
        addView(header())
        addView(gridScroll)
        addView(footer())
    }

    private fun header() = LinearLayout(ctx).apply {
        orientation = LinearLayout.HORIZONTAL
        gravity = Gravity.CENTER_VERTICAL
        val tabScroll = HorizontalScrollView(ctx).apply {
            isHorizontalScrollBarEnabled = false
            layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
            addView(tabRow)
        }
        addView(tabScroll)
        sizeButton.layoutParams = LinearLayout.LayoutParams(dp(Touch.h(38)), dp(Touch.h(29))).apply { marginStart = dp(4) }
        addView(sizeButton)
    }

    private fun footer() = LinearLayout(ctx).apply {
        orientation = LinearLayout.HORIZONTAL
        gravity = Gravity.CENTER_VERTICAL
        val pt = !host.context.isEnglish
        addView(button("⌫", COLOR_AMBER, weight = 0.6f) { host.onFooter(Footer.BACKSPACE) })
        addView(button(if (pt) "⌫ Palavra" else "⌫ Word", COLOR_AMBER) { host.onFooter(Footer.WORD_BACK) })
        addView(button("⌨ ABC", COLOR_CMD_CHIP) { host.onFooter(Footer.KEYBOARD) })
        addView(button("⤢ Editor", COLOR_FUNC_CHIP) { host.onFooter(Footer.EDITOR) })
        addView(button(if (pt) "Limpar" else "Clear", COLOR_DANGER_CHIP) { host.onFooter(Footer.CLEAR) })
        addView(button(if (pt) "▶ Enviar" else "▶ Send", COLOR_PHOSPHOR, weight = 1.2f, filled = true) { host.onFooter(Footer.SEND) })
    }

    fun toggle(show: Boolean = !visible) {
        visible = show
        view.visibility = if (show) View.VISIBLE else View.GONE
        if (show) rebuild()
    }

    fun rebuild() {
        applyHeight()
        rebuildTabs()
        rebuildGrid()
    }

    // O assistente pede números (depois de `>`, LIMIT...): a bancada vira calculadora.
    fun showNumPad() {
        if (!visible || activeTab == TAB_NUMPAD) return
        activeTab = TAB_NUMPAD
        rebuildTabs()
        rebuildGrid()
    }

    private fun tabTitles(): List<String> = if (host.context.isEnglish) {
        listOf("Tables", "Clauses", "Operators", "123", "Functions", "Commands")
    } else {
        listOf("Tabelas", "Cláusulas", "Operadores", "123", "Funções", "Comandos")
    }

    private fun rebuildTabs() {
        tabRow.removeAllViews()
        tabTitles().forEachIndexed { idx, title ->
            val selected = idx == activeTab
            tabRow.addView(Button(ctx).apply {
                text = title
                typeface = font
                setTextSize(TypedValue.COMPLEX_UNIT_SP, Touch.sp(11f))
                isAllCaps = false
                setTextColor(if (selected) COLOR_LCD_BG else COLOR_TEXT)
                minHeight = 0
                minimumHeight = 0
                setPadding(dp(10), 0, dp(10), 0)
                background = roundedRect(if (selected) COLOR_PHOSPHOR else COLOR_CHIP_BG, if (selected) COLOR_PHOSPHOR else COLOR_BORDER, dp(14))
                layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, dp(Touch.h(29))).apply { marginEnd = dp(6) }
                setOnClickListener {
                    activeTab = idx
                    rebuildTabs()
                    rebuildGrid()
                }
            })
        }
    }

    private fun rebuildGrid() {
        grid.removeAllViews()
        if (activeTab == TAB_NUMPAD) {
            grid.addView(NumPad.build(ctx, NumPad.Style(font, dp)) { host.onNumKey(it) })
            return
        }
        val c = host.context
        val chips = when (activeTab) {
            0 -> ChipCatalog.schema(c)
            1 -> ChipCatalog.keywords
            2 -> ChipCatalog.operators
            4 -> ChipCatalog.functions
            else -> ChipCatalog.commands(c.mode)
        }
        rows.populate(grid, chips, host.widthPx(), if (sizeLevel >= 1) 38 else 33, onChip = host::onChip)
    }

    private fun cycleSize() {
        sizeLevel = (sizeLevel + 1) % 3
        rebuild()
    }

    private fun applyHeight() {
        val landscape = host.landscape()
        view.layoutParams = if (landscape) {
            LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f)
        } else {
            LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
        }
        val wanted = dp(listOf(150, 236, 320)[sizeLevel])
        gridScroll.layoutParams = if (landscape) {
            LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f)
        } else {
            LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, wanted.coerceAtMost(host.maxGridPx()))
        }.apply {
            topMargin = dp(5)
            bottomMargin = dp(5)
        }
        sizeButton.text = listOf("⇕1", "⇕2", "⇕3")[sizeLevel]
    }

    private fun button(label: String, accent: Int, weight: Float = 1f, filled: Boolean = false, onClick: () -> Unit) =
        Button(ctx).apply {
            text = label
            setTextColor(if (filled) COLOR_LCD_BG else accent)
            typeface = font
            setTextSize(TypedValue.COMPLEX_UNIT_SP, Touch.sp(11f))
            isAllCaps = false
            maxLines = 1
            minHeight = 0
            minimumHeight = 0
            setPadding(dp(4), 0, dp(4), 0)
            background = roundedRect(if (filled) accent else COLOR_CHIP_BG, accent, dp(8))
            layoutParams = LinearLayout.LayoutParams(0, dp(Touch.h(36)), weight).apply { marginEnd = dp(4) }
            setOnClickListener { onClick() }
        }

    private companion object {
        const val TAB_NUMPAD = 3
        // A bancada abre nas tabelas da sala; o teclado numérico entra quando o assistente pede.
        const val TAB_TABLES = 0
    }
}
