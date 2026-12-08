#include "sql/laboratorio.hpp"
#include "i18n/idioma.hpp"
#include "sql/sugestao.hpp"

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <utility>

using namespace pg;

void verificarConexao(std::string_view conexao) {
    conectar(conexao);
}

Laboratorio::Laboratorio(std::string_view conexao, const Missao& missao, bool errosDetalhados,
                         std::string_view dadosProcedurais)
    : missao_(missao), conn_(conectar(conexao)) {
    if (!errosDetalhados) {
        PQsetErrorVerbosity(conn_.get(), PQERRORS_TERSE);
    }
    const auto sufixo = std::chrono::steady_clock::now().time_since_epoch().count();
    esquema_ = "ov_" + std::to_string(PQbackendPID(conn_.get())) + "_" + std::to_string(sufixo);
    usarPainel_ = std::ranges::find(missao_.passos, "BEGIN") != missao_.passos.end();
    PQsetNoticeReceiver(conn_.get(), receberAviso, this);
    try {
        criarEsquema(esquema_, missao_.seed);
        exigir(conn_.get(), "SET search_path TO " + esquema_ + ", pg_catalog");
        if (missao_.consulta) {
            prepararConjunto(esquema_, {}, {});
            prepararConjunto(esquema_ + "_eco", missao_.seedAlternativo,
                             mensagem("Bateu com os dados que você vê, mas errou num segundo conjunto com outros valores. "
                                      "Confira os limites (> ou >=), empates e NULL, e não dependa de ids ou nomes específicos.",
                                      "It matched the data you can see but failed on a second dataset with different values. "
                                      "Check boundaries (> or >=), ties and NULL, and don't rely on specific ids or names."));
            if (!dadosProcedurais.empty()) {
                prepararConjunto(esquema_ + "_sonho", dadosProcedurais,
                                 mensagem("A lógica divergiu no conjunto procedural.", "The logic differed on the procedural dataset."));
            }
        }
        if (missao_.exemplo.starts_with("EXPLAIN ")) {
            sqlPlano_ = missao_.exemplo.substr(0, missao_.exemplo.find(';') + 1);
            planoOriginal_ = exigir(conn_.get(), sqlPlano_);
        }
        nomesIniciais_ = nomesDoEsquema();
        avisos_.clear();
        avisosDoPainel_.clear();
    } catch (...) {
        limpar();
        throw;
    }
}

Laboratorio::~Laboratorio() {
    limpar();
}

void Laboratorio::prepararConjunto(std::string esquema, std::string_view seed, std::string falha) {
    // Registrado antes de criar o esquema, para que limpar() o remova se algo falhar no meio.
    auto& conjunto = conjuntos_.emplace_back(Conjunto{std::move(esquema), {}, std::move(falha)});
    // O esquema principal já existe; os demais nascem aqui com os próprios dados.
    if (conjunto.esquema != esquema_) {
        criarEsquema(conjunto.esquema, seed);
    }
    conjunto.esperado = consulta(missao_.exemplo, conjunto.esquema);
    if (!conjunto.esperado.erro.empty()) {
        throw std::runtime_error(mensagem("Falha na consulta de referência: ", "Reference query failed: ")
                                 + conjunto.esperado.erro);
    }
}

void Laboratorio::criarEsquema(const std::string& esquema, std::string_view seed) {
    exigir(conn_.get(), "BEGIN; CREATE SCHEMA " + esquema + "; GRANT USAGE ON SCHEMA "
                         + esquema + " TO " + mensagem("vigia", "guard")
                         + "; SET LOCAL search_path TO " + esquema + ", pg_catalog;");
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
        for (const auto& conjunto : conjuntos_) {
            if (conjunto.esquema != esquema_) {
                fixo(conn_.get(), "DROP SCHEMA IF EXISTS " + conjunto.esquema + " CASCADE;");
            }
        }
        if (!esquema_.empty()) {
            fixo(conn_.get(), "DROP SCHEMA IF EXISTS " + esquema_ + " CASCADE;");
        }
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
    avisos_.clear();
    auto r = consultar(conn_.get(), sql);
    r.avisos = std::exchange(avisos_, {});
    fixo(conn_.get(), "ROLLBACK;");
    sugerir(r);
    return r;
}

std::pair<std::vector<std::string>, std::vector<std::string>> Laboratorio::nomesDoEsquema() {
    std::pair<std::vector<std::string>, std::vector<std::string>> nomes;
    const auto ler = [&](const std::string& sql, std::vector<std::string>& destino) {
        for (const auto& linha : fixo(conn_.get(), sql).linhas) {
            if (linha[0]) {
                destino.push_back(*linha[0]);
            }
        }
    };
    const auto esquema = "'" + esquema_ + "'";
    ler("SELECT c.relname::text FROM pg_catalog.pg_class c"
        " JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace"
        " WHERE n.nspname = " + esquema + " AND c.relkind IN ('r','v','m','p');", nomes.first);
    ler("SELECT DISTINCT a.attname::text FROM pg_catalog.pg_attribute a"
        " JOIN pg_catalog.pg_class c ON c.oid = a.attrelid"
        " JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace"
        " WHERE n.nspname = " + esquema + " AND c.relkind IN ('r','v','m','p')"
        " AND a.attnum > 0 AND NOT a.attisdropped;", nomes.second);
    return nomes;
}

void Laboratorio::sugerir(Resultado& r) {
    if (r.erro.empty() || (r.codigo != "42P01" && r.codigo != "42703")) {
        return;
    }
    // Numa transação abortada o catálogo não responde; usamos os nomes do início da sala.
    const auto nomes = PQtransactionStatus(conn_.get()) == PQTRANS_IDLE ? nomesDoEsquema() : nomesIniciais_;
    r.sugestao = sugerirNome(r.erro, r.codigo, nomes.first, nomes.second);
}

void Laboratorio::receberAviso(void* contexto, const PGresult* aviso) noexcept {
    // A callback da libpq não pode propagar exceções.
    try {
        auto& lab = *static_cast<Laboratorio*>(contexto);
        const char* codigo = PQresultErrorField(aviso, PG_DIAG_SQLSTATE);
        if (lab.usarPainel_ && codigo && std::string_view(codigo) == "P0OV1") {
            // NOTICES já enviados continuam no histórico mesmo depois de um ROLLBACK.
            if (const char* teste = PQresultErrorField(aviso, PG_DIAG_MESSAGE_PRIMARY)) {
                lab.avisosDoPainel_.emplace_back(teste);
            }
        } else if (const char* texto = PQresultErrorMessage(aviso)) {
            std::string linha(texto);
            while (!linha.empty() && (linha.back() == '\n' || linha.back() == '\r')) {
                linha.pop_back();
            }
            if (!linha.empty()) {
                lab.avisos_.push_back(std::move(linha));
            }
        }
    } catch (...) {
    }
}

std::vector<Resultado> Laboratorio::script(std::string_view sql) {
    avisosDoPainel_.clear();
    avisos_.clear();
    if (!PQsendQuery(conn_.get(), std::string(sql).c_str())) {
        return {converter(nullptr, conn_.get())};
    }
    // Em roteiros, drenar a resposta preserva a execução e o replay dos comandos já enviados.
    LeitorResultados leitor(conn_.get());
    std::vector<Resultado> respostas;
    while (auto resultado = leitor.proximo()) {
        auto& r = *resultado;
        r.avisos = std::exchange(avisos_, {});
        if (!r.erro.empty()) {
            // Ainda dentro do PQgetResult: não dá para consultar o catálogo agora.
            r.sugestao = r.codigo == "42P01" ? tabelaPerdida(r.erro, tabelasPerdidas_) : std::string{};
            if (r.sugestao.empty()) {
                r.sugestao = sugerirNome(r.erro, r.codigo, nomesIniciais_.first, nomesIniciais_.second);
            }
        }
        if (!r.comando.empty()) {
            comandos_.push_back(r.comando);
            comandos_.insert(comandos_.end(), avisosDoPainel_.begin(), avisosDoPainel_.end());
        }
        avisosDoPainel_.clear();
        respostas.push_back(std::move(r));
    }
    return respostas;
}

std::vector<std::string> Laboratorio::conferirRebanho() {
    // Numa transação abortada o catálogo não responde; fica valendo a última conferência.
    if (PQtransactionStatus(conn_.get()) == PQTRANS_INERROR) {
        return {};
    }
    const auto atuais = nomesDoEsquema().first;
    std::vector<std::string> perdidas, novas;
    for (const auto& tabela : nomesIniciais_.first) {
        if (std::ranges::find(atuais, tabela) == atuais.end()) {
            if (std::ranges::find(tabelasPerdidas_, tabela) == tabelasPerdidas_.end()) {
                novas.push_back(tabela);
            }
            perdidas.push_back(tabela);
        }
    }
    tabelasPerdidas_ = std::move(perdidas);
    return novas;
}

std::vector<std::string> Laboratorio::tabelas() {
    std::vector<std::string> nomes;
    // Views entram na lista: alguns desafios entregam os dados numa view (agenda, bilhetes).
    const auto r = fixo(conn_.get(), "SELECT c.relname::text FROM pg_catalog.pg_class c"
                                     " JOIN pg_catalog.pg_namespace n ON n.oid = c.relnamespace"
                                     " WHERE n.nspname = '" + esquema_ + "' AND c.relkind IN ('r','v','m','p')"
                                     " ORDER BY 1;");
    for (const auto& linha : r.linhas) {
        if (linha[0]) {
            nomes.push_back(*linha[0]);
        }
    }
    return nomes;
}

Resultado Laboratorio::amostra(const std::string& tabela) {
    std::unique_ptr<char, decltype(&PQfreemem)> nome(
        PQescapeIdentifier(conn_.get(), tabela.data(), tabela.size()), PQfreemem);
    if (!nome) {
        return converter(nullptr, conn_.get());
    }
    auto r = consultar(conn_.get(), "SELECT * FROM " + esquema_ + "." + nome.get() + " LIMIT 8;");
    if (r.erro.empty()) {
        r.comando = tabela + mensagem(" (até oito linhas)", " (up to eight rows)");
    }
    return r;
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
