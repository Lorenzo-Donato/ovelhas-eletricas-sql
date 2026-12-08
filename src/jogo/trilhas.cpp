#include "jogo/partida.hpp"
#include "campanha/apoteose.hpp"
#include "campanha/genesis.hpp"
#include "campanha/leviata.hpp"
#include "motor/horizonte.hpp"
#include "sql/cronos.hpp"
#include "sql/desempenho.hpp"
#include "i18n/idioma.hpp"

#include <array>
#include <iostream>
#include <optional>
#include <string>

// O hub do pós-jogo: cada modo é uma linha desta tabela. Um modo novo entra aqui, sem
// mexer no desenho do mapa (aberto para extensão, fechado para modificação).
namespace {
struct Progresso {
    int feito;
    int total;
};

struct Trilha {
    std::string_view comando;      // o que o jogador digita (no hub ou direto no mapa)
    std::string_view comandoIngles;
    std::string_view nome;
    std::string_view nomeIngles;
    std::string_view requisito;    // mostrado enquanto a trilha está trancada
    std::string_view requisitoIngles;
    bool (*liberada)(const Jornada&);
    std::optional<Progresso> (*progresso)(const Jornada&);
    std::optional<Cena> (*abrir)(Partida&);
};

std::optional<Progresso> semProgresso(const Jornada&) { return std::nullopt; }

std::optional<Cena> abrirArquivoDeEcos(Partida& p) {
    return abrirQueries(p) ? std::optional{Cena::mapa} : std::nullopt;
}
std::optional<Cena> abrirQuadroDeBandeiras(Partida& p) {
    return abrirCtf(p) ? std::optional{Cena::mapa} : std::nullopt;
}
std::optional<Cena> abrirColiseu(Partida&) { return Cena::coliseu; }
std::optional<Cena> abrirHidra(Partida& p) { return enfrentarHidra(p); }

const std::array trilhas{
    Trilha{"queries", "queries", "Arquivo de Ecos", "Echo Archive",
           "termine a Vigília", "finish the Vigil",
           [](const Jornada& j) { return j.concluiuVigilia(); },
           [](const Jornada& j) { return std::optional{Progresso{j.consultasResolvidas(), totalQueries}}; },
           abrirArquivoDeEcos},
    Trilha{"ctf", "ctf", "Quadro de Bandeiras", "Flag Board",
           "termine a Vigília", "finish the Vigil",
           [](const Jornada& j) { return j.concluiuVigilia(); },
           [](const Jornada& j) { return std::optional{Progresso{j.bandeirasResolvidas(), totalCtf}}; },
           abrirQuadroDeBandeiras},
    Trilha{"coliseu", "colosseum", "Coliseu dos chefes", "Boss Colosseum",
           "termine a Vigília", "finish the Vigil",
           [](const Jornada& j) { return j.coliseuAberto(); }, semProgresso, abrirColiseu},
    Trilha{"pontes", "bridges", "Hidra Cartesiana (JOIN avançado)", "Cartesian Hydra (advanced JOIN)",
           "vença o chefe da Estação", "defeat the Station boss",
           [](const Jornada& j) { return pontesLiberadas(j); }, semProgresso, abrirHidra},
    Trilha{"genesis", "genesis", "Gênesis · modelagem", "Genesis · modeling",
           "termine a Vigília", "finish the Vigil",
           [](const Jornada& j) { return j.concluiuVigilia(); },
           [](const Jornada& j) { return std::optional{Progresso{j.etapasDeGenesisVencidas, etapasDeGenesis}}; },
           abrirGenesis},
    Trilha{"cronos", "cronos", "Cronos · duas sessões", "Cronos · two sessions",
           "avance no Gênesis", "progress through Genesis",
           [](const Jornada& j) { return j.concluiuVigilia() && j.etapasDeGenesisVencidas >= etapasFundamentaisGenesis; },
           [](const Jornada& j) { return std::optional{Progresso{j.etapasDeCronosVencidas, etapasDeCronos}}; },
           abrirCronos},
    Trilha{"leviata", "leviathan", "Leviatã · índices", "Leviathan · indexes",
           "avance no Cronos", "progress through Cronos",
           [](const Jornada& j) { return j.concluiuVigilia() && j.etapasDeCronosVencidas >= etapasFundamentaisCronos; },
           [](const Jornada& j) { return std::optional{Progresso{j.etapasDeLeviataVencidas, etapasDeLeviata}}; },
           abrirLeviata},
    Trilha{"horizonte", "horizon", "Horizonte · réplicas", "Horizon · replicas",
           "avance no Leviatã", "progress through Leviathan",
           [](const Jornada& j) { return j.concluiuVigilia() && j.etapasDeLeviataVencidas >= etapasFundamentaisLeviata; },
           [](const Jornada& j) { return std::optional{Progresso{j.etapasDeHorizonteVencidas, etapasDeHorizonte}}; },
           abrirHorizonte},
    Trilha{"apoteose", "apotheosis", "Apoteose · Cidade dos Sonhos", "Apotheosis · City of Dreams",
           "avance no Horizonte", "progress through Horizon",
           [](const Jornada& j) { return j.concluiuVigilia() && j.etapasDeHorizonteVencidas >= etapasFundamentaisHorizonte; },
           [](const Jornada& j) { return std::optional{Progresso{j.etapasDaApoteoseVencidas, etapasDaApoteose}}; },
           abrirApoteose},
    Trilha{"devorador", "devourer", "Devorador de Milissegundos (secreto)", "Millisecond Devourer (secret)",
           "???", "???",
           [](const Jornada& j) { return j.devoradorLiberado(); },
           [](const Jornada& j) { return std::optional{Progresso{j.etapasDoDevoradorVencidas, etapasDoDevorador}}; },
           abrirDevorador},
    Trilha{"criativo", "creative", "Pasto Livre · bancada e desafios próprios", "Free Pasture · workbench and custom challenges",
           "", "", [](const Jornada&) { return true; }, semProgresso, abrirPastoLivre},
};

int liberadas(const Jornada& j) {
    int n = 0;
    for (const auto& t : trilhas) {
        n += t.liberada(j) ? 1 : 0;
    }
    return n;
}

void listar(const Partida& p) {
    p.terminal.titulo(texto("Trilhas do pós-jogo", "Post-game tracks"));
    int numero = 0;
    for (const auto& t : trilhas) {
        ++numero;
        const bool aberta = t.liberada(p.jornada);
        if (!aberta && t.comando == "devorador") {
            continue;  // o chefe secreto só aparece quando acorda
        }
        std::string linha = "  " + std::to_string(numero) + (numero < 10 ? "  " : " ");
        linha += std::string(texto(t.comando, t.comandoIngles));
        linha.resize(std::max<std::size_t>(linha.size(), 16), ' ');
        linha += std::string(texto(t.nome, t.nomeIngles));
        if (!aberta) {
            std::cout << p.terminal.cor(linha + " · " + std::string(texto("trancada: ", "locked: "))
                                            + std::string(texto(t.requisito, t.requisitoIngles)), "2")
                      << '\n';
            continue;
        }
        if (const auto prog = t.progresso(p.jornada)) {
            linha += " (" + std::to_string(prog->feito) + '/' + std::to_string(prog->total) + ')';
            if (prog->feito >= prog->total) {
                linha += " ✓";
            }
        }
        std::cout << linha << '\n';
    }
    std::cout << texto("\n  Digite o nome ou o número da trilha. Enter ou voltar retorna ao mapa.\n",
                       "\n  Type a track name or number. Enter or back returns to the map.\n");
}

const Trilha* escolher(std::string_view cmd) {
    for (std::size_t i = 0; i < trilhas.size(); ++i) {
        const auto& t = trilhas[i];
        if (cmd == t.comando || cmd == t.comandoIngles || cmd == std::to_string(i + 1)) {
            return &t;
        }
    }
    return nullptr;
}
} // namespace

bool pontesLiberadas(const Jornada& j) {
    // A sala G abre quando a Estação das Pontes é restaurada, inclusive em jornadas legadas.
    return j.liberada({2 * salasPorDistrito, Grau::vigilia});
}

void rodapeDasTrilhas(const Partida& p) {
    const auto& j = p.jornada;
    const int abertas = liberadas(j) - 1;  // o Pasto Livre está sempre aberto e não conta
    if (abertas > 0) {
        std::cout << texto("  trilhas abre o hub do pós-jogo · ", "  tracks opens the post-game hub · ") << abertas
                  << texto(abertas == 1 ? " trilha liberada\n" : " trilhas liberadas\n",
                           abertas == 1 ? " track unlocked\n" : " tracks unlocked\n");
    }
    if (j.devoradorLiberado() && j.etapasDoDevoradorVencidas < etapasDoDevorador) {
        std::cout << "  " << p.terminal.cor(texto("[★] Chefe secreto acordado · devorador (", "[★] Secret boss awake · devourer ("),
                                            "1;95")
                  << j.etapasDoDevoradorVencidas << '/' << etapasDoDevorador << ")\n";
    }
}

std::optional<Cena> abrirTrilhas(Partida& p) {
    listar(p);
    const auto linha = p.terminal.ler(texto("trilhas> ", "tracks> "));
    if (!linha) {
        return std::nullopt;
    }
    const auto cmd = minusculas(aparar(*linha));
    if (cmd.empty() || cmd == "voltar" || cmd == "back" || cmd == "/voltar" || cmd == "/back") {
        return std::nullopt;
    }
    const auto* trilha = escolher(cmd);
    if (!trilha) {
        std::cout << texto("  Trilha desconhecida. Digite trilhas para ver a lista de novo.\n",
                           "  Unknown track. Type tracks to see the list again.\n");
        return std::nullopt;
    }
    if (!trilha->liberada(p.jornada)) {
        std::cout << texto("  Ainda trancada: ", "  Still locked: ") << texto(trilha->requisito, trilha->requisitoIngles) << ".\n";
        return std::nullopt;
    }
    return trilha->abrir(p);
}
