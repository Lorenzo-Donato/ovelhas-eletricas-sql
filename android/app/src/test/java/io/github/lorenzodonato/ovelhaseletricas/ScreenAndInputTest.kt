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
    fun scenePagerIsRecognizedOnlyAtItsPrompt() {
        val page = listOf("Oito limpa a tela.", "  ●○○  página 1 de 3  ·  Enter segue · < volta · pular", "  › ")
        assertTrue(TerminalContextParser.isPagerPrompt(page))
        assertTrue(TerminalContextParser.isPagerPrompt(listOf("  ●●  page 2 of 2  ·  Enter closes · < back", "› ")))
        assertFalse(TerminalContextParser.isPagerPrompt(listOf("  ●○○  página 1 de 3", "pasto> ")))
        assertFalse(TerminalContextParser.isPagerPrompt(listOf("›")))
    }
}
