#include "sql/conexao.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <stdexcept>

namespace pg {
constexpr int limiteVisual = 40;

static std::string limparMensagemPg(const char* s) {
    std::string texto = s ? s : "";
    while (!texto.empty() && (texto.back() == '\n' || texto.back() == '\r')) {
        texto.pop_back();
    }
    return texto;
}

Resultado converter(PGresult* res, PGconn* conn) {
    Resultado saida;
    if (!res) {
        saida.erro = limparMensagemPg(PQerrorMessage(conn));
        return saida;
    }
    const auto estado = PQresultStatus(res);
    if (estado != PGRES_TUPLES_OK && estado != PGRES_COMMAND_OK && estado != PGRES_EMPTY_QUERY) {
        saida.erro = limparMensagemPg(PQresultErrorMessage(res));
        if (saida.erro.empty()) {
            saida.erro = mensagem("Tipo de operação fora do console de treino.", "This operation is outside the training console.");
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
        throw std::runtime_error(limparMensagemPg(PQerrorMessage(conn.get())));
    }
    if (PQserverVersion(conn.get()) < 170000) {
        throw std::runtime_error(mensagem("O laboratório usa PostgreSQL 17 ou superior.", "The lab requires PostgreSQL 17 or later."));
    }
    auto r = exigir(conn.get(), R"SQL(
        SELECT current_database() = 'sonhos_sql' AND current_user = 'pastor'
               AND NOT rolsuper AND NOT rolcreatedb AND NOT rolcreaterole
               AND EXISTS (SELECT FROM pg_roles WHERE rolname = 'vigia')
        FROM pg_roles WHERE rolname = current_user;
    )SQL");
    if (r.linhas.empty() || r.linhas.front().front() != Celula{"t"}) {
        throw std::runtime_error(mensagem("Conecte ao banco do jogo (sonhos_sql) com o papel pastor e o papel vigia já criado.", "Connect to the game database (sonhos_sql) as pastor, with the vigia role already created."));
    }
    exigir(conn.get(), "SET statement_timeout = '4s'; SET lock_timeout = '2s'; SET work_mem = '4MB';");
    return conn;
}

}
