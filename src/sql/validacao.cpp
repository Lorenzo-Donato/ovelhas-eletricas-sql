#include "sql/laboratorio.hpp"
#include "i18n/idioma.hpp"
#include "sql/linhas.hpp"
#include "i18n/criterios.hpp"
#include "sql/tokenizacao.hpp"

#include <algorithm>
#include <initializer_list>
#include <optional>

namespace {
bool ehComando(std::string_view tag, std::string_view passo) {
    return tag == passo || (tag.starts_with(passo) && tag.size() > passo.size() && tag[passo.size()] == ' ');
}

std::string listar(const std::vector<std::string_view>& termos, std::string_view separador) {
    std::string texto;
    for (const auto termo : termos) {
        if (!texto.empty()) {
            texto += separador;
        }
        texto += termo;
    }
    return texto;
}

template <typename Condicao>
std::vector<std::string_view> ausentes(const std::vector<std::string_view>& termos, Condicao tem) {
    std::vector<std::string_view> falta;
    for (const auto termo : termos) {
        if (!tem(termo)) {
            falta.push_back(termo);
        }
    }
    return falta;
}

int cobertura(int peso, std::size_t falta, std::size_t total) {
    return total == 0 ? peso : static_cast<int>(peso * (total - falta) / total);
}

struct Criterio {
    int peso;
    std::size_t falta;
    std::size_t total;
};

// Média ponderada só dos critérios que a missão realmente tem. Um critério sem itens
// não pode render pontos de graça: antes, uma bancada vazia já marcava 35%.
std::optional<int> progresso(std::initializer_list<Criterio> criterios, int escala) {
    int pesos = 0;
    int pontos = 0;
    for (const auto& c : criterios) {
        if (c.total > 0) {
            pesos += c.peso;
            pontos += cobertura(c.peso, c.falta, c.total);
        }
    }
    if (pesos == 0) {
        return std::nullopt;
    }
    return pontos * escala / pesos;
}

bool variasInstrucoes(const std::vector<std::string>& tokens) {
    const auto ponto = std::ranges::find(tokens, ";");
    return std::any_of(ponto, tokens.end(), [](const auto& t) { return t != ";"; });
}

bool pareceConsulta(std::string_view primeiro) {
    return primeiro == "SELECT" || primeiro == "WITH" || primeiro == "TABLE"
        || primeiro == "VALUES" || primeiro == "(";
}
}

Tentativa Laboratorio::executar(std::string_view sql) {
    const auto tokens = palavras(sql);
    if (tokens.empty()) {
        return {};
    }
    return missao_.consulta ? julgarConsulta(sql, tokens) : julgarScript(sql, tokens);
}

Tentativa Laboratorio::julgarConsulta(std::string_view sql, const std::vector<std::string>& tokens) {
    Tentativa t;
    if (!pareceConsulta(tokens.front())) {
        t.pendencias.emplace_back(mensagem("Esta missão pede uma consulta que devolva linhas. Comece por SELECT ou WITH.", "This mission needs a query that returns rows. Start with SELECT or WITH."));
        t.medidor = Medidor{0, mensagem("Formato da instrução", "Statement format")};
        return t;
    }
    if (variasInstrucoes(tokens)) {
        t.pendencias.emplace_back(mensagem("Envie uma consulta por vez. Nesta missão, o Farol confere uma única instrução; apague o que vem depois do ponto e vírgula.", "Send one query at a time. This mission checks a single statement, so remove everything after the semicolon."));
        t.medidor = Medidor{0, mensagem("Formato da instrução", "Statement format")};
        return t;
    }
    const auto termos = ausentes(missao_.termos, [&](auto termo) { return temTermo(tokens, termo); });
    const int tecnica = cobertura(20, termos.size(), missao_.termos.size());
    auto r = consulta(sql, esquema_);
    if (r.excedeuLimite) {
        t.resultados.push_back(std::move(r));
        return t;
    }
    if (!r.erro.empty()) {
        t.medidor = Medidor{std::min(25, 5 + tecnica), mensagem("Formato e termos reconhecidos; o banco ainda retorna um erro", "Statement format and terms recognized; PostgreSQL still returns an error")};
        t.resultados.push_back(std::move(r));
        return t;
    }
    if (!termos.empty()) {
        t.pendencias.push_back(mensagem("Experimente a técnica desta missão: ", "Use the technique for this mission: ") + listar(termos, ", ") + ".");
    }
    const auto problema = comparar(r, esperado_, missao_.ordemImporta);
    if (!problema.empty()) {
        t.pendencias.push_back(problema);
    }
    if (t.pendencias.empty()) {
        auto eco = consulta(sql, alternativo_);
        if (eco.excedeuLimite) {
            t.resultados.push_back(std::move(eco));
            return t;
        }
        if (!eco.erro.empty() || !comparar(eco, esperadoAlternativo_, missao_.ordemImporta).empty()) {
            t.pendencias.emplace_back(mensagem("Funcionou no mapa. O segundo conjunto usa outros valores; reveja a lógica.", "It worked on the map, but the second dataset uses different values. Review the logic."));
        }
    }
    if (t.pendencias.empty() && !procedural_.empty()) {
        auto sonho = consulta(sql, procedural_);
        if (sonho.excedeuLimite) {
            t.resultados.push_back(std::move(sonho));
            return t;
        }
        if (!sonho.erro.empty() || !comparar(sonho, esperadoProcedural_, missao_.ordemImporta).empty()) {
            t.pendencias.emplace_back(mensagem("A lógica divergiu no conjunto procedural.", "The logic differed on the procedural dataset."));
        }
    }
    t.venceu = t.pendencias.empty();
    const int pontos = t.venceu ? 100 : std::min(25 + tecnica + pontosDasLinhas(r, esperado_, missao_.ordemImporta), 95);
    const auto confirmado = procedural_.empty()
        ? texto("Resultado confirmado nos dois conjuntos", "Result confirmed against both datasets")
        : texto("Resultado confirmado nos três conjuntos", "Result confirmed against all three datasets");
    t.medidor = Medidor{pontos,
                       t.venceu ? std::string(confirmado) : mensagem("Estimativa por técnica, colunas, linhas e ordem", "Estimate based on technique, columns, rows and ordering")};
    t.resultados.push_back(std::move(r));
    return t;
}

Tentativa Laboratorio::julgarScript(std::string_view sql, const std::vector<std::string>& tokens) {
    Tentativa t;
    t.resultados = script(sql);
    const bool aceito = std::ranges::all_of(t.resultados, [](const auto& r) { return r.erro.empty(); });
    auto termosNaEntrada = ausentes(missao_.termos, [&](auto termo) { return temTermo(tokens, termo); });
    if (aceito) {
        for (const auto termo : missao_.termos) {
            if (std::ranges::find(termosNaEntrada, termo) == termosNaEntrada.end()
                && std::ranges::find(termosVistos_, termo) == termosVistos_.end()) {
                termosVistos_.push_back(termo);
            }
        }
    }

    // Os checkpoints de uma transação incluem avisos de valores, além dos comandos SQL.
    const auto faltam = ausentes(missao_.passos, [&](auto passo) {
        return std::ranges::any_of(comandos_, [&](const auto& tag) { return ehComando(tag, passo); });
    });
    const auto termosFaltando = ausentes(missao_.termos, [&](auto termo) {
        return std::ranges::find(termosVistos_, termo) != termosVistos_.end();
    });
    // Rodar um comando não prova nada sobre o estado; o medidor só sobe com os passos e
    // as técnicas pedidas, e para em 75% até o /checar confirmar o banco.
    if (const auto valor = progresso({{55, faltam.size(), missao_.passos.size()},
                                      {20, termosFaltando.size(), missao_.termos.size()}}, 75)) {
        t.medidor = Medidor{*valor, mensagem("Roteiro executado; use /checar para confirmar o estado", "Steps run so far; use /check to verify the database state")};
    } else if (aceito) {
        t.pendencias.emplace_back(mensagem("Executado. Use /checar para conferir o estado do banco.", "Done. Use /check to verify the database state."));
    }
    return t;
}

Tentativa Laboratorio::checar() {
    Tentativa t;
    if (missao_.consulta) {
        t.pendencias.emplace_back(mensagem("Envie sua consulta. A verificação ocorre assim que o PostgreSQL devolve as linhas.", "Submit your query. It will be checked when PostgreSQL returns the rows."));
        return t;
    }
    if (PQtransactionStatus(conn_.get()) != PQTRANS_IDLE) {
        t.pendencias.emplace_back(mensagem("Encerre a transação com COMMIT ou ROLLBACK antes de checar.", "End the transaction with COMMIT or ROLLBACK before checking."));
        return t;
    }
    // Um SET ROLE vigia ou SET search_path esquecido não deve mudar o que o teste enxerga.
    const auto inicio = pg::fixo(conn_.get(), "BEGIN; SET LOCAL ROLE NONE; SET LOCAL search_path TO "
                                              + esquema_ + ", pg_catalog;");
    auto r = inicio.erro.empty() ? pg::fixo(conn_.get(), missao_.verificacao) : inicio;
    pg::fixo(conn_.get(), "ROLLBACK;");
    if (!r.erro.empty() || r.linhas.empty()) {
        t.pendencias.emplace_back(mensagem("O laboratório ainda não encontrou a estrutura pedida. Confira os nomes.", "The lab did not find the requested structure. Check the names."));
        t.medidor = Medidor{0, mensagem("O teste de estado não conseguiu ler a estrutura", "The state check could not read the structure")};
        t.resultados.push_back(std::move(r));
        return t;
    }

    const auto& linha = r.linhas.front();
    for (std::size_t i = 0; i < linha.size(); ++i) {
        if (linha[i] != Celula{"t"}) {
            t.pendencias.push_back(std::string(traduzirCriterio(r.colunas[i])) + ".");
        }
    }
    const auto falhasDeEstado = t.pendencias.size();
    const auto faltam = conferirPassos(t);
    const auto termos = ausentes(missao_.termos, [&](auto termo) {
        return std::ranges::find(termosVistos_, termo) != termosVistos_.end();
    });
    if (!termos.empty()) {
        t.pendencias.push_back(mensagem("Execute a técnica da missão: ", "Use the technique for this mission: ") + listar(termos, ", ") + ".");
    }
    t.venceu = t.pendencias.empty();
    const int pontos = progresso({{65, falhasDeEstado, linha.size()},
                                  {25, faltam, missao_.passos.size()},
                                  {10, termos.size(), missao_.termos.size()}}, 100).value_or(0);
    t.medidor = Medidor{t.venceu ? 100 : std::min(95, pontos),
                       t.venceu ? mensagem("Estado do banco confirmado", "Database state confirmed") : mensagem("Estimativa pelos testes de estado e pelo roteiro executado", "Estimate based on state checks and the statements run")};
    return t;
}

std::size_t Laboratorio::conferirPassos(Tentativa& t) const {
    if (missao_.passosEmOrdem) {
        auto passo = missao_.passos.begin();
        for (const auto& tag : comandos_) {
            if (passo != missao_.passos.end() && ehComando(tag, *passo)) {
                ++passo;
            }
        }
        if (passo != missao_.passos.end()) {
            t.pendencias.push_back(mensagem("Complete a sequência ", "Complete the sequence ") + listar(missao_.passos, " → ") + ".");
        }
        return static_cast<std::size_t>(missao_.passos.end() - passo);
    }
    auto restante = missao_.passos;
    for (const auto& tag : comandos_) {
        const auto passo = std::ranges::find_if(restante, [&](auto p) { return ehComando(tag, p); });
        if (passo != restante.end()) {
            restante.erase(passo);
        }
    }
    if (!restante.empty()) {
        t.pendencias.push_back(mensagem("Execute ", "Run ") + listar(restante, ", ") + mensagem(" nesta missão.", " in this mission."));
    }
    return restante.size();
}
