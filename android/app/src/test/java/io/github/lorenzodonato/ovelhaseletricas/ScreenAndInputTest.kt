package io.github.lorenzodonato.ovelhaseletricas

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class ScreenAndInputTest {
    private fun insert(before: String, snippet: String): String {
        val ins = SqlSnippet.insertion(before, snippet)
        return before.substring(0, ins.start) + ins.text
    }

    @Test
    fun commaAndClosingMarksGlueToThePreviousWord() {
        assertEquals("SELECT nome, ", insert("SELECT nome ", ", "))
        assertEquals("SELECT nome, ", insert("SELECT nome", ", "))
        assertEquals("COUNT(*);", insert("COUNT(*) ", ";"))
        assertEquals("(a, b)", insert("(a, b ", ")"))
    }

    @Test
    fun wordsNeverStickTogether() {
        assertEquals("ORDER BY carga DESC ", insert("ORDER BY carga", "DESC "))
        assertEquals("ORDER BY carga ASC ", insert("ORDER BY carga ", "ASC "))
        assertEquals("WHERE nome LIKE 'Lu", insert("WHERE nome LIKE '", "Lu"))
        assertEquals("COUNT(", insert("", "COUNT("))
    }

    @Test
    fun builderOffersAscendingOrderAndInequality() {
        val labels = (ChipCatalog.keywords + ChipCatalog.operators).map { it.label }
        assertTrue("ASC" in labels)
        assertTrue("<>" in labels && "!=" in labels)
        assertTrue("_" in labels && "%" in labels)
        assertEquals(", ", ChipCatalog.operators.first { it.label == "," }.payload)
    }

    @Test
    fun screenFollowsTheBottomUntilThePlayerScrollsUp() {
        assertTrue(TerminalFollow.isNearBottom(scrollY = 900, viewportHeight = 100, contentHeight = 1010, slackPx = 24))
        assertFalse(TerminalFollow.isNearBottom(scrollY = 400, viewportHeight = 100, contentHeight = 1010, slackPx = 24))
        assertTrue(TerminalFollow.isNearBottom(scrollY = 0, viewportHeight = 500, contentHeight = 300, slackPx = 24))
    }

    @Test
    fun tracksHubIsAMapScreen() {
        assertEquals(TerminalContextParser.ScreenMode.MAP, TerminalContextParser.detectMode(listOf("Trilhas", "trilhas> ")))
        assertEquals(TerminalContextParser.ScreenMode.MAP, TerminalContextParser.detectMode(listOf("tracks> ")))
        assertTrue(CommandCatalog.entries(TerminalContextParser.ScreenMode.MAP).any { it.first == "trilhas" })
    }

    @Test
    fun devourerSheetDescribesBothBenchmarks() {
        val atacar = CommandCatalog.entries(TerminalContextParser.ScreenMode.DEVOURER).first { it.first == "/atacar" }.second
        assertTrue("3 rodadas" in atacar && "5 rodadas" in atacar)
    }

    @Test
    fun mapBoardReadsRoomsAndBosses() {
        val lines = listOf(
            "Mapa da vigília",
            "  [+A]--[+B]--[+C]   Pasto de Espera · chefe vencido",
            "   ||    ||    ||",
            "  [+D]--[@E]--[>F]   Estação das Pontes · chefe 1/3",
            "   ||    ||    ||",
            "  [#G]--[#H]--[#I]",
            "   ||    ||    ||",
            "  [#J]--[#K]--[#L]",
            "   ||    ||    ||",
            "  [#M]--[#N]--[#O]",
            "   ||    ||    ||",
            "  [#P]--[#Q]--[#R]",
            "  5/18 história · 6/54 desafios",
            "pasto> ",
        )
        val board = TerminalContextParser.parseMapBoard(lines)
        assertNotNull(board)
        board!!
        assertEquals('E', board.selected)
        assertEquals(TerminalContextParser.BossState.DEFEATED, board.rows[0].boss)
        assertEquals(TerminalContextParser.BossState.OPEN, board.rows[1].boss)
        assertEquals('>' , board.rows[1].rooms[2].second)
        val ctx = TerminalContextParser.parse(lines)
        assertEquals(TerminalContextParser.ScreenMode.MAP, ctx.mode)
        assertNotNull(ctx.map)
    }

    @Test
    fun portraitsFollowTheEntityOnScreen() {
        val sql = TerminalContextParser.ScreenMode.SQL
        assertEquals("the-clockmaker", TerminalContextParser.detectPortrait(sql, "o relojoeiro · objetivo 1/4"))
        assertEquals("wolf-before", TerminalContextParser.detectPortrait(sql, "[!] lobo infiltrado · digite lobo"))
        assertEquals("cronos", TerminalContextParser.detectPortrait(TerminalContextParser.ScreenMode.CRONOS, "a: begin;"))
        assertNull(TerminalContextParser.detectPortrait(sql, "select nome from ovelhas;"))
        assertEquals(6, SpriteBank.districtBosses.size)
    }

    @Test
    fun soODedoDoJogadorSoltaATelaDoFim() {
        // Rolagem causada por texto novo ou layout, sem toque recente: continua no fim.
        assertTrue(TerminalFollow.keepsFollowing(nearBottom = false, wasFollowing = true, msSinceTouch = 60_000))
        // O jogador arrastou para cima agora há pouco: para de acompanhar.
        assertFalse(TerminalFollow.keepsFollowing(nearBottom = false, wasFollowing = true, msSinceTouch = 200))
        // Voltou ao fim: acompanha de novo.
        assertTrue(TerminalFollow.keepsFollowing(nearBottom = true, wasFollowing = false, msSinceTouch = 100))
    }

    @Test
    fun barraDaCenaSabeAPaginaAtual() {
        assertEquals(2 to 3, TerminalContextParser.pagerPosition("  ‹ 2/3 › "))
        assertEquals(0 to 0, TerminalContextParser.pagerPosition("sql> "))
        val ctx = TerminalContextParser.parse(listOf("Prefácio", "  ‹ 1/3 › Enter ou > segue · < volta · pular", "  ‹ 1/3 › "))
        assertTrue(ctx.pager)
        assertEquals(1, ctx.pagerPage)
        assertEquals(3, ctx.pagerTotal)
    }

    @Test
    fun v4SchemaWithPkFkAndFiveTiersParsesCleanly() {
        val ctx = TerminalContextParser.parse(
            listOf(
                "A / Faísca · O terminal de Oito",
                "Banco desta sala",
                "  ovelhas(id [PK], nome, setor_id [FK->setores], carga)",
                "  setores(id [PK], nome)",
                "sql> ",
            ),
            EngineEvents.Snapshot(prompt = "sql"),
        )
        assertEquals(TerminalContextParser.ScreenMode.SQL, ctx.mode)
        assertEquals("A / Faísca", ctx.roomBadge)
        assertEquals(listOf("ovelhas", "setores"), ctx.tables)
        assertEquals(listOf("id", "nome", "setor_id", "carga"), ctx.tableColumns["ovelhas"])
        assertTrue(ChipCatalog.operators.any { it.label == "||" })
        assertTrue(ChipCatalog.operators.any { it.label == "IS DISTINCT FROM" })
        assertTrue(ChipCatalog.keywords.any { it.label == "ON CONFLICT" })
        assertTrue(ChipCatalog.functions.any { it.label == "SUBSTRING(" })
        assertTrue(ChipCatalog.commands(TerminalContextParser.ScreenMode.SQL).any { it.payload == "/etapas" })
        assertTrue(CommandCatalog.entries(TerminalContextParser.ScreenMode.MAP).any { it.first == "explorar" })
        assertTrue(CommandCatalog.entries(TerminalContextParser.ScreenMode.MAP).any { it.first == "diario" })
    }

    @Test
    fun onboardingProfilesAndExplorationJournalWorkByTouch() {
        val onboarding = TerminalContextParser.parse(
            listOf(
                "Antes do Primeiro Sonho · como você prefere começar?",
                "  [1] Nunca usei um terminal.",
                "  [2] Conheço terminal, mas nunca estudei SQL.",
                "  [3] Já conheço SQL.",
                "perfil> ",
            ),
            EngineEvents.Snapshot(prompt = "campo"),
        )
        assertEquals(TerminalContextParser.ScreenMode.CHOICE, onboarding.mode)
        assertEquals(listOf("1", "2", "3"), onboarding.choices.map { it.payload })

        val explore = TerminalContextParser.parse(
            listOf(
                "Exploração do Pasto · Contratos e Segredos (1/6)",
                "  [✓] [1] Pasto de Espera · A ovelha que conta estrelas",
                "  [ ] [2] Estação das Pontes · (alcance este distrito)",
                "  Digite o número do contrato (1–6), diario para reler segredos, ou Enter para voltar ao mapa.",
                "explorar> ",
            ),
            EngineEvents.Snapshot(prompt = "campo"),
        )
        assertEquals(TerminalContextParser.ScreenMode.CHOICE, explore.mode)
        assertTrue(explore.choices.any { it.payload == "1" && it.tone == Choices.Tone.PRIMARY })
        assertTrue(explore.choices.any { it.payload == "2" && it.tone == Choices.Tone.LOCKED })
        assertTrue(explore.choices.any { it.payload == "diario" })

        val mapWithStar = TerminalContextParser.parseMapBoard(
            listOf(
                "  [@A]--[+B]--[+C]   Pasto de Espera ★ · chefe vencido",
                "  [>D]--[#E]--[#F]   Estação das Pontes",
                "  [#G]--[#H]--[#I]   Oficina de Lã",
                "  [#J]--[#K]--[#L]   Arquivo do Vigia",
                "  [#M]--[#N]--[#O]   Subsolo da Hora",
                "  [#P]--[#Q]--[#R]   Farol dos Sonhos",
            ),
        )
        assertNotNull(mapWithStar)
        assertEquals('A', mapWithStar!!.selected)
        assertEquals("Pasto de Espera ★", mapWithStar.rows[0].district)
        assertEquals(TerminalContextParser.BossState.DEFEATED, mapWithStar.rows[0].boss)
    }
}
