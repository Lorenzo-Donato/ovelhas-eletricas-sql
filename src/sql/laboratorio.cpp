#include "sql/laboratorio.hpp"
#include "i18n/idioma.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <utility>

using namespace pg;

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
                throw std::runtime_error(mensagem("Falha na consulta de referência: ", "Reference query failed: ")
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
            PQputCopyEnd(conn_.get(), texto("Use INSERT para carregar dados neste laboratório.",
                                          "Use INSERT to load data in this lab.").data());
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
                r.comando = *linha[0] + mensagem(" (até oito linhas)", " (up to eight rows)");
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
        case PQTRANS_INTRANS: return mensagem("[transação aberta] ", "[open transaction] ");
        case PQTRANS_INERROR: return mensagem("[transação abortada] ", "[aborted transaction] ");
        case PQTRANS_UNKNOWN: return mensagem("[conexão indisponível] ", "[connection unavailable] ");
        default: return {};
    }
}
