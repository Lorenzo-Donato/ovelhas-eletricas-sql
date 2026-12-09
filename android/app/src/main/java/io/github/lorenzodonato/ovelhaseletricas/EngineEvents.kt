package io.github.lorenzodonato.ovelhaseletricas

/**
 * Eventos estruturados que o motor C++ manda junto com o texto (OSC 7770, invisível na tela):
 *
 * - `prompt=sql|campo|mapa|editor`: o motor vai ler uma linha desse tipo;
 * - `fragmento=<SQL até o campo>`: o próximo `prompt=campo` é um pedaço de SQL do /preencher;
 * - `cena=menu|mapa|sala|chefe|lobo|coliseu`: a cena principal do jogo;
 * - `retrato=<sprite>`: chefe ou entidade em cena (vazio limpa o visor).
 *
 * Com eles a interface não precisa adivinhar pelo texto o que o jogo espera. Quando o motor é
 * antigo e não manda nada, [Snapshot.known] fica falso e o leitor de contexto volta ao texto.
 */
class EngineEvents {
    data class Snapshot(
        val prompt: String? = null,
        val scene: String? = null,
        val portrait: String? = null,
        // O motor já falou de retrato pelo menos uma vez: null em [portrait] quer dizer "nenhum".
        val portraitKnown: Boolean = false,
        // Começo da consulta do /preencher quando [prompt] é "fragmento".
        val fragmentPrefix: String = "",
    ) {
        val known: Boolean get() = prompt != null || scene != null || portraitKnown
    }

    private var state = Snapshot()
    private var pendingFragment: String? = null

    val snapshot: Snapshot get() = state

    fun reset() {
        state = Snapshot()
        pendingFragment = null
    }

    /** Recebe o conteúdo de uma sequência OSC (sem ESC ] e sem o terminador). */
    fun onOsc(payload: String): Boolean {
        if (!payload.startsWith(PREFIX)) return false
        val body = payload.substring(PREFIX.length)
        val eq = body.indexOf('=')
        val key = if (eq < 0) body else body.substring(0, eq)
        val value = if (eq < 0) "" else body.substring(eq + 1)
        apply(key, value)
        return true
    }

    fun apply(key: String, value: String) {
        state = when (key) {
            "prompt" -> {
                val fragment = pendingFragment
                pendingFragment = null
                if (fragment != null && value == "campo") {
                    state.copy(prompt = PROMPT_FRAGMENT, fragmentPrefix = fragment)
                } else {
                    state.copy(prompt = value, fragmentPrefix = "")
                }
            }
            "fragmento" -> {
                pendingFragment = value
                state
            }
            "cena" -> state.copy(scene = value)
            "retrato" -> state.copy(portrait = value.trim().ifEmpty { null }, portraitKnown = true)
            else -> state
        }
    }

    companion object {
        const val PREFIX = "7770;"
        const val PROMPT_FRAGMENT = "fragmento"
    }
}
