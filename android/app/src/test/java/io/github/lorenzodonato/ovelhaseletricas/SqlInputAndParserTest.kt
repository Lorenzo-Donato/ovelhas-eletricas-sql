package io.github.lorenzodonato.ovelhaseletricas

import org.junit.Assert.assertEquals
import org.junit.Test

class SqlInputAndParserTest {
    private fun digitar(vararg chips: String): String {
        var texto = ""
        for (chip in chips) {
            texto = SqlInput.inserir(texto, texto.length, texto.length, chip).texto
        }
        return texto
    }

    @Test
    fun virgulaGrudaNaColunaEPalavrasGanhamEspaco() {
        assertEquals("SELECT nome, carga FROM ovelhas ORDER BY carga DESC ", digitar("SELECT ", "nome ", ", ", "carga ", "FROM ", "ovelhas ", "ORDER BY ", "carga ", "DESC "))
        assertEquals("WHERE nome LIKE 'L_m%'", digitar("WHERE ", "nome ", "LIKE '", "L", "_", "m", "%", "'"))
        assertEquals("count(*);", digitar("count(", "*", ")", ";"))
        assertEquals("SELECT nome", digitar("SELECT", "nome"))
    }

    @Test
    fun hubDoPosJogoViraMenuComAsTrilhas() {
        val ctx = TerminalContextParser.parse(
            listOf(
                "Trilhas do pós-jogo",
                "  1  queries    Arquivo de Ecos (0/15)",
                "  5  genesis    Gênesis · modelagem (0/12)",
                "  6  cronos     Cronos · duas sessões · trancada: avance no Gênesis",
                "trilhas> ",
            ),
        )
        assertEquals(TerminalContextParser.ScreenMode.MENU, ctx.mode)
        assertEquals(listOf("1", "5", "6"), ctx.menuOptions.map { it.first })
        assertEquals("Gênesis", ctx.menuOptions[1].second)
        assertEquals(true, ctx.menuOptions[2].second.startsWith("🔒"))
    }

    @Test
    fun salaSqlLeEsquemaDaCena() {
        val ctx = TerminalContextParser.parse(
            listOf("A / Vigília · O censo das 05h", "  ovelhas(nome, carga, setor)", "sql> "),
        )
        assertEquals(TerminalContextParser.ScreenMode.SQL, ctx.mode)
        assertEquals(listOf("ovelhas"), ctx.tables)
        assertEquals(listOf("nome", "carga", "setor"), ctx.columns)
    }

    @Test
    fun cenaPaginadaViraModoCena() {
        val pt = TerminalContextParser.parse(listOf("Prefácio", "  ‹ 1/3 ›  Enter ou d avança · a volta · p pula", "cena> "))
        assertEquals(TerminalContextParser.ScreenMode.SCENE, pt.mode)
        val en = TerminalContextParser.parse(listOf("Preface", "  ‹ 2/3 ›", "scene> "))
        assertEquals(TerminalContextParser.ScreenMode.SCENE, en.mode)
    }
}
