package io.github.lorenzodonato.ovelhaseletricas

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class AnsiTerminalWrapTest {
    @Test
    fun longMenuItemWrapsAtWordBoundaryWithHangingIndentAndNeverExceedsMaxCols() {
        val buf = AnsiTerminalBuffer()
        buf.append("  [3] Ovelhas Elétricas QUERIES [fechado: 18 salas da Vigília + chefe do Farol]\n")
        val lines = buf.renderPlainWrapped(maxCols = 44)
        assertTrue("Menu longo deve quebrar em múltiplas linhas", lines.size >= 2)
        for (line in lines) {
            assertTrue("Linha excedeu 44 colunas: '$line' (${line.length})", line.length <= 44)
        }
        assertTrue("Linha de continuação deve ter recuo pendente", lines[1].startsWith("      "))
    }

    @Test
    fun separatorRuleAdjustsToScreenWidthInsteadOfSpillingToSecondLine() {
        val buf = AnsiTerminalBuffer()
        buf.append("        ================================================\n")
        val lines = buf.renderPlainWrapped(maxCols = 40)
        // 1 linha da régua + 1 linha vazia final após '\n'
        assertEquals(2, lines.size)
        assertTrue(lines[0].length <= 40)
        assertTrue(lines[0].trim().all { it == '=' })
    }

    @Test
    fun indentedAsciiArtRecentersCleanlyWithoutBreakingShape() {
        val buf = AnsiTerminalBuffer()
        buf.append("             OVELHAS ELÉTRICAS SONHAM COM SQL?\n")
        val lines = buf.renderPlainWrapped(maxCols = 42)
        assertEquals(2, lines.size)
        assertTrue(lines[0].length <= 42)
        assertEquals("OVELHAS ELÉTRICAS SONHAM COM SQL?", lines[0].trim())
    }

    @Test
    fun wideSqlTableCompactsAndStaysWithinMaxCols() {
        val buf = AnsiTerminalBuffer()
        buf.append(" nome          | setor          | carga          \n")
        buf.append("---------------+----------------+----------------\n")
        buf.append(" Oito          | Pasto Norte    | 92             \n")
        val lines = buf.renderPlainWrapped(maxCols = 42)
        for (line in lines) {
            assertTrue("Linha de tabela excedeu 42 cols: '$line' (${line.length})", line.length <= 42)
        }
    }

    @Test
    fun contextParserDetectsMoodRoomAndProgressBadges() {
        val ctxHappy = TerminalContextParser.parse(
            listOf(
                "A / Vigília · O censo das 05h",
                "1/54 sinais · Normal",
                "[ * ] Sinal restaurado.",
                "sql>",
            ),
        )
        assertEquals(TerminalContextParser.ScreenMode.SQL, ctxHappy.mode)
        assertEquals(TerminalContextParser.SheepMood.HAPPY, ctxHappy.mood)
        assertEquals("A / Vigília", ctxHappy.roomBadge)
        assertEquals("1/54", ctxHappy.progressBadge)
    }
}
