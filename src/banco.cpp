#include "banco.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <utility>

namespace {
using Conexao = std::unique_ptr<PGconn, decltype(&PQfinish)>;
using Resposta = std::unique_ptr<PGresult, decltype(&PQclear)>;
constexpr int limiteVisual = 40;

std::string mensagem(const char* s) {
    std::string texto = s ? s : "";
    while (!texto.empty() && (texto.back() == '\n' || texto.back() == '\r')) {
        texto.pop_back();
    }
    return texto;
}

Resultado converter(PGresult* res, PGconn* conn) {
    Resultado saida;
    if (!res) {
        saida.erro = mensagem(PQerrorMessage(conn));
        return saida;
    }
    const auto estado = PQresultStatus(res);
    if (estado != PGRES_TUPLES_OK && estado != PGRES_COMMAND_OK && estado != PGRES_EMPTY_QUERY) {
        saida.erro = mensagem(PQresultErrorMessage(res));
        if (saida.erro.empty()) {
            saida.erro = "Tipo de operação fora do console de treino.";
        }
        const char* codigo = PQresultErrorField(res, PG_DIAG_SQLSTATE);
        if (codigo) {
            saida.codigo = codigo;
        }
        return saida;
    }
    saida.comando = PQcmdStatus(res);
    saida.total = PQntuples(res);
    const int ncolunas = PQnfields(res);
    for (int coluna = 0; coluna < ncolunas; ++coluna) {
        saida.colunas.emplace_back(PQfname(res, coluna));
        saida.tipos.push_back(PQftype(res, coluna));
    }
    for (int linha = 0; linha < std::min(saida.total, limiteVisual); ++linha) {
        Linha dados;
        for (int coluna = 0; coluna < ncolunas; ++coluna) {
            if (PQgetisnull(res, linha, coluna)) {
                dados.emplace_back(std::nullopt);
            } else {
                dados.emplace_back(std::in_place, PQgetvalue(res, linha, coluna),
                                   static_cast<std::size_t>(PQgetlength(res, linha, coluna)));
            }
        }
        saida.linhas.push_back(std::move(dados));
    }
    return saida;
}

Resultado fixo(PGconn* conn, std::string_view sql) {
    Resposta res(PQexec(conn, std::string(sql).c_str()), PQclear);
    return converter(res.get(), conn);
}

Resultado exigir(PGconn* conn, std::string_view sql) {
    auto r = fixo(conn, sql);
    if (!r.erro.empty()) {
        throw std::runtime_error(r.erro);
    }
    return r;
}

Conexao conectar(std::string_view dsn) {
    const auto alvo = std::string(dsn);
    const char* chaves[] = {"dbname", "connect_timeout", "client_encoding", nullptr};
    const char* valores[] = {alvo.c_str(), "5", "UTF8", nullptr};
    Conexao conn(PQconnectdbParams(chaves, valores, 1), PQfinish);
    if (PQstatus(conn.get()) != CONNECTION_OK) {
        throw std::runtime_error(mensagem(PQerrorMessage(conn.get())));
    }
    if (PQserverVersion(conn.get()) < 170000) {
        throw std::runtime_error("O laboratório usa PostgreSQL 17 ou superior.");
    }
    auto r = exigir(conn.get(), R"SQL(
        SELECT current_database() = 'sonhos_sql' AND current_user = 'pastor'
               AND NOT rolsuper AND NOT rolcreatedb AND NOT rolcreaterole
               AND EXISTS (SELECT FROM pg_roles WHERE rolname = 'vigia')
        FROM pg_roles WHERE rolname = current_user;
    )SQL");
    if (r.linhas.empty() || r.linhas.front().front() != Celula{"t"}) {
        throw std::runtime_error("Conecte ao banco do jogo (sonhos_sql) com o papel pastor e o papel vigia já criado.");
    }
    exigir(conn.get(), "SET statement_timeout = '4s'; SET lock_timeout = '2s'; SET work_mem = '4MB';");
    return conn;
}

bool caracterePalavra(char c) {
    const auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) || c == '_' || c == '$' || u >= 128;
}

std::vector<std::string> palavras(std::string_view sql) {
    std::vector<std::string> tokens;
    for (std::size_t i = 0; i < sql.size();) {
        const char c = sql[i];
        const auto atual = sql.substr(i);
        if (std::isspace(static_cast<unsigned char>(c))) {
            ++i;
        } else if (atual.starts_with("--")) {
            const auto fim = sql.find('\n', i + 2);
            i = fim == sql.npos ? sql.size() : fim + 1;
        } else if (atual.starts_with("/*")) {
            i += 2;
            int nivel = 1;
            while (i < sql.size() && nivel > 0) {
                if (sql.substr(i).starts_with("/*")) {
                    ++nivel;
                    i += 2;
                } else if (sql.substr(i).starts_with("*/")) {
                    --nivel;
                    i += 2;
                } else {
                    ++i;
                }
            }
        } else if (c == '\'' || c == '"') {
            const bool escape = c == '\'' && i > 0 && (sql[i-1] == 'E' || sql[i-1] == 'e')
                                && (i < 2 || !caracterePalavra(sql[i-2]));
            tokens.emplace_back(1, c);
            ++i;
            while (i < sql.size()) {
                const char ler = sql[i++];
                if (escape && ler == '\\' && i < sql.size()) {
                    ++i;
                } else if (ler == c) {
                    if (i < sql.size() && sql[i] == c) {
                        ++i;
                    } else {
                        break;
                    }
                }
            }
        } else if (c == '$') {
            const auto fimTag = sql.find('$', i + 1);
            const auto meio = fimTag == sql.npos ? std::string_view{} : sql.substr(i + 1, fimTag - i - 1);
            if (fimTag != sql.npos && std::ranges::all_of(meio, caracterePalavra)
                && (meio.empty() || !std::isdigit(static_cast<unsigned char>(meio.front())))) {
                const auto marca = sql.substr(i, fimTag - i + 1);
                const auto fim = sql.find(marca, fimTag + 1);
                i = fim == sql.npos ? sql.size() : fim + marca.size();
            } else {
                ++i;
            }
            tokens.emplace_back("$");
        } else if (caracterePalavra(c)) {
            const auto comeco = i++;
            while (i < sql.size() && caracterePalavra(sql[i])) {
                ++i;
            }
            std::string token(sql.substr(comeco, i - comeco));
            std::ranges::transform(token, token.begin(), [](unsigned char v) {
                return static_cast<char>(std::toupper(v));
            });
            tokens.push_back(std::move(token));
        } else {
            tokens.emplace_back(1, c);
            ++i;
        }
    }
    return tokens;
}

bool temTermo(const std::vector<std::string>& tokens, std::string_view termo) {
    const auto esperado = palavras(termo);
    return std::search(tokens.begin(), tokens.end(), esperado.begin(), esperado.end()) != tokens.end();
}

int familia(Oid tipo) {
    switch (tipo) {
        case 19: case 25: case 1042: case 1043: return -1; // name, text, char, varchar
        case 20: case 21: case 23: case 1700: return -2; // bigint, smallint, integer, numeric
        default: return static_cast<int>(tipo);
    }
}

std::vector<Linha> normalizar(const Resultado& resultado, bool ordenado) {
    auto linhas = resultado.linhas;
    for (auto& linha : linhas) {
        for (std::size_t i = 0; i < linha.size(); ++i) {
            if (familia(resultado.tipos[i]) == -2 && linha[i]) {
                auto& numero = *linha[i];
                const auto ponto = numero.find('.');
                if (ponto != numero.npos && numero.find_first_not_of('0', ponto + 1) == numero.npos) {
                    numero.resize(ponto);
                }
            }
        }
    }
    if (!ordenado) {
        std::sort(linhas.begin(), linhas.end());
    }
    return linhas;
}

std::string comparar(const Resultado& resultado, const Resultado& esperado, bool ordenado) {
    if (resultado.colunas.size() != esperado.colunas.size()) {
        return "Mostre " + std::to_string(esperado.colunas.size())
            + (esperado.colunas.size() == 1 ? " coluna." : " colunas, na ordem do enunciado.");
    }
    for (std::size_t i = 0; i < resultado.tipos.size(); ++i) {
        if (familia(resultado.tipos[i]) != familia(esperado.tipos[i])) {
            return "O tipo da coluna " + std::to_string(i + 1) + " não corresponde ao que a missão pede.";
        }
    }
    if (resultado.total != esperado.total) {
        return std::string(resultado.total == 1 ? "Veio 1 linha" : "Vieram " + std::to_string(resultado.total) + " linhas")
             + ". Neste conjunto, o Farol esperava " + std::to_string(esperado.total) + ".";
    }
    if (normalizar(resultado, ordenado) == normalizar(esperado, ordenado)) {
        return {};
    }
    if (ordenado && normalizar(resultado, false) == normalizar(esperado, false)) {
        return "As linhas estão certas. Confira a ordem e os critérios de desempate.";
    }
    return "Confira os valores, as colunas e as condições pedidas pela missão.";
}

bool equivale(std::string_view tag, std::string_view passo) {
    return tag == passo || tag.starts_with(std::string(passo) + " ");
}

std::string descricaoPassos(const std::vector<std::string_view>& passos) {
    std::string lista;
    for (const auto passo : passos) {
        if (!lista.empty()) {
            lista += " → ";
        }
        lista += passo;
    }
    return lista;
}
}

void verificarConexao(std::string_view conexao) {
    conectar(conexao);
}

Laboratorio::Laboratorio(std::string_view conexao, const Missao& missao)
    : missao_(missao), conn_(conectar(conexao)) {
    const auto sufixo = std::chrono::steady_clock::now().time_since_epoch().count();
    esquema_ = "ov_" + std::to_string(PQbackendPID(conn_.get())) + "_" + std::to_string(sufixo);
    if (std::ranges::find(missao_.passos, "BEGIN") != missao_.passos.end()) {
        PQsetNoticeReceiver(conn_.get(), receberAviso, this);
    }
    try {
        criarEsquema(esquema_, missao_.seed);
        if (missao_.consulta) {
            alternativo_ = esquema_ + "_eco";
            criarEsquema(alternativo_, missao_.seedAlternativo);
        }
        exigir(conn_.get(), "SET search_path TO " + esquema_ + ", pg_catalog");
        if (missao_.consulta) {
            esperado_ = consulta(missao_.exemplo, esquema_);
            esperadoAlternativo_ = consulta(missao_.exemplo, alternativo_);
            if (!esperado_.erro.empty() || !esperadoAlternativo_.erro.empty()) {
                throw std::runtime_error("Falha na consulta de referência: "
                  + esperado_.erro + esperadoAlternativo_.erro);
            }
        }
        if (missao_.exemplo.starts_with("EXPLAIN ")) {
            sqlPlano_ = missao_.exemplo.substr(0, missao_.exemplo.find(';') + 1);
            planoOriginal_ = exigir(conn_.get(), sqlPlano_);
        }
    } catch (...) {
        limpar();
        throw;
    }
}

Laboratorio::~Laboratorio() {
    limpar();
}

void Laboratorio::criarEsquema(const std::string& esquema, std::string_view seed) {
    exigir(conn_.get(), "BEGIN; CREATE SCHEMA " + esquema + "; GRANT USAGE ON SCHEMA "
                         + esquema + " TO vigia; SET LOCAL search_path TO " + esquema + ", pg_catalog;");
    if (!seed.empty()) {
        exigir(conn_.get(), seed);
    }
    exigir(conn_.get(), "COMMIT;");
}

void Laboratorio::limpar() noexcept {
    if (PQtransactionStatus(conn_.get()) == PQTRANS_UNKNOWN) {
        return;
    }
    try {
        if (PQtransactionStatus(conn_.get()) != PQTRANS_IDLE) {
            fixo(conn_.get(), "ROLLBACK;");
        }
        fixo(conn_.get(), "RESET ROLE; RESET SESSION AUTHORIZATION; SET client_min_messages TO warning;");
        if (!alternativo_.empty()) {
            fixo(conn_.get(), "DROP SCHEMA IF EXISTS " + alternativo_ + " CASCADE;");
        }
        fixo(conn_.get(), "DROP SCHEMA IF EXISTS " + esquema_ + " CASCADE;");
    } catch (...) {
        // O encerramento da conexão também desfaz qualquer transação ainda aberta.
    }
}

Resultado Laboratorio::consulta(std::string_view sql, const std::string& esquema) {
    const auto inicio = fixo(conn_.get(), "BEGIN READ ONLY; SET LOCAL search_path TO " + esquema + ", pg_catalog;");
    if (!inicio.erro.empty()) {
        fixo(conn_.get(), "ROLLBACK;");
        return inicio;
    }
    Resposta res(PQexecParams(conn_.get(), std::string(sql).c_str(), 0,
                              nullptr, nullptr, nullptr, nullptr, 0), PQclear);
    auto r = converter(res.get(), conn_.get());
    fixo(conn_.get(), "ROLLBACK;");
    return r;
}

void Laboratorio::receberAviso(void* contexto, const PGresult* aviso) noexcept {
    const char* codigo = PQresultErrorField(aviso, PG_DIAG_SQLSTATE);
    if (codigo && std::string_view(codigo) == "P0OV1") {
        // NOTICES já enviados continuam no histórico mesmo depois de um ROLLBACK.
        try {
            auto& lab = *static_cast<Laboratorio*>(contexto);
            if (const char* teste = PQresultErrorField(aviso, PG_DIAG_MESSAGE_PRIMARY)) {
                lab.avisosDoPainel_.emplace_back(teste);
            }
        } catch (...) {
            // A callback da libpq não pode propagar exceções.
        }
    } else if (const char* texto = PQresultErrorMessage(aviso)) {
        std::fputs(texto, stderr);
    }
}

std::vector<Resultado> Laboratorio::script(std::string_view sql) {
    avisosDoPainel_.clear();
    if (!PQsendQuery(conn_.get(), std::string(sql).c_str())) {
        return {converter(nullptr, conn_.get())};
    }
    std::vector<Resultado> respostas;
    while (Resposta res{PQgetResult(conn_.get()), PQclear}) {
        const auto estado = PQresultStatus(res.get());
        if (estado == PGRES_COPY_IN) {
            PQputCopyEnd(conn_.get(), "Use INSERT para carregar dados neste laboratório.");
            continue;
        }
        if (estado == PGRES_COPY_OUT) {
            char* dados = nullptr;
            while (PQgetCopyData(conn_.get(), &dados, 0) > 0) {
                PQfreemem(dados);
            }
        }
        auto r = converter(res.get(), conn_.get());
        if (!r.comando.empty()) {
            comandos_.push_back(r.comando);
            comandos_.insert(comandos_.end(), avisosDoPainel_.begin(), avisosDoPainel_.end());
        }
        avisosDoPainel_.clear();
        respostas.push_back(std::move(r));
    }
    return respostas;
}

Tentativa Laboratorio::executar(std::string_view sql) {
    Tentativa t;
    const auto tokens = palavras(sql);
    if (tokens.empty()) {
        return t;
    }
    if (missao_.consulta) {
        if (tokens.front() != "SELECT" && tokens.front() != "WITH"
            && tokens.front() != "TABLE" && tokens.front() != "VALUES" && tokens.front() != "(") {
            t.pendencias.emplace_back("Esta missão pede uma consulta SQL que devolva linhas.");
            return t;
        }
        auto r = consulta(sql, esquema_);
        if (r.erro.empty()) {
            for (const auto termo : missao_.termos) {
                if (!temTermo(tokens, termo)) {
                    t.pendencias.push_back("Experimente a técnica da missão: " + std::string(termo) + ".");
                }
            }
            const auto problema = comparar(r, esperado_, missao_.ordemImporta);
            if (!problema.empty()) {
                t.pendencias.push_back(problema);
            }
            if (t.pendencias.empty()) {
                auto eco = consulta(sql, alternativo_);
                if (!eco.erro.empty() || !comparar(eco, esperadoAlternativo_, missao_.ordemImporta).empty()) {
                    t.pendencias.emplace_back("Passou com os dados do mapa, mas o eco usa outros valores. Confira se a lógica funciona com linhas diferentes.");
                }
            }
            t.venceu = t.pendencias.empty();
        }
        t.resultados.push_back(std::move(r));
        return t;
    }
    t.resultados = script(sql);
    if (std::ranges::all_of(t.resultados, [](const auto& r) { return r.erro.empty(); })) {
        for (const auto termo : missao_.termos) {
            if (temTermo(tokens, termo) && std::ranges::find(termosVistos_, termo) == termosVistos_.end()) {
                termosVistos_.push_back(termo);
            }
        }
    }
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

    auto r = fixo(conn_.get(), missao_.verificacao);
    if (!r.erro.empty()) {
        t.pendencias.emplace_back("O laboratório não encontrou a estrutura pedida. Confira os nomes ou use /reiniciar.");
        t.resultados.push_back(std::move(r));
        return t;
    }
    if (r.linhas.empty()) {
        t.pendencias.emplace_back("A verificação não recebeu um resultado.");
        return t;
    }
    const auto& linha = r.linhas.front();
    for (std::size_t i = 0; i < linha.size(); ++i) {
        if (linha[i] != Celula{"t"}) {
            t.pendencias.push_back(r.colunas[i] + ".");
        }
    }
    if (missao_.passosEmOrdem) {
        auto passo = missao_.passos.begin();
        for (const auto& tag : comandos_) {
            if (passo != missao_.passos.end() && equivale(tag, *passo)) {
                ++passo;
            }
        }
        if (passo != missao_.passos.end()) {
            t.pendencias.push_back("Complete a sequência " + descricaoPassos(missao_.passos) + ".");
        }
    } else {
        for (const auto passo : missao_.passos) {
            if (std::ranges::none_of(comandos_, [&](const auto& tag) { return equivale(tag, passo); })) {
                t.pendencias.push_back("Execute " + std::string(passo) + " nesta missão.");
            }
        }
    }
    for (const auto termo : missao_.termos) {
        if (std::ranges::find(termosVistos_, termo) == termosVistos_.end()) {
            t.pendencias.push_back("Execute a técnica da missão: " + std::string(termo) + ".");
        }
    }
    t.venceu = t.pendencias.empty();
    return t;
}

std::vector<Resultado> Laboratorio::amostras() {
    std::vector<Resultado> amostras;
    const auto tabelas = fixo(conn_.get(), "SELECT tablename FROM pg_catalog.pg_tables WHERE schemaname = '"
                                          + esquema_ + "' ORDER BY tablename;");
    if (!tabelas.erro.empty()) {
        return {tabelas};
    }
    for (const auto& linha : tabelas.linhas) {
        std::unique_ptr<char, decltype(&PQfreemem)> nome(
            PQescapeIdentifier(conn_.get(), linha[0]->data(), linha[0]->size()), PQfreemem);
        if (nome) {
            auto r = fixo(conn_.get(), "SELECT * FROM " + esquema_ + "." + nome.get() + " LIMIT 8;");
            if (r.erro.empty()) {
                r.comando = *linha[0] + " (até oito linhas)";
            }
            amostras.push_back(std::move(r));
        }
    }
    return amostras;
}

std::optional<std::pair<Resultado, Tentativa>> Laboratorio::plano() {
    if (!planoOriginal_) {
        return std::nullopt;
    }
    return std::pair{*planoOriginal_, executar(sqlPlano_)};
}

std::string Laboratorio::statusTransacao() const {
    switch (PQtransactionStatus(conn_.get())) {
        case PQTRANS_INTRANS: return "[transação aberta] ";
        case PQTRANS_INERROR: return "[transação abortada] ";
        case PQTRANS_UNKNOWN: return "[conexão indisponível] ";
        default: return {};
    }
}
