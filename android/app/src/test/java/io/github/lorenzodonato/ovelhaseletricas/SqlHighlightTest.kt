package io.github.lorenzodonato.ovelhaseletricas

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

// Painel da consulta: formatação só para leitura, realce por papel e o que falta fechar.
class SqlHighlightTest {
    private fun fmt(sql: String) = SqlHighlight.format(sql).text

    @Test
    fun clausesGoToTheirOwnLinesAndConditionsAreIndented() {
        assertEquals(
            "SELECT o.nome, COALESCE(s.nome, 'sem setor')\n" +
                "FROM ovelhas AS o\n" +
                "LEFT JOIN setores AS s ON o.setor_id = s.id\n" +
                "WHERE o.carga >= 80\n" +
                "  AND o.acordada\n" +
                "ORDER BY o.nome;",
            fmt("select   o.nome ,COALESCE( s.nome,'sem setor' ) from ovelhas AS o left join setores AS s on o.setor_id=s.id where o.carga >= 80 and o.acordada order by o.nome ;"),
        )
    }

    @Test
    fun subqueriesAndCtesAreIndented() {
        assertEquals(
            "SELECT nome\nFROM ovelhas\nWHERE carga > (\n  SELECT AVG(carga)\n  FROM ovelhas\n);",
            fmt("SELECT nome FROM ovelhas WHERE carga > (SELECT AVG(carga) FROM ovelhas);"),
        )
        assertEquals(
            "WITH base AS (\n  SELECT setor_id, carga\n  FROM ovelhas\n)\nSELECT SUM(carga)\nFROM base;",
            fmt("WITH base AS (SELECT setor_id, carga FROM ovelhas) SELECT SUM(carga) FROM base;"),
        )
    }

    @Test
    fun betweenAndFunctionParensAndOperatorsStayTogether() {
        assertEquals("SELECT x::int\nFROM t\nWHERE a BETWEEN 1 AND 5\n  AND b <> 2", fmt("SELECT x::int FROM t WHERE a BETWEEN 1 AND 5 AND b<>2"))
        // OVER (ORDER BY ...) não quebra: só parênteses de consulta abrem bloco.
        assertEquals("SELECT ROW_NUMBER() OVER (ORDER BY nome)\nFROM t", fmt("SELECT ROW_NUMBER() OVER (ORDER BY nome) FROM t"))
        assertEquals("SELECT 'a  b  ''c'''", fmt("SELECT 'a  b  ''c'''"))
    }

    @Test
    fun everyTypedPositionMapsToTheSameCharacterInTheFormattedText() {
        val sql = "select nome ,COALESCE(sonho,'x')  from ovelhas where sonho is null"
        val f = SqlHighlight.format(sql)
        for (i in sql.indices) {
            if (!sql[i].isWhitespace()) assertEquals("posição $i", sql[i].lowercaseChar(), f.text[f.at(i)].lowercaseChar())
        }
        // Fim do texto e espaço final: o cursor vai para o fim, depois de um espaço.
        assertEquals(f.text.length, f.at(sql.length))
        val g = SqlHighlight.format("SELECT ")
        assertEquals("SELECT ", g.text)
        assertEquals(7, g.at(7))
        // Cursor logo depois de uma palavra fica colado nela, não antes da próxima linha.
        val h = SqlHighlight.format("SELECT nome FROM t")
        assertEquals(11, h.at(11))
    }

    @Test
    fun rolesFollowTheBenchColors() {
        val sql = "SELECT o.nome, COALESCE(sonho, 'x'), 3 FROM ovelhas o WHERE carga > 2"
        val roles = SqlHighlight.spans(sql, listOf("ovelhas"), listOf("nome", "sonho", "carga"))
            .associate { sql.substring(it.start, it.end) to it.role }
        assertEquals(SqlHighlight.Role.KEYWORD, roles["SELECT"])
        assertEquals(SqlHighlight.Role.TABLE, roles["o"])
        assertEquals(SqlHighlight.Role.COLUMN, roles["nome"])
        assertEquals(SqlHighlight.Role.FUNCTION, roles["COALESCE"])
        assertEquals(SqlHighlight.Role.LITERAL, roles["'x'"])
        assertEquals(SqlHighlight.Role.NUMBER, roles["3"])
        assertEquals(SqlHighlight.Role.TABLE, roles["ovelhas"])
        assertEquals(SqlHighlight.Role.COLUMN, roles["carga"])
        // Nome de CTE vira tabela.
        val cte = "WITH etapa AS (SELECT 1) SELECT * FROM etapa"
        assertTrue(SqlHighlight.spans(cte, emptyList(), emptyList()).filter { cte.substring(it.start, it.end) == "etapa" }.all { it.role == SqlHighlight.Role.TABLE })
    }

    @Test
    fun headerSaysWhatIsMissingOrWhereTheCursorIs() {
        assertEquals("falta 1 ) · COALESCE( )", SqlHighlight.hint("SELECT COALESCE(sonho", 21, english = false))
        assertEquals("texto aberto · feche com '", SqlHighlight.hint("SELECT 'sem re", 14, english = false))
        assertEquals(") sobrando", SqlHighlight.hint("SELECT 1)", 9, english = false))
        assertEquals("dentro de COALESCE( … )", SqlHighlight.hint("SELECT COALESCE()", 16, english = false))
        assertEquals("✓ pronta · ↵ envia", SqlHighlight.hint("SELECT 1;", 9, english = false))
        assertEquals("", SqlHighlight.hint("SELECT nome", 11, english = false))
        assertEquals("missing 2 )", SqlHighlight.hint("SELECT ((1", 10, english = true))
    }

    @Test
    fun enclosingPairFindsTheInnermostParens() {
        val sql = "SELECT COALESCE(NULLIF(a, ''), 'x')"
        val inner = SqlHighlight.enclosingPair(sql, sql.indexOf("a,") + 1)!!
        assertEquals("NULLIF", inner.opener)
        assertEquals(sql.indexOf("NULLIF(") + 6, inner.open)
        assertEquals(sql.indexOf("),"), inner.close)
        assertEquals("COALESCE", SqlHighlight.enclosingPair(sql, sql.indexOf("'x'"))!!.opener)
        assertNull(SqlHighlight.enclosingPair(sql, 3))
        val open = SqlHighlight.enclosingPair("SELECT COUNT(", 13)!!
        assertEquals(-1, open.close)
        assertFalse(SqlHighlight.status("SELECT ')'").strayClose)
    }

    @Test
    fun downArrowOnlyWhenThereIsTextBelow() {
        // Rolou até o fim: o aviso some.
        val atEnd = TerminalFollow.isNearBottom(scrollY = 1200, viewportHeight = 600, contentHeight = 1800, slackPx = 24)
        assertFalse(TerminalFollow.showsMoreBelow(atEnd, revealing = false))
        // Lá em cima no histórico: o aviso aparece.
        val up = TerminalFollow.isNearBottom(scrollY = 200, viewportHeight = 600, contentHeight = 1800, slackPx = 24)
        assertTrue(TerminalFollow.showsMoreBelow(up, revealing = false))
        // A tela cresceu e o texto passou a caber: some sem precisar rolar.
        assertFalse(TerminalFollow.showsMoreBelow(TerminalFollow.isNearBottom(0, 900, 800, 24), revealing = false))
        // Durante a revelação, só o ▼ dela.
        assertFalse(TerminalFollow.showsMoreBelow(up, revealing = true))
    }

    @Test
    fun revealDoesNotPauseForTheLastLines() {
        val line = 20
        assertFalse(RevealPlan.shouldPause(limit = 1000, content = 1030, line = line))
        assertFalse(RevealPlan.shouldPause(limit = 1000, content = 1040, line = line))
        assertTrue(RevealPlan.shouldPause(limit = 1000, content = 1100, line = line))
    }

    @Test
    fun panelSettingRoundTrips() {
        val off = UiSettings(queryPanel = false)
        assertEquals(off, UiSettings.fromPrefs { off.toPrefs()[it] })
        assertTrue(UiSettings().queryPanel)
    }
}
