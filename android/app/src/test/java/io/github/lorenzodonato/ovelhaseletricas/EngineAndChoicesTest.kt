package io.github.lorenzodonato.ovelhaseletricas

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

// Eventos estruturados do motor (OSC 7770), telas de escolha com botões e ajustes da interface.
class EngineAndChoicesTest {
    private fun osc(payload: String) = "\u001B]7770;$payload\u0007"

    @Test
    fun oscEventsAreInvisibleAndUpdateTheEngineState() {
        val buffer = AnsiTerminalBuffer()
        buffer.append("antes ${osc("retrato=the-clockmaker")}${osc("cena=chefe")}depois\n")
        buffer.append(osc("prompt=sql") + "sql> ")
        assertEquals(listOf("antes depois", "sql> "), buffer.recentPlainLines())
        val engine = buffer.engine
        assertEquals("the-clockmaker", engine.portrait)
        assertEquals("chefe", engine.scene)
        assertEquals("sql", engine.prompt)
        // ESC \ também termina a sequência; retrato vazio limpa o visor.
        buffer.append("\u001B]7770;retrato=\u001B\\")
        assertNull(buffer.engine.portrait)
        assertTrue(buffer.engine.portraitKnown)
    }

    @Test
    fun bossSpriteStaysDuringTheWholeFight() {
        val buffer = AnsiTerminalBuffer()
        buffer.append(osc("retrato=the-clockmaker") + "O Relojoeiro\nObjetivo 1/4 · Ponte\n")
        // Várias consultas depois, o nome do chefe já saiu do fim da tela.
        repeat(40) { buffer.append("sql> SELECT 1;\n ?column? \n----------\n 1\n") }
        buffer.append(osc("prompt=sql") + "sql> ")
        val ctx = TerminalContextParser.parse(buffer.recentPlainLines(80), buffer.engine)
        assertEquals("the-clockmaker", ctx.portrait)
        assertTrue(ctx.encounter)
        assertEquals(TerminalContextParser.ScreenMode.SQL, ctx.mode)
        assertEquals(TerminalContextParser.SheepMood.ALERT, ctx.mood)
    }

    @Test
    fun fragmentPromptOpensTheBenchWithTheStartOfTheQuery() {
        val events = EngineEvents()
        events.apply("fragmento", "SELECT nome, ")
        events.apply("prompt", "campo")
        assertEquals(EngineEvents.PROMPT_FRAGMENT, events.snapshot.prompt)
        val ctx = TerminalContextParser.parse(listOf("SELECT nome, [expressão] FROM ovelhas", "expressão > "), events.snapshot)
        assertEquals(TerminalContextParser.ScreenMode.SQL, ctx.mode)
        assertEquals("SELECT nome, ", ctx.fragmentPrefix)
        // O próximo campo comum não herda o fragmento.
        events.apply("prompt", "campo")
        assertEquals("campo", events.snapshot.prompt)
    }

    @Test
    fun difficultyScreenBecomesButtons() {
        val engine = EngineEvents.Snapshot(prompt = "campo")
        val ctx = TerminalContextParser.parse(
            listOf(
                "Dificuldade da jornada",
                "  [1] Normal · com ajudas",
                "  [2] Difícil · SQL direto, sem dicas",
                "  [3] Pesadelo · SQL direto e dados procedurais nas consultas",
                "  Enter para Normal ou voltar > ",
            ),
            engine,
        )
        assertEquals(TerminalContextParser.ScreenMode.CHOICE, ctx.mode)
        assertEquals(listOf("[1] Normal", "[2] Difícil", "[3] Pesadelo", "↵ Normal", "voltar"), ctx.choices.map { it.label })
        assertEquals(listOf("1", "2", "3", "", "voltar"), ctx.choices.map { it.payload })
        assertEquals(Choices.Tone.PRIMARY, ctx.choices.first().tone)
    }

    @Test
    fun twoOptionsOnOneLineAndYesNoQuestions() {
        val lang = Choices.detect(listOf("Idioma / Language", "  [1] Português   [2] English", "  > "), "  > ", english = false)
        assertEquals(listOf("1", "2"), lang.map { it.payload })
        assertEquals("[2] English", lang[1].label)

        val yesNo = Choices.detect(listOf("  A ordem das linhas importa? (s/N) > "), "  A ordem das linhas importa? (s/N) > ", english = false)
        assertEquals(listOf("s", "n"), yesNo.map { it.payload })
        val yesNoEn = Choices.detect(listOf("Keep the file? [y/N] > "), "Keep the file? [y/N] > ", english = true)
        assertEquals(listOf("Yes", "No"), yesNoEn.map { it.label })
    }

    @Test
    fun dangerousConfirmationNeedsTheWordAndOffersCancel() {
        val c = Choices.detect(listOf("Apagar a jornada 2?", "  Digite APAGAR para confirmar > "), "  Digite APAGAR para confirmar > ", english = false)
        assertEquals(listOf("APAGAR", ""), c.map { it.payload })
        assertEquals(Choices.Tone.DANGER, c.first().tone)
    }

    @Test
    fun memoriesListMarksSleepingOnesAsLocked() {
        val ctx = TerminalContextParser.parse(
            listOf(
                "Memórias da vigília",
                "  [1] Memória I · o sino sob o pasto",
                "  [2] (ainda adormecida)",
                "  Digite o número da memória para rever ou Enter para voltar.",
                "memória> ",
            ),
            EngineEvents.Snapshot(prompt = "campo"),
        )
        assertEquals(Choices.Tone.PRIMARY, ctx.choices[0].tone)
        assertEquals("[1] Memória I", ctx.choices[0].label)
        assertEquals(Choices.Tone.LOCKED, ctx.choices[1].tone)
        assertTrue(ctx.choices.any { it.label == "↵ Voltar" && it.payload.isEmpty() })
    }

    @Test
    fun colosseumListIsTappableEvenAfterTheMap() {
        val ctx = TerminalContextParser.parse(
            listOf(
                "Mapa da vigília",
                "  [+A]--[+B]--[+C]  Pasto de Espera · chefe vencido",
                "Coliseu dos sonhos",
                "  [1] A Ovelha Anômala · Pasto de Espera · ★☆☆",
                "      grau II liberado",
                "  [2] O Pastor de Três Cabeças · Estação das Pontes · ☆☆☆",
                "  Digite o número do chefe e o grau, como 3 2. Enter ou voltar retorna ao mapa.",
                "coliseu> ",
            ),
            EngineEvents.Snapshot(prompt = "mapa"),
        )
        assertEquals(TerminalContextParser.ScreenMode.MAP, ctx.mode)
        assertNull(ctx.map)
        assertEquals(listOf("1", "2"), ctx.choices.filter { it.label.startsWith("[") }.map { it.payload })
    }

    @Test
    fun sqlScreensNeverShowChoicesFromResultTables() {
        val ctx = TerminalContextParser.parse(
            listOf("C / Vigília · teste", " id | rotulo", "----+-------", " 1  | [1] x", "sql> "),
            EngineEvents.Snapshot(prompt = "sql"),
        )
        assertTrue(ctx.choices.isEmpty())
    }

    @Test
    fun withoutEventsTheTextHeuristicsStillWork() {
        val ctx = TerminalContextParser.parse(listOf("O Relojoeiro · Objetivo 1/4", "sql> "))
        assertEquals("the-clockmaker", ctx.portrait)
        assertFalse(ctx.encounter)
    }

    @Test
    fun settingsRoundTripAndTouchTargetsGrow() {
        val chosen = UiSettings(TouchSize.LARGE, autoNumPad = false, assist = AssistLevel.WORDS, autoPair = false)
        val stored = chosen.toPrefs()
        assertEquals(chosen, UiSettings.fromPrefs { stored[it] })
        assertEquals(UiSettings(), UiSettings.fromPrefs { null })
        Touch.size = TouchSize.NORMAL
        assertEquals(29, Touch.h(29))
        Touch.size = TouchSize.LARGE
        assertEquals(48, Touch.h(29))
        assertEquals(52, Touch.h(40))
        Touch.size = TouchSize.HUGE
        assertEquals(56, Touch.h(29))
        Touch.size = TouchSize.NORMAL
        assertFalse(AssistLevel.WORDS.nextSteps)
        assertTrue(AssistLevel.WORDS.completions)
        assertFalse(AssistLevel.OFF.completions)
    }
}
