package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Color
import android.graphics.Typeface
import android.text.TextUtils
import android.util.TypedValue
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.LinearLayout

/**
 * Decks táteis da tela de baixo para as telas que não são a bancada SQL: menu da Estação,
 * mapa (tabuleiro + D-pad), Pasto Livre, Devorador, Cronos e as telas de escolha
 * (`[1] [2] [3]`, sim/não, Enter, voltar). Saiu da MainActivity para que ela só costure telas.
 */
internal class ContextDeck(
    private val ctx: Context,
    private val fonts: Fonts,
    private val sprites: SpriteBank,
    private val dp: (Int) -> Int,
    private val host: Host,
) {
    class Fonts(val regular: Typeface, val bold: Typeface)

    interface Host {
        fun send(line: String)
        fun onChip(spec: ChipSpec)
        fun showKeyboard()
        fun widthPx(): Int
        fun landscape(): Boolean
    }

    private val chipRows = ChipRows(ctx, fonts.regular, dp)

    fun build(container: LinearLayout, c: TerminalContextParser.Context) {
        when (c.mode) {
            TerminalContextParser.ScreenMode.MENU -> menu(container, c)
            TerminalContextParser.ScreenMode.MAP -> if (c.map == null && c.choices.isNotEmpty()) choices(container, c) else map(container, c)
            TerminalContextParser.ScreenMode.CREATIVE -> creative(container, c)
            TerminalContextParser.ScreenMode.DEVOURER -> chips(container, devourerChips(c))
            TerminalContextParser.ScreenMode.CRONOS -> chips(container, cronosChips(c))
            TerminalContextParser.ScreenMode.CHOICE, TerminalContextParser.ScreenMode.GENERIC -> choices(container, c)
            else -> chips(container, ChipCatalog.sqlCompact(c))
        }
    }

    fun chips(container: LinearLayout, list: List<ChipSpec>, heightDp: Int = 30, maxRows: Int = Int.MAX_VALUE) {
        chipRows.populate(container, list, host.widthPx(), heightDp, maxRows, onChip = host::onChip)
    }

    // Telas de escolha: cada opção vira um botão; Enter, voltar e sim/não também.
    private fun choices(container: LinearLayout, c: TerminalContextParser.Context) {
        val pt = !c.isEnglish
        val numbered = c.choices.filter { it.tone == Choices.Tone.PRIMARY || it.tone == Choices.Tone.NORMAL || it.tone == Choices.Tone.LOCKED }
        val actions = c.choices - numbered.toSet()
        grid(container, numbered, columns = if (numbered.size > 8 || host.landscape()) 3 else 2)
        val row = row()
        for (choice in actions) {
            row.addView(gridButton(choice.label, accentOf(choice.tone), if (choice.tone == Choices.Tone.DANGER) 1.3f else 1f) { host.send(choice.payload) })
        }
        // Texto livre (título, enunciado) ou nada para tocar: o teclado do sistema abre por aqui.
        if (Choices.isFreeText(c.promptLine) || c.choices.isEmpty()) {
            row.addView(gridButton(if (pt) "⌨ Escrever" else "⌨ Type", COLOR_CMD_CHIP, 1.2f) { host.showKeyboard() })
            if (actions.none { it.payload.isEmpty() }) row.addView(gridButton("↵ Enter", COLOR_PHOSPHOR, 0.9f) { host.send("") })
        }
        if (row.childCount > 0) {
            (row.getChildAt(row.childCount - 1).layoutParams as LinearLayout.LayoutParams).marginEnd = 0
            container.addView(row)
        }
    }

    private fun accentOf(tone: Choices.Tone): Int = when (tone) {
        Choices.Tone.PRIMARY -> COLOR_PHOSPHOR
        Choices.Tone.LOCKED -> COLOR_MUTED
        Choices.Tone.DANGER -> COLOR_DANGER_CHIP
        Choices.Tone.QUIET -> COLOR_TEXT
        Choices.Tone.NORMAL -> COLOR_CMD_CHIP
    }

    private fun grid(container: LinearLayout, list: List<Choices.Choice>, columns: Int) {
        var i = 0
        while (i < list.size) {
            val r = row()
            for (col in 0 until columns) {
                val choice = list.getOrNull(i + col)
                if (choice == null) {
                    r.addView(View(ctx).apply { layoutParams = LinearLayout.LayoutParams(0, dp(Touch.h(33)), 1f) })
                    continue
                }
                r.addView(optionButton(choice, last = col == columns - 1))
            }
            container.addView(r)
            i += columns
        }
    }

    private fun optionButton(choice: Choices.Choice, last: Boolean): Button = Button(ctx).apply {
        val primary = choice.tone == Choices.Tone.PRIMARY
        val locked = choice.tone == Choices.Tone.LOCKED
        val accent = accentOf(choice.tone)
        text = choice.label
        setTextColor(if (primary) COLOR_PHOSPHOR else if (locked) COLOR_MUTED else COLOR_TEXT_BRIGHT)
        typeface = if (primary) fonts.bold else fonts.regular
        setTextSize(TypedValue.COMPLEX_UNIT_SP, Touch.sp(10.5f))
        isAllCaps = false
        maxLines = 1
        ellipsize = TextUtils.TruncateAt.END
        gravity = Gravity.CENTER_VERTICAL or Gravity.START
        minHeight = dp(Touch.h(33))
        minimumHeight = dp(Touch.h(33))
        setPadding(dp(8), 0, dp(8), 0)
        background = roundedRect(if (primary) Color.parseColor("#112E28") else COLOR_CHIP_BG, accent, dp(8))
        layoutParams = LinearLayout.LayoutParams(0, dp(Touch.h(33)), 1f).apply { if (!last) marginEnd = dp(5) }
        setOnClickListener { host.send(choice.payload) }
    }

    // Grade de 2 colunas da Estação de Vigília, como o menu de um portátil.
    private fun menu(container: LinearLayout, c: TerminalContextParser.Context) {
        val opts = c.menuOptions.map { (num, label) ->
            Choices.Choice("[$num] $label", num, if (num == "1") Choices.Tone.PRIMARY else if (label.startsWith("🔒")) Choices.Tone.LOCKED else Choices.Tone.NORMAL)
        }
        grid(container, opts, columns = 2)
        val quick = row(bottom = 0)
        quick.addView(gridButton(if (c.isEnglish) "📖 SQL Notebook" else "📖 Caderno SQL", COLOR_CMD_CHIP, 1f) { host.send(if (c.isEnglish) "guide" else "guia") })
        quick.addView(gridButton(if (c.isEnglish) "🔁 Review" else "🔁 Revisão", COLOR_AMBER, 1f) { host.send(if (c.isEnglish) "review" else "revisao") })
        quick.addView(gridButton("↵ Enter", COLOR_PHOSPHOR, 0.75f, last = true) { host.send("") })
        container.addView(quick)
    }

    // Mapa: tabuleiro com a Oito e os chefes em pixel art, D-pad à esquerda e ações à direita.
    private fun map(container: LinearLayout, c: TerminalContextParser.Context) {
        val en = c.isEnglish
        c.map?.let { board ->
            container.addView(
                MapBoardView(ctx, sprites, fonts.bold) { cmd -> host.send(cmd) }.apply {
                    this.board = board
                    layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(if (host.landscape()) 132 else 186))
                        .apply { setMargins(dp(6), dp(4), dp(6), dp(4)) }
                },
            )
        }
        val deckRow = LinearLayout(ctx).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
        }
        deckRow.addView(Dpad.build(ctx, fonts.bold, dp, { fill, accent, radius -> roundedRect(fill, accent, radius) }) { host.send(it) })
        deckRow.addView(mapActions(c))
        container.addView(deckRow)
    }

    // Lado direito do mapa: próxima/entrar, seletor de grau e atalhos (lobo, chefe, guia...).
    private fun mapActions(c: TerminalContextParser.Context): LinearLayout {
        val en = c.isEnglish
        val actions = LinearLayout(ctx).apply {
            orientation = LinearLayout.VERTICAL
            layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
        }
        val top = row()
        top.addView(primaryButton(if (en) "⚡ NEXT" else "⚡ PRÓXIMA", COLOR_PHOSPHOR, 1.25f) { host.send(if (en) "next" else "proxima") })
        top.addView(gridButton(if (en) "▶ ENTER" else "▶ ENTRAR", COLOR_TEXT_BRIGHT, 0.9f, last = true) { host.send("e") })
        actions.addView(top)
        val tiers = if (en) listOf("Spark", "Pulse", "Vigil", "Echo", "Dawn")
                    else listOf("Faísca", "Pulso", "Vigília", "Eco", "Aurora")
        for (group in tiers.withIndex().chunked(3)) {
            val buttons = row()
            for ((index, name) in group) {
                val number = (index + 1).toString()
                buttons.addView(gridButton("$number $name", COLOR_AMBER, 1f, last = index == group.last().index) {
                    host.send(number)
                })
            }
            actions.addView(buttons)
        }
        actions.addView(mapShortcuts(c))
        return actions
    }

    private fun mapShortcuts(c: TerminalContextParser.Context): LinearLayout {
        val en = c.isEnglish
        val util = row(bottom = 0)
        val encounters = listOf(
            Triple(c.hasLobo, if (en) "🐺 Wolf" else "🐺 Lobo", if (en) "wolf" else "lobo") to COLOR_DANGER_CHIP,
            Triple(c.hasChefe, if (en) "⚔ Boss" else "⚔ Chefe", if (en) "boss" else "chefe") to COLOR_TABLE_CHIP,
            Triple(c.hasDevorador, "★ Devor.", if (en) "devourer" else "devorador") to COLOR_TABLE_CHIP,
        )
        for ((spec, color) in encounters) {
            val (shown, label, cmd) = spec
            if (shown) util.addView(gridButton(label, color, 1f) { host.send(cmd) })
        }
        util.addView(gridButton(if (en) "🧭 Explore" else "🧭 Explorar", COLOR_PHOSPHOR, 1f) { host.send(if (en) "explore" else "explorar") })
        util.addView(gridButton(if (en) "★ Journal" else "★ Diário", COLOR_AMBER, 0.95f) { host.send(if (en) "journal" else "diario") })
        util.addView(gridButton(if (en) "📖 Guide" else "📖 Guia", COLOR_CMD_CHIP, 0.95f) { host.send(if (en) "guide" else "guia") })
        util.addView(gridButton("🗺 Atlas", COLOR_MUTED, 0.85f) { host.send("atlas") })
        util.addView(gridButton("Menu", COLOR_MUTED, 0.75f, last = true) { host.send("menu") })
        return util
    }

    private fun creative(container: LinearLayout, c: TerminalContextParser.Context) {
        val en = c.isEnglish
        val r1 = row()
        r1.addView(gridButton(if (en) "[1] Workbench" else "[1] Bancada", COLOR_PHOSPHOR, 1f) { host.send("1") })
        r1.addView(gridButton(if (en) "[2] Create challenge" else "[2] Criar desafio", COLOR_AMBER, 1f, last = true) { host.send("2") })
        container.addView(r1)
        val r2 = row(bottom = 0)
        r2.addView(gridButton(if (en) "[3] Play" else "[3] Jogar", COLOR_CMD_CHIP, 1f) { host.send("3") })
        r2.addView(gridButton(if (en) "[4] Remove" else "[4] Remover", COLOR_DANGER_CHIP, 1f) { host.send("4") })
        r2.addView(gridButton(if (en) "[5] Back" else "[5] Voltar", COLOR_MUTED, 0.9f, last = true) { host.send("5") })
        container.addView(r2)
    }

    private fun devourerChips(c: TerminalContextParser.Context): List<ChipSpec> = listOf(
        ChipSpec("⚡ /atacar", "/atacar", COLOR_PHOSPHOR, immediate = true),
        ChipSpec("/plano", "/plano", COLOR_CMD_CHIP, immediate = true),
        ChipSpec("/indices", "/indices", COLOR_TABLE_CHIP, immediate = true),
        ChipSpec("/dica", "/dica", COLOR_AMBER, immediate = true),
        ChipSpec("CREATE INDEX", "CREATE INDEX ", COLOR_SQL_CHIP),
        ChipSpec("DROP INDEX", "DROP INDEX ", COLOR_DANGER_CHIP),
        ChipSpec("INCLUDE (", "INCLUDE (", COLOR_SQL_CHIP),
        ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true),
    ) + c.tables.take(2).map { ChipSpec("▤ $it", "$it ", COLOR_TABLE_CHIP) } +
        c.columns.take(4).map { ChipSpec(it, "$it ", COLOR_AMBER) }

    private fun cronosChips(c: TerminalContextParser.Context): List<ChipSpec> = listOf(
        ChipSpec("a:", "a: ", COLOR_PHOSPHOR),
        ChipSpec("b:", "b: ", COLOR_CMD_CHIP),
        ChipSpec("/locks", "/locks", COLOR_TABLE_CHIP, immediate = true),
        ChipSpec("/receitas", "/receitas", COLOR_AMBER, immediate = true),
        ChipSpec("BEGIN;", "BEGIN; ", COLOR_SQL_CHIP),
        ChipSpec("COMMIT;", "COMMIT;", COLOR_SQL_CHIP),
        ChipSpec("ROLLBACK;", "ROLLBACK;", COLOR_DANGER_CHIP),
        ChipSpec("/cancelar a", "/cancelar a", COLOR_DANGER_CHIP, immediate = true),
        ChipSpec("/cancelar b", "/cancelar b", COLOR_DANGER_CHIP, immediate = true),
        ChipSpec(if (c.isEnglish) "/back" else "/voltar", if (c.isEnglish) "/back" else "/voltar", COLOR_MUTED, immediate = true),
    )

    private fun row(bottom: Int = 4): LinearLayout = LinearLayout(ctx).apply {
        orientation = LinearLayout.HORIZONTAL
        layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            .apply { bottomMargin = dp(bottom) }
    }

    private fun primaryButton(label: String, bg: Int, weight: Float, onClick: () -> Unit): Button = Button(ctx).apply {
        text = label
        setTextColor(COLOR_LCD_BG)
        typeface = fonts.bold
        setTextSize(TypedValue.COMPLEX_UNIT_SP, Touch.sp(11f))
        isAllCaps = false
        maxLines = 1
        minHeight = dp(Touch.h(33))
        minimumHeight = dp(Touch.h(33))
        setPadding(dp(6), 0, dp(6), 0)
        background = roundedRect(bg, bg, dp(8))
        layoutParams = LinearLayout.LayoutParams(0, dp(Touch.h(33)), weight).apply { marginEnd = dp(4) }
        setOnClickListener { onClick() }
    }

    private fun gridButton(label: String, accent: Int, weight: Float, last: Boolean = false, onClick: () -> Unit): Button = Button(ctx).apply {
        text = label
        setTextColor(accent)
        typeface = fonts.bold
        setTextSize(TypedValue.COMPLEX_UNIT_SP, Touch.sp(10.5f))
        isAllCaps = false
        maxLines = 1
        ellipsize = TextUtils.TruncateAt.END
        minHeight = dp(Touch.h(32))
        minimumHeight = dp(Touch.h(32))
        setPadding(dp(5), 0, dp(5), 0)
        background = roundedRect(COLOR_CHIP_BG, accent, dp(8))
        layoutParams = LinearLayout.LayoutParams(0, dp(Touch.h(32)), weight).apply { if (!last) marginEnd = dp(4) }
        setOnClickListener { onClick() }
    }
}
