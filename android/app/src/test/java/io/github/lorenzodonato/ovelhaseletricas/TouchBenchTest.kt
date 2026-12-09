package io.github.lorenzodonato.ovelhaseletricas

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

// Bancada tátil (tela de baixo): próximo passo, apelidos, teclado numérico e revelação da cena.
class TouchBenchTest {
    private val sala = TerminalContextParser.parse(
        listOf(
            "C / Vigília · O sonho sem nome",
            "Dados: ovelhas(id, nome, setor_id, carga, sonho, acordada)",
            "setores(id, nome)",
            "Seu objetivo: liste ovelha_nome e setor_nome das ovelhas acordadas.",
            "sql> ",
        ),
    )

    private fun labels(before: String) = SqlAssist.advise(before, sala).steps.map { it.label }

    @Test
    fun parserLinksEachColumnToItsTable() {
        assertEquals(listOf("id", "nome"), sala.tableColumns["setores"])
        assertTrue("setor_id" in sala.tableColumns["ovelhas"].orEmpty())
        assertTrue("setor_nome" in sala.sceneNames && "ovelha_nome" in sala.sceneNames)
        assertFalse("setor_id" in sala.sceneNames)
    }

    @Test
    fun dataSheetOfARelationAlsoFeedsItsColumns() {
        val ctx = TerminalContextParser.parse(
            listOf(
                "C / Vigília · teste",
                "  [TABELA] pastos",
                " coluna | tipo    | nulo",
                "--------+---------+-----",
                " id     | integer | NOT NULL",
                " area   | numeric | NULL",
                "sql> ",
            ),
        )
        assertEquals(listOf("id", "area"), ctx.tableColumns["pastos"])
        assertTrue("pastos" in ctx.tables)
    }

    @Test
    fun afterFromComesTheRoomTablesAndThenAnAlias() {
        assertEquals(listOf("▤ ovelhas", "▤ setores"), labels("SELECT nome FROM "))
        val afterTable = labels("SELECT nome FROM setores ")
        assertEquals("AS s", afterTable.first())
        assertTrue("WHERE" in afterTable && "JOIN" in afterTable)
        assertEquals(listOf("o"), labels("SELECT * FROM ovelhas AS "))
    }

    @Test
    fun joinedTableAsksForOnAndAliasesNeverCollide() {
        assertTrue("ON" in labels("SELECT * FROM ovelhas o JOIN setores s "))
        assertEquals("se", SqlAssist.aliasFor("setores", listOf("s")))
        assertEquals("pp", SqlAssist.aliasFor("prazos_patrulha", emptyList()))
        assertEquals("o", SqlAssist.aliasFor("ovelhas", emptyList()))
    }

    @Test
    fun onOffersColumnsOfEachAliasButNotTheJoinCondition() {
        val on = labels("SELECT * FROM ovelhas o JOIN setores s ON ")
        assertTrue("o.setor_id" in on && "s.id" in on && "s.nome" in on)
        assertFalse(on.any { "=" in it })
    }

    @Test
    fun qualifiedColumnGetsReadyMadeAliasLikeSetoresNome() {
        val steps = labels("SELECT s.nome ")
        assertEquals("AS setores_nome", steps.first())
        assertTrue("AS nome" in steps && "FROM" in steps && "," in steps)
        val names = labels("SELECT o.nome AS ")
        assertEquals("ovelhas_nome", names.first())
        assertTrue("setor_nome" in names && "ovelha_nome" in names)
    }

    @Test
    fun qualifiedCompletionOnlyListsColumnsOfThatTable() {
        val cols = SqlAssist.qualified("SELECT s.", "s.", sala).orEmpty().map { it.label }
        assertEquals(listOf("s.id", "s.nome", "s.*"), cols)
        val chips = ChipCatalog.completions(sala, "SELECT o.ca", "o.ca")
        assertEquals(listOf("o.carga"), chips.map { it.label })
        assertTrue(chips.all { it.replacePrefix })
    }

    @Test
    fun comparisonsAndLimitOpenTheNumberPad() {
        assertTrue(SqlAssist.advise("SELECT nome FROM ovelhas WHERE carga > ", sala).wantsNumber)
        assertTrue(SqlAssist.advise("SELECT nome FROM ovelhas LIMIT ", sala).wantsNumber)
        assertFalse(SqlAssist.advise("SELECT nome FROM ovelhas WHERE ", sala).wantsNumber)
        assertEquals(listOf("NULL", "NOT NULL", "DISTINCT FROM"), labels("SELECT nome FROM ovelhas WHERE sonho IS "))
    }

    @Test
    fun onlyTheStatementBeingTypedCounts() {
        assertEquals(listOf("SELECT", "WITH", "INSERT INTO", "UPDATE", "DELETE FROM"), labels("SELECT 1; "))
        val empty = ChipCatalog.nextSteps(SqlAssist.advise("", sala), inputEmpty = true, context = sala)
        assertTrue(empty.first().immediate)
        assertTrue(empty.any { it.label == "SELECT" })
    }

    @Test
    fun numberPadGluesDigitsAndSpacesAfterWords() {
        fun type(before: String, key: String): String {
            val ins = NumPad.insertion(before, key)
            return before.substring(0, ins.start) + ins.text
        }
        assertEquals("LIMIT 1", type("LIMIT", "1"))
        assertEquals("LIMIT 12", type("LIMIT 1", "2"))
        assertEquals("carga > 3.5", type("carga > 3.", "5"))
        assertEquals("carga >= 4", type("carga >=", "4"))
        assertEquals("IN (1, ", type("IN (1", ","))
        assertEquals("x ", type("x", NumPad.SPACE))
        assertEquals("7", type("", "7"))
    }

    @Test
    fun revealStartsWhereTheOldTextEnded() {
        val old = "cena antiga\nsql> "
        val new = "cena antiga\nsql> /cena\nNuvem diz algo longo\n"
        assertEquals(old.length, RevealPlan.anchorOffset(old, new))
        assertEquals(0, RevealPlan.anchorOffset("", "tudo novo"))
        assertEquals(-1, RevealPlan.anchorOffset("texto que sumiu por completo", "outra coisa"))
        // Um prompt igual impresso depois não engana a âncora.
        val again = "a\nsql> " + "resultado\nsql> "
        assertEquals("a\nsql> ".length, RevealPlan.anchorOffset("a\nsql> ", again))
    }

    @Test
    fun revealOnlyForBigChunksAndFollowsLikeCredits() {
        assertFalse(RevealPlan.deservesReveal(newPx = 100, viewportPx = 1000, speed = RevealSpeed.NORMAL))
        assertTrue(RevealPlan.deservesReveal(newPx = 600, viewportPx = 1000, speed = RevealSpeed.NORMAL))
        assertFalse(RevealPlan.deservesReveal(newPx = 6000, viewportPx = 1000, speed = RevealSpeed.INSTANT))
        // Começo: duas linhas de contexto acima do texto novo.
        assertEquals(960, RevealPlan.scrollFor(revealBottom = 1000, anchorTop = 1000, viewport = 800, content = 3000, line = 20))
        // Quando a linha revelada passa do pé da tela, a tela vai junto.
        assertEquals(1220, RevealPlan.scrollFor(revealBottom = 2000, anchorTop = 1000, viewport = 800, content = 3000, line = 20))
        assertEquals(1760, RevealPlan.pageLimit(pageTop = 1000, viewport = 800, line = 20))
        assertEquals(RevealSpeed.FAST, RevealSpeed.NORMAL.next())
        assertEquals(RevealSpeed.NORMAL, RevealSpeed.of("??"))
    }
}
