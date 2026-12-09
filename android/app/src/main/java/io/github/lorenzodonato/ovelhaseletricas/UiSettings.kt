package io.github.lorenzodonato.ovelhaseletricas

import kotlin.math.roundToInt

/** Tamanho dos alvos de toque. GRANDE e ENORME seguem o mínimo de 48 dp das diretrizes de acessibilidade. */
internal enum class TouchSize(val scale: Float, val minDp: Int) {
    NORMAL(1f, 0),
    LARGE(1.3f, 48),
    HUGE(1.6f, 56);

    fun label(english: Boolean): String = when (this) {
        NORMAL -> if (english) "Normal (compact)" else "Normal (compacto)"
        LARGE -> if (english) "Large (48 dp)" else "Grande (48 dp)"
        HUGE -> if (english) "Huge (56 dp)" else "Enorme (56 dp)"
    }
}

/**
 * Quanto a bancada ajuda a montar a consulta:
 * FULL mostra o próximo passo, os literais da cena e o autocompletar;
 * WORDS só completa a palavra que está sendo escrita;
 * OFF deixa só as abas de peças, sem nenhuma sugestão.
 */
internal enum class AssistLevel {
    FULL,
    WORDS,
    OFF;

    val nextSteps: Boolean get() = this == FULL
    val completions: Boolean get() = this != OFF

    fun label(english: Boolean): String = when (this) {
        FULL -> if (english) "Full: next step, scene literals and completion" else "Completa: próximo passo, literais da cena e autocompletar"
        WORDS -> if (english) "Words: only completes the word being typed" else "Palavras: só completa a palavra em curso"
        OFF -> if (english) "Off: only the piece tabs" else "Desligada: só as abas de peças"
    }
}

/** Preferências da interface do celular, gravadas em SharedPreferences. Puro Kotlin. */
internal data class UiSettings(
    val touch: TouchSize = TouchSize.NORMAL,
    val autoNumPad: Boolean = true,
    val assist: AssistLevel = AssistLevel.FULL,
    val autoPair: Boolean = true,
    val queryPanel: Boolean = true,
) {
    fun toPrefs(): Map<String, String> = mapOf(
        KEY_TOUCH to touch.name,
        KEY_NUMPAD to autoNumPad.toString(),
        KEY_ASSIST to assist.name,
        KEY_PAIR to autoPair.toString(),
        KEY_PANEL to queryPanel.toString(),
    )

    companion object {
        const val KEY_TOUCH = "touch_size"
        const val KEY_NUMPAD = "auto_numpad"
        const val KEY_ASSIST = "assist_level"
        const val KEY_PAIR = "auto_pair"
        const val KEY_PANEL = "query_panel"

        fun fromPrefs(get: (String) -> String?): UiSettings = UiSettings(
            touch = TouchSize.entries.firstOrNull { it.name == get(KEY_TOUCH) } ?: TouchSize.NORMAL,
            autoNumPad = get(KEY_NUMPAD)?.toBooleanStrictOrNull() ?: true,
            assist = AssistLevel.entries.firstOrNull { it.name == get(KEY_ASSIST) } ?: AssistLevel.FULL,
            autoPair = get(KEY_PAIR)?.toBooleanStrictOrNull() ?: true,
            queryPanel = get(KEY_PANEL)?.toBooleanStrictOrNull() ?: true,
        )
    }
}

/**
 * Alturas de toque de toda a interface passam por aqui, para o ajuste "botões maiores" valer
 * em todas as telas de uma vez.
 */
internal object Touch {
    @Volatile
    var size: TouchSize = TouchSize.NORMAL

    /** Altura em dp para um botão desenhado com [baseDp] no tamanho normal. */
    fun h(baseDp: Int): Int = maxOf((baseDp * size.scale).roundToInt(), size.minDp)

    /** Texto cresce menos que o botão, para os rótulos continuarem cabendo. */
    fun sp(base: Float): Float = base * (1f + (size.scale - 1f) * 0.45f)
}
