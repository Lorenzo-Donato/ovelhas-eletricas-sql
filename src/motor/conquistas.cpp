#include "motor/conquistas.hpp"
#include "campanha/apoteose.hpp"
#include "campanha/genesis.hpp"
#include "campanha/leviata.hpp"
#include "i18n/idioma.hpp"
#include "motor/horizonte.hpp"
#include "sql/cronos.hpp"
#include "sql/desempenho.hpp"

#include <algorithm>

namespace {
constexpr int metaDeHabito = 12;

// Conta os desafios da campanha (Vigília, Eco e Aurora) que satisfazem a condição.
template <typename Condicao>
int contarDesafios(const Jornada& j, Condicao condicao) {
    int total = 0;
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (int grau = 0; grau < totalGraus; ++grau) {
            total += condicao(j.stats({sala, static_cast<Grau>(grau)}));
        }
    }
    return total;
}

int resolvidosNoGrau(const Jornada& j, Grau grau) {
    int total = 0;
    for (int distrito = 0; distrito < totalDistritos; ++distrito) {
        total += j.resolvidosNoDistrito(distrito, grau);
    }
    return total;
}

int melhorDistrito(const Jornada& j) {
    int melhor = 0;
    for (int distrito = 0; distrito < totalDistritos; ++distrito) {
        int feitos = 0;
        for (int grau = 0; grau < totalGraus; ++grau) {
            feitos += j.resolvidosNoDistrito(distrito, static_cast<Grau>(grau));
        }
        melhor = std::max(melhor, feitos);
    }
    return melhor;
}
}

namespace {
std::vector<Conquista> conquistasDasTrilhas(const Jornada& j) {
    return {
        {texto("Jardineiro do Gênesis", "Genesis gardener"),
         texto("Conclua as etapas fundamentais de Gênesis (modelagem e DDL).",
               "Finish the core stages of Genesis (modeling and DDL)."),
         std::min(j.etapasDeGenesisVencidas, etapasFundamentaisGenesis), etapasFundamentaisGenesis},
        {texto("Senhor do tempo", "Master of time"),
         texto("Conclua os experimentos fundamentais de Cronos (transações e travas).",
               "Finish the core Cronos experiments (transactions and locks)."),
         std::min(j.etapasDeCronosVencidas, etapasFundamentaisCronos), etapasFundamentaisCronos},
        {texto("Domador do Leviatã", "Leviathan tamer"),
         texto("Conclua as etapas fundamentais do Leviatã.", "Finish the core Leviathan stages."),
         std::min(j.etapasDeLeviataVencidas, etapasFundamentaisLeviata), etapasFundamentaisLeviata},
        {texto("Além do horizonte", "Beyond the horizon"),
         texto("Conclua as etapas fundamentais do Horizonte.", "Finish the core Horizon stages."),
         std::min(j.etapasDeHorizonteVencidas, etapasFundamentaisHorizonte), etapasFundamentaisHorizonte},
    };
}
}  // namespace

std::vector<Conquista> conquistas(const Jornada& j) {
    const int historia = j.historia();
    const int vigiliaComFarol = historia + j.concluiuVigilia();
    std::vector<Conquista> lista{
        {texto("Primeiro sinal", "First signal"),
         texto("Conclua a primeira sala da Vigília.", "Clear the first Vigil room."), std::min(historia, 1), 1},
        {texto("Vigília inteira", "The whole Vigil"),
         texto("Conclua as 18 salas da Vigília.", "Clear all 18 Vigil rooms."), historia, totalSalas},
        {texto("Ressonância", "Resonance"),
         texto("Conclua os 18 Ecos.", "Clear all 18 Echoes."), resolvidosNoGrau(j, Grau::eco), totalSalas},
        {texto("Aurora boreal", "Northern lights"),
         texto("Conclua as 18 Auroras.", "Clear all 18 Dawns."), resolvidosNoGrau(j, Grau::aurora), totalSalas},
        {texto("Distrito luminoso", "Lit district"),
         texto("Conclua os nove desafios de um distrito.", "Clear all nine challenges in one district."),
         melhorDistrito(j), salasPorDistrito * totalGraus},
        {texto("Seis chefes", "Six bosses"),
         texto("Vença os seis chefes de distrito.", "Defeat all six district bosses."), j.chefesVencidos(), totalDistritos},
        {texto("Matilha desfeita", "Pack broken"),
         texto("Desmascare os seis lobos.", "Unmask all six wolves."), j.lobosPegos(), totalLobos},
        {texto("De primeira", "First try"),
         texto("Resolva 10 desafios da campanha na primeira tentativa.", "Clear 10 campaign challenges on the first attempt."),
         contarDesafios(j, [](const Estatistica& s) { return s.primeiroAcerto == 1; }), 10},
        {texto("Sem muletas", "No crutches"),
         texto("Conclua 12 desafios da campanha sem pedir dica.", "Clear 12 campaign challenges without asking for a hint."),
         contarDesafios(j, [](const Estatistica& s) { return s.acertos > 0 && s.dicas == 0; }), metaDeHabito},
        {texto("Mão limpa", "Clean hands"),
         texto("Conclua 12 desafios da campanha sem nenhum erro de SQL.", "Clear 12 campaign challenges without a single SQL error."),
         contarDesafios(j, [](const Estatistica& s) { return s.acertos > 0 && s.errosSql == 0; }), metaDeHabito},
        {texto("Memória longa", "Long memory"),
         texto("Leve 5 desafios ao terceiro intervalo da revisão espaçada.", "Take 5 challenges to the third spaced-review interval."),
         contarDesafios(j, [](const Estatistica& s) { return s.etapaRevisao >= 2; }), 5},
        {texto("Sem rede", "No safety net"),
         texto("Conclua a Vigília no Difícil ou no Pesadelo, incluindo o chefe do Farol.",
               "Finish the Vigil on Hard or Nightmare, including the Lighthouse boss."),
         j.dificil() ? vigiliaComFarol : 0, totalSalas + 1},
        {texto("Arquivo de Ecos", "Echo Archive"),
         texto("Resolva os 15 casos de QUERIES.", "Solve all 15 QUERIES cases."), j.consultasResolvidas(), totalQueries},
        {texto("Todas as bandeiras", "Every flag"),
         texto("Capture as 9 bandeiras do CTF.", "Capture all 9 CTF flags."), j.bandeirasResolvidas(), totalCtf},
        {texto("Gladiador", "Gladiator"),
         texto("Vença um chefe no coliseu.", "Defeat a boss in the colosseum."), std::min(j.vitoriasNoColiseu(1), 1), 1},
        {texto("Campeão do coliseu", "Colosseum champion"),
         texto("Vença os seis chefes no grau III do coliseu.", "Defeat all six bosses at colosseum grade III."),
         j.vitoriasNoColiseu(grausDoColiseu), totalDistritos},
        {texto("Sonho lúcido", "Lucid dream"),
         texto("Conclua a Vigília no Pesadelo, incluindo o chefe do Farol.",
               "Finish the Vigil on Nightmare, including the Lighthouse boss."),
         j.dificuldade == Dificuldade::pesadelo ? vigiliaComFarol : 0, totalSalas + 1},
        {texto("Sem rede no coliseu", "No safety net in the colosseum"),
         texto("Vença os seis chefes no grau II ou superior do coliseu.",
               "Defeat all six bosses at colosseum grade II or higher."),
         j.vitoriasNoColiseu(2), totalDistritos},
        {texto("Pastor da Eternidade", "Shepherd of Eternity"),
         texto("Restaure a Cidade dos Sonhos e conclua a defesa em Apoteose.",
               "Restore the City of Dreams and pass the final defense in Apotheosis."),
         std::min(j.etapasDaApoteoseVencidas, etapasDaApoteose), etapasDaApoteose},
        {texto("Caçador de Milissegundos", "Millisecond Hunter"),
         texto("Derrote o chefe secreto O Devorador de Milissegundos no Farol.",
               "Defeat the secret boss The Millisecond Devourer at the Lighthouse."),
         std::min(j.etapasDoDevoradorVencidas, etapasDoDevorador), etapasDoDevorador},
        {texto("Otimização sem força bruta", "Optimization without brute force"),
         texto("Derrote O Devorador de Milissegundos sem índices desnecessários, sem alterar dados e sem forçar o planejador.",
               "Defeat The Millisecond Devourer without redundant indexes, data edits, or planner overrides."),
         j.devoradorSemForcaBruta ? 1 : 0, 1},
    };
    // As trilhas do pós-jogo: novas conquistas entram sempre no fim, para não mudar os bits antigos.
    auto trilhas = conquistasDasTrilhas(j);
    lista.insert(lista.end(), trilhas.begin(), trilhas.end());
    return lista;
}

std::uint64_t conquistasObtidas(const Jornada& j) {
    std::uint64_t bits = 0;
    const auto lista = conquistas(j);
    for (std::size_t i = 0; i < lista.size(); ++i) {
        if (lista[i].obtida()) {
            bits |= std::uint64_t{1} << i;
        }
    }
    return bits;
}

std::string_view tituloDoPastor(std::size_t obtidas) {
    if (obtidas >= 15) {
        return texto("Luz do Farol", "Lighthouse Light");
    }
    if (obtidas >= 10) {
        return texto("Sentinela dos Sonhos", "Dream Sentinel");
    }
    if (obtidas >= 6) {
        return texto("Guia do rebanho", "Flock Guide");
    }
    if (obtidas >= 3) {
        return texto("Vigia", "Watcher");
    }
    return texto("Aprendiz", "Apprentice");
}
