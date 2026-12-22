#include "campanha/catalogo.hpp"
#include "i18n/identificadores.hpp"
#include "i18n/idioma.hpp"
#include "motor/arquivo.hpp"
#include "motor/bancada.hpp"
#include "sql/laboratorio.hpp"

#include "negativos_campanha.hpp"
#include "negativos_praticas.hpp"

#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {
constexpr AliasSql aliasesDossie[] = {
    {"autorizacoes", "authorizations"}, {"aprovada", "approved"}, {"confirmada", "confirmed"},
    {"credenciais", "credentials"}, {"credencial_id", "credential_id"}, {"depoimentos", "statements"},
    {"entrada", "is_entry"}, {"entradas", "entries"}, {"fim", "ends_at"}, {"horario", "recorded_at"},
    {"inicio", "starts_at"}, {"ocorrencia_id", "incident_id"}, {"ordem", "position"},
    {"passagens", "passages"}, {"relatos", "ranked"}, {"retratado", "retracted"},
    {"testemunha", "witness"}, {"valida_ate", "valid_until"}, {"valida_desde", "valid_from"},
};

bool ehInvestigacao(char sala, Grau grau) {
    return grau == Grau::aurora && (sala == 'E' || sala == 'F' || sala == 'N' || sala == 'O');
}

std::string traduzirSql(const CasoMatriz& caso, std::string_view sqlPt, bool en) {
    if (!en) {
        return std::string(sqlPt);
    }
    return ehInvestigacao(caso.sala, caso.grau) ? sqlEmIngles(sqlPt, aliasesDossie) : sqlEmIngles(sqlPt);
}

std::string_view nomeMotivo(MotivoRejeicao m) {
    switch (m) {
        case MotivoRejeicao::erroSql: return "erroSql";
        case MotivoRejeicao::resultadoIncorreto: return "resultadoIncorreto";
        case MotivoRejeicao::generalizacaoOculta: return "generalizacaoOculta";
        case MotivoRejeicao::tecnicaAusente: return "tecnicaAusente";
        case MotivoRejeicao::estadoIncorreto: return "estadoIncorreto";
    }
    return "?";
}

bool criterioFalhou(const Tentativa& t, std::string_view pt, std::string_view en) {
    for (const auto& c : t.criterios) {
        if ((c.nome == pt || c.nome == en) && !c.ok) {
            return true;
        }
    }
    return false;
}

bool houveErroSql(const Tentativa& t) {
    for (const auto& r : t.resultados) {
        if (!r.erro.empty()) {
            return true;
        }
    }
    return false;
}

MotivoRejeicao classificarRejeicao(const Missao& m, const Tentativa& envio, const Tentativa& final) {
    if (houveErroSql(envio)) {
        return MotivoRejeicao::erroSql;
    }
    if (m.consulta) {
        const bool visivelOk = final.criterios.size() >= 2 && final.criterios[0].ok && final.criterios[1].ok
            && (!m.ordemImporta || (final.criterios.size() >= 3 && final.criterios[2].ok));
        if (visivelOk && criterioFalhou(final, "Generalização (outros conjuntos)", "Generalization (hidden datasets)")) {
            return MotivoRejeicao::generalizacaoOculta;
        }
        if (visivelOk && criterioFalhou(final, "Técnicas exigidas", "Required techniques")) {
            return MotivoRejeicao::tecnicaAusente;
        }
        return MotivoRejeicao::resultadoIncorreto;
    }
    const bool passosFalhou = criterioFalhou(final, "Passos do roteiro", "Required script steps");
    const bool tecFalhou = criterioFalhou(final, "Técnicas exigidas", "Required techniques");
    bool estadoOk = true;
    for (const auto& c : final.criterios) {
        const bool meta = c.nome == "Passos do roteiro" || c.nome == "Required script steps"
            || c.nome == "Técnicas exigidas" || c.nome == "Required techniques";
        if (!meta && !c.ok) {
            estadoOk = false;
        }
    }
    return estadoOk && (passosFalhou || tecFalhou) ? MotivoRejeicao::tecnicaAusente : MotivoRejeicao::estadoIncorreto;
}

struct Contadores {
    int altAceitas = 0;
    int negRejeitadas = 0;
    int erroSql = 0;
    int resultadoIncorreto = 0;
    int generalizacaoOculta = 0;
    int tecnicaAusente = 0;
    int estadoIncorreto = 0;

    void registrar(MotivoRejeicao m) {
        ++negRejeitadas;
        switch (m) {
            case MotivoRejeicao::erroSql: ++erroSql; break;
            case MotivoRejeicao::resultadoIncorreto: ++resultadoIncorreto; break;
            case MotivoRejeicao::generalizacaoOculta: ++generalizacaoOculta; break;
            case MotivoRejeicao::tecnicaAusente: ++tecnicaAusente; break;
            case MotivoRejeicao::estadoIncorreto: ++estadoIncorreto; break;
        }
    }
};

bool verificarCaso(const char* dsn, const CasoMatriz& caso, Idioma idioma, std::uint32_t semente, Contadores& cont) {
    mudarIdioma(idioma);
    const LicaoId id{caso.sala - 'A', caso.grau};
    const auto& m = licao(id);
    const bool en = idioma == Idioma::ingles;
    const auto proc = semente ? dadosProcedurais(id, semente, VersaoProcedural::ajustada) : std::string{};
    if (semente != 0 && proc.empty()) {
        return true;
    }

    // Em missões somente leitura, reaproveitamos uma única instância do laboratório (cada consulta roda em ROLLBACK).
    std::unique_ptr<Laboratorio> labConsulta = m.consulta ? std::make_unique<Laboratorio>(dsn, m, true, proc) : nullptr;
    auto rodar = [&](std::string_view sql) -> std::pair<Tentativa, Tentativa> {
        if (m.consulta) {
            auto envio = labConsulta->executar(sql);
            return {envio, envio};
        }
        Laboratorio lab(dsn, m, true, proc);
        auto envio = lab.executar(sql);
        auto final = lab.checar();
        return {std::move(envio), std::move(final)};
    };

    // 1. Referência aceita
    {
        const auto [envio, res] = rodar(m.exemplo);
        if (!res.venceu) {
            std::cerr << "FALHA referencia [" << caso.sala << '/' << nomeDoGrau(caso.grau)
                      << " idioma=" << (en ? "en" : "pt") << " proc=" << semente << "]\n";
            return false;
        }
    }
    // 2. Alternativa válida aceita
    if (!caso.alternativaPt.empty()) {
        const auto sql = traduzirSql(caso, caso.alternativaPt, en);
        const auto [envio, res] = rodar(sql);
        if (!res.venceu) {
            std::cerr << "FALHA alternativa valida [" << caso.sala << '/' << nomeDoGrau(caso.grau)
                      << " idioma=" << (en ? "en" : "pt") << " proc=" << semente << "]: " << sql << "\n";
            for (const auto& r : envio.resultados) if (!r.erro.empty()) std::cerr << "  erro: " << r.erro << "\n";
            for (const auto& p : res.pendencias) std::cerr << "  pendencia: " << p << "\n";
            return false;
        }
        ++cont.altAceitas;
    }
    // 3. Sondas negativas rejeitadas pelo motivo exato esperado
    bool ok = true;
    for (const auto& sonda : caso.invalidas) {
        const auto sql = traduzirSql(caso, sonda.sqlPt, en);
        const auto [envio, final] = rodar(sql);
        if (final.venceu) {
            std::cerr << "FALHA negativo aceito indevidamente [" << caso.sala << '/' << nomeDoGrau(caso.grau)
                      << " idioma=" << (en ? "en" : "pt") << " proc=" << semente << "]: " << sql << "\n";
            ok = false;
            continue;
        }
        const auto obtido = classificarRejeicao(m, envio, final);
        if (obtido != sonda.motivo) {
            std::cerr << "FALHA motivo de rejeicao [" << caso.sala << '/' << nomeDoGrau(caso.grau)
                      << " idioma=" << (en ? "en" : "pt") << " proc=" << semente << "]: esperado "
                      << nomeMotivo(sonda.motivo) << ", obtido " << nomeMotivo(obtido) << " | SQL: " << sql << "\n";
            ok = false;
            continue;
        }
        cont.registrar(obtido);
    }
    return ok;
}

bool verificarCoberturaCompleta(const std::vector<CasoMatriz>& todos) {
    std::array<std::array<int, totalGraus>, totalSalas> contagem{};
    for (const auto& caso : todos) {
        const int s = caso.sala - 'A';
        const int g = static_cast<int>(caso.grau);
        if (s < 0 || s >= totalSalas || g < 0 || g >= totalGraus || caso.invalidas.empty()) {
            std::cerr << "Caso invalido ou sem sondas negativas na matriz.\n";
            return false;
        }
        ++contagem[static_cast<std::size_t>(s)][static_cast<std::size_t>(g)];
    }
    for (int s = 0; s < totalSalas; ++s) {
        for (int g = 0; g < totalGraus; ++g) {
            if (contagem[static_cast<std::size_t>(s)][static_cast<std::size_t>(g)] != 1) {
                std::cerr << "Cobertura incompleta na sala " << static_cast<char>('A' + s)
                          << " grau " << g << " (contagem=" << contagem[static_cast<std::size_t>(s)][static_cast<std::size_t>(g)] << ").\n";
                return false;
            }
        }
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
    const auto& dPulso = licao({'D' - 'A', Grau::pulso});
    {
        Laboratorio normal(dsn, dPulso, true);
        const auto t = normal.executar("SELECT codigo FROM pecas WHERE codigo LIKE 'RX%';");
        if (t.venceu || t.pendencias.empty()
            || t.pendencias.back().find("Exemplo concreto:") == std::string::npos) {
            std::cerr << "Normal deve exibir exemplo concreto de contraexemplo em D Pulso (codigo LIKE 'RX%').\n";
            return false;
        }
    }
    {
        Laboratorio dificil(dsn, dPulso, false);
        const auto t = dificil.executar("SELECT codigo FROM pecas WHERE codigo LIKE 'RX%';");
        if (t.venceu || t.pendencias.empty()
            || t.pendencias.back().find("Exemplo concreto:") != std::string::npos) {
            std::cerr << "Dificil/Pesadelo nao deve vazar linha concreta do conjunto oculto.\n";
            return false;
        }
    }
    return true;
}

bool verificarRoteiroLongo(const char* dsn) {
    mudarIdioma(Idioma::portugues);
    std::istringstream legado("ovelhas-1\n8\n-\n");
    auto jornada = lerJornada(legado);
    const LicaoId id{'I' - 'A', Grau::vigilia};
    BancadaSql bancada(dsn, jornada, id);
    // Seis envios de 64 KiB ocupam todo o histórico antes dos cinco separadores.
    const std::array comandos{
        "BEGIN;",
        "INSERT INTO reparos VALUES ('reserva', 'fila');",
        "UPDATE reparos SET status = 'pronto' WHERE item = 'sino';",
        "DELETE FROM reparos WHERE item = 'simulado';",
        "SELECT \"item\" FROM reparos;",
        "COMMIT;",
    };
    std::string esperado;
    for (const auto* comando : comandos) {
        std::string sql = comando;
        sql += " -- \\";
        sql.resize(limiteSql, 'x');
        if (!esperado.empty()) {
            esperado += '\n';
        }
        esperado += sql;
        if (houveErroSql(bancada.enviar(sql))) {
            std::cerr << "Erro ao executar o roteiro longo.\n";
            return false;
        }
    }
    if (!bancada.checar().venceu || bancada.rascunho().solucaoAprovada != esperado) {
        std::cerr << "O roteiro aprovado deve conter todos os envios e separadores.\n";
        return false;
    }
    bancada.rascunho().comandos.clear();
    std::stringstream save;
    escreverJornada(save, jornada);
    if (lerJornada(save).bancada(id).solucaoAprovada != esperado) {
        std::cerr << "A solução longa mudou ao reabrir o save.\n";
        return false;
    }
    return true;
}

bool verificarSolucaoAprovadaSeparada(const char* dsn) {
    mudarIdioma(Idioma::portugues);
    // 1. Consulta: tentativa incorreta posterior NÃO sobrescreve solucaoAprovada.
    {
        Jornada j;
        const LicaoId id{0, Grau::vigilia};
        BancadaSql b(dsn, j, id);
        if (b.enviar("SELECT nome FROM ovelhas;").venceu || !b.rascunho().solucaoAprovada.empty()) {
            std::cerr << "Tentativa incorreta inicial nao pode preencher solucaoAprovada.\n";
            return false;
        }
        const std::string certa = "SELECT o.nome, o.carga FROM ovelhas o;";
        if (!b.enviar(certa).venceu || b.rascunho().solucaoAprovada != certa) {
            std::cerr << "Vitoria em consulta deve registrar solucaoAprovada.\n";
            return false;
        }
        if (b.enviar("SELECT nome FROM ovelhas;").venceu
            || b.rascunho().ultimoEnvio != "SELECT nome FROM ovelhas;"
            || b.rascunho().solucaoAprovada != certa) {
            std::cerr << "Tentativa incorreta posterior nao pode sobrescrever solucaoAprovada.\n";
            return false;
        }
    }
    // 2. Estado (DML em múltiplos passos): preserva o roteiro vencedor completo e não sobrescreve após erro.
    {
        Jornada j;
        const LicaoId id{'I' - 'A', Grau::vigilia};
        BancadaSql b(dsn, j, id);
        b.enviar("INSERT INTO reparos VALUES ('reserva', 'fila');");
        b.enviar("UPDATE reparos SET status = 'pronto' WHERE item = 'sino';");
        b.enviar("DELETE FROM reparos WHERE item = 'simulado';");
        if (!b.checar().venceu) {
            std::cerr << "Roteiro vencedor em I Vigilia deveria passar no /checar.\n";
            return false;
        }
        const std::string esperado =
            "INSERT INTO reparos VALUES ('reserva', 'fila');\n"
            "UPDATE reparos SET status = 'pronto' WHERE item = 'sino';\n"
            "DELETE FROM reparos WHERE item = 'simulado';";
        if (b.rascunho().solucaoAprovada != esperado) {
            std::cerr << "solucaoAprovada deve preservar o roteiro completo em missoes de alteracao.\n";
            return false;
        }
        b.enviar("DELETE FROM reparos WHERE item = 'farol';");
        if (b.checar().venceu || b.rascunho().solucaoAprovada != esperado) {
            std::cerr << "Checagem reprovada posterior nao pode sobrescrever solucaoAprovada.\n";
            return false;
        }
    }
    return true;
}
}

int main() {
    const char* dsn = std::getenv("OVE_TEST_DB");
    if (!dsn || !*dsn) {
        std::cerr << "OVE_TEST_DB nao definido; pulando testes negativos.\n";
        return 77;
    }
    std::vector<CasoMatriz> todos;
    todos.reserve(matrizPraticas.size() + matrizCampanha.size());
    todos.insert(todos.end(), matrizPraticas.begin(), matrizPraticas.end());
    todos.insert(todos.end(), matrizCampanha.begin(), matrizCampanha.end());
    if (!verificarCoberturaCompleta(todos) || !verificarDicasProgressivas()
        || !verificarContraexemploPorDificuldade(dsn) || !verificarSolucaoAprovadaSeparada(dsn)
        || !verificarRoteiroLongo(dsn)) {
        return 1;
    }
    Contadores cont;
    bool tudoOk = true;
    for (auto idioma : {Idioma::portugues, Idioma::ingles}) {
        for (const auto& caso : todos) {
            tudoOk &= verificarCaso(dsn, caso, idioma, 0, cont);
            tudoOk &= verificarCaso(dsn, caso, idioma, 20260401u, cont);
        }
    }
    if (!tudoOk) {
        return 1;
    }
    std::cout << "Matriz 90/90 OK (PT/EN + procedural): "
              << todos.size() << " missoes | "
              << cont.altAceitas << " execucoes alternativas aceitas | "
              << cont.negRejeitadas << " execucoes incorretas rejeitadas "
              << "(generalizacaoOculta=" << cont.generalizacaoOculta
              << ", resultadoIncorreto=" << cont.resultadoIncorreto
              << ", tecnicaAusente=" << cont.tecnicaAusente
              << ", estadoIncorreto=" << cont.estadoIncorreto
              << ", erroSql=" << cont.erroSql << ").\n";
    return 0;
}
