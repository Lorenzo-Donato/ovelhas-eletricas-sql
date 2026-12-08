package io.github.lorenzodonato.ovelhaseletricas

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class CatalogsTest {
    private fun context(
        mode: TerminalContextParser.ScreenMode,
        tables: List<String> = emptyList(),
        columns: List<String> = emptyList(),
    ) = TerminalContextParser.Context(
        mode = mode,
        menuOptions = emptyList(),
        tables = tables,
        columns = columns,
        hasDevorador = false,
        hasChefe = false,
        hasLobo = false,
        isEnglish = false,
    )

    @Test
    fun paletteMatchesOpaqueArgbLikeParseColor() {
        assertEquals(0xFFFBBF24.toInt(), COLOR_AMBER)
        assertEquals(0xFF060B12.toInt(), COLOR_LCD_BG)
    }

    @Test
    fun everyScreenHasCommandsAndAnInterruptChip() {
        for (mode in TerminalContextParser.ScreenMode.entries) {
            assertTrue("Folha de comandos vazia em $mode", CommandCatalog.entries(mode).isNotEmpty())
            assertTrue("Sem Ctrl-C em $mode", ChipCatalog.commands(mode).any { it.isInterrupt })
        }
    }

    @Test
    fun schemaChipsComeFromTheRoomAndFallBackToCommands() {
        val sala = ChipCatalog.schema(context(TerminalContextParser.ScreenMode.SQL, listOf("ovelhas"), listOf("nome")))
        assertEquals("▤ ovelhas", sala.first().label)
        assertTrue(sala.any { it.payload == "nome " })

        val vazia = ChipCatalog.schema(context(TerminalContextParser.ScreenMode.SQL))
        assertTrue(vazia.any { it.payload == "/dados" && it.immediate })
    }

    @Test
    fun compactDeckLimitsRoomChips() {
        val chips = ChipCatalog.sqlCompact(
            context(TerminalContextParser.ScreenMode.SQL, listOf("a", "b", "c"), listOf("1", "2", "3", "4", "5")),
        )
        assertEquals(2, chips.count { it.label.startsWith("▤ ") })
        assertTrue(chips.none { it.label == "SELECT" })
    }
}
