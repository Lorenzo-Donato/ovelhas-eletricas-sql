#include "campanha/apoteose.hpp"
#include "jogo/encontro.hpp"
#include "motor/horizonte.hpp"

#include <array>

namespace {
struct Decisao {
    std::string_view pergunta;
    std::string_view explicacao;
    std::string_view certa;
};

constexpr std::array pt{
    Decisao{"A mesma réplica enviou duas cópias do voto para a versão 9. Uma réplica diferente votou na versão 8. Qual decisão preserva o quórum de dois votos independentes?\n[1] Confirmar a versão 9 porque recebeu duas mensagens\n[2] Aguardar outro voto independente\n[3] Confirmar a versão 8 porque veio de outra réplica",
        "Uma cópia repetida não acrescenta uma réplica ao quórum. Nenhuma das versões recebeu dois votos independentes.", "2"},
    Decisao{"O catálogo local já está na versão 12. A recuperação traz a versão 11, confirmada por quórum. Por que manter a versão 12?\n[1] A recuperação só avança a versão local\n[2] A menor versão sempre é mais confiável\n[3] O horário de chegada faz a versão 11 se tornar mais recente",
        "A condição do UPDATE compara versões. Uma entrega atrasada pode chegar por último mesmo trazendo dados mais antigos.", "1"},
    Decisao{"A aplicação perdeu a resposta depois de restaurar a versão 13 e tenta o mesmo envio de novo. O que permite essa repetição?\n[1] A próxima tentativa vai incrementar a versão\n[2] O banco duplica o registro para confirmar o primeiro envio\n[3] A chave identifica a mesma estação e uma versão igual não aciona a atualização",
        "A segunda execução encontra a mesma estação e a mesma versão. Ela não altera a linha nem duplica o registro.", "3"},
};
constexpr std::array en{
    Decisao{"One replica sent two copies of a vote for version 9. A different replica voted for version 8. Which decision preserves a quorum of two independent votes?\n[1] Confirm version 9 because it received two messages\n[2] Wait for another independent vote\n[3] Confirm version 8 because it came from another replica",
        "A repeated message adds no replica to the quorum. Neither version received two independent votes.", "2"},
    Decisao{"The local ledger already holds version 12. Recovery brings version 11, confirmed by quorum. Why keep version 12?\n[1] Recovery only advances the local version\n[2] The lower version is always more reliable\n[3] Arriving last makes version 11 more recent",
        "The UPDATE condition compares versions. A delayed delivery may arrive last while carrying older data.", "1"},
    Decisao{"The application lost the reply after restoring version 13 and sends the same request again. What makes the retry safe?\n[1] The retry increments the version\n[2] The database duplicates the record to confirm the first request\n[3] The key identifies the same station and an equal version triggers no update",
        "The second execution finds the same station and version. It leaves the row unchanged and creates no duplicate.", "3"},
};

Cena justificarRecuperacao(Partida& p) {
    p.terminal.titulo(texto("Defesa da recuperação", "Defend the recovery"));
    const auto& decisoes = idiomaAtual() == Idioma::portugues ? pt : en;
    for (const auto& decisao : decisoes) {
        p.terminal.paragrafo(decisao.pergunta);
        while (true) {
            const auto linha = p.terminal.ler(texto("Justifique a decisão (1–3, Enter volta)> ",
                                                   "Justify the decision (1–3, Enter goes back)> "));
            if (!linha) {
                return Cena::sair;
            }
            const auto resposta = aparar(*linha);
            if (resposta.empty()) {
                return Cena::mapa;
            }
            if (resposta == decisao.certa) {
                p.terminal.paragrafo(decisao.explicacao);
                break;
            }
            p.terminal.paragrafo(texto("Releia o cenário e tente outra justificativa.",
                                       "Read the scenario again and try a different justification."));
        }
    }
    p.jornada.etapasDaApoteoseVencidas = etapasDaApoteose;
    p.salvar();
    p.terminal.pulso(texto("Cidade dos Sonhos restaurada", "City of Dreams restored"));
    return Cena::mapa;
}
}

std::optional<Cena> abrirApoteose(Partida& p) {
    if (p.jornada.etapasDeHorizonteVencidas < etapasFundamentaisHorizonte) {
        p.terminal.paragrafo(texto("Conclua Horizonte para abrir Apoteose.", "Complete Horizon to unlock Apotheosis."));
        return std::nullopt;
    }
    auto& etapas = p.jornada.etapasDaApoteoseVencidas;
    if (etapas == etapasDaApoteose) {
        p.terminal.paragrafo(texto("A Cidade dos Sonhos já foi restaurada.", "The City of Dreams has been restored."));
        return std::nullopt;
    }
    p.terminal.evento("retrato", "the-eternal-shepherd");
    p.terminal.titulo(texto("Apoteose", "Apotheosis"));
    int dentro = 0;
    const Encontro encontro{etapas, etapasSqlApoteose, dentro, prepararEtapaApoteose, [](int) { return std::string{}; }};
    if (const auto saida = percorrerEncontro(p, encontro)) {
        return *saida;
    }
    return justificarRecuperacao(p);
}
