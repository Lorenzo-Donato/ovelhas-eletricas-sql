#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#else
#include <poll.h>
#endif

#include "sql/conexao.hpp"
#include "i18n/idioma.hpp"
#include "nucleo/interrupcao.hpp"
#include "nucleo/limites.hpp"

#include <pg_config.h>

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

namespace pg {
namespace {
using Relogio = std::chrono::steady_clock;
using namespace std::chrono_literals;

int tempoDeEspera(Relogio::time_point prazo) {
    const auto ms = std::chrono::ceil<std::chrono::milliseconds>(prazo - Relogio::now());
    return static_cast<int>(std::clamp(ms, 0ms, 50ms).count());
}

int eventosDoSocket(int socket, short interesse, int ms) {
    if (socket < 0) {
        return -1;
    }
#ifdef _WIN32
    WSAPOLLFD descritor{static_cast<SOCKET>(socket), interesse, 0};
    const auto resultado = WSAPoll(&descritor, 1, ms);
    if (resultado == SOCKET_ERROR && WSAGetLastError() == WSAEINTR) {
        return 0;
    }
#else
    pollfd descritor{socket, interesse, 0};
    const auto resultado = poll(&descritor, 1, ms);
    if (resultado < 0 && errno == EINTR) {
        return 0;
    }
#endif
    return resultado > 0 ? descritor.revents : resultado;
}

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

bool cancelar(PGconn* conn, Relogio::time_point prazo) {
#if PG_VERSION_NUM >= 170000
    const std::unique_ptr<PGcancelConn, decltype(&PQcancelFinish)> pedido(PQcancelCreate(conn), PQcancelFinish);
    if (!pedido || !PQcancelStart(pedido.get())) {
        return false;
    }
    auto estado = PGRES_POLLING_WRITING;
    while (Relogio::now() < prazo) {
        const short interesse = estado == PGRES_POLLING_READING ? POLLIN : POLLOUT;
        const auto evento = eventosDoSocket(PQcancelSocket(pedido.get()), interesse, tempoDeEspera(prazo));
        if (evento < 0 || (evento & POLLNVAL)) {
            return false;
        }
        if (evento == 0) {
            continue;
        }
        estado = PQcancelPoll(pedido.get());
        if (estado == PGRES_POLLING_OK || estado == PGRES_POLLING_FAILED) {
            return estado == PGRES_POLLING_OK;
        }
    }
#else
    (void)conn;
    (void)prazo;
#endif
    return false;
}

bool drenarCancelamento(PGconn* conn, Relogio::time_point prazo) {
    while (Relogio::now() < prazo) {
        if (PQisBusy(conn)) {
            const auto evento = eventosDoSocket(PQsocket(conn), POLLIN, tempoDeEspera(prazo));
            if (evento < 0 || (evento & POLLNVAL) || (evento > 0 && !PQconsumeInput(conn))) {
                return false;
            }
            continue;
        }
        const Resposta resposta(PQgetResult(conn), PQclear);
        if (!resposta) {
            const auto estado = PQtransactionStatus(conn);
            return estado == PQTRANS_IDLE || estado == PQTRANS_INTRANS || estado == PQTRANS_INERROR;
        }
        const auto estado = PQresultStatus(resposta.get());
        if (estado == PGRES_COPY_IN || estado == PGRES_COPY_OUT || estado == PGRES_COPY_BOTH) {
            return false;
        }
    }
    return false;
}

std::string mensagemDoLimite(bool linhas) {
    if (linhas) {
        return mensagem("O resultado excede o limite de ", "The result exceeds the limit of ")
            + std::to_string(limiteLinhasResultado) + mensagem(" linhas.", " rows.");
    }
    return mensagem("O resultado excede o orçamento de ", "The result exceeds the budget of ")
        + std::to_string(limiteBytesResultado / (1024 * 1024)) + mensagem(" MiB para as linhas.", " MiB for result rows.");
}

std::string limparMensagemPg(const char* s) {
    const std::string_view original = s ? s : "";
    std::string texto(original.substr(0, limiteBytesDiagnostico));
    while (!texto.empty() && (texto.back() == '\n' || texto.back() == '\r')) {
        texto.pop_back();
    }
    if (original.size() > limiteBytesDiagnostico) {
        texto += mensagem(" [diagnóstico abreviado]", " [diagnostic shortened]");
    }
    return texto;
}

double milissegundosDesde(Relogio::time_point inicio) {
    return std::chrono::duration<double, std::milli>(Relogio::now() - inicio).count();
}
}

std::string identificadorSql(Conexao& conn, std::string_view nome) {
    if (!conn) {
        throw std::runtime_error(mensagem("Conexão indisponível para escapar identificador.",
                                          "Connection unavailable to escape identifier."));
    }
    std::unique_ptr<char, decltype(&PQfreemem)> escapado(
        PQescapeIdentifier(conn.get(), nome.data(), nome.size()), PQfreemem);
    if (!escapado) {
        throw std::runtime_error(limparMensagemPg(PQerrorMessage(conn.get())));
    }
    return std::string(escapado.get());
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
        if (const char* codigo = PQresultErrorField(res, PG_DIAG_SQLSTATE)) {
            saida.codigo = codigo;
        }
        if (const char* pos = PQresultErrorField(res, PG_DIAG_STATEMENT_POSITION)) {
            int valor = 0;
            const auto fim = pos + std::strlen(pos);
            if (std::from_chars(pos, fim, valor).ec == std::errc{} && valor > 0) {
                saida.posicaoErro = valor;
            }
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

namespace {
std::string mensagemDeInterrupcao(MotivoInterrupcao motivo) {
    std::string inicio;
    switch (motivo) {
        case MotivoInterrupcao::jogador:
            inicio = mensagem("Envio interrompido.", "Submission interrupted.");
            break;
        case MotivoInterrupcao::prazo:
            inicio = mensagem("O envio excedeu o prazo do laboratório.", "The submission exceeded the lab deadline.");
            break;
        case MotivoInterrupcao::armazenamento: {
            const auto mib = std::to_string(limiteArmazenamentoBancada / (1024 * 1024));
            inicio = mensagem("A bancada excedeu o limite de " + mib + " MiB de armazenamento.",
                              "The workbench exceeded the " + mib + " MiB storage limit.");
            break;
        }
        case MotivoInterrupcao::medicao:
            inicio = mensagem("O laboratório não conseguiu medir o armazenamento da bancada.",
                              "The lab could not measure workbench storage.");
            break;
    }
    return inicio + mensagem(" Reabra a bancada para retomar o histórico salvo.",
                            " Reopen the console to resume saved work.");
}
}

EnvioInterrompido::EnvioInterrompido(MotivoInterrupcao motivo)
    : std::runtime_error(mensagemDeInterrupcao(motivo)), motivo_(motivo) {}

LeitorResultados::LeitorResultados(Conexao& conn, std::string_view sql, ProtocoloSql protocolo,
                                   std::span<const std::string_view> parametros)
    : conn_(conn), sqlOriginal_(sql), inicio_(Relogio::now()), inicioInstrucao_(inicio_),
      prazo_(inicio_ + prazoEnvioSql), cancelarAoExceder_(protocolo == ProtocoloSql::consulta) {
    if (!conn_ || PQsetnonblocking(conn_.get(), 1) != 0) {
        falhaDeTransporte();
    }
    conferirPrazo();
    std::vector<std::string> copias;
    std::vector<const char*> ponteiros;
    copias.reserve(parametros.size());
    ponteiros.reserve(parametros.size());
    for (const auto param : parametros) {
        copias.emplace_back(param);
        ponteiros.push_back(copias.back().c_str());
    }
    const auto enviou = protocolo == ProtocoloSql::consulta
        ? PQsendQueryParams(conn_.get(), sqlOriginal_.c_str(), static_cast<int>(ponteiros.size()),
                            nullptr, ponteiros.empty() ? nullptr : ponteiros.data(), nullptr, nullptr, 0)
        : PQsendQuery(conn_.get(), sqlOriginal_.c_str());
    if (!enviou || !PQsetSingleRowMode(conn_.get())) {
        falhaDeTransporte();
    }
    descarregar();
    enviado_ = true;
}

void LeitorResultados::conferirPrazo() {
    const auto manual = consumirInterrupcao();
    if (!manual && Relogio::now() < prazo_) {
        return;
    }
    if (enviado_) {
        const auto fim = Relogio::now() + 750ms;
        const auto pedido = cancelar(conn_.get(), fim);
        if (!pedido || emCopia_ || !drenarCancelamento(conn_.get(), fim)) {
            conn_.reset();
        }
    } else {
        conn_.reset();
    }
    throw EnvioInterrompido(manual ? MotivoInterrupcao::jogador : MotivoInterrupcao::prazo);
}

[[noreturn]] void LeitorResultados::falhaDeTransporte() {
    conn_.reset();
    throw std::runtime_error(mensagem("A conexão com o PostgreSQL caiu. Reabra a bancada para retomar o histórico salvo.",
                                     "The PostgreSQL connection was lost. Reopen the console to resume saved work."));
}

void LeitorResultados::esperar(bool escrita) {
    conferirPrazo();
    const auto interesse = static_cast<short>(POLLIN | (escrita ? POLLOUT : 0));
    const auto evento = eventosDoSocket(PQsocket(conn_.get()), interesse, tempoDeEspera(prazo_));
    if (evento < 0 || (evento & POLLNVAL)) {
        falhaDeTransporte();
    }
    if ((evento & (POLLIN | POLLERR | POLLHUP)) && !PQconsumeInput(conn_.get())) {
        falhaDeTransporte();
    }
}

void LeitorResultados::descarregar() {
    while (true) {
        conferirPrazo();
        const auto estado = PQflush(conn_.get());
        if (estado == 0) {
            return;
        }
        if (estado < 0) {
            falhaDeTransporte();
        }
        esperar(true);
    }
}

void LeitorResultados::terminarCopia(ExecStatusType estado) {
    emCopia_ = true;
    if (estado == PGRES_COPY_IN) {
        int enviado;
        do {
            conferirPrazo();
            enviado = PQputCopyEnd(conn_.get(), texto("Use INSERT para carregar dados neste laboratório.",
                                                    "Use INSERT to load data in this lab.").data());
            if (enviado == 0) {
                descarregar();
            }
        } while (enviado == 0);
        if (enviado < 0) {
            falhaDeTransporte();
        }
        descarregar();
    } else {
        while (true) {
            conferirPrazo();
            char* dados = nullptr;
            const auto n = PQgetCopyData(conn_.get(), &dados, 1);
            PQfreemem(dados);
            if (n < 0) {
                break;
            }
            if (n == 0) {
                esperar();
            }
        }
    }
    emCopia_ = false;
}

std::optional<Resultado> LeitorResultados::proximo() {
    Resultado resultado;
    while (true) {
        conferirPrazo();
        while (PQisBusy(conn_.get())) {
            esperar();
        }
        Resposta res{PQgetResult(conn_.get()), PQclear};
        if (!res) {
            if (PQstatus(conn_.get()) != CONNECTION_OK) {
                falhaDeTransporte();
            }
            return std::nullopt;
        }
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
                    cancelar(conn_.get(), std::min(prazo_, Relogio::now() + 250ms));
                }
            } else {
                resultado.linhas.push_back(copiarLinha(res.get(), 0));
                ++linhas_;
                bytes_ += tamanho;
            }
            continue;
        }
        if (estado == PGRES_COPY_IN || estado == PGRES_COPY_OUT) {
            terminarCopia(estado);
            continue;
        }
        if (estado == PGRES_COPY_BOTH) {
            falhaDeTransporte();
        }
        const auto duracao = milissegundosDesde(inicioInstrucao_);
        inicioInstrucao_ = Relogio::now();
        if (limiteAtingido_ && (resultado.excedeuLimite || estado == PGRES_TUPLES_OK)) {
            resultado.comando = PQcmdStatus(res.get());
            resultado.duracaoMs = duracao;
            return resultado;
        }
        if (estado == PGRES_TUPLES_OK) {
            copiarCabecalho(resultado, res.get());
            resultado.total = static_cast<int>(resultado.linhas.size());
            resultado.duracaoMs = duracao;
            return resultado;
        }
        // Um erro depois de linhas parciais invalida o resultado inteiro.
        auto convertido = converter(res.get(), conn_.get());
        convertido.duracaoMs = duracao;
        if (!convertido.erro.empty()) {
            convertido.sqlOriginal = sqlOriginal_;
        }
        return convertido;
    }
}

Resultado consultar(Conexao& conn, std::string_view sql) {
    return consultarParametros(conn, sql, {});
}

Resultado consultarParametros(Conexao& conn, std::string_view sql, std::span<const std::string_view> parametros) {
    LeitorResultados leitor(conn, sql, ProtocoloSql::consulta, parametros);
    auto resultado = leitor.proximo();
    while (leitor.proximo()) {
    }
    return resultado ? std::move(*resultado) : converter(nullptr, conn.get());
}

Resultado fixo(Conexao& conn, std::string_view sql) {
    LeitorResultados leitor(conn, sql, ProtocoloSql::roteiro);
    Resultado ultimo;
    while (auto resultado = leitor.proximo()) {
        if (ultimo.erro.empty()) {
            ultimo = std::move(*resultado);
        }
    }
    return ultimo;
}

Resultado exigir(Conexao& conn, std::string_view sql) {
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
    exigir(conn, "SET search_path TO pg_catalog;");
    auto r = exigir(conn, R"SQL(
        WITH esperados(nome) AS (
            VALUES ('vigia'), ('guard')
            UNION ALL SELECT 'ovelhas_exec_' || n FROM generate_series(1, 16) AS n
            UNION ALL SELECT 'ovelhas_sec_' || n FROM generate_series(1, 4) AS n
            UNION ALL SELECT 'ovelhas_val_' || n FROM generate_series(1, 16) AS n
        )
        SELECT current_database() = 'sonhos_sql' AND session_user = 'pastor' AND current_user = 'pastor'
            AND (SELECT count(*) FROM pg_roles r JOIN esperados e ON e.nome = r.rolname) = 38
            AND NOT EXISTS (
                SELECT FROM pg_roles
                WHERE (rolname = 'pastor' OR rolname IN (SELECT nome FROM esperados)
                       OR pg_has_role(session_user, oid, 'MEMBER'))
                  AND (
                      (rolname <> 'pastor' AND rolname NOT IN (SELECT nome FROM esperados))
                      OR rolsuper OR rolcreatedb OR rolcreaterole OR rolreplication OR rolbypassrls
                      OR (rolname IN ('vigia', 'guard') AND rolcanlogin)
                      OR (rolname <> 'pastor' AND pg_has_role(session_user, oid, 'MEMBER WITH ADMIN OPTION'))
                      OR (rolname <> 'pastor' AND (
                          has_database_privilege(oid, current_database(), 'CREATE')
                          OR has_schema_privilege(oid, 'public', 'CREATE')
                      ))
                  )
            )
            AND NOT EXISTS (
                SELECT FROM pg_auth_members m
                JOIN pg_roles membro ON membro.oid = m.member
                JOIN pg_roles grupo ON grupo.oid = m.roleid
                WHERE (membro.rolname LIKE 'ovelhas_exec_%' OR membro.rolname LIKE 'ovelhas_val_%')
                   OR (membro.rolname LIKE 'ovelhas_sec_%'
                       AND (grupo.rolname NOT IN ('vigia', 'guard') OR m.admin_option OR m.inherit_option))
            );
    )SQL");
    if (r.linhas.empty() || r.linhas.front().front() != Celula{"t"}) {
        throw std::runtime_error(mensagem(
            "Use o banco sonhos_sql e os papéis configurados por bootstrap.sql e db/guard.sql. "
            "Os papéis de treino não podem ter privilégios administrativos ou associações adicionais.",
            "Use the sonhos_sql database and roles configured by bootstrap.sql and db/guard.sql. "
            "Training roles must have no administrative privileges or extra memberships."));
    }
    exigir(conn, "SET statement_timeout = '4s'; SET lock_timeout = '2s'; SET work_mem = '4MB'; "
                       "SET idle_in_transaction_session_timeout = '5min';");
    return conn;
}

Conexao conectarExecutor(std::string_view dsn, std::string_view papel, bool somenteLeitura) {
    const std::string alvo(dsn);
    const std::string usuario(papel);
    const char* senhaEnv = std::getenv("OVE_EXEC_PASSWORD");
    const char* senhaExec = (senhaEnv && *senhaEnv) ? senhaEnv : "ovelhas-exec-local";
    const char* chaves[] = {"dbname", "user", "password", "connect_timeout", "client_encoding", nullptr};
    const char* valores[] = {alvo.c_str(), usuario.c_str(), senhaExec, "5", "UTF8", nullptr};
    Conexao conn(PQconnectdbParams(chaves, valores, 1), PQfinish);
    if (PQstatus(conn.get()) != CONNECTION_OK) {
        throw std::runtime_error(limparMensagemPg(PQerrorMessage(conn.get())));
    }
    exigir(conn, "SET search_path TO pg_catalog;");
    const std::string_view parametros[] = {usuario};
    const auto check = consultarParametros(
        conn,
        "SELECT current_database() = 'sonhos_sql'"
        " AND session_user = $1 AND current_user = $1"
        " AND NOT pg_has_role('pastor', 'MEMBER')"
        " AND NOT has_database_privilege(current_database(), 'CREATE')"
        " AND NOT has_schema_privilege('public', 'CREATE')"
        " AND NOT EXISTS (SELECT FROM pg_proc p WHERE p.pronamespace = 'pg_catalog'::regnamespace"
        "   AND p.proname IN ('lo_creat','lo_create','lo_from_bytea','lo_import','lo_put','lowrite','lo_truncate','lo_truncate64')"
        "   AND has_function_privilege(p.oid, 'EXECUTE'));",
        parametros);
    if (!check.erro.empty() || check.linhas.empty() || check.linhas.front().front() != Celula{"t"}) {
        throw std::runtime_error(mensagem("Falha ao validar as permissões do papel da bancada. Confira a configuração de db/guard.sql.",
                                          "Failed to validate the workbench role permissions. Check the db/guard.sql setup."));
    }
    std::string sessao = "SET statement_timeout = '4s'; SET lock_timeout = '2s'; SET work_mem = '4MB'; "
                         "SET idle_in_transaction_session_timeout = '5min';";
    if (somenteLeitura) {
        sessao += " SET default_transaction_read_only = on;";
    }
    exigir(conn, sessao);
    return conn;
}

}
