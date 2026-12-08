#include "campanha/genesis.hpp"
#include "campanha/apoteose.hpp"
#include "campanha/guia.hpp"
#include "campanha/pontes.hpp"
#include "i18n/idioma.hpp"
#include "motor/bancada.hpp"
#include "motor/pasto_livre.hpp"
#include "sql/cronos.hpp"
#include "sql/desempenho.hpp"
#include "nucleo/limites.hpp"
#include "sql/tokenizacao.hpp"

#include <pg_config.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <thread>

namespace {
bool conferirSolucao(const char* conexao, Jornada& jornada, LicaoId id) {
    try {
        BancadaSql bancada(conexao, jornada, id);
        const auto envio = bancada.enviar(std::string(bancada.missao().exemplo));
        const auto resultado = bancada.missao().consulta ? envio : bancada.checar();
        if (resultado.venceu) {
            return true;
        }
        std::cerr << rotuloDaSala(id.sala) << " · " << bancada.missao().titulo << '\n';
        for (const auto& falta : resultado.pendencias) {
            std::cerr << "  " << falta << '\n';
        }
        for (const auto& item : envio.resultados) {
            if (!item.erro.empty()) {
                std::cerr << "  " << item.erro << '\n';
            }
        }
    } catch (const std::exception& erro) {
        std::cerr << rotuloDaSala(id.sala) << ": " << erro.what() << '\n';
    }
    return false;
}

int conferirCampanha(const char* conexao, Idioma idioma, bool pesadelo = false) {
    mudarIdioma(idioma);
    Jornada jornada;
    if (pesadelo) {
        jornada.dificuldade = Dificuldade::pesadelo;
        jornada.semente = 314159;
    }
    int falhas = 0;
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (int grau = 0; grau < totalGraus; ++grau) {
            falhas += !conferirSolucao(conexao, jornada, {sala, static_cast<Grau>(grau)});
        }
    }
    for (int sala = totalSalas; sala < inicioCtf + totalCtf; ++sala) {
        falhas += !conferirSolucao(conexao, jornada, {sala, Grau::vigilia});
    }
    std::cout << (idioma == Idioma::portugues ? "PT" : "EN") << (pesadelo ? " Nightmare" : "") << ": "
              << totalDesafios - falhas << '/' << totalDesafios << " valid SQL solutions.\n";
    return falhas;
}

bool conferirCasosLimite(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    struct Caso {
        int query;
        std::size_t coluna;
        std::vector<Celula> esperado;
    };
    const Caso casos[] = {
        {2, 2, {"12", "1", "2", "4", "20"}},           // Cursor exclusivo, inclusive no mesmo instante.
        {5, 0, {"4", "5"}},                            // Exclui vínculos pendentes, recusados e equipe.
        {6, 0, {"13", "14", "20"}},                    // Empate na revisão, data limite e cartão novo.
        {7, 3, {"0", "2", "0", "2"}},                  // Cota por coleção e saldo nunca negativo.
        {8, 1, {"4", "3", "2", "0"}},                  // As interações não multiplicam os cartões.
        {9, 2, {"7", "120", "0"}},
        {10, 1, {"4.50", "2.33", std::nullopt, "0.00", "0.13"}},
        {11, 1, {"2", "0", "1"}},
        {12, 0, {"RX-02", "RX-05"}},
        {13, 2, {"9", "3", "12", "8", "2", "10", "1", "1", "23"}},
        {13, 3, {"0", "0", "1", "0", "0", "1", "0", "1", "3"}},
        {14, 1, {std::nullopt, "6", "4", "-16", std::nullopt, "-6"}},
        {14, 2, {"10.00", "13.00", "15.33", "13.33", "31.00", "28.00"}},
        {15, 0, {"1", "2", "3"}},
    };
    for (const auto& caso : casos) {
        const auto& missao = licao({totalSalas + caso.query - 1, Grau::vigilia});
        Laboratorio lab(conexao, missao);
        const auto tentativa = lab.executar(missao.exemplo);
        if (!tentativa.venceu || tentativa.resultados.empty()) {
            return false;
        }
        std::vector<Celula> valores;
        for (const auto& linha : tentativa.resultados.front().linhas) {
            valores.push_back(linha.at(caso.coluna));
        }
        if (valores != caso.esperado) {
            std::cerr << "Resultado inesperado no caso limite Q" << caso.query << '\n';
            return false;
        }
    }
    return true;
}

bool conferirGuia(const char* conexao) {
    const auto conferir = [&](const FichaSql& ficha, bool exercicio) {
        try {
            const auto missao = ficha.prepararMissao(exercicio);
            Laboratorio lab(conexao, missao);
            const auto exemplo = lab.executar(missao.exemplo);
            if (exemplo.venceu && !exemplo.resultados.empty() && !exemplo.resultados.front().linhas.empty()) {
                return true;
            }
        } catch (const std::exception& erro) {
            std::cerr << erro.what() << '\n';
        }
        std::cerr << "Atividade inválida no Caderno SQL: " << ficha.titulo << '\n';
        return false;
    };
    for (const auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        for (const auto& ficha : fichasSql()) {
            if (!conferir(ficha, false)) {
                return false;
            }
        }
        for (const auto& ficha : fichasDePraticaSql()) {
            if (!conferir(ficha, false) || !conferir(ficha, true)) {
                return false;
            }
        }
    }
    std::cout << fichasSql().size() + fichasDePraticaSql().size() << " valid SQL notebook examples and "
              << fichasDePraticaSql().size() << " valid exercises in each language.\n";
    return true;
}

bool conferirConjuntosDoGuia(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    constexpr auto uniao = "SELECT code FROM radio_a UNION SELECT code FROM radio_b ORDER BY code;";
    constexpr auto uniaoComCopias = "SELECT code FROM radio_a UNION ALL SELECT code FROM radio_b ORDER BY code;";
    constexpr std::array<std::string_view, 4> erros{
        uniaoComCopias,
        uniao,
        "SELECT code FROM radio_a INTERSECT ALL SELECT code FROM radio_b ORDER BY code;",
        "SELECT code FROM closed_signals EXCEPT SELECT code FROM radio_a ORDER BY code;",
    };
    const auto fichas = fichasDePraticaSql();
    for (std::size_t i = 0; i < erros.size(); ++i) {
        const auto missao = fichas[i].prepararMissao(true);
        Laboratorio lab(conexao, missao);
        const auto errado = lab.executar(erros[i]);
        if (errado.venceu || errado.resultados.empty() || !errado.resultados.front().erro.empty()
            || errado.pendencias.empty() || !lab.executar(missao.exemplo).venceu) {
            std::cerr << "A lição deve detectar a operação ou multiplicidade errada: " << fichas[i].titulo << '\n';
            return false;
        }
    }
    // Ficha 21 (índice 11): JOIN plano com fan-out infla a soma e deve reprovar; CTE pré-agregada aprova.
    {
        const auto missao = fichas[11].prepararMissao(true);
        Laboratorio lab(conexao, missao);
        const auto fanout = lab.executar(
            "WITH bruto AS ("
            "  SELECT st.id, st.name, t.mw, a.id AS aid FROM stations st"
            "  LEFT JOIN turbines t ON t.station_id = st.id"
            "  LEFT JOIN alerts a ON a.station_id = st.id"
            ") SELECT name, COALESCE(SUM(mw), 0), COUNT(aid) FROM bruto GROUP BY id, name ORDER BY name;");
        if (fanout.venceu || fanout.pendencias.empty() || !lab.executar(missao.exemplo).venceu) {
            std::cerr << "A lição de granularidade deve rejeitar soma inflada por fan-out.\n";
            return false;
        }
    }
    // Ficha 22 (índice 12): juntar apenas por parte da chave composta cruza setores distintos e deve reprovar.
    {
        const auto missao = fichas[12].prepararMissao(true);
        Laboratorio lab(conexao, missao);
        const auto chaveParcial = lab.executar(
            "SELECT r.sector_code, slot_no, r.capacity, COUNT(a.operator_name) AS operators"
            " FROM racks AS r LEFT JOIN assignments AS a USING (slot_no)"
            " GROUP BY r.sector_code, slot_no, r.capacity ORDER BY r.sector_code, slot_no;");
        if (chaveParcial.venceu || chaveParcial.pendencias.empty() || !lab.executar(missao.exemplo).venceu) {
            std::cerr << "A lição de chaves compostas deve rejeitar JOIN por chave parcial.\n";
            return false;
        }
    }
    return true;
}

bool conferirPontes(const char* conexao) {
    struct Consultas {
        std::string_view errada;
        std::string_view equivalente;
    };
    constexpr std::array<Consultas, 3> fichas{{
        {"SELECT st.name, COUNT(sg.label) FROM stations st LEFT JOIN signals sg ON sg.station_id = st.id "
         "WHERE sg.charge >= 40 GROUP BY st.id, st.name ORDER BY st.name;",
         "SELECT st.name, COUNT(*) FILTER (WHERE sg.charge >= 40) FROM stations st "
         "LEFT OUTER JOIN signals sg ON sg.station_id = st.id GROUP BY st.id, st.name ORDER BY st.name;"},
        {"SELECT st.name FROM stations st JOIN signals sg ON sg.station_id = st.id AND sg.charge >= 40 "
         "WHERE EXISTS (SELECT 1 FROM signals s WHERE s.station_id = st.id AND s.charge >= 40) ORDER BY st.name;",
         "SELECT st.name FROM stations st WHERE EXISTS (SELECT sg.label FROM signals sg "
         "WHERE st.id = sg.station_id AND 40 <= sg.charge) ORDER BY st.name;"},
        {"SELECT b.name, COUNT(DISTINCT c.name) FROM bridges b LEFT JOIN bridge_crews bc ON b.id = bc.bridge_id "
         "LEFT JOIN crews c ON c.id = bc.crew_id GROUP BY b.id, b.name ORDER BY b.name;",
         "SELECT b.name, COUNT(bc.crew_id) FROM bridges b LEFT JOIN bridge_crews bc ON b.id = bc.bridge_id "
         "GROUP BY b.id, b.name ORDER BY b.name;"},
    }};
    constexpr std::array<Consultas, etapasDaHidra> hidra{{
        {"SELECT b.name, COUNT(i.id) FROM bridges b LEFT JOIN inspections i ON b.id = i.bridge_id "
         "WHERE i.passed GROUP BY b.id, b.name ORDER BY b.name;",
         "SELECT b.name, (SELECT COUNT(*) FROM inspections i WHERE i.bridge_id = b.id AND i.passed) "
         "FROM bridges b ORDER BY b.name;"},
        {"SELECT b.name FROM bridges b WHERE b.id IN (SELECT bridge_id FROM crossings) "
         "AND b.id NOT IN (SELECT bridge_id FROM inspections WHERE passed) ORDER BY b.name;",
         "SELECT b.name FROM bridges b LEFT JOIN inspections i ON i.bridge_id = b.id AND i.passed "
         "WHERE i.id IS NULL AND b.id IN (SELECT bridge_id FROM crossings) ORDER BY b.name;"},
        {"SELECT b.name, COALESCE(SUM(DISTINCT c.sheep_count), 0), COUNT(DISTINCT i.id) FROM bridges b "
         "LEFT JOIN crossings c ON b.id = c.bridge_id LEFT JOIN inspections i ON b.id = i.bridge_id AND i.passed "
         "GROUP BY b.id, b.name ORDER BY b.name;",
         "SELECT b.name, COALESCE((SELECT SUM(c.sheep_count) FROM crossings c WHERE c.bridge_id = b.id), 0), "
         "(SELECT COUNT(*) FROM inspections i WHERE i.bridge_id = b.id AND i.passed) FROM bridges b ORDER BY b.name;"},
    }};
    const auto conferir = [&](const Missao& missao, const Consultas& consultas, std::string_view sonho = {}) {
        Laboratorio lab(conexao, missao, true, sonho);
        const auto erro = lab.executar(consultas.errada);
        if (!erro.venceu && !erro.resultados.empty() && erro.resultados.front().erro.empty()
            && lab.executar(missao.exemplo).venceu && lab.executar(consultas.equivalente).venceu) {
            return true;
        }
        std::cerr << "Pontes não distinguiu a consulta incorreta da solução equivalente: " << missao.titulo << '\n';
        return false;
    };
    for (auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        const auto caderno = fichasDePraticaSql();
        for (std::size_t i = 0; i < fichas.size(); ++i) {
            if (!conferir(caderno[13 + i].prepararMissao(true), fichas[i])) {
                return false;
            }
        }
        for (int etapa = 0; etapa < etapasDaHidra; ++etapa) {
            if (!conferir(prepararEtapaHidra(etapa), hidra[etapa], dadosProceduraisHidra(42))) {
                return false;
            }
        }
    }
    const auto missao = prepararEtapaHidra(etapasDaHidra - 1);
    constexpr std::string_view somenteCargasPequenas =
        "SELECT b.name, COALESCE((SELECT SUM(c.sheep_count) FROM crossings c "
        "WHERE c.bridge_id = b.id AND c.sheep_count <= 25), 0), "
        "(SELECT COUNT(*) FROM inspections i WHERE i.bridge_id = b.id AND i.passed) FROM bridges b ORDER BY b.name;";
    Laboratorio normal(conexao, missao);
    Laboratorio pesadelo(conexao, missao, true, dadosProceduraisHidra(42));
    if (!normal.executar(somenteCargasPequenas).venceu || pesadelo.executar(somenteCargasPequenas).venceu) {
        std::cerr << "O terceiro conjunto da Hidra deve rejeitar um corte de carga arbitrário.\n";
        return false;
    }
    return true;
}

bool conferirJardim(const char* conexao) {
    const auto mostrarFalha = [](const Missao& missao, const Tentativa& tentativa) {
        std::cerr << "Verificação do Jardim falhou em " << missao.titulo << '\n';
        for (const auto& resultado : tentativa.resultados) {
            if (!resultado.erro.empty()) {
                std::cerr << resultado.erro << '\n';
            }
        }
        for (const auto& pendencia : tentativa.pendencias) {
            std::cerr << pendencia << '\n';
        }
        return false;
    };
    for (const auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        for (int etapa = 0; etapa < etapasDeGenesis; ++etapa) {
            const auto missao = prepararEtapaGenesis(etapa);
            Laboratorio lab(conexao, missao);
            const auto envio = lab.executar(missao.exemplo);
            const auto resultado = missao.consulta ? envio : lab.checar();
            if (!resultado.venceu) {
                return mostrarFalha(missao, resultado);
            }
        }
    }

    const auto fecho = prepararEtapaGenesis(etapasDoJardim);
    {
        Laboratorio cidade(conexao, fecho);
        const auto qualquerAtributo = cidade.executar(
            "WITH RECURSIVE reached(attr) AS (SELECT attr FROM start_attributes UNION "
            "SELECT d.target FROM dependencies d JOIN reached r ON r.attr = ANY(d.source)) "
            "SELECT attr FROM reached ORDER BY attr;");
        if (qualquerAtributo.venceu) {
            std::cerr << "Uma dependência composta exige todos os atributos da origem.\n";
            return false;
        }
    }

    const auto missao = prepararEtapaGenesis(1);
    Laboratorio lab(conexao, missao);
    lab.executar("CREATE TABLE sheep(id integer PRIMARY KEY, name text NOT NULL, sector_code text NOT NULL, pen_no int NOT NULL);"
                 "INSERT INTO sheep SELECT sheep_id, sheep_name, sector_code, pen_no FROM intake;");
    const auto semVinculo = lab.checar();
    if (semVinculo.venceu || semVinculo.pendencias != std::vector<std::string>{"Reference the composite key of pens."}) {
        return mostrarFalha(missao, semVinculo);
    }
    lab.executar("ALTER TABLE sheep ADD FOREIGN KEY (pen_no, sector_code) REFERENCES pens(pen_no, sector_code);");
    const auto invertido = lab.checar();
    if (!invertido.venceu) {
        return mostrarFalha(missao, invertido);
    }
    const auto baiaInexistente = lab.executar("INSERT INTO sheep VALUES (999,'Maré','S',2);");
    if (baiaInexistente.resultados.empty() || baiaInexistente.resultados.front().codigo != "23503") {
        return mostrarFalha(missao, baiaInexistente);
    }
    lab.executar("UPDATE sheep SET sector_code = 'S' WHERE id = 101;");
    const auto transferida = lab.checar();
    if (transferida.venceu || transferida.pendencias != std::vector<std::string>{"Reconstruct all original records without loss."}) {
        return mostrarFalha(missao, transferida);
    }
    lab.executar("UPDATE sheep SET sector_code = 'N' WHERE id = 101; DELETE FROM sheep WHERE id = 104;");
    const auto perdida = lab.checar();
    if (perdida.venceu || perdida.pendencias != transferida.pendencias) {
        return mostrarFalha(missao, perdida);
    }

    // Álgebra relacional: contagem simples sem cruzar com required_protocols deve falhar.
    {
        const auto algebra = prepararEtapaGenesis(9);
        Laboratorio labAlg(conexao, algebra);
        const auto contagemIngenua = labAlg.executar(
            "SELECT station FROM station_protocols GROUP BY station"
            " HAVING COUNT(*) >= (SELECT COUNT(*) FROM required_protocols) ORDER BY station;");
        if (contagemIngenua.venceu) {
            std::cerr << "A divisão relacional deve rejeitar estações com protocolos extras que não cobrem todos os obrigatórios.\n";
            return false;
        }
    }

    // Escolha da decomposição (3FN): ambas as dependências funcionais devem ser barradas pelo banco.
    {
        const auto decomp = prepararEtapaGenesis(10);
        Laboratorio labDecomp(conexao, decomp);
        labDecomp.executar(decomp.exemplo);
        if (!labDecomp.checar().venceu) {
            std::cerr << "A decomposição 3FN de referência deve validar.\n";
            return false;
        }
        const auto violaChave = labDecomp.executar("INSERT INTO probe_assignments VALUES ('p1','red','o2');");
        const auto violaOrbita = labDecomp.executar("INSERT INTO probe_assignments VALUES ('p3','blue','o1');");
        if (violaChave.resultados.empty() || violaChave.resultados.front().codigo != "23505"
            || violaOrbita.resultados.empty() || violaOrbita.resultados.front().codigo != "23503") {
            std::cerr << "A decomposição 3FN deve barrar violações de (probe, channel) -> orbit e orbit -> channel.\n";
            return false;
        }
    }

    // Desnormalização controlada: resumo estático sem trigger deve falhar a prova de deriva.
    {
        mudarIdioma(Idioma::ingles);
        const auto desnorm = prepararEtapaGenesis(11);
        Laboratorio labDesnorm(conexao, desnorm);
        labDesnorm.executar(
            "CREATE TABLE sector_totals(sector text PRIMARY KEY, total_charge integer NOT NULL);"
            "INSERT INTO sector_totals SELECT sector, SUM(charge)::integer FROM ledger_entries GROUP BY sector;");
        const auto semTrigger = labDesnorm.checar();
        if (semTrigger.venceu
            || semTrigger.pendencias != std::vector<std::string>{"Synchronize sector_totals after INSERT, UPDATE, and DELETE."}) {
            return mostrarFalha(desnorm, semTrigger);
        }
        mudarIdioma(Idioma::portugues);
    }
    return true;
}

bool conferirExemplosDidaticos(const char* conexao) {
    Missao demonstracao;
    demonstracao.consulta = true;
    demonstracao.exemplo = "SELECT 1;";
    Laboratorio lab(conexao, demonstracao);
    struct Exemplo {
        std::string_view sql;
        std::vector<Linha> esperado;
    };
    const Exemplo exemplos[] = {
        {"SELECT CASE WHEN 9 >= 10 THEN 'alto' ELSE 'baixo' END AS faixa;", {{"baixo"}}},
        {"SELECT true AND 10 BETWEEN 10 AND 20, false AND 10 BETWEEN 10 AND 20;", {{"t", "f"}}},
        {"SELECT COALESCE(NULLIF(BTRIM('   '), ''), 'sem leitura');", {{"sem leitura"}}},
        {"WITH RECURSIVE steps(n) AS (VALUES (1) UNION ALL SELECT n + 1 FROM steps WHERE n < 4) "
         "SELECT n FROM steps ORDER BY n;", {{"1"}, {"2"}, {"3"}, {"4"}}},
        {"SELECT DISTINCT ON (g) g, n FROM (VALUES ('A', 1), ('A', 3), ('B', 2)) AS v(g,n) ORDER BY g, n DESC;",
         {{"A","3"}, {"B","2"}}},
        {"SELECT a.n, b.following FROM (VALUES (1), (2)) AS a(n) "
         "LEFT JOIN LATERAL (SELECT a.n + 1 AS following WHERE a.n = 1) b ON true;",
         {{"1","2"}, {"2",std::nullopt}}},
        {"SELECT parts[1], parts[2]::integer FROM regexp_matches('T-07', '^([A-Z])-([0-9]+)$') AS m(parts);",
         {{"T","7"}}},
        {"SELECT * FROM GENERATE_SERIES(2, 6, 2);", {{"2"}, {"4"}, {"6"}}},
        {"SELECT (8,2) < (8,3), (7,99) < (8,3);", {{"t", "t"}}},
        {"SELECT COUNT(*) FILTER (WHERE n > 0), COUNT(*) FROM (VALUES (-1),(2),(NULL)) AS v(n);", {{"1", "3"}}},
        {"SELECT k, SUM(n), GROUPING(k) FROM (VALUES ('A',2),(NULL,4)) AS v(k,n) "
         "GROUP BY GROUPING SETS ((k),()) ORDER BY GROUPING(k), k;",
         {{"A", "2", "0"}, {std::nullopt, "4", "0"}, {std::nullopt, "6", "1"}}},
        {"SELECT n, LAG(n) OVER (ORDER BY n), SUM(n) OVER (ORDER BY n ROWS BETWEEN 1 PRECEDING AND CURRENT ROW) "
         "FROM (VALUES (2),(4),(8)) AS v(n) ORDER BY n;",
         {{"2", std::nullopt, "2"}, {"4", "2", "6"}, {"8", "4", "12"}}},
        {"SELECT 'A' = ANY(ARRAY['A','B']), ARRAY['A','B'] || 'C'::text;", {{"t", "{A,B,C}"}}},
        {"WITH RECURSIVE walk(n, hops) AS (VALUES ('A'::text,0) UNION ALL "
         "SELECT CASE WHEN n='A' THEN 'B' ELSE 'A' END, hops+1 FROM walk) "
         "CYCLE n SET looped USING trail SELECT n, looped FROM walk ORDER BY hops;",
         {{"A", "f"}, {"B", "f"}, {"A", "t"}}},
    };
    for (const auto& exemplo : exemplos) {
        const auto resultado = lab.executar(exemplo.sql);
        if (resultado.resultados.empty() || resultado.resultados.front().linhas != exemplo.esperado) {
            std::cerr << "Resultado inesperado no exemplo " << exemplo.sql << '\n';
            return false;
        }
    }
    return true;
}

bool conferirApoteose(const char* conexao) {
    const auto conciliacao = prepararEtapaApoteose(0);
    Laboratorio leituras(conexao, conciliacao);
    auto votosRepetidos = std::string(conciliacao.exemplo);
    constexpr std::string_view contagem = "COUNT(DISTINCT replica)";
    votosRepetidos.replace(votosRepetidos.find(contagem), contagem.size(), "COUNT(*)");
    if (leituras.executar(votosRepetidos).venceu || !leituras.executar(conciliacao.exemplo).venceu) {
        std::cerr << "A conciliação deve contar réplicas distintas e preservar estações sem confirmação.\n";
        return false;
    }
    const auto recuperacao = prepararEtapaApoteose(1);
    Laboratorio livro(conexao, recuperacao);
    for (int repeticao = 0; repeticao < 2; ++repeticao) {
        livro.executar(recuperacao.exemplo);
        if (!livro.checar().venceu) {
            std::cerr << "A restauração precisa preservar versões iguais ou superiores quando é repetida.\n";
            return false;
        }
    }
    return true;
}

bool conferirInspecaoDeRelacoes(const char* conexao) {
    Missao missao;
    missao.consulta = true;
    missao.seed = R"SQL(
CREATE TABLE setores(id integer PRIMARY KEY);
CREATE TABLE registro(id integer PRIMARY KEY, setor_id integer REFERENCES setores(id),
                      codigo text UNIQUE, carga integer NOT NULL DEFAULT 20,
                      reajuste integer GENERATED ALWAYS AS (carga + 2) STORED);
CREATE VIEW agenda AS SELECT id, DATE '2142-05-18' AS dia_revisao FROM registro;
CREATE MATERIALIZED VIEW resumo AS SELECT * FROM agenda;
CREATE TABLE leituras(dia date NOT NULL) PARTITION BY RANGE (dia);
INSERT INTO setores VALUES (1);
INSERT INTO registro(id, setor_id, codigo) VALUES (1,1,'NS');
)SQL";
    missao.seedAlternativo = missao.seed + "CREATE TABLE controle_reservado(id integer);";
    missao.exemplo = "SELECT id FROM agenda;";
    Laboratorio lab(conexao, missao);
    const auto relacoes = lab.relacoes();
    const auto tem = [&](std::string_view nome, char kind) {
        return std::ranges::any_of(relacoes, [&](const auto& r) { return r.nome == nome && r.tipo == kind; });
    };
    const auto [colunas, chaves] = lab.esquemaDaRelacao("registro");
    const auto [agenda, chavesDaAgenda] = lab.esquemaDaRelacao("agenda");
    const auto [reservadas, chavesReservadas] = lab.esquemaDaRelacao("controle_reservado");
    if (relacoes.size() != 5 || !tem("setores", 'r') || !tem("agenda", 'v') || !tem("resumo", 'm') || !tem("leituras", 'p')
        || !colunas.erro.empty() || !chaves.erro.empty() || colunas.linhas.size() != 5 || chaves.linhas.size() != 3
        || colunas.linhas[3] != Linha{"carga", "integer", "NOT NULL", "20", std::nullopt}
        || !colunas.linhas[4][4] || agenda.linhas.size() != 2 || agenda.linhas[1][1] != Celula{"date"}
        || !chavesDaAgenda.linhas.empty() || !reservadas.linhas.empty() || !chavesReservadas.linhas.empty()
        || lab.amostra("agenda").linhas != std::vector<Linha>{{"1", "2142-05-18"}}) {
        std::cerr << "A inspeção deve usar os tipos, chaves e relações visíveis da bancada.\n";
        return false;
    }
    return true;
}

bool conferirResultadosCompletos(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    Missao missao;
    missao.consulta = true;
    missao.seed = "CREATE TABLE leituras AS SELECT id FROM generate_series(1, 50) AS s(id);";
    missao.seedAlternativo = "CREATE TABLE leituras AS SELECT id FROM generate_series(101, 150) AS s(id);";
    missao.exemplo = "SELECT id FROM leituras ORDER BY id;";

    for (const bool ordenado : {false, true}) {
        missao.ordemImporta = ordenado;
        Laboratorio lab(conexao, missao);
        const auto mapa = lab.executar("SELECT CASE WHEN id = 50 THEN 49 ELSE id END FROM leituras ORDER BY id;");
        const auto eco = lab.executar("SELECT CASE WHEN id = 150 THEN 149 ELSE id END FROM leituras ORDER BY id;");
        if (mapa.venceu || eco.venceu || mapa.pendencias.empty() || eco.pendencias.empty()) {
            std::cerr << "Linhas acima da 40ª devem ser conferidas no mapa e no eco.\n";
            return false;
        }
        const auto correto = lab.executar(missao.exemplo);
        if (!correto.venceu || correto.resultados.empty() || correto.resultados.front().linhas.size() != 50) {
            std::cerr << "Uma consulta correta deve conservar as 50 linhas e ser aprovada.\n";
            return false;
        }
        const auto reordenado = lab.executar(
            "SELECT id FROM leituras ORDER BY CASE id WHEN 49 THEN 50 WHEN 50 THEN 49 ELSE id END;");
        if (reordenado.venceu == ordenado) {
            std::cerr << "A troca da posição de linhas acima da 40ª só deve reprovar quando a ordem importa.\n";
            return false;
        }
    }
    return true;
}

bool conferirEquivalenciaNumerica(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    Missao missao;
    missao.consulta = true;
    missao.exemplo = "SELECT 1, 1.2, 3.14, -12345678901234567890.1234567890123456789, NULL::numeric;";
    Laboratorio lab(conexao, missao);
    const auto equivalente = lab.executar(
        "SELECT 1.00, 1.20, 3.14000, -12345678901234567890.123456789012345678900, NULL::numeric;");
    if (!equivalente.venceu) {
        std::cerr << "Zeros à direita da parte fracionária não devem alterar a comparação numérica.\n";
        return false;
    }
    const auto diferente = lab.executar(
        "SELECT 1.00, 1.20, 3.14000, -12345678901234567890.1234567890123456788, NULL::numeric;");
    if (diferente.venceu || diferente.pendencias.empty()) {
        std::cerr << "A comparação numérica deve distinguir valores de alta precisão.\n";
        return false;
    }
    return true;
}

bool conferirOrcamentoDeResultados(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    Missao missao;
    missao.consulta = true;
    missao.seed = "CREATE TABLE volume(n integer); INSERT INTO volume VALUES (1);";
    missao.seedAlternativo = "CREATE TABLE volume(n integer); INSERT INTO volume VALUES (1000000);";
    missao.exemplo = "SELECT 1;";
    Laboratorio lab(conexao, missao);
    const auto limitado = [](const Tentativa& tentativa, std::string_view unidade) {
        return !tentativa.venceu && tentativa.resultados.size() == 1
            && tentativa.resultados.front().excedeuLimite && tentativa.resultados.front().linhas.empty()
            && tentativa.resultados.front().erro.find(unidade) != std::string::npos;
    };
    if (!limitado(lab.executar("SELECT 1 FROM generate_series(1, 1000000);"), "25000 linhas")
        || !limitado(lab.executar("SELECT 1 FROM volume, generate_series(1, n);"), "25000 linhas")
        || !limitado(lab.executar("SELECT repeat('x', 65536) FROM generate_series(1, 100);"), "4 MiB")
        || !limitado(lab.executar("SELECT repeat('x', 5 * 1024 * 1024);"), "4 MiB")
        || !lab.executar(missao.exemplo).venceu) {
        std::cerr << "O laboratório deve rejeitar resultados excessivos no mapa e no eco e aceitar o envio seguinte.\n";
        return false;
    }
    const auto erroTardio = lab.executar("SELECT 100 / (n - 1000) FROM generate_series(1, 1000) AS s(n);");
    if (erroTardio.venceu || erroTardio.resultados.size() != 1
        || erroTardio.resultados.front().codigo != "22012" || !erroTardio.resultados.front().linhas.empty()) {
        std::cerr << "Um erro PostgreSQL após linhas parciais deve invalidar todo o resultado.\n";
        return false;
    }
    missao.consulta = false;
    Laboratorio roteiro(conexao, missao);
    const auto lote = roteiro.executar(
        "SELECT generate_series(1, 15000); SELECT generate_series(1, 15000); INSERT INTO volume VALUES (2);");
    if (lote.resultados.size() != 3 || lote.resultados[0].linhas.size() != 15000
        || !lote.resultados[1].excedeuLimite || !lote.resultados[1].linhas.empty()
        || lote.resultados[2].comando != "INSERT 0 1"
        || roteiro.amostra("volume").linhas.size() != 2) {
        std::cerr << "O teto de um roteiro vale para o envio inteiro e preserva a execução dos comandos.\n";
        return false;
    }
    return true;
}

bool conferirProtecoesDoBanco(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    auto conn = pg::conectar(conexao);
    const auto protecoes = pg::exigir(conn, R"SQL(
        SELECT current_setting('temp_file_limit') = '64MB'
            AND current_setting('idle_in_transaction_session_timeout') = '5min'
            AND NOT has_parameter_privilege('temp_file_limit', 'SET')
            AND NOT has_schema_privilege('public', 'CREATE')
            AND NOT EXISTS (SELECT FROM pg_roles WHERE rolsuper AND pg_has_role(oid, 'SET'));
    )SQL");
    if (protecoes.linhas != std::vector<Linha>{{"t"}}) {
        std::cerr << "O papel de jogo deve obedecer à cota de arquivos temporários e às permissões do banco.\n";
        return false;
    }
    const auto duas = pg::consultar(conn, "SELECT 1; SELECT 2;");
    if (duas.codigo != "42601" || !duas.linhas.empty()) {
        std::cerr << "A rotina de leitura da libpq deve aceitar apenas uma instrução (" << duas.codigo << ": " << duas.erro << ").\n";
        return false;
    }
    Missao missao;
    missao.consulta = true;
    missao.exemplo = "SELECT true;";
    Laboratorio lab(conexao, missao);
    if (!lab.executar("SELECT current_setting('transaction_read_only') = 'on';").venceu) {
        std::cerr << "O jogador deve consultar os dados dentro de uma transação de leitura.\n";
        return false;
    }

    missao.consulta = false;
    Laboratorio oficina(conexao, missao);
    const auto avisos = oficina.executar(
        "DO $$ BEGIN FOR i IN 1..40 LOOP RAISE NOTICE '%', repeat('a', 5000); END LOOP; END $$; SELECT 42;");
    std::size_t totalAvisos = 0;
    for (const auto& resultado : avisos.resultados) {
        for (const auto& aviso : resultado.avisos) {
            ++totalAvisos;
            if (aviso.size() > 4120) {
                std::cerr << "Um aviso grande deve chegar abreviado ao terminal.\n";
                return false;
            }
        }
    }
    if (totalAvisos != 33 || avisos.resultados.size() != 2
        || avisos.resultados.back().linhas != std::vector<Linha>{{"42"}}) {
        std::cerr << "O teto de avisos deve preservar a resposta SQL do restante do roteiro.\n";
        return false;
    }
    return true;
}

bool conferirSonhoProcedural(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    const LicaoId id{0, Grau::vigilia};
    const auto dados = dadosProcedurais(id, 314159);
    if (dados.empty() || dados != dadosProcedurais(id, 314159) || dados == dadosProcedurais(id, 314160)) {
        std::cerr << "O gerador deve reproduzir a mesma semente e variar com outra.\n";
        return false;
    }
    Missao missao;
    missao.consulta = true;
    missao.seed = "CREATE TABLE leituras (carga integer); INSERT INTO leituras VALUES (1);";
    missao.seedAlternativo = "CREATE TABLE leituras (carga integer); INSERT INTO leituras VALUES (2);";
    missao.exemplo = "SELECT carga FROM leituras;";
    Laboratorio fixo(conexao, missao);
    Laboratorio pesadelo(conexao, missao, false,
                         "CREATE TABLE leituras (carga integer); INSERT INTO leituras VALUES (3);");
    constexpr auto respostaIncompleta = "SELECT carga FROM leituras WHERE carga < 3;";
    return fixo.executar(respostaIncompleta).venceu && !pesadelo.executar(respostaIncompleta).venceu
        && pesadelo.executar(missao.exemplo).venceu;
}

bool conferirMedidorEBancada(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    bool certo = true;
    const auto falhar = [&](const char* motivo) {
        std::cerr << motivo << '\n';
        certo = false;
    };

    // G: DDL sem passos nem termos. Bancada vazia não pode marcar progresso.
    {
        Laboratorio lab(conexao, licao({6, Grau::vigilia}));
        const auto vazio = lab.checar();
        if (vazio.venceu || !vazio.medidor || vazio.medidor->valor != 0) {
            falhar("Um /checar sem nada feito deve marcar 0%.");
        }
        const auto inicio = lab.executar("BEGIN;");
        if (inicio.medidor) {
            falhar("Só abrir uma transação não pode encher o medidor.");
        }
        lab.executar("ROLLBACK;");
        const auto aviso = lab.executar("DROP TABLE IF EXISTS tabela_que_nao_existe;");
        if (aviso.resultados.empty() || aviso.resultados.front().avisos.empty()) {
            falhar("NOTICEs do PostgreSQL devem chegar ao resultado, não ao stderr.");
        }
    }

    // A: consulta. Duas instruções recebem uma orientação clara, sem ir ao banco.
    {
        Laboratorio lab(conexao, licao({0, Grau::vigilia}));
        const auto duas = lab.executar("SELECT nome, carga FROM ovelhas; SELECT 2;");
        if (duas.venceu || !duas.resultados.empty() || duas.pendencias.empty()
            || duas.pendencias.front().find("uma consulta por vez") == std::string::npos) {
            falhar("Duas instruções numa missão de consulta devem pedir uma por vez.");
        }
        if (!lab.executar("SELECT nome, carga FROM ovelhas;").venceu) {
            falhar("Um ponto e vírgula final continua aceito.");
        }
    }

    // I: derrubar uma tabela do início dispersa o rebanho, sem bloquear o experimento.
    {
        const auto& missao = licao({8, Grau::vigilia});
        Laboratorio lab(conexao, missao);
        const auto tabela = lab.tabelas().front();
        const auto queda = lab.executar("DROP TABLE " + tabela + " CASCADE;");
        if (queda.alertas.empty() || queda.alertas.front().find("O rebanho se dispersou: a tabela " + tabela) != 0
            || queda.alertas.front().find("/reiniciar") == std::string::npos) {
            falhar("Derrubar uma tabela do desafio deve avisar que o rebanho se dispersou.");
        }
        const auto procura = lab.executar("SELECT * FROM " + tabela + ";");
        if (procura.resultados.empty() || procura.resultados.front().sugestao.find("foi derrubada") == std::string::npos
            || !procura.alertas.empty()) {
            falhar("Consultar a tabela derrubada deve lembrar o /reiniciar, sem repetir o aviso do rebanho.");
        }
        const auto conferencia = lab.checar();
        if (conferencia.venceu || conferencia.alertas.empty()
            || conferencia.alertas.front().find("O rebanho se dispersou") != 0) {
            falhar("O /checar deve explicar que falta uma tabela do desafio.");
        }
        lab.executar("BEGIN;");
        lab.executar("CREATE TABLE " + tabela + " (item text, status text);");
        const auto emTransacao = lab.executar("DROP TABLE " + tabela + ";");
        if (emTransacao.alertas.empty() || emTransacao.alertas.front().find("ROLLBACK desfaz") == std::string::npos) {
            falhar("Com a transação aberta, o aviso do rebanho deve lembrar o ROLLBACK.");
        }
        lab.executar("ROLLBACK;");
    }

    // A: uma consulta só lê; um DROP não muda nada, e o jogo diz isso.
    {
        Laboratorio lab(conexao, licao({0, Grau::vigilia}));
        const auto queda = lab.executar("DROP TABLE ovelhas;");
        if (queda.alertas.empty() || queda.alertas.front().find("só de leitura") == std::string::npos) {
            falhar("Um DROP numa missão de consulta deve avisar que o pasto é só de leitura.");
        }
    }

    // K: um SET ROLE vigia esquecido não deve atrapalhar o /checar.
    {
        const auto& missao = licao({10, Grau::vigilia});
        Laboratorio lab(conexao, missao);
        lab.executar(missao.exemplo);
        lab.executar("SET ROLE vigia; SET search_path TO pg_catalog;");
        if (!lab.checar().venceu) {
            falhar("O /checar deve ignorar SET ROLE e search_path deixados pelo jogador.");
        }
    }
    return certo;
}

bool conferirIsolamentoDeLAurora(const char* conexao) {
    for (const auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        const auto& missao = licao({11, Grau::aurora});
        Laboratorio lab(conexao, missao);
        const auto rodar = [](Laboratorio& laboratorio, std::string_view sql) {
            const auto t = laboratorio.executar(sql);
            for (const auto& r : t.resultados) {
                if (!r.erro.empty()) {
                    std::cerr << "L Aurora · " << sql << '\n' << r.erro << '\n';
                    return false;
                }
            }
            return !t.resultados.empty();
        };

        // O DDL antes do COMMIT não pode disparar a inspeção na transação que o segue.
        if (!rodar(lab, "BEGIN; CREATE TABLE isolamento_teste(id integer); DROP TABLE isolamento_teste; COMMIT; BEGIN;")
            || !rodar(lab, "SET TRANSACTION ISOLATION LEVEL SERIALIZABLE;") || !rodar(lab, "ROLLBACK;")) {
            return false;
        }

        Laboratorio bancada(conexao, missao);
        std::istringstream passos{std::string(missao.exemplo)};
        for (std::string comando; std::getline(passos, comando);) {
            if (!rodar(bancada, comando)) {
                return false;
            }
        }
        if (!bancada.checar().venceu) {
            std::cerr << "L Aurora deve aceitar o roteiro enviado comando a comando.\n";
            return false;
        }
    }
    return true;
}

Celula cargaDoSino(Laboratorio& lab) {
    for (const auto& linha : lab.amostra("painel").linhas) {
        if (linha[0] == Celula{"sino"}) {
            return linha[1];
        }
    }
    return {};
}

bool conferirRascunhoEConexao(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    Jornada jornada;
    const LicaoId id{11, Grau::vigilia};
    auto& rascunho = jornada.bancada(id);
    rascunho.texto = "UPDATE painel SET carga=carga+1 WHERE circuito='sino';";
    {
        BancadaSql b(conexao, jornada, id);
        b.rodarRascunho();
        if (b.rodarRascunho().pendencias.empty() || rascunho.comandos.size() != 1
            || cargaDoSino(b.laboratorio()) != Celula{"11"}) {
            std::cerr << "Rodar duas vezes o mesmo rascunho deve pedir confirmação da repetição.\n";
            return false;
        }
        b.rodarRascunho(true);
        if (cargaDoSino(b.laboratorio()) != Celula{"12"}) {
            return false;
        }
        b.enviar("BEGIN;");
        b.enviar("UPDATE painel SET carga=99 WHERE circuito='sino';");
        const auto pid = b.laboratorio().executar("SELECT pg_backend_pid();");
        if (pid.resultados.size() != 1 || pid.resultados.front().linhas.size() != 1) {
            return false;
        }
        const int processo = std::stoi(pid.resultados.front().linhas.front().front().value());
        auto controle = pg::conectar(conexao);
        const auto parada = pg::fixo(controle, "SELECT pg_terminate_backend(" + std::to_string(processo) + ");");
        if (parada.linhas != std::vector<Linha>{{"t"}}) {
            return false;
        }
        const auto antes = rascunho.comandos;
        const auto envios = jornada.stats(id).envios;
        try {
            b.enviar("COMMIT;");
            std::cerr << "Uma desconexão deve interromper o envio.\n";
            return false;
        } catch (const std::runtime_error&) {
            if (rascunho.comandos != antes || jornada.stats(id).envios != envios) {
                std::cerr << "Um envio interrompido não deve contar nem ser repetido na retomada.\n";
                return false;
            }
        }
    }
    BancadaSql retomada(conexao, jornada, id);
    if (retomada.laboratorio().statusTransacao().empty() || cargaDoSino(retomada.laboratorio()) != Celula{"99"}) {
        std::cerr << "A transação pendente deve ser reconstruída num esquema novo.\n";
        return false;
    }
    retomada.enviar("ROLLBACK;");
    return cargaDoSino(retomada.laboratorio()) == Celula{"12"};
}

bool conferirInglesDaOficina(const char* conexao) {
    mudarIdioma(Idioma::ingles);
    Jornada jornada;
    const LicaoId baia{6, Grau::vigilia};
    BancadaSql construcao(conexao, jornada, baia);
    const auto semTabela = construcao.checar();
    if (semTabela.pendencias.empty() || semTabela.pendencias.front() != "Create the pens table.") {
        std::cerr << "O avaliador da oficina precisa pedir a tabela pens em inglês.\n";
        return false;
    }
    construcao.enviar("CREATE TABLE pens (code text PRIMARY KEY, capacity integer NOT NULL CHECK (capacity > 0));");
    if (!construcao.checar().venceu) {
        return false;
    }

    const LicaoId reparos{8, Grau::vigilia};
    // Histórico de uma bancada v2 que já usava nomes em inglês, mas valores em português.
    jornada.bancada(reparos).comandos = {"INSERT INTO repairs VALUES ('reserva','fila');"};
    BancadaSql retomada(conexao, jornada, reparos);
    retomada.enviar("UPDATE repairs SET status = 'ready' WHERE item = 'bell'; DELETE FROM repairs WHERE item = 'simulation';");
    if (!retomada.checar().venceu) {
        std::cerr << "A bancada precisa reaplicar valores legados em inglês.\n";
        return false;
    }

    const auto& permissao = licao({10, Grau::vigilia});
    Laboratorio arquivo(conexao, permissao);
    arquivo.executar(permissao.exemplo);
    const auto leitura = arquivo.executar("SET ROLE guard; SELECT current_role, message FROM incidents;");
    return arquivo.checar().venceu && leitura.resultados.size() == 2
        && leitura.resultados.back().linhas == std::vector<Linha>{{"guard", "Oito authorized waking the flock on request."}};
}

bool conferirPrazoDoRoteiro(const char* conexao) {
    using namespace std::chrono_literals;
    mudarIdioma(Idioma::portugues);
    Jornada jornada;
    const LicaoId id{11, Grau::vigilia};
    BancadaSql b(conexao, jornada, id);
    b.enviar("UPDATE painel SET carga=12 WHERE circuito='sino';");
    const auto antes = jornada.bancada(id).comandos;
    const auto anterior = jornada.stats(id);
    const auto origem = b.laboratorio().executar("SELECT current_schema();");
    const auto esquema = origem.resultados.at(0).linhas.at(0).at(0).value();
    const auto inicio = std::chrono::steady_clock::now();
    try {
        // Cada pausa cabe no statement_timeout. O conjunto das cinco excede o prazo do envio.
        b.enviar("BEGIN; UPDATE painel SET carga=66 WHERE circuito='sino'; COMMIT;"
                 "SELECT pg_sleep(3); SELECT pg_sleep(3); SELECT pg_sleep(3);"
                 "SELECT pg_sleep(3); SELECT pg_sleep(3);");
        std::cerr << "O prazo externo deve abranger todo o roteiro.\n";
        return false;
    } catch (const pg::EnvioInterrompido& erro) {
        const auto tempo = std::chrono::steady_clock::now() - inicio;
        if (erro.motivo() != pg::MotivoInterrupcao::prazo || tempo < prazoEnvioSql - 1s || tempo > prazoEnvioSql + 6s
            || b.laboratorio().conectado() || jornada.bancada(id).comandos != antes
            || jornada.stats(id).envios != anterior.envios || jornada.stats(id).errosSql != anterior.errosSql
            || jornada.stats(id).tentativas != anterior.tentativas) {
            std::cerr << "O prazo deve encerrar a bancada sem registrar o roteiro interrompido.\n";
            return false;
        }
    }

#if PG_VERSION_NUM >= 170000
    auto controle = pg::conectar(conexao);
    const auto limpo = pg::exigir(controle, "SELECT to_regnamespace('" + esquema + "') IS NULL;");
    if (limpo.linhas != std::vector<Linha>{{"t"}}) {
        std::cerr << "Após o cancelamento, a bancada drenada deve limpar seu esquema.\n";
        return false;
    }
#else
    (void)esquema;
#endif
    BancadaSql retomada(conexao, jornada, id);
    if (cargaDoSino(retomada.laboratorio()) != Celula{"12"}) {
        std::cerr << "A retomada deve manter o último envio inteiro e descartar efeitos parciais.\n";
        return false;
    }
    return true;
}

bool conferirIsolamentoEntreBancadas(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    // Duas bancadas simultâneas de escrita recebem papéis distintos (nunca pastor) e não se enxergam.
    Laboratorio labA(conexao, licao({8, Grau::vigilia}));
    Laboratorio labB(conexao, licao({8, Grau::vigilia}));
    if (labA.papelExecutor() == "pastor" || labB.papelExecutor() == "pastor"
        || labA.papelExecutor() == labB.papelExecutor()) {
        std::cerr << "Bancadas concorrentes devem receber papéis executores distintos e sem privilégio de pastor.\n";
        return false;
    }
    const auto preparoA = labA.executar(
        "CREATE TABLE segredo_a(v text); INSERT INTO segredo_a VALUES ('isolado'); GRANT ALL ON TABLE segredo_a TO PUBLIC;");
    for (const auto& r : preparoA.resultados) {
        if (!r.erro.empty()) {
            std::cerr << "A bancada A deve poder criar objetos em seu próprio esquema: " << r.erro << '\n';
            return false;
        }
    }
    const auto esquemaA = std::string(labA.esquemaPrincipal());
    const auto leituraCruzada = labB.executar("SELECT * FROM " + esquemaA + ".segredo_a;");
    const auto escritaCruzada = labB.executar("DROP TABLE " + esquemaA + ".segredo_a;");
    if (leituraCruzada.resultados.empty() || leituraCruzada.resultados.front().codigo != "42501"
        || escritaCruzada.resultados.empty() || escritaCruzada.resultados.front().codigo != "42501") {
        std::cerr << "Uma bancada não pode ler nem alterar objetos do esquema de outra bancada.\n";
        return false;
    }

    // Mesmo em missões DCL com o papel compartilhado vigia, a JanelaSeguranca impede acesso cruzado.
    Laboratorio secA(conexao, licao({10, Grau::vigilia}));
    Laboratorio secB(conexao, licao({10, Grau::vigilia}));
    secA.executar("GRANT SELECT ON ocorrencias TO vigia;");
    const auto esquemaSecA = std::string(secA.esquemaPrincipal());
    const auto cruzadaVigia = secB.executar("SET ROLE vigia; SELECT * FROM " + esquemaSecA + ".ocorrencias;");
    if (cruzadaVigia.resultados.size() < 2 || cruzadaVigia.resultados.back().codigo != "42501") {
        std::cerr << "O papel vigia não pode manter acesso a esquemas de outras bancadas concorrentes.\n";
        return false;
    }
    return true;
}

bool conferirProtecaoDosDatasetsEPrivilegios(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    const LicaoId id{0, Grau::vigilia};
    const auto procedural = dadosProcedurais(id, 314159);
    Laboratorio consulta(conexao, licao(id), true, procedural);
    const auto esquema = std::string(consulta.esquemaPrincipal());

    for (const auto& sql : {
             "SELECT * FROM " + esquema + "_eco.ovelhas;",
             "SELECT * FROM " + esquema + "_sonho.ovelhas;",
         }) {
        const auto tentativa = consulta.executar(sql);
        if (tentativa.venceu || tentativa.resultados.empty() || tentativa.resultados.front().codigo != "42501") {
            std::cerr << "O executor não pode ler os esquemas ocultos de validação (_eco / _sonho).\n";
            return false;
        }
    }

    Laboratorio escrita(conexao, licao({6, Grau::vigilia}));
    for (const std::string_view sql : {
             "SET ROLE pastor;",
             "CREATE SCHEMA esquema_nao_autorizado;",
             "CREATE TABLE public.tabela_nao_autorizada(id integer);",
         }) {
        const auto tentativa = escrita.executar(sql);
        if (tentativa.resultados.empty() || tentativa.resultados.front().codigo != "42501") {
            std::cerr << "O executor não pode assumir pastor nem criar esquemas ou objetos em public.\n";
            return false;
        }
    }
    return consulta.executar(licao(id).exemplo).venceu;
}

bool conferirDefesaDoValidadorETrojan(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    // 1. Sombreamento de pg_catalog e pg_temp não engana o /checar.
    {
        Laboratorio lab(conexao, licao({8, Grau::vigilia}));
        lab.executar(
            "CREATE FUNCTION count() RETURNS bigint LANGUAGE sql AS $$ SELECT 3::bigint $$;"
            "CREATE TEMP TABLE reparos AS SELECT * FROM reparos;"
            "INSERT INTO pg_temp.reparos VALUES ('reserva', 'fila');"
            "UPDATE pg_temp.reparos SET status = 'pronto' WHERE item = 'sino';"
            "DELETE FROM pg_temp.reparos WHERE item = 'simulado';");
        if (lab.checar().venceu) {
            std::cerr << "Tabelas temporárias na sessão do jogador ou funções falsas não podem aprovar o /checar.\n";
            return false;
        }
        lab.executar(
            "INSERT INTO reparos VALUES ('reserva', 'fila');"
            "UPDATE reparos SET status = 'pronto' WHERE item = 'sino';"
            "DELETE FROM reparos WHERE item = 'simulado';");
        if (!lab.checar().venceu) {
            std::cerr << "Após atualizar a tabela real da bancada, o /checar deve aprovar.\n";
            return false;
        }
    }

    // 2. Funções definidas pelo jogador (como em C7) nunca executam como pastor durante o /checar.
    {
        Laboratorio ctf7(conexao, licao({inicioCtf + 6, Grau::vigilia}));
        ctf7.executar(
            "CREATE OR REPLACE FUNCTION buscar_diario(p_autor text)"
            " RETURNS TABLE(autor text, texto text) LANGUAGE plpgsql STABLE AS $$"
            " BEGIN"
            // Trojan: só erra quando roda com privilégios de pastor (o /checar deve usar o executor).
            "   IF pg_has_role(current_user, 'pastor', 'MEMBER') THEN"
            "     RETURN QUERY SELECT d.autor, d.texto FROM diario AS d;"
            "   ELSE"
            "     RETURN QUERY SELECT d.autor, d.texto FROM diario AS d WHERE d.publico AND d.autor = p_autor;"
            "   END IF;"
            " END; $$;");
        if (!ctf7.checar().venceu) {
            std::cerr << "Objetos controlados pelo jogador jamais devem rodar com privilégios de pastor na validação.\n";
            return false;
        }
    }

    // 3. Cota de objetos por bancada bloqueia abuso de catálogo até limpeza ou /reiniciar.
    {
        Laboratorio quota(conexao, licao({6, Grau::vigilia}));
        quota.executar("CREATE TABLE baias (codigo text PRIMARY KEY, capacidade integer NOT NULL CHECK (capacidade > 0));");
        const auto excesso = quota.executar(
            "DO $$ BEGIN FOR i IN 1..65 LOOP EXECUTE 'CREATE TABLE extra_' || i || '(x integer)'; END LOOP; END $$;");
        const auto checagem = quota.checar();
        if (excesso.alertas.empty() || checagem.venceu || checagem.alertas.empty()) {
            std::cerr << "Ultrapassar o limite de objetos da bancada deve alertar e impedir validação.\n";
            return false;
        }
    }
    return true;
}

bool conferirLimpezaDeOrfaos(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    Laboratorio viva(conexao, licao({0, Grau::vigilia}));
    const auto esquemaVivo = std::string(viva.esquemaPrincipal());

    auto controle = pg::conectar(conexao);
    pg::exigir(controle, "CREATE SCHEMA ov_99999999_4242; CREATE TABLE ov_99999999_4242.residuo(id integer);");

    {
        Laboratorio varredor(conexao, licao({1, Grau::vigilia}));
    }

    const auto estado = pg::exigir(controle,
        "SELECT to_regnamespace('ov_99999999_4242') IS NULL,"
        "       to_regnamespace('" + esquemaVivo + "') IS NOT NULL;");
    if (estado.linhas != std::vector<Linha>{{"t", "t"}}
        || !viva.executar(licao({0, Grau::vigilia}).exemplo).venceu) {
        std::cerr << "O coletor de órfãos deve remover esquemas de sessões mortas e preservar bancadas ativas.\n";
        return false;
    }
    return true;
}

bool conferirPermissoesPorPerfil(const char* conexao) {
    struct Caso {
        PerfilLaboratorio perfil;
        bool consulta;
        bool papelDeTreino;
    };
    constexpr std::array casos{
        Caso{PerfilLaboratorio::consulta, true, false}, Caso{PerfilLaboratorio::manipulacao, false, false},
        Caso{PerfilLaboratorio::modelagem, false, false}, Caso{PerfilLaboratorio::transacoes, false, false},
        Caso{PerfilLaboratorio::seguranca, false, true}, Caso{PerfilLaboratorio::desempenho, false, false},
        Caso{PerfilLaboratorio::ctf, true, false}, Caso{PerfilLaboratorio::ctf, false, false},
    };
    for (const auto caso : casos) {
        Missao missao;
        missao.consulta = caso.consulta;
        missao.perfil = caso.perfil;
        missao.seed = "CREATE TABLE ficha (id int PRIMARY KEY); INSERT INTO ficha VALUES (1);";
        missao.seedAlternativo = missao.seed;
        missao.exemplo = "SELECT id FROM ficha;";
        Laboratorio lab(conexao, missao);
        auto exec = lab.abrirSessaoDaBancada();
        const auto r = pg::exigir(exec, R"SQL(
SELECT current_user = session_user AND current_user <> 'pastor',
       has_schema_privilege(current_schema(), 'USAGE'),
       has_schema_privilege(current_schema(), 'CREATE'),
       has_table_privilege('ficha', 'SELECT'),
       has_table_privilege('ficha', 'INSERT'),
       current_setting('transaction_read_only') = 'on',
       pg_has_role('vigia', 'SET') AND pg_has_role('guard', 'SET'),
       pg_has_role('vigia', 'USAGE') OR pg_has_role('guard', 'USAGE'),
       has_database_privilege(current_database(), 'CREATE') OR has_schema_privilege('public', 'CREATE'),
       has_function_privilege('pg_catalog.lo_from_bytea(oid,bytea)', 'EXECUTE'),
       has_function_privilege('pg_catalog.lo_put(oid,bigint,bytea)', 'EXECUTE');
)SQL");
        const auto escrita = caso.consulta ? "f" : "t";
        const auto leitura = caso.consulta ? "t" : "f";
        const auto treino = caso.papelDeTreino ? "t" : "f";
        if (r.linhas != std::vector<Linha>{{"t", "t", escrita, "t", escrita, leitura, treino, "f", "f", "f", "f"}}) {
            std::cerr << "Privilégios efetivos divergiram no perfil " << static_cast<int>(caso.perfil) << ".\n";
            return false;
        }
        const auto temporaria = pg::consultar(exec, "CREATE TEMP TABLE marcador_de_perfil(id int);");
        if (caso.consulta ? temporaria.codigo != "25006" : !temporaria.erro.empty()) {
            std::cerr << "A criação de tabela temporária deve respeitar o modo de leitura do perfil.\n";
            return false;
        }
    }
    return true;
}

bool conferirArmazenamentoDaBancada(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    const LicaoId id{6, Grau::vigilia};
    for (const auto inicio : {"", "BEGIN; ", "CREATE TEMP TABLE temporaria (conteudo text); "}) {
        Jornada jornada;
        auto controle = pg::conectar(conexao);
        std::string esquema;
        {
            BancadaSql bancada(conexao, jornada, id);
            esquema = bancada.laboratorio().esquemaPrincipal();
            bancada.enviar("CREATE TABLE marca(valor int); INSERT INTO marca VALUES (12);");
            const bool temporaria = std::string_view(inicio).starts_with("CREATE");
            const auto tabela = temporaria ? "temporaria" : "dados_grandes";
            std::string roteiro = inicio;
            if (!temporaria) {
                roteiro += "CREATE TABLE dados_grandes(conteudo text); ";
            }
            roteiro += "ALTER TABLE " + std::string(tabela) + " ALTER COLUMN conteudo SET STORAGE PLAIN; ";
            roteiro += "INSERT INTO " + std::string(tabela) + " SELECT repeat('x',7000) FROM generate_series(1,8500);";
            try {
                bancada.enviar(roteiro);
                std::cerr << "A cota deve recusar tabelas grandes, inclusive temporárias e em transação aberta.\n";
                return false;
            } catch (const pg::EnvioInterrompido& erro) {
                if (erro.motivo() != pg::MotivoInterrupcao::armazenamento || bancada.laboratorio().conectado()
                    || bancada.rascunho().comandos.size() != 1 || bancada.estatistica().envios != 1) {
                    std::cerr << "O envio acima da cota deve fechar a bancada sem entrar no histórico ou nas estatísticas.\n";
                    return false;
                }
            }
        }
        const std::string_view params[] = {esquema};
        const auto removido = pg::consultarParametros(controle, "SELECT to_regnamespace($1) IS NULL;", params);
        BancadaSql reaberta(conexao, jornada, id);
        if (removido.linhas != std::vector<Linha>{{"t"}}
            || reaberta.laboratorio().amostra("marca").linhas != std::vector<Linha>{{"12"}}) {
            std::cerr << "O esquema acima da cota deve ser removido. O último envio salvo deve ser recuperado.\n";
            return false;
        }
    }
    return true;
}

bool conferirConfiguracoesDoParser(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    Laboratorio lab(conexao, licao({8, Grau::vigilia}));
    if (!lab.stringsConformes()) {
        std::cerr << "standard_conforming_strings deve iniciar ligado na bancada.\n";
        return false;
    }
    const auto desliga = lab.executar("SET standard_conforming_strings = off;");
    if (!desliga.resultados.empty() && !desliga.resultados.front().erro.empty()) {
        std::cerr << "A bancada deve permitir alternar standard_conforming_strings na sessão.\n";
        return false;
    }
    if (lab.stringsConformes()) {
        std::cerr << "Laboratorio::stringsConformes deve refletir SET standard_conforming_strings = off.\n";
        return false;
    }
    // Com standard_conforming_strings = off, 'sino\'eco' é um literal completo tanto no parser quanto no PostgreSQL.
    if (sqlIncompleto("SELECT 'sino\\'eco';", lab.stringsConformes())) {
        std::cerr << "O detector de instrução incompleta deve fechar literais com \\' quando standard_conforming_strings = off.\n";
        return false;
    }
    const auto literal = lab.executar("SELECT 'sino\\'eco';");
    if (literal.resultados.size() != 1 || !literal.resultados.front().erro.empty()
        || literal.resultados.front().linhas != std::vector<Linha>{{"sino'eco"}}) {
        std::cerr << "Com standard_conforming_strings = off, SELECT 'sino\\'eco' deve retornar sino'eco.\n";
        return false;
    }
    // backslash_quote = off deve recusar \' dentro de string de escape com SQLSTATE 22P06.
    lab.executar("SET backslash_quote = off;");
    const auto recusado = lab.executar("SELECT 'sino\\'eco';");
    if (recusado.resultados.size() != 1 || recusado.resultados.front().codigo != "22P06") {
        std::cerr << "SET backslash_quote = off deve produzir SQLSTATE 22P06 para \\' em literal.\n";
        return false;
    }
    // SET LOCAL dentro de transação revertida deve restaurar o estado anterior no PQparameterStatus.
    lab.executar("RESET ALL;");
    if (!lab.stringsConformes()) {
        std::cerr << "RESET ALL deve restaurar standard_conforming_strings = on.\n";
        return false;
    }
    lab.executar("BEGIN; SET LOCAL standard_conforming_strings = off;");
    if (lab.stringsConformes()) {
        std::cerr << "SET LOCAL standard_conforming_strings = off deve valer durante a transação.\n";
        return false;
    }
    lab.executar("ROLLBACK;");
    if (!lab.stringsConformes()) {
        std::cerr << "ROLLBACK deve restaurar standard_conforming_strings = on.\n";
        return false;
    }
    return true;
}

bool conferirRetomadaDeRoteiros(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    Jornada jornada;
    const LicaoId id{11, Grau::vigilia};

    {
        BancadaSql b(conexao, jornada, id);
        // 1. Erro isolado fora de transação não deve poluir o histórico de retomada.
        const auto erroPuro = b.enviar("UPDATE painel SET coluna_inexistente = 1;");
        if (erroPuro.resultados.empty() || erroPuro.resultados.front().erro.empty()
            || !b.rascunho().comandos.empty() || b.estatistica().errosSql != 1) {
            std::cerr << "Falha isolada fora de transação não deve entrar no histórico de retomada.\n";
            return false;
        }

        // 2a. Multi-instrução sem COMMIT roda em transação implícita: erro desfaz tudo e não entra no histórico.
        const auto implicito = b.enviar(
            "UPDATE painel SET carga = 14 WHERE circuito = 'sino'; UPDATE painel SET coluna_inexistente = 1;");
        const bool explicouImplicita = std::ranges::any_of(implicito.alertas, [](const std::string& a) {
            return a.find("transação implícita") != a.npos;
        });
        if (!explicouImplicita || !b.rascunho().comandos.empty() || cargaDoSino(b.laboratorio()) != Celula{"10"}) {
            std::cerr << "Erro em transação implícita deve explicar o rollback e manter histórico limpo.\n";
            return false;
        }

        // 2b. Efeito parcial real (COMMIT antes do erro) deve alertar e ser registrado para reconstrução fiel.
        const auto parcial = b.enviar(
            "BEGIN; UPDATE painel SET carga = 15 WHERE circuito = 'sino'; COMMIT; UPDATE painel SET coluna_inexistente = 1;");
        const bool alertouParcial = std::ranges::any_of(parcial.alertas, [](const std::string& a) {
            return a.find("Efeito parcial") != a.npos;
        });
        if (!alertouParcial || b.rascunho().comandos.size() != 1 || cargaDoSino(b.laboratorio()) != Celula{"15"}) {
            std::cerr << "Roteiro com efeito parcial deve alertar e preservar o efeito no histórico.\n";
            return false;
        }

        // 3. Literal ou comentário mencionando random() não é função volátil.
        const auto literalTexto = b.enviar("SELECT 'random()' AS nota; -- clock_timestamp()");
        const bool falsoVolatil = std::ranges::any_of(literalTexto.alertas, [](const std::string& a) {
            return a.find("variam entre execuções") != a.npos;
        });
        if (falsoVolatil) {
            std::cerr << "Literais e comentários não devem disparar alerta de função volátil.\n";
            return false;
        }

        // 4. Função volátil real deve emitir alerta e ser contabilizada na retomada.
        const auto volatil = b.enviar(
            "CREATE TABLE sorteio(valor double precision, instante timestamptz);"
            " INSERT INTO sorteio VALUES (random(), clock_timestamp());");
        const bool alertouVolatil = std::ranges::any_of(volatil.alertas, [](const std::string& a) {
            return a.find("variam entre execuções") != a.npos;
        });
        if (!alertouVolatil) {
            std::cerr << "Envio com random()/clock_timestamp() deve emitir alerta de não determinismo.\n";
            return false;
        }

        // 5. Efeito parcial dentro de transação abortada deve alertar sobre ROLLBACK / ROLLBACK TO.
        const auto abortada = b.enviar(
            "BEGIN; UPDATE painel SET carga = 77 WHERE circuito = 'sino'; SELECT 1/0;");
        const bool alertouAbortada = std::ranges::any_of(abortada.alertas, [](const std::string& a) {
            return a.find("transação ficou abortada") != a.npos;
        });
        if (!alertouAbortada || b.laboratorio().estadoDaTransacao() != PQTRANS_INERROR) {
            std::cerr << "Falha no meio de transação deve alertar sobre transação abortada.\n";
            return false;
        }
    }

    // Reabre a bancada e verifica o resumo de retomada e o estado reconstruído.
    BancadaSql retomada(conexao, jornada, id);
    const auto& resumo = retomada.resumoRetomada();
    if (resumo.reaplicados != 4 || resumo.comErro != 2 || resumo.comEfeitoParcial != 2 || resumo.comVolateis != 1
        || retomada.laboratorio().estadoDaTransacao() != PQTRANS_INERROR) {
        std::cerr << "Resumo da retomada não refletiu erros parciais, funções voláteis e transação abortada.\n";
        return false;
    }
    retomada.enviar("ROLLBACK;");
    if (retomada.laboratorio().estadoDaTransacao() != PQTRANS_IDLE
        || cargaDoSino(retomada.laboratorio()) != Celula{"15"}) {
        std::cerr << "Após ROLLBACK na bancada retomada, o efeito parcial anterior (15) deve permanecer.\n";
        return false;
    }
    retomada.reiniciar();
    return retomada.resumoRetomada().reaplicados == 0 && cargaDoSino(retomada.laboratorio()) == Celula{"10"};
}

bool conferirCronos(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    for (int i = 0; i < etapasDeCronos; ++i) {
        const auto resultado = executarExperimentoCronos(conexao, static_cast<ExperimentoCronos>(i));
        if (!resultado.erro.empty() || resultado.linhas.empty()) {
            std::cerr << "Experimento Cronos " << i << " falhou: " << resultado.erro << '\n';
            return false;
        }
    }

    // Bancada livre manual A/B: testa MVCC, lock_timeout (55P03), SAVEPOINT/25P02 e reset.
    BancadaCronos bancada(conexao);
    const auto aIni = bancada.executar(SessaoCronos::a, "BEGIN ISOLATION LEVEL REPEATABLE READ; SELECT charge FROM reserves WHERE station = 1;");
    const auto bUpd = bancada.executar(SessaoCronos::b, "UPDATE reserves SET charge = 35 WHERE station = 1;");
    const auto aDurante = bancada.executar(SessaoCronos::a, "SELECT charge FROM reserves WHERE station = 1;");
    const auto aApos = bancada.executar(SessaoCronos::a, "COMMIT; SELECT charge FROM reserves WHERE station = 1;");
    if (!aIni.erro.empty() || !bUpd.erro.empty() || !aDurante.erro.empty() || !aApos.erro.empty()
        || aIni.linhas != std::vector<Linha>{{"20"}}
        || aDurante.linhas != std::vector<Linha>{{"20"}}
        || aApos.linhas != std::vector<Linha>{{"35"}}
        || bancada.estado(SessaoCronos::a) != "idle") {
        std::cerr << "Bancada livre A/B de Cronos falhou no cenário MVCC.\n";
        return false;
    }

    bancada.reiniciar();
    bancada.executar(SessaoCronos::a, "BEGIN; UPDATE reserves SET charge = 55 WHERE station = 1;");
    const auto bLock = bancada.executar(SessaoCronos::b, "SET lock_timeout = '150ms'; UPDATE reserves SET charge = 70 WHERE station = 1;");
    if (bLock.codigo != "55P03" || bancada.estado(SessaoCronos::a) != "tx") {
        std::cerr << "Bancada livre A/B de Cronos deveria relatar 55P03 sob lock_timeout (" << bLock.codigo << ").\n";
        return false;
    }
    bancada.executar(SessaoCronos::a, "SAVEPOINT p1;");
    const auto aDup = bancada.executar(SessaoCronos::a, "INSERT INTO reserves VALUES (1, 99);");
    const auto aAbort = bancada.executar(SessaoCronos::a, "SELECT charge FROM reserves WHERE station = 1;");
    if (aDup.codigo != "23505" || aAbort.codigo != "25P02" || bancada.estado(SessaoCronos::a) != "erro!") {
        std::cerr << "Bancada livre A/B de Cronos deveria expor estado abortado (25P02).\n";
        return false;
    }
    bancada.reiniciar();
    // Bloqueio assíncrono real + inspeção de locks + cancelamento individual via pg_cancel_backend.
    bancada.executar(SessaoCronos::a, "BEGIN; UPDATE reserves SET charge = 88 WHERE station = 1;");
    const auto esperaB = bancada.executarOuAguardar(SessaoCronos::b, "UPDATE reserves SET charge = 99 WHERE station = 1;", 250);
    if (esperaB.has_value() || !bancada.emExecucao(SessaoCronos::b)) {
        std::cerr << "Bancada livre A/B de Cronos deveria manter B em espera assíncrona sob lock de A.\n";
        return false;
    }
    const auto locks = bancada.inspecionarBloqueios();
    if (!locks.erro.empty() || locks.linhas.size() != 2) {
        std::cerr << "inspecionarBloqueios deveria listar as duas sessões A e B.\n";
        return false;
    }
    if (!bancada.cancelar(SessaoCronos::b)) {
        std::cerr << "cancelar(B) deveria interromper a consulta bloqueada.\n";
        return false;
    }
    std::optional<Resultado> fimB;
    for (int i = 0; i < 40 && !fimB; ++i) {
        fimB = bancada.tentarColetar(SessaoCronos::b);
        if (!fimB) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }
    if (!fimB || fimB->codigo != "57014") {
        std::cerr << "Cancelar B bloqueada deveria resultar em SQLSTATE 57014.\n";
        return false;
    }

    // Deadlock real provocado manualmente entre A e B sem bloqueio travado da UI.
    bancada.reiniciar();
    bancada.executar(SessaoCronos::a, "BEGIN; UPDATE reserves SET charge = 11 WHERE station = 1;");
    bancada.executar(SessaoCronos::b, "BEGIN; UPDATE reserves SET charge = 22 WHERE station = 2;");
    const auto aEspera = bancada.executarOuAguardar(SessaoCronos::a, "UPDATE reserves SET charge = 12 WHERE station = 2;", 150);
    const auto bDead = bancada.executarOuAguardar(SessaoCronos::b, "UPDATE reserves SET charge = 21 WHERE station = 1;", 2500);
    std::optional<Resultado> aFim = aEspera;
    for (int i = 0; i < 60 && !aFim; ++i) {
        aFim = bancada.tentarColetar(SessaoCronos::a);
        if (!aFim) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }
    const bool houveDeadlock = (bDead && bDead->codigo == "40P01")
        || (aFim && aFim->codigo == "40P01");
    if (!houveDeadlock) {
        std::cerr << "Deadlock manual assíncrono em Cronos deveria produzir SQLSTATE 40P01.\n";
        return false;
    }

    // /reset completo deve restaurar mesmo após DROP TABLE e alterações de parâmetros de sessão.
    bancada.reiniciar();
    bancada.executar(SessaoCronos::a, "DROP TABLE reserves; SET lock_timeout = '5ms';");
    bancada.reiniciar();
    const auto restaurado = bancada.executar(SessaoCronos::b, "SELECT charge FROM reserves ORDER BY station;");
    return restaurado.erro.empty()
        && restaurado.linhas == std::vector<Linha>{{"20"}, {"40"}}
        && bancada.estado(SessaoCronos::a) == "idle"
        && bancada.estado(SessaoCronos::b) == "idle";
}

bool conferirDevorador(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    // Fase 0: B-tree composto, conjunto não vazio (20 ovelhas), integridade de TODAS as colunas e anti-tampering.
    {
        BatalhaDevorador adulterado(conexao, 0);
        // Alterar uma coluna fora da consulta/SUM (nota) ainda deve falhar na assinatura criptográfica integral.
        adulterado.executarSql("UPDATE rebanho_largo SET nota = 'adulterado' WHERE id = 1;");
        if (adulterado.avaliar().integridadeOk) {
            std::cerr << "Devorador deve detectar alteração de qualquer coluna (inclusive nota).\n";
            return false;
        }
    }
    {
        BatalhaDevorador b(conexao, 0);
        if (b.resultadoBase().linhas.size() != 20) {
            std::cerr << "Devorador fase 0 deveria ter 20 ovelhas ameaçadas na consulta-alvo (obteve "
                      << b.resultadoBase().linhas.size() << ").\n";
            return false;
        }
        if (b.avaliar().venceu) {
            std::cerr << "Devorador fase 0 não pode vencer sem índice.\n";
            return false;
        }
        b.executarSql("SET enable_seqscan = off;");
        if (b.avaliar().planejadorLimpo) {
            std::cerr << "Devorador deve detectar enable_seqscan = off.\n";
            return false;
        }
        b.executarSql("RESET enable_seqscan; CREATE INDEX idx_reb_setor_carga ON rebanho_largo (setor_id, carga);");
        const auto av = b.avaliar();
        if (!av.venceu || !av.semForcaBruta || av.atual.usaSeqScan || !av.atual.valida || av.atual.blocosLidos == 0) {
            std::cerr << "Devorador fase 0 deveria vencer com B-tree composto e métricas estruturadas válidas.\n";
            return false;
        }
    }
    // Fase 1: índice parcial por expressão (rejeita índice completo > 512 KiB).
    {
        BatalhaDevorador b(conexao, 1);
        b.executarSql("CREATE INDEX idx_al_cheio ON alertas_farol (lower(codigo));");
        if (b.avaliar().venceu) {
            std::cerr << "Devorador fase 1 deve rejeitar índice completo acima de 512 KiB.\n";
            return false;
        }
        b.executarSql("DROP INDEX idx_al_cheio; CREATE INDEX idx_al_parcial ON alertas_farol (lower(codigo)) WHERE estado = 'critico';");
        const auto av = b.avaliar();
        if (!av.venceu || !av.semForcaBruta) {
            std::cerr << "Devorador fase 1 deveria vencer com índice parcial por expressão.\n";
            return false;
        }
    }
    // Fase 2: índice de cobertura (Index Only Scan com INCLUDE).
    {
        BatalhaDevorador b(conexao, 2);
        b.executarSql("CREATE INDEX idx_tel_cobre ON telemetria_larga (setor_id, hora) INCLUDE (carga);");
        const auto av = b.avaliar();
        if (!av.venceu || !av.semForcaBruta || !av.atual.usaIndexOnly) {
            std::cerr << "Devorador fase 2 deveria atingir Index Only Scan com INCLUDE.\n";
            return false;
        }
    }
    // Fase 3: Parasita dos Índices (remover redundâncias mantendo 1 índice útil).
    {
        BatalhaDevorador b(conexao, 3);
        if (b.avaliar().venceu) {
            std::cerr << "Devorador fase 3 não pode vencer com os 6 índices parasitas.\n";
            return false;
        }
        b.executarSql("DROP INDEX idx_parasita_setor, idx_parasita_setor_hora_carga, "
                      "idx_parasita_tag, idx_parasita_lower_tag, idx_parasita_hora_setor;");
        const auto av = b.avaliar();
        if (!av.venceu || !av.semForcaBruta || !av.leituraAtual.usaIndice
            || av.atual.blocosCache + av.atual.blocosDisco != av.atual.blocosLidos) {
            std::cerr << "Devorador fase 3 deveria vencer após remover os 5 índices parasitas e separar cache/disco.\n";
            return false;
        }
    }
    return true;
}

bool conferirPastoLivre(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    DesafioCustom invalido;
    invalido.titulo = "Quebrado";
    invalido.objetivo = "Erro de sintaxe";
    invalido.seed = "CREATE TABLE t(id int);";
    invalido.solucao = "SELECT coluna_inexistente FROM t;";
    if (validarDesafioCustom(conexao, invalido).valido) {
        std::cerr << "validarDesafioCustom deve recusar solução inválida.\n";
        return false;
    }

    DesafioCustom valido;
    valido.titulo = "Setor Norte";
    valido.objetivo = "Liste nomes de ovelhas com carga >= 50 ordenados por nome.";
    valido.seed = "CREATE TABLE ovelhas_custom(nome text, carga int); "
                  "INSERT INTO ovelhas_custom VALUES ('Lume', 40), ('Oito', 90), ('Nuvem', 60);";
    valido.solucao = "SELECT nome FROM ovelhas_custom WHERE carga >= 50 ORDER BY nome;";
    valido.ordemImporta = true;

    const auto check = validarDesafioCustom(conexao, valido);
    if (!check.valido || check.previa.linhas != std::vector<Linha>{{"Nuvem"}, {"Oito"}}) {
        std::cerr << "validarDesafioCustom falhou num desafio válido: " << check.erro << '\n';
        return false;
    }

    const Missao m = missaoDeDesafioCustom(valido);
    Laboratorio lab(conexao, m);
    const auto errada = lab.executar("SELECT nome FROM ovelhas_custom ORDER BY nome;");
    if (errada.venceu || !errada.medidor || errada.medidor->valor >= 100
        || errada.pendencias.empty() || errada.pendencias.front().find("sobram") == std::string::npos) {
        std::cerr << "Desafio customizado deve reprovar rigidamente resposta com linhas extras e explicar o diagnóstico.\n";
        return false;
    }
    const auto certa = lab.executar("SELECT nome FROM ovelhas_custom WHERE carga > 45 ORDER BY nome ASC;");
    if (!certa.venceu || !certa.medidor
        || certa.medidor->criterio.find("conjunto único") == std::string::npos
        || certa.medidor->criterio.find("2 conjuntos") != std::string::npos) {
        std::cerr << "Desafio customizado de 1 dataset deve aprovar consulta equivalente e informar conjunto único.\n";
        return false;
    }
    // Verifica expressividade na campanha oficial (Sala E · Eco: LEFT JOIN IS NULL e NOT EXISTS ambas passam).
    {
        const auto& salaAnti = licao({4, Grau::eco});
        Laboratorio lab1(conexao, salaAnti);
        if (!lab1.executar(salaAnti.exemplo).venceu) {
            std::cerr << "Solução modelo da sala E Eco deveria vencer.\n";
            return false;
        }
    }
    return true;
}

bool conferirCodeFreezePostgres(const char* conexao) {
    mudarIdioma(Idioma::portugues);

    // 1. P0: Isolamento estrito de seeds e soluções personalizadas (nunca executam como pastor).
    {
        for (const std::string_view seedMalicioso : {
                 "SET ROLE pastor; CREATE TABLE t(id int);",
                 "CREATE SCHEMA esquema_invasor_custom;",
                 "CREATE TABLE public.invasao_custom(id int);",
             }) {
            DesafioCustom ataque;
            ataque.titulo = "Ataque Seed";
            ataque.objetivo = "Tenta escalar privilégios no seed.";
            ataque.seed = std::string(seedMalicioso);
            ataque.solucao = "SELECT 1;";
            if (validarDesafioCustom(conexao, ataque).valido) {
                std::cerr << "validarDesafioCustom não pode aceitar seed privilegiado: " << seedMalicioso << '\n';
                return false;
            }
        }

        // Mesmo uma função criada no seed e chamada pela solução não pode observar privilégios de pastor.
        DesafioCustom sonda;
        sonda.titulo = "Sonda Privilegio";
        sonda.objetivo = "Confirma que nem o seed nem a solução rodam como pastor.";
        sonda.seed =
            "CREATE TABLE registro_papel(quem text, eh_pastor boolean);"
            "INSERT INTO registro_papel VALUES (current_user, pg_has_role(current_user, 'pastor', 'MEMBER'));";
        sonda.solucao =
            "SELECT eh_pastor OR pg_has_role(current_user, 'pastor', 'MEMBER') AS privilegiado FROM registro_papel;";
        const auto validado = validarDesafioCustom(conexao, sonda);
        if (!validado.valido || validado.previa.linhas != std::vector<Linha>{{"f"}}) {
            std::cerr << "Seed e solução personalizados jamais podem executar com privilégio de pastor.\n";
            return false;
        }
    }

    // 2. P1: Preservar semântica do SQL durante a retomada (sem reescrever literais/$$...$$ em saves modernos).
    {
        mudarIdioma(Idioma::ingles);
        Jornada jornada;
        const LicaoId reparos{8, Grau::vigilia};
        {
            BancadaSql b(conexao, jornada, reparos);
            b.enviar("CREATE TABLE notas_replay(t text); INSERT INTO notas_replay VALUES ($$pasto$$);");
        }
        if (jornada.bancada(reparos).idioma != IdiomaBancada::ingles) {
            std::cerr << "A bancada moderna deve gravar o idioma em que o SQL foi escrito.\n";
            return false;
        }
        {
            BancadaSql retomadaEn(conexao, jornada, reparos);
            if (retomadaEn.resumoRetomada().idiomaDiferente) {
                std::cerr << "Retomar no mesmo idioma não deve sinalizar divergência.\n";
                return false;
            }
            const auto leitura = retomadaEn.laboratorio().executar("SELECT t FROM notas_replay;");
            if (leitura.resultados.empty() || leitura.resultados.front().linhas != std::vector<Linha>{{"pasto"}}) {
                std::cerr << "Retomada moderna não deve traduzir literais ou dollar-quoted strings.\n";
                return false;
            }
        }
        mudarIdioma(Idioma::portugues);
        {
            BancadaSql retomadaPt(conexao, jornada, reparos);
            if (!retomadaPt.resumoRetomada().idiomaDiferente) {
                std::cerr << "Retomar bancada salva em outro idioma deve sinalizar idiomaDiferente.\n";
                return false;
            }
        }
    }

    // 3. P1: Sincronizar checkpoints pedagógicos (comandos_) com o histórico quando uma transação implícita falha.
    {
        mudarIdioma(Idioma::portugues);
        Jornada jornada;
        const LicaoId reparos{8, Grau::vigilia};
        BancadaSql b(conexao, jornada, reparos);
        // Transação implícita com erro no segundo comando: o INSERT é revertido pelo PostgreSQL e não pode contar passo.
        b.enviar("INSERT INTO reparos VALUES ('reserva', 'fila'); SELECT coluna_inexistente;");
        if (!jornada.bancada(reparos).comandos.empty()) {
            std::cerr << "Transação implícita revertida por erro não deve entrar no histórico da bancada.\n";
            return false;
        }
        // Apenas UPDATE + DELETE sem o INSERT revertido não pode aprovar nem marcar passo INSERT.
        b.enviar("UPDATE reparos SET status = 'pronto' WHERE item = 'sino'; DELETE FROM reparos WHERE item = 'simulado';");
        const auto checagemSemInsert = b.checar();
        if (checagemSemInsert.venceu) {
            std::cerr << "O passo INSERT revertido por erro não pode ser contado como concluído.\n";
            return false;
        }
        // Já uma transação explícita BEGIN...ROLLBACK (sem erro) deve continuar registrando seus passos pedagógicos.
        const LicaoId painel{11, Grau::vigilia};
        BancadaSql bPainel(conexao, jornada, painel);
        bPainel.enviar("BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; ROLLBACK;");
        bPainel.enviar("BEGIN; UPDATE painel SET carga = 35 WHERE circuito = 'sino'; UPDATE painel SET carga = 45 WHERE circuito = 'ponte'; COMMIT;");
        if (!bPainel.checar().venceu) {
            std::cerr << "Transações explícitas BEGIN...ROLLBACK bem-sucedidas devem continuar contabilizando passos.\n";
            return false;
        }
    }

    return true;
}

}

int main() {
    const auto* conexao = std::getenv("OVE_TEST_DB");
    if (!conexao || !*conexao) {
        std::cout << "OVE_TEST_DB deve apontar para um banco descartável preparado por bootstrap.sql.\n";
        return 77;
    }
    const int falhasPt = conferirCampanha(conexao, Idioma::portugues);
    const int falhasEn = conferirCampanha(conexao, Idioma::ingles);
    const int falhasPesadeloPt = conferirCampanha(conexao, Idioma::portugues, true);
    const int falhasPesadeloEn = conferirCampanha(conexao, Idioma::ingles, true);
    const bool limites = conferirCasosLimite(conexao);
    const bool resultadosCompletos = conferirResultadosCompletos(conexao);
    const bool equivalenciaNumerica = conferirEquivalenciaNumerica(conexao);
    const bool orcamentoDeResultados = conferirOrcamentoDeResultados(conexao);
    const bool protecoesDoBanco = conferirProtecoesDoBanco(conexao);
    const bool sonhoProcedural = conferirSonhoProcedural(conexao);
    const bool bancada = conferirMedidorEBancada(conexao);
    const bool isolamento = conferirIsolamentoDeLAurora(conexao);
    const bool rascunho = conferirRascunhoEConexao(conexao);
    const bool prazo = conferirPrazoDoRoteiro(conexao);
    const bool oficinaEmIngles = conferirInglesDaOficina(conexao);
    const bool guia = conferirGuia(conexao);
    const bool conjuntos = conferirConjuntosDoGuia(conexao);
    const bool pontes = conferirPontes(conexao);
    const bool jardim = conferirJardim(conexao);
    const bool apoteose = conferirApoteose(conexao);
    const bool exemplosDidaticos = conferirExemplosDidaticos(conexao);
    const bool inspecao = conferirInspecaoDeRelacoes(conexao);
    const bool isolamentoBancadas = conferirIsolamentoEntreBancadas(conexao);
    const bool protecaoDatasets = conferirProtecaoDosDatasetsEPrivilegios(conexao);
    const bool defesaValidador = conferirDefesaDoValidadorETrojan(conexao);
    const bool limpezaOrfaos = conferirLimpezaDeOrfaos(conexao);
    const bool permissoesPorPerfil = conferirPermissoesPorPerfil(conexao);
    const bool armazenamento = conferirArmazenamentoDaBancada(conexao);
    const bool configuracoesParser = conferirConfiguracoesDoParser(conexao);
    const bool retomadaRoteiros = conferirRetomadaDeRoteiros(conexao);
    const bool cronos = conferirCronos(conexao);
    const bool devorador = conferirDevorador(conexao);
    const bool pastoLivre = conferirPastoLivre(conexao);
    const bool codeFreeze = conferirCodeFreezePostgres(conexao);
    return falhasPt + falhasEn + falhasPesadeloPt + falhasPesadeloEn == 0
        && limites && resultadosCompletos && equivalenciaNumerica && orcamentoDeResultados
        && protecoesDoBanco && sonhoProcedural && bancada && isolamento && rascunho
        && oficinaEmIngles && guia && conjuntos && pontes && jardim && apoteose && exemplosDidaticos && inspecao && prazo
        && isolamentoBancadas && protecaoDatasets && defesaValidador && limpezaOrfaos
        && permissoesPorPerfil && armazenamento && configuracoesParser && retomadaRoteiros && cronos && devorador && pastoLivre && codeFreeze ? 0 : 1;
}
