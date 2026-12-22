#include "sql/laboratorio.hpp"
#include "i18n/idioma.hpp"
#include "nucleo/limites.hpp"
#include "sql/linhas.hpp"
#include "i18n/criterios.hpp"
#include "sql/tokenizacao.hpp"
#include "nucleo/lexico.hpp"
#include "sql/sugestao.hpp"

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <optional>
#include <utility>

namespace {
bool ehComando(std::string_view tag, std::string_view passo) {
    return tag == passo || (tag.starts_with(passo) && tag.size() > passo.size() && tag[passo.size()] == ' ');
}

bool alterouCatalogoNaTransacao(const std::vector<Resultado>& resultados) {
    // Uma entrada pode encerrar uma transação e abrir outra. Só vale o DDL da transação atual.
    for (auto r = resultados.rbegin(); r != resultados.rend(); ++r) {
        const std::string_view tag = r->comando;
        if (tag == "BEGIN" || tag == "COMMIT" || tag == "ROLLBACK") {
            return false;
        }
        if (tag.starts_with("CREATE ") || tag.starts_with("ALTER ") || tag.starts_with("DROP ")) {
            return true;
        }
    }
    return false;
}

bool acessouDadosNaTransacao(const std::vector<Resultado>& resultados) {
    constexpr std::string_view acessos[] = {"SELECT", "INSERT", "UPDATE", "DELETE", "MERGE", "COPY", "FETCH"};
    for (auto r = resultados.rbegin(); r != resultados.rend(); ++r) {
        const std::string_view tag = r->comando;
        if (tag == "BEGIN" || tag == "COMMIT" || tag == "ROLLBACK") {
            return false;
        }
        if (std::ranges::any_of(acessos, [&](auto acesso) { return ehComando(tag, acesso); })) {
            return true;
        }
    }
    return false;
}

std::string listar(const std::vector<std::string_view>& termos, std::string_view separador) {
    std::string texto;
    for (const auto termo : termos) {
        if (!texto.empty()) {
            texto += separador;
        }
        texto += rotuloDoTermo(termo);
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

// Primeiro texto entre aspas simples com letra maiúscula, para lembrar que 'Pronto' e 'pronto' diferem.
std::optional<std::string_view> textoComMaiuscula(std::string_view sql, bool stringsConformes) {
    for (std::size_t i = 0; i < sql.size(); ++i) {
        if (sql[i] != '\'') {
            continue;
        }
        const auto fim = lexico::fimDoTexto(sql, i, stringsConformes);
        if (fim == sql.npos) {
            return std::nullopt;
        }
        const auto conteudo = sql.substr(i, fim - i);
        if (std::ranges::any_of(conteudo, [](unsigned char c) { return c >= 'A' && c <= 'Z'; })) {
            return conteudo;
        }
        i = fim - 1;
    }
    return std::nullopt;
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

bool palavraSimples(const std::string& token) {
    return !token.empty() && (std::isalpha(static_cast<unsigned char>(token.front())) || token.front() == '_');
}

// "SELECT nome carga FROM ovelhas" é válido: carga vira o apelido de nome. Quem esqueceu a
// vírgula só vê uma coluna a menos; achamos o par para explicar o que aconteceu.
std::optional<std::pair<std::string, std::string>> apelidoSemVirgula(const std::vector<std::string>& tokens) {
    static constexpr std::string_view chaves[] = {
        "SELECT", "DISTINCT", "ALL", "AS", "FROM", "CASE", "WHEN", "THEN", "ELSE", "END", "AND", "OR",
        "NOT", "IS", "NULL", "IN", "LIKE", "ILIKE", "BETWEEN", "OVER", "FILTER", "ON", "TRUE", "FALSE",
    };
    const auto chave = [](const std::string& t) { return std::ranges::find(chaves, t) != std::end(chaves); };
    int nivel = 0;
    for (std::size_t i = 1; i + 1 < tokens.size(); ++i) {
        const auto& t = tokens[i];
        nivel += t == "(" ? 1 : t == ")" ? -1 : 0;
        if (nivel == 0 && t == "FROM") {
            return std::nullopt;
        }
        const auto& seguinte = tokens[i + 1];
        if (nivel == 0 && palavraSimples(t) && palavraSimples(seguinte) && !chave(t) && !chave(seguinte)
            && tokens[i - 1] != "." && (i + 2 >= tokens.size() || tokens[i + 2] != "(")) {
            return std::pair{t, seguinte};
        }
    }
    return std::nullopt;
}

bool temGroupBy(const std::vector<std::string>& tokens) {
    for (std::size_t i = 0; i + 1 < tokens.size(); ++i) {
        if (tokens[i] == "GROUP" && tokens[i + 1] == "BY") {
            return true;
        }
    }
    return false;
}

void diagnosticarGranularidade(std::vector<std::string>& pendencias, const std::vector<std::string>& tokens,
                               const Resultado& obtido, const Resultado& esperado) {
    if (!temGroupBy(tokens) || obtido.total <= esperado.total) {
        return;
    }
    pendencias.push_back(mensagem(
        "Diagnóstico de granularidade: seu GROUP BY criou mais grupos (" + std::to_string(obtido.total)
            + ") do que o esperado (" + std::to_string(esperado.total)
            + "). Pergunte-se: cada linha do resultado deve representar o quê? Colunas muito específicas (como o id de cada item) dividem um mesmo grupo.",
        "Granularity diagnosis: your GROUP BY produced more groups (" + std::to_string(obtido.total)
            + ") than expected (" + std::to_string(esperado.total)
            + "). Ask yourself: what should each output row represent? Overly specific columns (such as an individual row id) split one group into many."));
}

bool comparaComNullIgualdade(const std::vector<std::string>& tokens) {
    for (std::size_t i = 1; i < tokens.size(); ++i) {
        if (tokens[i] == "NULL" && (tokens[i - 1] == "=" || tokens[i - 1] == "<>" || tokens[i - 1] == "!=")) {
            return true;
        }
    }
    return false;
}

bool encerraFiltro(std::string_view t) {
    static constexpr std::string_view fins[] = {"GROUP", "ORDER", "LIMIT", "UNION", "EXCEPT", "INTERSECT"};
    return std::ranges::find(fins, t) != std::end(fins);
}

bool misturaAndOrSemParenteses(const std::vector<std::string>& tokens) {
    struct Estado { bool ativo = false, viuAnd = false, viuOr = false, between = false; } e;
    int nivel = 0;
    for (const auto& t : tokens) {
        nivel += (t == "(") - (t == ")");
        if (nivel != 0) continue;
        if (t == "WHERE" || t == "HAVING") { e = {true, false, false, false}; continue; }
        if (!e.ativo) continue;
        if (encerraFiltro(t)) {
            if (e.viuAnd && e.viuOr) return true;
            e.ativo = false;
            continue;
        }
        if (t == "BETWEEN") e.between = true;
        else if (t == "AND") { e.viuAnd |= !e.between; e.between = false; }
        else if (t == "OR") e.viuOr = true;
    }
    return e.ativo && e.viuAnd && e.viuOr;
}

std::string diagnosticarContraexemplo(const Resultado& outro, const Resultado& esperado,
                                      std::string_view falhaBase, bool detalhado, bool ordenada) {
    if (!outro.erro.empty()) {
        return mensagem("Sua consulta bateu nos dados visíveis, mas retornou erro em outro conjunto de teste (",
                        "Your query matched the visible data, but errored on another test dataset (")
            + outro.erro + ").";
    }
    std::string msg;
    if (outro.total != esperado.total) {
        msg = mensagem("Sua consulta bateu nos dados visíveis, mas em outro conjunto de teste devolveu ",
                       "Your query matched the visible data, but on another test dataset it returned ")
            + std::to_string(outro.total)
            + (outro.total == 1 ? mensagem(" linha quando o esperado era ", " row when ")
                                : mensagem(" linhas quando o esperado era ", " rows when "))
            + std::to_string(esperado.total)
            + mensagem(". ", " were expected. ")
            + std::string(falhaBase);
    } else {
        msg = std::string(falhaBase);
    }
    if (detalhado) {
        if (const auto exemplo = resumoContraexemplo(outro, esperado, ordenada); !exemplo.empty()) {
            msg += "\n   " + exemplo;
        }
    }
    return msg;
}

struct EstadoCriteriosConsulta {
    bool ordemImporta = false;
    bool temTecnicas = false;
    bool tecnicasOk = false;
    bool testouAlternativos = false;
    bool alternativosOk = false;
};

std::string textoDoMedidorConsulta(bool venceu, int pontos, std::size_t totalConjuntos) {
    if (venceu) {
        if (totalConjuntos <= 1) {
            return mensagem("Resultado confirmado no conjunto único da missão", "Result confirmed against the mission's single dataset");
        }
        if (totalConjuntos == 2) {
            return mensagem("Resultado confirmado nos 2 conjuntos", "Result confirmed against both datasets");
        }
        if (totalConjuntos == 3) {
            return mensagem("Resultado confirmado nos 3 conjuntos", "Result confirmed against all three datasets");
        }
        return mensagem("Resultado confirmado nos " + std::to_string(totalConjuntos) + " conjuntos",
                        "Result confirmed against all " + std::to_string(totalConjuntos) + " datasets");
    }
    if (pontos >= 85) {
        return mensagem("Quase lá · ajuste fino (ordem, desempate, coluna ou caso de borda)",
                        "Almost there · fine-tune ordering, tie-breakers, columns, or edge cases");
    }
    if (pontos >= 60) {
        return mensagem("No caminho certo · revise filtros, duplicatas ou valores",
                        "On the right track · refine filters, duplicates, or values");
    }
    if (pontos >= 30) {
        return mensagem("Parcial · parte do formato já bate; revise junções ou agrupamento",
                        "Partial match · review joins, filters, or grouping");
    }
    return mensagem("Ainda distante · confira as tabelas com /dados e as colunas pedidas",
                    "Still far · inspect tables with /data and check the requested columns");
}

void preencherCriteriosConsulta(Tentativa& t, const Resultado& r, const Resultado& esperado,
                                EstadoCriteriosConsulta estado) {
    const bool colsOk = colunasETiposBatem(r, esperado);
    const bool linhasOk = linhasMulticonjuntoBatem(r, esperado);
    t.criterios.push_back({mensagem("Colunas e tipos", "Columns and types"), colsOk});
    t.criterios.push_back({mensagem("Linhas e filtros", "Rows and filters"), linhasOk});
    if (estado.ordemImporta) {
        t.criterios.push_back({mensagem("Ordenação", "Ordering"), ordemBate(r, esperado)});
    }
    if (estado.temTecnicas) {
        t.criterios.push_back({mensagem("Técnicas exigidas", "Required techniques"), estado.tecnicasOk});
    }
    if (estado.testouAlternativos) {
        t.criterios.push_back({mensagem("Generalização (outros conjuntos)", "Generalization (hidden datasets)"), estado.alternativosOk});
    }
}

void preencherCriteriosChecagem(Tentativa& t, const Resultado& r, bool temPassos, bool passosOk,
                                bool temTecnicas, bool tecnicasOk) {
    const auto& linha = r.linhas.front();
    for (std::size_t i = 0; i < linha.size(); ++i) {
        t.criterios.push_back({std::string(traduzirCriterio(r.colunas[i])), linha[i] == Celula{"t"}});
    }
    if (temPassos) {
        t.criterios.push_back({mensagem("Passos do roteiro", "Required script steps"), passosOk});
    }
    if (temTecnicas) {
        t.criterios.push_back({mensagem("Técnicas exigidas", "Required techniques"), tecnicasOk});
    }
}

// Palpites extras quando o resultado não bate: texto com maiúsculas que zerou o resultado
// ou vírgula esquecida entre duas colunas.
void palpitesDoResultado(std::vector<std::string>& pendencias, std::string_view sql,
                         const std::vector<std::string>& tokens, const Resultado& obtido, const Resultado& esperado,
                         bool stringsConformes) {
    diagnosticarGranularidade(pendencias, tokens, obtido, esperado);
    if (comparaComNullIgualdade(tokens)) {
        pendencias.push_back(mensagem(
            "Diagnóstico: usar = NULL ou <> NULL produz desconhecido em SQL. Use IS NULL ou IS NOT NULL.",
            "Diagnosis: using = NULL or <> NULL yields unknown in SQL. Use IS NULL or IS NOT NULL."));
    }
    if (misturaAndOrSemParenteses(tokens)) {
        pendencias.push_back(mensagem(
            "Hipótese: seu filtro mistura AND e OR sem parênteses. Em SQL, AND é avaliado antes de OR — agrupe as alternativas entre parênteses.",
            "Hypothesis: your filter mixes AND and OR without parentheses. In SQL, AND binds tighter than OR — wrap the alternatives in parentheses."));
    }
    if (obtido.linhas.empty() && !esperado.linhas.empty()) {
        if (const auto literal = textoComMaiuscula(sql, stringsConformes)) {
            pendencias.push_back(mensagem("Nenhuma linha voltou. Textos entre aspas simples diferenciam maiúsculas: ", "No rows came back. Text in single quotes is case-sensitive: ")
                + std::string(*literal) + mensagem(" só encontra o valor escrito exatamente assim. Confira com SELECT DISTINCT na coluna.", " only matches a value written exactly that way. Check with SELECT DISTINCT on the column."));
        }
    }
    if (tokens.front() != "SELECT" || obtido.colunas.size() >= esperado.colunas.size()) {
        return;
    }
    if (const auto par = apelidoSemVirgula(tokens)) {
        auto [coluna, apelido] = *par;
        for (auto* nome : {&coluna, &apelido}) {
            std::ranges::transform(*nome, nome->begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        }
        pendencias.push_back(mensagem("Faltou uma vírgula? Em \"", "Missing a comma? In \"") + coluna + ' ' + apelido
            + mensagem("\", o PostgreSQL entende ", "\", PostgreSQL reads ") + apelido
            + mensagem(" como um apelido para ", " as an alias for ") + coluna + ".");
    }
}

bool alteraOBanco(std::string_view primeiro) {
    constexpr std::string_view comandos[] = {"DROP", "TRUNCATE", "DELETE", "UPDATE", "INSERT", "ALTER", "CREATE", "MERGE"};
    return std::ranges::find(comandos, primeiro) != std::end(comandos);
}

bool pareceConsulta(std::string_view primeiro) {
    return primeiro == "SELECT" || primeiro == "WITH" || primeiro == "TABLE"
        || primeiro == "VALUES" || primeiro == "(";
}
}

Tentativa Laboratorio::executar(std::string_view sql) try {
    const auto tokens = palavras(sql, stringsConformes());
    if (tokens.empty()) {
        return {};
    }
    return missao_.consulta ? julgarConsulta(sql, tokens) : julgarScript(sql, tokens);
} catch (const pg::EnvioInterrompido&) {
    limpar();
    prepConn_.reset();
    throw;
}

Tentativa Laboratorio::julgarConsulta(std::string_view sql, const std::vector<std::string>& tokens) {
    Tentativa t;
    if (!pareceConsulta(tokens.front())) {
        if (alteraOBanco(tokens.front())) {
            t.alertas.emplace_back(mensagem("Nesta missão o pasto é só de leitura: nada foi apagado nem alterado. Responda com uma consulta.",
                                            "This mission's pasture is read-only: nothing was dropped or changed. Answer with a query."));
        }
        t.pendencias.emplace_back(mensagem("Esta missão pede uma consulta que devolva linhas. Comece por SELECT ou WITH (use /dados para ver as tabelas ou /dica se precisar de ajuda).",
                                           "This mission needs a query that returns rows. Start with SELECT or WITH (use /data to inspect tables or /hint if you need help)."));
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
    auto r = consultaExecutor(sql);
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
    const auto& principal = conjuntos_.front();
    const auto problema = comparar(r, principal.esperado, missao_.ordemImporta);
    const bool principalOk = problema.empty();
    if (!principalOk) {
        t.pendencias.push_back(problema);
        palpitesDoResultado(t.pendencias, sql, tokens, r, principal.esperado, stringsConformes());
    }
    // Só vale conferir os outros conjuntos quando o principal já bateu.
    bool alternativosOk = true;
    for (auto conjunto = conjuntos_.begin() + 1; principalOk && alternativosOk && conjunto != conjuntos_.end(); ++conjunto) {
        auto outro = consultaValidacao(sql, conjunto->esquema);
        if (outro.excedeuLimite) {
            t.resultados.push_back(std::move(outro));
            return t;
        }
        if (!outro.erro.empty() || !comparar(outro, conjunto->esperado, missao_.ordemImporta).empty()) {
            alternativosOk = false;
            t.pendencias.push_back(diagnosticarContraexemplo(outro, conjunto->esperado, conjunto->falha,
                                                             errosDetalhados_, missao_.ordemImporta));
        }
    }
    t.venceu = t.pendencias.empty();
    preencherCriteriosConsulta(t, r, principal.esperado,
                               {missao_.ordemImporta, !missao_.termos.empty(), termos.empty(),
                                principalOk && conjuntos_.size() > 1, alternativosOk});
    const int pontos = t.venceu ? 100 : std::min(25 + tecnica + pontosDasLinhas(r, principal.esperado, missao_.ordemImporta), 95);
    t.medidor = Medidor{pontos, textoDoMedidorConsulta(t.venceu, pontos, conjuntos_.size())};
    t.resultados.push_back(std::move(r));
    return t;
}

Tentativa Laboratorio::julgarScript(std::string_view sql, const std::vector<std::string>& tokens) {
    Tentativa t;
    const auto estadoAntes = estadoDaTransacao();
    const auto comandosAntes = comandos_.size();
    t.resultados = script(sql);
    const auto estado = estadoDaTransacao();
    const bool emTransacao = estado == PQTRANS_INTRANS;
    const bool alterouCatalogo = emTransacao && alterouCatalogoNaTransacao(t.resultados);
    // Sincroniza evidências pedagógicas (comandos_) com o efeito real do PostgreSQL:
    // quando um roteiro falha em transação implícita sem COMMIT prévio, o banco desfaz tudo
    // e BancadaSql omite o envio do histórico — portanto os comandos descartados não devem
    // contar como checkpoints pedagógicos.
    bool houveErro = false;
    bool houveCommitAntesDoErro = false;
    bool commitVisto = false;
    for (const auto& r : t.resultados) {
        if (!r.erro.empty()) {
            houveErro = true;
            if (commitVisto) {
                houveCommitAntesDoErro = true;
            }
        } else if (r.comando == "COMMIT") {
            commitVisto = true;
        }
    }
    if (estadoAntes == PQTRANS_IDLE && estado == PQTRANS_IDLE && houveErro && !houveCommitAntesDoErro) {
        comandos_.resize(comandosAntes);
    }
    if (estado == PQTRANS_IDLE || (emTransacao && (alterouCatalogo || acessouDadosNaTransacao(t.resultados)))) {
        conferirArmazenamento(execConn_);
    } else if (std::ranges::any_of(t.resultados, [](const Resultado& r) { return r.comando == "COMMIT"; })) {
        // COMMIT AND CHAIN pode deixar uma transação nova, ainda sem snapshot.
        conferirArmazenamento(prepConn_);
    }
    // A inspeção faz SELECT no catálogo. Logo após BEGIN, ocupar essa primeira leitura
    // impediria o jogador de escolher o isolamento com SET TRANSACTION.
    if (estado == PQTRANS_IDLE || alterouCatalogo) {
        if (const auto sumiram = conferirRebanho(); !sumiram.empty()) {
            t.alertas.push_back(avisoDeRebanho(sumiram, emTransacao));
        }
        if (estado == PQTRANS_IDLE && contarObjetosNoEsquema() > limiteObjetosBancada) {
            t.alertas.push_back(mensagem(
                "A bancada ultrapassou o limite de " + std::to_string(limiteObjetosBancada)
                    + " objetos no esquema. Remova objetos extras ou use /reiniciar.",
                "The workbench exceeded the limit of " + std::to_string(limiteObjetosBancada)
                    + " objects in the schema. Drop extra objects or use /reset."));
        }
    }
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
    const auto faltam = passosRestantes();
    const auto termosFaltando = ausentes(missao_.termos, [&](auto termo) {
        return std::ranges::find(termosVistos_, termo) != termosVistos_.end();
    });
    // Rodar um comando não prova nada sobre o estado; o medidor só sobe com os passos e
    // as técnicas pedidas, e para em 75% até o /checar confirmar o banco.
    if (const auto valor = progresso({{55, faltam.size(), missao_.passos.size()},
                                      {20, termosFaltando.size(), missao_.termos.size()}}, 75)) {
        auto criterio = missao_.passosEmOrdem && !faltam.empty()
            ? mensagem("Próximo passo do roteiro: ", "Next step in the script: ") + std::string(faltam.front())
            : mensagem("Roteiro executado; use /checar para confirmar o estado", "Steps run so far; use /check to verify the database state");
        t.medidor = Medidor{*valor, std::move(criterio)};
    } else if (aceito) {
        t.pendencias.emplace_back(mensagem("Executado. Use /checar para conferir o estado do banco.", "Done. Use /check to verify the database state."));
    }
    return t;
}

Tentativa Laboratorio::checar() try {
    Tentativa t;
    if (missao_.consulta) {
        t.pendencias.emplace_back(mensagem("Envie sua consulta. A verificação ocorre assim que o PostgreSQL devolve as linhas.", "Submit your query. It will be checked when PostgreSQL returns the rows."));
        return t;
    }
    if (estadoDaTransacao() != PQTRANS_IDLE) {
        t.pendencias.emplace_back(mensagem("Encerre a transação com COMMIT ou ROLLBACK antes de checar.", "End the transaction with COMMIT or ROLLBACK before checking."));
        return t;
    }
    conferirArmazenamento(execConn_);
    // Sem as tabelas do início o teste de estado só daria um erro de catálogo.
    conferirRebanho();
    if (!tabelasPerdidas_.empty()) {
        t.alertas.push_back(avisoDeRebanho(tabelasPerdidas_, false));
        t.medidor = Medidor{0, mensagem("Faltam tabelas do desafio", "Challenge tables are missing")};
        return t;
    }
    if (contarObjetosNoEsquema() > limiteObjetosBancada) {
        t.alertas.push_back(mensagem(
            "A bancada ultrapassou o limite de " + std::to_string(limiteObjetosBancada)
                + " objetos no esquema. Remova objetos extras ou use /reiniciar.",
            "The workbench exceeded the limit of " + std::to_string(limiteObjetosBancada)
                + " objects in the schema. Drop extra objects or use /reset."));
        t.medidor = Medidor{0, mensagem("Limite de objetos da bancada excedido", "Workbench object limit exceeded")};
        return t;
    }
    // A verificação roda numa conexão limpa com o papel executor do slot (nunca pastor e sem
    // objetos pg_temp ou SET ROLE deixados na sessão interativa), mantendo pg_catalog à frente.
    JanelaSeguranca janela(*this);
    auto checarConn = abrirConexaoChecagem();
    const auto esquemaId = pg::identificadorSql(checarConn, esquema_);
    const auto inicio = pg::fixo(checarConn, "BEGIN; SET LOCAL search_path TO " + esquemaId + ", pg_temp;");
    auto r = inicio.erro.empty() ? pg::fixo(checarConn, missao_.verificacao) : inicio;
    if (checarConn && PQstatus(checarConn.get()) == CONNECTION_OK) {
        pg::fixo(checarConn, "ROLLBACK;");
    }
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
    const auto faltam = passosRestantes();
    if (!faltam.empty()) {
        if (missao_.passosEmOrdem) {
            t.pendencias.push_back(mensagem("Complete a sequência ", "Complete the sequence ")
                                  + listar(missao_.passos, " → ") + ".");
            t.pendencias.push_back(mensagem("Primeiro passo pendente: ", "First pending step: ")
                                  + std::string(faltam.front()) + ".");
        } else {
            t.pendencias.push_back(mensagem("Execute ", "Run ") + listar(faltam, ", ")
                                  + mensagem(" nesta missão.", " in this mission."));
        }
    }
    const auto termos = ausentes(missao_.termos, [&](auto termo) {
        return std::ranges::find(termosVistos_, termo) != termosVistos_.end();
    });
    if (!termos.empty()) {
        t.pendencias.push_back(mensagem("Execute a técnica da missão: ", "Use the technique for this mission: ") + listar(termos, ", ") + ".");
    }
    t.venceu = t.pendencias.empty();
    preencherCriteriosChecagem(t, r, !missao_.passos.empty(), faltam.empty(),
                               !missao_.termos.empty(), termos.empty());
    const int pontos = progresso({{65, falhasDeEstado, linha.size()},
                                  {25, faltam.size(), missao_.passos.size()},
                                  {10, termos.size(), missao_.termos.size()}}, 100).value_or(0);
    t.medidor = Medidor{t.venceu ? 100 : std::min(95, pontos),
                       t.venceu ? mensagem("Estado do banco confirmado", "Database state confirmed") : mensagem("Estimativa pelos testes de estado e pelo roteiro executado", "Estimate based on state checks and the statements run")};
    return t;
} catch (const pg::EnvioInterrompido&) {
    limpar();
    prepConn_.reset();
    throw;
}

std::vector<std::string_view> Laboratorio::passosRestantes() const {
    if (missao_.passosEmOrdem) {
        auto passo = missao_.passos.begin();
        for (const auto& tag : comandos_) {
            if (passo != missao_.passos.end() && ehComando(tag, *passo)) {
                ++passo;
            }
        }
        return {passo, missao_.passos.end()};
    }
    auto restante = missao_.passos;
    for (const auto& tag : comandos_) {
        const auto passo = std::ranges::find_if(restante, [&](auto p) { return ehComando(tag, p); });
        if (passo != restante.end()) {
            restante.erase(passo);
        }
    }
    return restante;
}
