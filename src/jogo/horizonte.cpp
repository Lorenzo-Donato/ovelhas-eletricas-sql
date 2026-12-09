#include "campanha/leviata.hpp"
#include "jogo/encontro.hpp"
#include "motor/horizonte.hpp"
#include "terminal/resultado.hpp"

#include <array>
#include <iostream>

Missao prepararModeloHorizonte(int etapa);

namespace {
struct Previsao {
    std::string_view titulo;
    std::string_view cenario;
    std::string_view conclusao;
    char resposta;
};

constexpr std::array<Previsao, etapasDeSimulacaoHorizonte> pt{{
    {"Oráculo das Três Réplicas",
     "Cada réplica tem a carga 20 na versão 1. C fica desconectada quando A e B gravam 35 com quórum de escrita 2. C volta antes de receber a nova versão. Preveja a carga de uma leitura de C e de uma leitura que escolhe a versão mais alta de A e C.\n[1] 35 e 35\n[2] 20 e 35\n[3] 20 e 20",
     "Com três réplicas, uma leitura em duas e uma escrita confirmada em duas têm pelo menos uma réplica em comum. Uma leitura de apenas C ainda pode devolver a versão anterior.", '2'},
    {"A ponte partida",
     "Uma partição deixa apenas A acessível para escrever. O quórum continua sendo 2. Depois, B volta com a versão mais recente, e a sincronização tenta atualizar C. O que acontece com a escrita feita pelo lado de A?\n[1] O quórum recusa a escrita\n[2] A escrita é confirmada por A\n[3] C perde a última versão confirmada",
     "Este simulador só aplica uma escrita que alcança o quórum. Quando a comunicação volta, C recebe o registro mais recente. Sistemas reais podem precisar tratar confirmações incertas e conflitos entre escritores.", '1'},
    {"O endereço do rebanho",
     "Uma réplica guarda uma cópia do mesmo dado. Particionar distribui chaves diferentes entre grupos. Nesta demonstração, a partição é o resto da divisão da chave pela quantidade de partições, começando em zero. Para onde vai a chave 7 com 2 e com 4 partições?\n[1] 0 e 0\n[2] 1 e 1\n[3] 1 e 3",
     "Mudar o número de partições muda o destino de algumas chaves. Uma migração de partições precisa saber quais registros mover e quando leitores podem usar o novo mapeamento.", '3'},
    {"Dois autores, duas versões",
     "Nesta simulação, A e B aceitam escritas locais enquanto estão separados. A registra carga 35 com relógio [1,0]. B registra 50 com [0,1]. Cada posição conta as escritas conhecidas de A e de B. Uma versão pode substituir outra quando conhece pelo menos o mesmo número de escritas de cada autor e a supera em algum deles. O que acontece quando C recebe as duas versões?\n[1] Conserva apenas 35\n[2] Conserva as duas até a resolução\n[3] Conserva apenas 50",
     "Cada versão conhece uma escrita que a outra desconhece. O simulador conserva as duas. Depois de ler ambas e escolher 50, A publica [2,1]. Essa versão inclui o histórico das duas escritas e pode substituí-las.", '2'},
}};

constexpr std::array<Previsao, etapasDeSimulacaoHorizonte> en{{
    {"Oracle of the three replicas",
     "Every replica has charge 20 at version 1. C disconnects while A and B write 35 with a write quorum of 2. C returns before receiving the update. Predict the charge read from C alone and from a read that chooses the highest version on A and C.\n[1] 35 and 35\n[2] 20 and 35\n[3] 20 and 20",
     "Among three replicas, a two-replica read and a write confirmed by two replicas share at least one replica. A read from C alone can still return the old version.", '2'},
    {"The broken bridge",
     "A partition leaves only A available for a write. The quorum is still 2. Later B returns with the latest version and synchronization attempts to update C. What happens to the write attempted on A's side?\n[1] The quorum rejects the write\n[2] A confirms the write\n[3] C loses the last confirmed version",
     "This simulation applies writes once they reach quorum. When communication returns, C receives the latest record. Real systems may need to handle uncertain acknowledgments and conflicts between writers.", '1'},
    {"The flock's address",
     "Replication keeps copies of the same data. Partitioning distributes different keys across groups. Here, a key's partition is the remainder when dividing by the number of partitions, starting from zero. Where does key 7 go with 2 and with 4 partitions?\n[1] 0 and 0\n[2] 1 and 1\n[3] 1 and 3",
     "Changing the partition count moves some keys. A partition migration needs to track which records move and when readers can use the new mapping.", '3'},
    {"Two writers, two versions",
     "In this simulation, A and B accept local writes while partitioned. A records charge 35 with clock [1,0]. B records 50 with [0,1]. Each position counts the known writes from A and B. One version can replace another if it knows at least as many writes from each writer and more from at least one. What happens when C receives both versions?\n[1] It keeps only 35\n[2] It keeps both until resolution\n[3] It keeps only 50",
     "Each version knows about a write the other has not seen. The simulator retains both. After reading both and choosing 50, A publishes [2,1]. That version includes both histories and can replace them.", '2'},
}};

std::string mostrarCarga(const CargaConcorrente& registro) {
    return "[" + std::to_string(registro.conhecida[0]) + "," + std::to_string(registro.conhecida[1])
        + "] · " + std::to_string(registro.carga);
}

Resultado observar(int etapa) {
    Resultado r;
    r.colunas = {mensagem("Observação", "Observation"), mensagem("Resultado", "Result")};
    if (etapa == etapasFundamentaisHorizonte) {
        const auto a = escreverCarga({}, 0, 35);
        const auto b = escreverCarga({}, 1, 50);
        const auto emC = reconciliarCargas(std::array{a, b, a});
        const auto resolvida = escreverCarga(emC, 0, 50);
        const auto convergente = reconciliarCargas(std::array{a, resolvida, b});
        r.linhas = {{mensagem("Escrita em A", "Write on A"), mostrarCarga(a)},
                    {mensagem("Escrita em B", "Write on B"), mostrarCarga(b)},
                    {mensagem("Versões em C", "Versions on C"), std::to_string(emC.size())},
                    {mensagem("C após a resolução", "C after resolution"), mostrarCarga(convergente.at(0))}};
    } else if (etapa == 2) {
        r.linhas = {{mensagem("Chave 7 com 2 partições", "Key 7 with 2 partitions"), std::to_string(particaoDe(7, 2))},
                    {mensagem("Chave 7 com 4 partições", "Key 7 with 4 partitions"), std::to_string(particaoDe(7, 4))}};
    } else {
        TresReplicas rede(20);
        rede.conectar(2, false);
        rede.escrever(35, 2);
        if (etapa == 0) {
            rede.conectar(2, true);
            r.linhas = {{mensagem("Leitura em C", "Read from C"), std::to_string(rede.ler({2}).value().carga)},
                        {mensagem("Leitura em A e C", "Read from A and C"), std::to_string(rede.ler({0, 2}).value().carga)}};
        } else {
            rede.conectar(1, false);
            const bool confirmou = rede.escrever(50, 2);
            rede.conectar(1, true);
            rede.conectar(2, true);
            rede.sincronizar(1, 2);
            r.linhas = {{mensagem("Escrita com A isolada", "Write with A isolated"),
                         confirmou ? mensagem("confirmada", "confirmed") : mensagem("recusada", "rejected")},
                        {mensagem("Carga de C após sincronizar", "C's charge after synchronization"),
                         std::to_string(rede.ler({2}).value().carga)}};
        }
    }
    r.total = static_cast<int>(r.linhas.size());
    return r;
}
}

std::optional<Cena> abrirHorizonte(Partida& p) {
    if (p.jornada.etapasDeLeviataVencidas < etapasFundamentaisLeviata) {
        p.terminal.paragrafo(texto("Conclua Leviatã para abrir Horizonte.", "Complete Leviathan to unlock Horizon."));
        return std::nullopt;
    }
    auto& etapas = p.jornada.etapasDeHorizonteVencidas;
    if (etapas == etapasDeHorizonte) {
        p.terminal.paragrafo(texto("Horizonte já foi concluído nesta jornada.", "Horizon has been completed in this journey."));
        return std::nullopt;
    }
    p.terminal.evento("retrato", "horizon");
    if (etapas >= etapasDeSimulacaoHorizonte) {
        p.terminal.titulo(texto("Horizonte · Modelos de dados", "Horizon · Data models"));
        int dentro = 0;
        const Encontro encontro{etapas, etapasDeHorizonte, dentro,
            [](int etapa) { return prepararModeloHorizonte(etapa - etapasDeSimulacaoHorizonte); }, {}};
        if (const auto saida = percorrerEncontro(p, encontro)) {
            return *saida;
        }
        p.terminal.pulso(texto("Modelos de Horizonte concluídos", "Horizon data models complete"));
        return Cena::mapa;
    }
    const auto& previsoes = idiomaAtual() == Idioma::portugues ? pt : en;
    p.terminal.paragrafo(texto("Simulação local com três réplicas.", "Local simulation with three replicas."));
    while (etapas < etapasDeSimulacaoHorizonte) {
        const auto& previsao = previsoes.at(etapas);
        p.terminal.titulo(previsao.titulo);
        p.terminal.paragrafo(previsao.cenario);
        const auto entrada = p.terminal.ler(texto("Preveja o resultado (1–3, Enter volta)> ", "Predict the result (1–3, Enter goes back)> "));
        if (!entrada) {
            return Cena::sair;
        }
        const auto resposta = aparar(*entrada);
        if (resposta.empty()) {
            return Cena::mapa;
        }
        if (resposta.size() != 1 || resposta.front() < '1' || resposta.front() > '3') {
            continue;
        }
        tabela(p.terminal, observar(etapas));
        p.terminal.paragrafo(previsao.conclusao);
        if (resposta.front() == previsao.resposta) {
            ++etapas;
            p.salvar();
            p.terminal.pulso(texto("Previsão confirmada", "Prediction confirmed"));
            if (etapas == etapasFundamentaisHorizonte) {
                p.terminal.paragrafo(texto("Apoteose disponível. Você pode praticar a conciliação entre dois escritores ou voltar ao mapa.",
                                          "Apotheosis is available. Try two-writer reconciliation or return to the map."));
            }
        }
    }
    p.terminal.pulso(texto("Simulação de Horizonte concluída", "Horizon simulation complete"));
    p.terminal.paragrafo(texto("Volte a Horizonte para praticar modelos de documentos e chave-valor.",
                              "Return to Horizon to practice document and key-value models."));
    return Cena::mapa;
}
