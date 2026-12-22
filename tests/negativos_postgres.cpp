#include "campanha/catalogo.hpp"
#include "i18n/identificadores.hpp"
#include "i18n/idioma.hpp"
#include "sql/laboratorio.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace {
struct CasoPratica {
    char sala;
    Grau grau;
    std::string_view alternativaPt; // solução válida alternativa (vazia se script único)
    std::vector<std::string_view> invalidasPt; // soluções incorretas/incompletas plausíveis
};

// Matriz de equivalência e testes negativos para TODOS os 36 exercícios Faísca e Pulso.
const std::vector<CasoPratica> matrizPraticas = {
    {'A', Grau::faisca,
     "SELECT id, nome, setor_id, carga, sonho, acordada FROM ovelhas;",
     {"SELECT nome FROM ovelhas;", "SELECT * FROM ovelhas WHERE carga > 50;"}},
    {'A', Grau::pulso,
     "SELECT o.nome FROM ovelhas AS o;",
     {"SELECT * FROM ovelhas;", "SELECT nome FROM ovelhas WHERE acordada;"}},
    {'B', Grau::faisca,
     "SELECT nome, carga FROM ovelhas WHERE NOT (carga < 80);",
     {"SELECT nome, carga FROM ovelhas WHERE carga > 80;", "SELECT nome, carga FROM ovelhas;"}},
    {'B', Grau::pulso,
     "SELECT nome FROM ovelhas ORDER BY char_length(nome) ASC, nome ASC;",
     {"SELECT nome FROM ovelhas ORDER BY LENGTH(nome);", "SELECT nome FROM ovelhas ORDER BY nome;"}},
    {'C', Grau::faisca,
     "SELECT nome FROM ovelhas WHERE NOT (sonho IS NOT NULL);",
     {"SELECT nome FROM ovelhas WHERE sonho = NULL;", "SELECT nome FROM ovelhas WHERE sonho = '';"}},
    {'C', Grau::pulso,
     "SELECT CONCAT(nome, ' ', COALESCE(sonho, '?')) FROM ovelhas WHERE acordada = true;",
     {"SELECT nome || ' ' || sonho FROM ovelhas WHERE acordada;",
      "SELECT nome || ' ' || COALESCE(sonho, '?') FROM ovelhas;"}},
    // D Faísca: hardcoded fornecedor_id = 1 DEVE ser rejeitado no alternativo/procedural!
    {'D', Grau::faisca,
     "SELECT codigo FROM pecas WHERE fornecedor_id IN (SELECT id FROM fornecedores WHERE nome = 'Lume');",
     {"SELECT codigo FROM pecas WHERE fornecedor_id = 1;",
      "SELECT p.codigo FROM pecas p JOIN fornecedores f ON f.id = p.fornecedor_id WHERE f.nome = 'Cobre';"}},
    // D Pulso: hardcoded categoria_id = 1 DEVE ser rejeitado no alternativo/procedural!
    {'D', Grau::pulso,
     "SELECT p.codigo FROM pecas p WHERE EXISTS (SELECT 1 FROM categorias c WHERE c.id = p.categoria_id AND c.nome = 'RX');",
     {"SELECT codigo FROM pecas WHERE categoria_id = 1;",
      "SELECT p.codigo FROM pecas p JOIN categorias c ON c.id = p.categoria_id WHERE c.nome = 'TX';"}},
    // E Faísca: hardcoded IDs DEVEM ser rejeitados!
    {'E', Grau::faisca,
     "SELECT p.codigo FROM pecas p WHERE p.categoria_id IN (SELECT id FROM categorias WHERE nome = 'RX') "
     "AND p.fornecedor_id IN (SELECT id FROM fornecedores WHERE nome = 'Lume');",
     {"SELECT codigo FROM pecas WHERE categoria_id = 1 AND fornecedor_id = 1;",
      "SELECT p.codigo FROM pecas p JOIN fornecedores f ON f.id = p.fornecedor_id WHERE f.nome = 'Lume';"}},
    {'E', Grau::pulso,
     "SELECT s.nome, o.nome FROM setores s LEFT OUTER JOIN ovelhas o ON s.id = o.setor_id;",
     {"SELECT s.nome, o.nome FROM setores s INNER JOIN ovelhas o ON o.setor_id = s.id;",
      "SELECT s.nome, o.nome FROM ovelhas o LEFT JOIN setores s ON o.setor_id = s.id;"}},
    {'F', Grau::faisca,
     "SELECT setor_id, COUNT(id) FROM ovelhas GROUP BY setor_id;",
     {"SELECT setor_id, COUNT(*) FROM ovelhas WHERE setor_id IS NOT NULL GROUP BY setor_id;",
      "SELECT setor_id, COUNT(setor_id) FROM ovelhas GROUP BY setor_id;",
      "SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id, id;"}},
    // F Pulso: excluir grupo NULL ou usar COUNT(setor_id) DEVE ser rejeitado!
    {'F', Grau::pulso,
     "SELECT setor_id, COUNT(1) FROM ovelhas GROUP BY setor_id HAVING COUNT(1) > 1;",
     {"SELECT setor_id, COUNT(*) FROM ovelhas WHERE setor_id IS NOT NULL GROUP BY setor_id HAVING COUNT(*) >= 2;",
      "SELECT setor_id, COUNT(setor_id) FROM ovelhas GROUP BY setor_id HAVING COUNT(setor_id) >= 2;",
      "SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id HAVING COUNT(*) > 2;"}},
    {'G', Grau::faisca,
     "SELECT ROUND(SUM(carga)::numeric / COUNT(*), 2) FROM ovelhas;",
     {"SELECT AVG(carga) FROM ovelhas;", "SELECT ROUND(AVG(carga), 0) FROM ovelhas;"}},
    {'G', Grau::pulso,
     "SELECT codigo, ROUND(((entrada_w - saida_w)::numeric * 100) / entrada_w, 1) FROM pecas;",
     {"SELECT codigo, ROUND(100 * (entrada_w - saida_w) / entrada_w, 1) FROM pecas;",
      "SELECT codigo, ROUND(100.0 * saida_w / entrada_w, 1) FROM pecas;"}},
    {'H', Grau::faisca,
     "SELECT c.nome, SUM(p.quantidade) FROM pecas p INNER JOIN categorias c ON c.id = p.categoria_id GROUP BY c.id, c.nome;",
     {"SELECT c.nome, SUM(p.quantidade) FROM categorias c LEFT JOIN pecas p ON p.categoria_id = c.id GROUP BY c.id, c.nome;",
      "SELECT c.nome, COUNT(*) FROM categorias c JOIN pecas p ON p.categoria_id = c.id GROUP BY c.id, c.nome;"}},
    {'H', Grau::pulso,
     "SELECT ROUND(SUM(saida_w * quantidade * 1.0) / SUM(quantidade), 2) FROM pecas;",
     {"SELECT ROUND(AVG(saida_w), 2) FROM pecas;",
      "SELECT ROUND(SUM(saida_w * quantidade) / SUM(quantidade), 2) FROM pecas;"}},
    {'I', Grau::faisca,
     "INSERT INTO estoque VALUES ('TX', 2);",
     {"INSERT INTO estoque VALUES ('TX', 5);", "DELETE FROM estoque WHERE codigo = 'RX';"}},
    {'I', Grau::pulso,
     "DELETE FROM estoque WHERE codigo = 'ZZ'; UPDATE estoque SET quantidade = quantidade + 2 WHERE codigo = 'RX';",
     {"UPDATE estoque SET quantidade = 5 WHERE codigo = 'RX';", "DELETE FROM estoque;"}},
    {'J', Grau::faisca,
     "SELECT LEFT(codigo, 2) || '-' || SUBSTR(codigo, 3) FROM pecas;",
     {"SELECT SUBSTRING(codigo FROM 1 FOR 2) || '-' || SUBSTRING(codigo FROM 3 FOR 3) FROM pecas;",
      "SELECT codigo FROM pecas;"}},
    {'J', Grau::pulso,
     "INSERT INTO estoque VALUES ('RX', 99), ('TX', 1) ON CONFLICT DO NOTHING;",
     {"INSERT INTO estoque VALUES ('TX', 1);",
      "INSERT INTO estoque VALUES ('RX', 2), ('TX', 1) ON CONFLICT (codigo) DO UPDATE SET quantidade = EXCLUDED.quantidade;"}},
    {'K', Grau::faisca,
     "SELECT nome, CASE WHEN carga < 40 THEN 'C' WHEN carga < 80 THEN 'B' ELSE 'A' END FROM ovelhas;",
     {"SELECT nome, CASE WHEN carga > 80 THEN 'A' WHEN carga > 40 THEN 'B' ELSE 'C' END FROM ovelhas;",
      "SELECT nome, CASE WHEN carga >= 40 THEN 'B' WHEN carga >= 80 THEN 'A' ELSE 'C' END FROM ovelhas;"}},
    {'K', Grau::pulso,
     "GRANT SELECT ON TABLE ocorrencias TO vigia;",
     {"GRANT ALL ON ocorrencias TO vigia;", "GRANT UPDATE ON ocorrencias TO vigia;"}},
    {'L', Grau::faisca,
     "SELECT setor_id, COUNT(*) FROM ovelhas WHERE acordada = true GROUP BY setor_id HAVING COUNT(*) > 1;",
     {"SELECT setor_id, COUNT(*) FROM ovelhas GROUP BY setor_id HAVING COUNT(*) >= 2;",
      "SELECT setor_id, COUNT(*) FROM ovelhas WHERE acordada AND setor_id IS NOT NULL GROUP BY setor_id HAVING COUNT(*) >= 2;"}},
    {'L', Grau::pulso,
     "BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; ROLLBACK WORK;",
     {"BEGIN; UPDATE painel SET carga = 99 WHERE circuito = 'sino'; COMMIT;",
      "BEGIN; ROLLBACK;"}},
    {'M', Grau::faisca,
     "SELECT setor_id, acordada, COUNT(1) FROM ovelhas GROUP BY setor_id, acordada HAVING COUNT(1) >= 2;",
     {"SELECT setor_id, acordada, COUNT(*) FROM ovelhas GROUP BY setor_id, acordada;",
      "SELECT setor_id, acordada, COUNT(setor_id) FROM ovelhas GROUP BY setor_id, acordada HAVING COUNT(setor_id) > 1;"}},
    {'M', Grau::pulso,
     "WITH media AS (SELECT AVG(carga) AS m FROM ovelhas) SELECT o.nome FROM ovelhas o, media WHERE o.carga > media.m;",
     {"SELECT nome FROM ovelhas WHERE carga > 69;",
      "SELECT nome FROM ovelhas WHERE carga >= 80;"}},
    {'N', Grau::faisca,
     "WITH turno AS (SELECT id, nome FROM ovelhas WHERE acordada = true) SELECT nome FROM turno;",
     {"SELECT nome FROM ovelhas WHERE acordada;",
      "WITH turno AS (SELECT nome FROM ovelhas) SELECT nome FROM turno;"}},
    {'N', Grau::pulso,
     "WITH grupos AS (SELECT setor_id, COUNT(*) AS n FROM ovelhas GROUP BY setor_id) SELECT MAX(n) FROM grupos;",
     {"SELECT MAX(n) FROM (SELECT COUNT(*) AS n FROM ovelhas GROUP BY setor_id) s;",
      "WITH grupos AS (SELECT COUNT(*) AS n FROM ovelhas WHERE setor_id IS NOT NULL GROUP BY setor_id) SELECT MAX(n) FROM grupos;"}},
    {'O', Grau::faisca,
     "SELECT nome, carga FROM ovelhas ORDER BY carga DESC, id ASC;",
     {"SELECT nome, carga FROM ovelhas ORDER BY carga DESC, nome ASC;",
      "SELECT nome, carga FROM ovelhas ORDER BY carga DESC;"}},
    {'O', Grau::pulso,
     "SELECT nome, ROW_NUMBER() OVER (ORDER BY carga DESC, id ASC) AS pos FROM ovelhas;",
     {"SELECT nome, RANK() OVER (ORDER BY carga DESC) FROM ovelhas;",
      "SELECT nome, ROW_NUMBER() OVER (ORDER BY carga DESC, nome) FROM ovelhas;"}},
    // P Faísca: excluir limite inferior 40 ou superior 80 DEVE ser rejeitado!
    {'P', Grau::faisca,
     "SELECT id FROM ovelhas WHERE carga >= 40 AND carga <= 80;",
     {"SELECT id FROM ovelhas WHERE carga > 40 AND carga <= 80;",
      "SELECT id FROM ovelhas WHERE carga >= 40 AND carga < 80;"}},
    {'P', Grau::pulso,
     "CREATE INDEX idx_pulsos_setor ON pulsos USING btree (setor);",
     {"CREATE INDEX idx_pulsos_hora ON pulsos (hora);",
      "CREATE INDEX idx_pulsos_parcial ON pulsos (setor) WHERE estado = 'pendente';"}},
    {'Q', Grau::faisca,
     "SELECT nome FROM ovelhas WHERE (sonho IS NULL AND carga < 50) OR (sonho IS NULL AND carga > 90);",
     {"SELECT nome FROM ovelhas WHERE sonho IS NULL AND carga < 50 OR carga > 90;",
      "SELECT nome FROM ovelhas WHERE sonho IS NULL AND (carga <= 50 OR carga >= 90);"}},
    {'Q', Grau::pulso,
     "CREATE INDEX idx_pend_setor ON pulsos USING btree (setor) WHERE estado = 'pendente';",
     {"CREATE INDEX idx_sem_filtro ON pulsos (setor);",
      "CREATE INDEX idx_outro_estado ON pulsos (setor) WHERE estado = 'lido';"}},
    {'R', Grau::faisca,
     "SELECT f.nome, SUM(p.quantidade * c.tarifa + CASE WHEN p.saida_w >= 80 THEN p.quantidade * 2 ELSE 0 END) "
     "FROM pecas p JOIN categorias c ON c.id = p.categoria_id JOIN fornecedores f ON f.id = p.fornecedor_id GROUP BY f.id, f.nome;",
     {"SELECT f.nome, SUM(p.quantidade * (c.tarifa + CASE WHEN p.saida_w > 80 THEN 2 ELSE 0 END)) "
      "FROM pecas p JOIN categorias c ON c.id = p.categoria_id JOIN fornecedores f ON f.id = p.fornecedor_id GROUP BY f.id, f.nome;",
      "SELECT f.nome, SUM(c.tarifa + CASE WHEN p.saida_w >= 80 THEN 2 ELSE 0 END) "
      "FROM pecas p JOIN categorias c ON c.id = p.categoria_id JOIN fornecedores f ON f.id = p.fornecedor_id GROUP BY f.id, f.nome;"}},
    {'R', Grau::pulso,
     "SELECT DISTINCT e2.destino FROM enlaces e1 INNER JOIN enlaces e2 ON e1.destino = e2.origem WHERE e1.origem = 'farol';",
     {"SELECT b.destino FROM enlaces a JOIN enlaces b ON b.origem = a.destino WHERE a.origem = 'farol';",
      "SELECT destino FROM enlaces WHERE origem = 'farol';"}},
};

// Amostra adicional cobrindo Vigília, Eco e Aurora (incluindo o caso de Conrad e armadilhas clássicas).
const std::vector<CasoPratica> matrizCampanhaOriginal = {
    {'A', Grau::vigilia,
     "SELECT o.nome, o.carga FROM ovelhas AS o;",
     {"SELECT carga, nome FROM ovelhas;", "SELECT nome FROM ovelhas;"}},
    {'B', Grau::vigilia, // Caso clássico de Conrad: falta WHERE carga >= 80
     "SELECT nome, carga FROM ovelhas WHERE carga >= 80 ORDER BY carga DESC, nome LIMIT 2;",
     {"SELECT nome, carga FROM ovelhas ORDER BY carga DESC, nome LIMIT 2;",
      "SELECT nome, carga FROM ovelhas WHERE carga > 80 ORDER BY carga DESC, nome LIMIT 2;"}},
    {'C', Grau::vigilia,
     "SELECT nome, COALESCE(sonho, 'sem registro') FROM ovelhas WHERE sonho IS NULL;",
     {"SELECT nome, 'sem registro' FROM ovelhas WHERE sonho = NULL;",
      "SELECT nome, COALESCE(sonho, 'sem registro') FROM ovelhas;"}},
    {'D', Grau::vigilia,
     "SELECT o.nome, s.nome FROM setores s INNER JOIN ovelhas o ON o.setor_id = s.id;",
     {"SELECT o.nome, s.nome FROM ovelhas o LEFT JOIN setores s ON o.setor_id = s.id;"}},
    {'E', Grau::vigilia,
     "SELECT o.nome, COALESCE(s.nome, 'sem setor') FROM ovelhas o LEFT OUTER JOIN setores s ON s.id = o.setor_id;",
     {"SELECT o.nome, s.nome FROM ovelhas o INNER JOIN setores s ON s.id = o.setor_id;"}},
    {'F', Grau::vigilia,
     "SELECT s.nome, COUNT(o.id) FROM setores s INNER JOIN ovelhas o ON o.setor_id = s.id GROUP BY s.id, s.nome HAVING COUNT(o.id) >= 2;",
     {"SELECT s.nome, COUNT(*) FROM setores s JOIN ovelhas o ON o.setor_id = s.id GROUP BY s.id, s.nome, o.id HAVING COUNT(*) >= 2;",
      "SELECT s.nome, COUNT(*) FROM setores s JOIN ovelhas o ON o.setor_id = s.id GROUP BY s.id, s.nome;"}},
    {'A', Grau::eco,
     "SELECT DISTINCT setor_id FROM ovelhas WHERE setor_id IS NOT NULL UNION SELECT setor_id FROM ovelhas WHERE setor_id IS NULL;",
     {"SELECT setor_id FROM ovelhas;"}},
    {'A', Grau::aurora,
     "SELECT nome, carga, CASE WHEN carga < 80 THEN 'rotina' ELSE 'prioridade' END FROM ovelhas;",
     {"SELECT nome, carga, CASE WHEN carga > 80 THEN 'prioridade' ELSE 'rotina' END FROM ovelhas;"}},
};

bool executarSql(Laboratorio& lab, const Missao& m, std::string_view sql) {
    const auto envio = lab.executar(sql);
    if (m.consulta) {
        return envio.venceu;
    }
    return lab.checar().venceu;
}

bool verificarCaso(const char* dsn, const CasoPratica& caso, Idioma idioma, std::uint32_t semente,
                   int& totalAltAceitas, int& totalNegRejeitadas, int& pegasAlternativo) {
    mudarIdioma(idioma);
    const LicaoId id{caso.sala - 'A', caso.grau};
    const auto& m = licao(id);
    const bool en = idioma == Idioma::ingles;
    const auto loc = [&](std::string_view sql) { return en ? sqlEmIngles(sql) : std::string(sql); };
    const auto proc = semente ? dadosProcedurais(id, semente, VersaoProcedural::ajustada) : std::string{};

    // 1. Referência aceita
    {
        Laboratorio lab(dsn, m, true, proc);
        const auto envio = lab.executar(m.exemplo);
        const auto res = m.consulta ? envio : lab.checar();
        if (!res.venceu) {
            std::cerr << "FALHA referencia [" << caso.sala << '/' << nomeDoGrau(caso.grau)
                      << " idioma=" << (en ? "en" : "pt") << " proc=" << semente << "]\n";
            for (const auto& p : res.pendencias) std::cerr << "  pendencia: " << p << "\n";
            for (const auto& r : envio.resultados) if (!r.erro.empty()) std::cerr << "  erro: " << r.erro << "\n";
            return false;
        }
    }
    // 2. Alternativa válida aceita
    if (!caso.alternativaPt.empty()) {
        Laboratorio lab(dsn, m, true, proc);
        if (!executarSql(lab, m, loc(caso.alternativaPt))) {
            std::cerr << "FALHA alternativa valida [" << caso.sala << '/' << nomeDoGrau(caso.grau)
                      << " idioma=" << (en ? "en" : "pt") << "]: " << loc(caso.alternativaPt) << "\n";
            return false;
        }
        ++totalAltAceitas;
    }
    // 3. Soluções incorretas/incompletas rejeitadas
    for (const auto invalidaPt : caso.invalidasPt) {
        Laboratorio lab(dsn, m, true, proc);
        const auto sql = loc(invalidaPt);
        const auto t = lab.executar(sql);
        const bool venceu = m.consulta ? t.venceu : lab.checar().venceu;
        if (venceu) {
            std::cerr << "FALHA negativo aceito indevidamente [" << caso.sala << '/' << nomeDoGrau(caso.grau)
                      << " idioma=" << (en ? "en" : "pt") << " proc=" << semente << "]: " << sql << "\n";
            return false;
        }
        if (m.consulta && !t.criterios.empty() && !t.criterios.back().ok
            && t.criterios.size() >= 3 && t.criterios[1].ok) {
            ++pegasAlternativo;
        }
        ++totalNegRejeitadas;
    }
    return true;
}

bool verificarDicasProgressivas() {
    for (auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        for (int sala = 0; sala < totalSalas; ++sala) {
            for (auto grau : {Grau::faisca, Grau::pulso}) {
                const auto& m = licao({sala, grau});
                if (m.licao.empty() || m.exemploDidatico.empty() || m.dica.empty() || m.explicacaoDoModelo.empty()
                    || m.licao == m.dica || m.licao == m.exemploDidatico || m.dica == m.exemploDidatico) {
                    std::cerr << "FALHA dicas progressivas nao diferenciadas em sala "
                              << static_cast<char>('A' + sala) << '/' << nomeDoGrau(grau) << "\n";
                    return false;
                }
            }
        }
    }
    return true;
}

bool verificarContraexemploPorDificuldade(const char* dsn) {
    mudarIdioma(Idioma::portugues);
    // D Faísca com fornecedor_id = 1: bate no principal, falha no alternativo!
    const auto& dFaisca = licao({'D' - 'A', Grau::faisca});
    {
        Laboratorio normal(dsn, dFaisca, true);
        const auto t = normal.executar("SELECT codigo FROM pecas WHERE fornecedor_id = 1;");
        if (t.venceu || t.pendencias.empty()
            || t.pendencias.back().find("Exemplo concreto:") == std::string::npos) {
            std::cerr << "Normal deve exibir exemplo concreto de contraexemplo em D Faísca.\n";
            return false;
        }
    }
    {
        Laboratorio dificil(dsn, dFaisca, false);
        const auto t = dificil.executar("SELECT codigo FROM pecas WHERE fornecedor_id = 1;");
        if (t.venceu || t.pendencias.empty()
            || t.pendencias.back().find("Exemplo concreto:") != std::string::npos) {
            std::cerr << "Difícil/Pesadelo não deve vazar linha concreta do conjunto oculto.\n";
            return false;
        }
    }
    return true;
}
}

int main() {
    const char* dsn = std::getenv("OVE_TEST_DB");
    if (!dsn || !*dsn) {
        std::cerr << "OVE_TEST_DB não definido; pulando testes negativos.\n";
        return 77;
    }
    if (!verificarDicasProgressivas()) {
        return 1;
    }
    if (!verificarContraexemploPorDificuldade(dsn)) {
        return 1;
    }
    int altAceitas = 0, negRejeitadas = 0, pegasAlternativo = 0;
    for (auto idioma : {Idioma::portugues, Idioma::ingles}) {
        for (const auto& caso : matrizPraticas) {
            if (!verificarCaso(dsn, caso, idioma, 0, altAceitas, negRejeitadas, pegasAlternativo)) {
                return 1;
            }
        }
        // Testa também com conjunto procedural determinístico (Pesadelo) em PT/EN para toda a matriz.
        for (const auto& caso : matrizPraticas) {
            if (!verificarCaso(dsn, caso, idioma, 20260401u, altAceitas, negRejeitadas, pegasAlternativo)) {
                return 1;
            }
        }
        for (const auto& caso : matrizCampanhaOriginal) {
            if (!verificarCaso(dsn, caso, idioma, 0, altAceitas, negRejeitadas, pegasAlternativo)) {
                return 1;
            }
        }
    }
    std::cout << "Matriz negativa e de equivalencia OK: "
              << matrizPraticas.size() << " praticas (PT/EN + procedural) + "
              << matrizCampanhaOriginal.size() << " missoes Vigilia/Eco/Aurora | "
              << altAceitas << " execucoes alternativas aceitas | "
              << negRejeitadas << " execucoes incorretas rejeitadas ("
              << pegasAlternativo << " barradas pelos datasets ocultos/procedurais).\n";
    return 0;
}
