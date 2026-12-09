package io.github.lorenzodonato.ovelhaseletricas

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Assert.fail
import org.junit.Test

/**
 * Fluxos completos da bancada tátil, do campo vazio até a consulta enviada, só com toques.
 * Cada `tap` procura a peça na fileira do próximo passo (a mesma que a Activity mostra) e a
 * aplica com o InputModel, exatamente como o botão faria. Se uma peça necessária não aparece,
 * o teste falha mostrando o que estava disponível: é o "dá para jogar sem digitar" automatizado.
 */
class BenchFlowTest {
    private class Bench(private val ctx: TerminalContextParser.Context, private val prefix: String = "") {
        var model = InputModel("", 0)
            private set

        fun available(): List<ChipSpec> {
            val before = prefix + model.text.substring(0, model.cursor)
            return ChipCatalog.nextSteps(SqlAssist.advise(before, ctx), inputEmpty = before.isBlank(), context = ctx) +
                ChipCatalog.schema(ctx)
        }

        fun tap(label: String): Bench {
            val chip = available().firstOrNull { it.label == label && !it.immediate }
                ?: fail("Peça '$label' indisponível em «${model.text}|». Havia: ${available().map { it.label }}") as Nothing
            model = model.insert(chip.payload, replacePrefix = chip.replacePrefix, autoPair = true, raw = chip.raw)
            return this
        }

        fun taps(vararg labels: String): Bench {
            labels.forEach { tap(it) }
            return this
        }

        fun sent(): String = InputModel.balanced(model.text)
    }

    private fun room(vararg lines: String) = TerminalContextParser.parse(lines.toList() + "sql> ")

    private val sonhoSemNome = room(
        "C / Vigília · O sonho sem nome",
        "Dados: ovelhas(id, nome, setor_id, carga, sonho, acordada)",
        "Liste nome e o texto 'sem registro' para as ovelhas cujo sonho é NULL. Use IS NULL e mostre o rótulo com COALESCE.",
    )

    @Test
    fun coalesceRoomIsBuiltOnlyByTapsAndTheParenClosesItself() {
        val bench = Bench(sonhoSemNome).taps("SELECT", "nome", ",", "COALESCE(")
        // COALESCE( já chega fechado, com o cursor no meio.
        assertEquals("SELECT nome, COALESCE()", bench.model.text)
        assertEquals("SELECT nome, COALESCE(".length, bench.model.cursor)
        bench.taps("sonho", ",", "'sem registro'", "⇥ )", "FROM", "▤ ovelhas", "WHERE", "sonho", "IS NULL", ";")
        assertEquals("SELECT nome, COALESCE(sonho, 'sem registro') FROM ovelhas WHERE sonho IS NULL;", bench.sent())
    }

    @Test
    fun leftJoinRoomUsesPredictedAliasesAndTheOtherSideOfTheEquals() {
        val ctx = room(
            "E / Vigília · A ovelha fora da rota",
            "ovelhas(id, nome, setor_id, carga, sonho, acordada)",
            "setores(id, nome)",
            "Mostre o nome de todas as ovelhas e seu setor. Exiba 'sem setor' quando não houver correspondência. Use LEFT JOIN.",
        )
        val sql = Bench(ctx).taps(
            "SELECT", "o.nome", ",", "COALESCE(", "s.nome", ",", "'sem setor'", "⇥ )",
            "FROM", "▤ ovelhas", "AS o", "LEFT JOIN", "▤ setores", "AS s", "ON", "o.setor_id", "=", "s.id", ";",
        ).sent()
        assertEquals("SELECT o.nome, COALESCE(s.nome, 'sem setor') FROM ovelhas AS o LEFT JOIN setores AS s ON o.setor_id = s.id;", sql)
    }

    @Test
    fun cteRoomNamesTheStepAndReadsItsColumnsLater() {
        val ctx = room(
            "N / Vigília · A patrulha em duas etapas",
            "ovelhas(id, nome, setor_id, carga, sonho, acordada)",
            "setores(id, nome)",
            "Use uma CTE para selecionar as ovelhas acordadas. Mostre o nome dos setores e a soma de sua carga.",
        )
        val sql = Bench(ctx).taps(
            "WITH", "base", "AS (", "SELECT", "setor_id", ",", "carga", "FROM", "▤ ovelhas", "WHERE", "acordada", "⇥ )",
            "SELECT", "s.nome", ",", "SUM(", "b.carga", "⇥ )", "FROM", "▤ base", "AS b", "JOIN", "▤ setores", "AS s",
            "ON", "b.setor_id", "=", "s.id", "GROUP BY", "s.nome", ";",
        ).sent()
        assertEquals(
            "WITH base AS (SELECT setor_id, carga FROM ovelhas WHERE acordada) SELECT s.nome, SUM(b.carga) " +
                "FROM base AS b JOIN setores AS s ON b.setor_id = s.id GROUP BY s.nome;",
            sql,
        )
    }

    @Test
    fun subqueryInWhereSeesTheOuterTableAndCloses() {
        val ctx = room(
            "Q4 · Acima da média",
            "ovelhas(id, nome, setor_id, carga, sonho, acordada)",
            "Liste o nome das ovelhas com carga acima da média do rebanho.",
        )
        val sql = Bench(ctx).taps(
            "SELECT", "nome", "FROM", "▤ ovelhas", "WHERE", "carga", ">", "(", "SELECT", "AVG(", "carga", "⇥ )",
            "FROM", "▤ ovelhas", "⇥ )", ";",
        ).sent()
        assertEquals("SELECT nome FROM ovelhas WHERE carga > (SELECT AVG(carga) FROM ovelhas);", sql)
    }

    @Test
    fun guidedFillFieldContinuesTheQueryOfTheTemplate() {
        // /preencher: "SELECT nome, [expressão para o relato] FROM ovelhas WHERE [condição]".
        val bench = Bench(sonhoSemNome, prefix = "SELECT nome, ")
        assertTrue(bench.available().any { it.label == "COALESCE(" })
        bench.taps("COALESCE(", "sonho", ",", "'sem registro'", "⇥ )")
        assertEquals("COALESCE(sonho, 'sem registro')", bench.sent())
    }

    @Test
    fun forgottenClosersAreBalancedOnSend() {
        assertEquals("SELECT COALESCE(sonho, 'x');", InputModel.balanced("SELECT COALESCE(sonho, 'x;"))
        assertEquals("SELECT COUNT(*)", InputModel.balanced("SELECT COUNT(*"))
        assertEquals("SELECT 'a;b'", InputModel.balanced("SELECT 'a;b'"))
        assertEquals("SELECT nome FROM ovelhas WHERE nome IN ('Lua');", InputModel.balanced("SELECT nome FROM ovelhas WHERE nome IN ('Lua';"))
    }

    @Test
    fun autoPairStepsOverAndDeletesEmptyPairs() {
        var m = InputModel("", 0).insert("COUNT(")
        assertEquals("COUNT()" to 6, m.text to m.cursor)
        m = m.insert("*").insert(")")
        assertEquals("COUNT(*)" to 8, m.text to m.cursor)
        // Apagar o "(" recém-aberto leva o ")" junto.
        val empty = InputModel("", 0).insert("SUM(").backspace()
        assertEquals("SUM", empty.text)
        // Aspas: LIKE '' com o cursor no meio; a peça de continuação entra crua.
        var like = InputModel("WHERE nome ", 11).insert("LIKE '")
        assertEquals("WHERE nome LIKE ''", like.text)
        like = like.insert("Lu", raw = true).insert("%", raw = true).insert("'")
        assertEquals("WHERE nome LIKE 'Lu%'", like.text)
        assertEquals(like.text.length, like.cursor)
        // Sem o ajuste de fechar sozinho, a peça entra como está.
        assertEquals("COALESCE(", InputModel("", 0).insert("COALESCE(", autoPair = false).text)
        // Teclado numérico também fecha o parêntese.
        assertEquals("IN ()", InputModel("IN ", 3).numKey("(").text)
    }

    @Test
    fun deleteWordTakesTheEmptyPairWithIt() {
        val m = InputModel("SELECT COALESCE()", "SELECT COALESCE(".length).deleteWord()
        assertEquals("SELECT ", m.text)
    }

    @Test
    fun literalInProgressOffersSceneTextsAndTheClosingQuote() {
        val steps = SqlAssist.advise("SELECT COALESCE(sonho, 'sem re", sonhoSemNome).steps
        assertEquals("sem registro", steps.first().label)
        assertEquals("gistro", steps.first().insert)
        assertTrue(steps.any { it.kind == SqlAssist.Kind.CLOSE && it.insert == "'" })
        assertTrue(SqlAssist.openLiteral("WHERE x = 'a;b") != null)
        assertFalse(SqlAssist.openLiteral("WHERE x = 'ab'") != null)
    }
}
