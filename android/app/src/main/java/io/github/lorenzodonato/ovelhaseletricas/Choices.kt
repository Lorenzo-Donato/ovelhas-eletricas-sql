package io.github.lorenzodonato.ovelhaseletricas

/**
 * Botões para as telas que pedem uma escolha: listas `[1] ...`, perguntas `(s/N)`,
 * confirmações "Digite APAGAR", "Enter para voltar" e "voltar". Com eles nenhuma escolha do
 * jogo exige o teclado. Puro Kotlin, lê só as linhas da cena e o prompt.
 */
object Choices {
    enum class Tone { PRIMARY, NORMAL, LOCKED, DANGER, QUIET }

    data class Choice(val label: String, val payload: String, val tone: Tone = Tone.NORMAL)

    // Várias opções podem dividir a linha: "[1] Português   [2] English".
    private val optionRegex = Regex("""\[(\d{1,2}|[A-Z])]\s+(.+?)(?=\s{2,}\[(?:\d{1,2}|[A-Z])]\s|$)""")
    private val yesNoRegex = Regex("""[\[(]\s*([sy])\s*/\s*n\s*[\])]""", RegexOption.IGNORE_CASE)
    private val confirmRegex = Regex("""(?:digite|type)\s+([A-ZÇÃ]{4,})\s+(?:para confirmar|to confirm)""", RegexOption.IGNORE_CASE)
    private const val MAX_LABEL = 24

    /** Opções numeradas visíveis no fim da cena, na ordem do número (a última ocorrência vale). */
    fun options(sceneLines: List<String>): List<Choice> {
        val byKey = LinkedHashMap<String, Choice>()
        for (line in sceneLines.takeLast(40)) {
            // Prompts e tabelas SQL (com |) não são listas de opções.
            if ('|' in line) continue
            for (m in optionRegex.findAll(line)) {
                val key = m.groupValues[1]
                val full = m.groupValues[2].trim()
                if (full.isEmpty()) continue
                val locked = full.contains("[fechado", ignoreCase = true) || full.contains("[locked", ignoreCase = true) ||
                    full.contains("(ainda adormecida)") || full.contains("(still asleep)") ||
                    full.contains("(alcance este distrito)") || full.contains("(reach this district)")
                byKey.remove(key)
                byKey[key] = Choice("[$key] ${shorten(full)}", key, if (locked) Tone.LOCKED else Tone.NORMAL)
            }
        }
        val sorted = byKey.values.sortedWith(compareBy({ it.payload.toIntOrNull() == null }, { it.payload.toIntOrNull() ?: 0 }, { it.payload }))
        return sorted.mapIndexed { i, c -> if (i == 0 && c.tone == Tone.NORMAL) c.copy(tone = Tone.PRIMARY) else c }
    }

    private fun shorten(full: String): String {
        val base = full.substringBefore(" · ").substringBefore("  ").trim()
            .replace("Ovelhas Elétricas ", "")
            .replace("Electric Sheep ", "")
        return if (base.length > MAX_LABEL) base.take(MAX_LABEL - 1) + "…" else base
    }

    /**
     * Tudo o que dá para tocar nessa tela: as opções numeradas e os atalhos que o prompt ou a
     * última instrução anunciam. [prompt] é a última linha (onde o cursor está).
     */
    fun detect(sceneLines: List<String>, prompt: String, english: Boolean): List<Choice> {
        val out = ArrayList<Choice>()
        out.addAll(options(sceneLines.dropLast(1)))
        val hint = (sceneLines.takeLast(3).joinToString(" ") + " " + prompt).lowercase()
        val promptLow = prompt.lowercase()

        yesNoRegex.find(prompt)?.let { m ->
            val yes = m.groupValues[1].lowercase()
            out.add(Choice(if (english) "Yes" else "Sim", yes, Tone.PRIMARY))
            out.add(Choice(if (english) "No" else "Não", "n", Tone.QUIET))
        }
        confirmRegex.find(sceneLines.takeLast(2).joinToString(" ") + " " + prompt)?.let { m ->
            val word = m.groupValues[1]
            out.add(Choice(word, word, Tone.DANGER))
            out.add(Choice(if (english) "Cancel" else "Cancelar", "", Tone.QUIET))
            return out
        }
        if ("diario" in hint || "journal" in hint) {
            out.add(Choice(if (english) "📖 Journal" else "📖 Diário", if (english) "journal" else "diario", Tone.QUIET))
        }
        if ("pular" in hint || "skip" in hint) {
            out.add(Choice(if (english) "Skip" else "Pular", if (english) "skip" else "pular", Tone.QUIET))
        }
        if ("enter" in promptLow || "enter" in hint) {
            out.add(Choice(enterLabel(hint, english), "", Tone.QUIET))
        }
        val offersBack = Regex("""\b(voltar|back)\b""").containsMatchIn(hint)
        if (offersBack && out.none { it.payload.isEmpty() && it.label.contains(if (english) "Back" else "Voltar") }) {
            out.add(Choice(if (english) "back" else "voltar", if (english) "back" else "voltar", Tone.QUIET))
        }
        return out
    }

    // O que o Enter faz em cada tela, pela frase do prompt: (pistas, rótulo pt, rótulo en).
    private val enterLabels = listOf(
        Triple(listOf("enter para normal", "enter for normal"), "↵ Normal", "↵ Normal"),
        Triple(listOf("enter pula", "enter skips"), "↵ Pular", "↵ Skip"),
        Triple(listOf("enter fecha", "enter closes"), "↵ Fechar", "↵ Close"),
        Triple(
            listOf("enter volta", "enter para voltar", "enter goes back", "enter to go back", "enter ou voltar", "press enter or type back"),
            "↵ Voltar",
            "↵ Back",
        ),
    )

    private fun enterLabel(hint: String, english: Boolean): String {
        val match = enterLabels.firstOrNull { (cues, _, _) -> cues.any { it in hint } } ?: return "↵ Enter"
        return if (english) match.third else match.second
    }

    /** Prompt de texto livre (título, enunciado...): nenhuma escolha fixa cabe ali. */
    fun isFreeText(prompt: String): Boolean {
        val low = prompt.lowercase()
        return listOf("título", "title", "enunciado", "objective", "dica opcional", "optional hint").any { it in low }
    }
}
