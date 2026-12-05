#include "sql/laboratorio.hpp"
#include "sql/linhas.hpp"
#include "sql/tokenizacao.hpp"

#include <algorithm>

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
        t.pendencias.emplace_back("Esta missão pede uma consulta que devolva linhas. Comece por SELECT ou WITH.");
        t.medidor = Medidor{0, "Formato da instrução"};
        return t;
    }
    const auto termos = ausentes(missao_.termos, [&](auto termo) { return temTermo(tokens, termo); });
    const int tecnica = cobertura(20, termos.size(), missao_.termos.size());
    auto r = consulta(sql, esquema_);
    if (!r.erro.empty()) {
        t.medidor = Medidor{std::min(25, 5 + tecnica), "Formato e termos reconhecidos; o banco ainda retorna um erro"};
        t.resultados.push_back(std::move(r));
        return t;
    }
    if (!termos.empty()) {
        t.pendencias.push_back("Experimente a técnica desta missão: " + listar(termos, ", ") + ".");
    }
    const auto problema = comparar(r, esperado_, missao_.ordemImporta);
    if (!problema.empty()) {
        t.pendencias.push_back(problema);
    }
    const int pontos = 25 + tecnica + pontosDasLinhas(r, esperado_, missao_.ordemImporta);
    if (t.pendencias.empty()) {
        const auto eco = consulta(sql, alternativo_);
        if (!eco.erro.empty() || !comparar(eco, esperadoAlternativo_, missao_.ordemImporta).empty()) {
            t.pendencias.emplace_back("Funcionou no mapa. O segundo conjunto usa outros valores; reveja a lógica.");
        }
    }
    t.venceu = t.pendencias.empty();
    t.medidor = Medidor{t.venceu ? 100 : std::min(pontos, 95),
                       t.venceu ? "Resultado confirmado nos dois conjuntos" : "Estimativa por técnica, colunas, linhas e ordem"};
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
    const int comandos = cobertura(55, faltam.size(), missao_.passos.size());
    t.medidor = Medidor{comandos + (aceito ? 20 : 0),
                       "Sinais de execução; use /checar para confirmar o estado"};
    return t;
}

Tentativa Laboratorio::checar() {
    Tentativa t;
    if (missao_.consulta) {
        t.pendencias.emplace_back("Envie sua consulta. A verificação ocorre assim que o PostgreSQL devolve as linhas.");
        return t;
    }
    if (PQtransactionStatus(conn_.get()) != PQTRANS_IDLE) {
        t.pendencias.emplace_back("Encerre a transação com COMMIT ou ROLLBACK antes de checar.");
        return t;
    }
    const auto inicio = pg::fixo(conn_.get(), "BEGIN;");
    auto r = inicio.erro.empty() ? pg::fixo(conn_.get(), missao_.verificacao) : inicio;
    pg::fixo(conn_.get(), "ROLLBACK;");
    if (!r.erro.empty() || r.linhas.empty()) {
        t.pendencias.emplace_back("O laboratório ainda não encontrou a estrutura pedida. Confira os nomes.");
        t.medidor = Medidor{0, "O teste de estado não conseguiu ler a estrutura"};
        t.resultados.push_back(std::move(r));
        return t;
    }

    const auto& linha = r.linhas.front();
    for (std::size_t i = 0; i < linha.size(); ++i) {
        if (linha[i] != Celula{"t"}) {
            t.pendencias.push_back(r.colunas[i] + ".");
        }
    }
    const auto falhasDeEstado = t.pendencias.size();
    const auto faltam = conferirPassos(t);
    const auto termos = ausentes(missao_.termos, [&](auto termo) {
        return std::ranges::find(termosVistos_, termo) != termosVistos_.end();
    });
    if (!termos.empty()) {
        t.pendencias.push_back("Execute a técnica da missão: " + listar(termos, ", ") + ".");
    }
    t.venceu = t.pendencias.empty();
    const int pontos = cobertura(65, falhasDeEstado, linha.size())
        + cobertura(25, faltam, missao_.passos.size()) + cobertura(10, termos.size(), missao_.termos.size());
    t.medidor = Medidor{t.venceu ? 100 : std::min(95, pontos),
                       t.venceu ? "Estado do banco confirmado" : "Estimativa pelos testes de estado e pelo roteiro executado"};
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
            t.pendencias.push_back("Complete a sequência " + listar(missao_.passos, " → ") + ".");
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
        t.pendencias.push_back("Execute " + listar(restante, ", ") + " nesta missão.");
    }
    return restante.size();
}
