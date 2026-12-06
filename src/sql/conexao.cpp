#include "sql/conexao.hpp"
#include "i18n/idioma.hpp"
#include "sql/limites.hpp"

#include <stdexcept>
#include <utility>

namespace pg {
namespace {
Linha copiarLinha(PGresult* res, int linha) {
    Linha dados;
    dados.reserve(PQnfields(res));
    for (int coluna = 0; coluna < PQnfields(res); ++coluna) {
        if (PQgetisnull(res, linha, coluna)) {
            dados.emplace_back(std::nullopt);
        } else {
            dados.emplace_back(std::in_place, PQgetvalue(res, linha, coluna),
                               static_cast<std::size_t>(PQgetlength(res, linha, coluna)));
        }
    }
    return dados;
}

void copiarCabecalho(Resultado& resultado, PGresult* res) {
    resultado.comando = PQcmdStatus(res);
    for (int coluna = 0; coluna < PQnfields(res); ++coluna) {
        resultado.colunas.emplace_back(PQfname(res, coluna));
        resultado.tipos.push_back(PQftype(res, coluna));
    }
}

std::size_t tamanhoDaLinha(PGresult* res) {
    std::size_t bytes = sizeof(Linha) + static_cast<std::size_t>(PQnfields(res)) * sizeof(Celula);
    for (int coluna = 0; coluna < PQnfields(res); ++coluna) {
        if (!PQgetisnull(res, 0, coluna)) {
            bytes += static_cast<std::size_t>(PQgetlength(res, 0, coluna)) + 1;
        }
    }
    return bytes;
}

void cancelar(PGconn* conn) {
    // A API está disponível também na libpq do Debian usada no Dockerfile.
    std::unique_ptr<PGcancel, decltype(&PQfreeCancel)> pedido(PQgetCancel(conn), PQfreeCancel);
    if (pedido) {
        char erro[256]{};
        PQcancel(pedido.get(), erro, sizeof(erro));
    }
}

std::string mensagemDoLimite(bool linhas) {
    if (linhas) {
        return mensagem("O resultado excede o limite de ", "The result exceeds the limit of ")
            + std::to_string(limiteLinhasResultado) + mensagem(" linhas.", " rows.");
    }
    return mensagem("O resultado excede o orçamento de ", "The result exceeds the budget of ")
        + std::to_string(limiteBytesResultado / (1024 * 1024)) + mensagem(" MiB para as linhas.", " MiB for result rows.");
}
}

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
    copiarCabecalho(saida, res);
    saida.total = PQntuples(res);
    saida.linhas.reserve(saida.total);
    for (int linha = 0; linha < saida.total; ++linha) {
        saida.linhas.push_back(copiarLinha(res, linha));
    }
    return saida;
}

LeitorResultados::LeitorResultados(PGconn* conn, bool cancelarAoExceder)
    : conn_(conn), cancelarAoExceder_(cancelarAoExceder) {
    if (!PQsetSingleRowMode(conn_)) {
        throw std::runtime_error(mensagem("Não foi possível receber o resultado linha a linha. Reinicie a bancada.",
                                          "Could not receive rows individually. Reset the console."));
    }
}

std::optional<Resultado> LeitorResultados::proximo() {
    Resultado resultado;
    while (Resposta res{PQgetResult(conn_), PQclear}) {
        const auto estado = PQresultStatus(res.get());
        if (estado == PGRES_SINGLE_TUPLE) {
            if (limiteAtingido_) {
                continue;
            }
            const auto tamanho = tamanhoDaLinha(res.get());
            const bool muitasLinhas = linhas_ == limiteLinhasResultado;
            if (muitasLinhas || tamanho > limiteBytesResultado - bytes_) {
                limiteAtingido_ = true;
                resultado = {};
                resultado.excedeuLimite = true;
                resultado.erro = mensagemDoLimite(muitasLinhas);
                if (cancelarAoExceder_) {
                    res.reset();
                    cancelar(conn_);
                }
            } else {
                resultado.linhas.push_back(copiarLinha(res.get(), 0));
                ++linhas_;
                bytes_ += tamanho;
            }
            continue;
        }
        if (estado == PGRES_COPY_IN) {
            PQputCopyEnd(conn_, texto("Use INSERT para carregar dados neste laboratório.",
                                     "Use INSERT to load data in this lab.").data());
            continue;
        }
        if (estado == PGRES_COPY_OUT) {
            char* dados = nullptr;
            while (PQgetCopyData(conn_, &dados, 0) > 0) {
                PQfreemem(dados);
            }
        }
        if (limiteAtingido_ && (resultado.excedeuLimite || estado == PGRES_TUPLES_OK)) {
            resultado.comando = PQcmdStatus(res.get());
            return resultado;
        }
        if (estado == PGRES_TUPLES_OK) {
            copiarCabecalho(resultado, res.get());
            resultado.total = static_cast<int>(resultado.linhas.size());
            return resultado;
        }
        // Um erro depois de linhas parciais invalida o resultado inteiro.
        return converter(res.get(), conn_);
    }
    return std::nullopt;
}

Resultado consultar(PGconn* conn, std::string_view sql) {
    if (!PQsendQueryParams(conn, std::string(sql).c_str(), 0, nullptr, nullptr, nullptr, nullptr, 0)) {
        return converter(nullptr, conn);
    }
    LeitorResultados leitor(conn, true);
    auto resultado = leitor.proximo();
    // A conexão só pode receber o próximo comando depois de esgotar os resultados.
    while (leitor.proximo()) {
    }
    return resultado ? std::move(*resultado) : converter(nullptr, conn);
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
               AND NOT rolreplication AND NOT rolbypassrls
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
