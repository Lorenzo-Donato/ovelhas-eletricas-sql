#include "jogo/comandos.hpp"
#include "campanha/apoteose.hpp"
#include "campanha/arte.hpp"
#include "campanha/genesis.hpp"
#include "campanha/leviata.hpp"
#include "motor/horizonte.hpp"
#include "sql/cronos.hpp"
#include "sql/desempenho.hpp"
#include "i18n/idioma.hpp"

#include <iostream>
#include <sstream>
#include <vector>

namespace {
bool pontesLiberadas(const Jornada& j) {
    // A sala G abre quando a Estação das Pontes é restaurada, inclusive em jornadas legadas.
    return j.liberada({2 * salasPorDistrito, Grau::vigilia});
}

// Modos do pós-jogo na ordem em que se abrem. O rodapé do mapa só cita os nomes;
// o comando hub mostra cada um com o progresso.
struct ModoPosJogo {
    std::string_view comandoPt, comandoEn, descricaoPt, descricaoEn;
    int vencidas = -1, total = 0;
};

std::vector<ModoPosJogo> modosAbertos(const Jornada& j) {
    std::vector<ModoPosJogo> modos;
    if (j.concluiuVigilia()) {
        modos.push_back({"queries", "queries", "abre o Arquivo de Ecos", "opens the Echo Archive",
                         j.consultasResolvidas(), totalQueries});
        modos.push_back({"ctf", "ctf", "abre o Quadro de Bandeiras", "opens the Flag Board"});
        modos.push_back({"coliseu", "colosseum", "enfrenta os chefes de novo", "fights the bosses again"});
        modos.push_back({"genesis", "genesis", "abre a campanha de modelagem", "opens the modeling campaign",
                         j.etapasDeGenesisVencidas, etapasDeGenesis});
        if (j.etapasDeGenesisVencidas >= etapasFundamentaisGenesis) {
            modos.push_back({"cronos", "cronos", "abre os experimentos com duas sessões", "opens the two-session experiments",
                             j.etapasDeCronosVencidas, etapasDeCronos});
        }
        if (j.etapasDeCronosVencidas >= etapasFundamentaisCronos) {
            modos.push_back({"leviata", "leviata", "abre o arquivo de índices", "opens the index archive",
                             j.etapasDeLeviataVencidas, etapasDeLeviata});
        }
        if (j.etapasDeLeviataVencidas >= etapasFundamentaisLeviata) {
            modos.push_back({"horizonte", "horizon", "abre a simulação de réplicas", "opens the replica simulation",
                             j.etapasDeHorizonteVencidas, etapasDeHorizonte});
        }
        if (j.etapasDeHorizonteVencidas >= etapasFundamentaisHorizonte) {
            modos.push_back({"apoteose", "apotheosis", "abre a Cidade dos Sonhos", "opens the City of Dreams",
                             j.etapasDaApoteoseVencidas, etapasDaApoteose});
        }
    }
    if (pontesLiberadas(j)) {
        modos.push_back({"pontes", "bridges", "enfrenta a Hidra Cartesiana (desafio avançado de JOIN)",
                         "challenges the Cartesian Hydra (advanced JOIN challenge)"});
    }
    return modos;
}

void rodapePosJogo(const Partida& p) {
    const auto modos = modosAbertos(p.jornada);
    if (modos.size() == 1) {
        const auto& m = modos.front();
        std::cout << "  " << texto(m.comandoPt, m.comandoEn) << ' ' << texto(m.descricaoPt, m.descricaoEn) << ".\n";
    } else if (!modos.empty()) {
        std::cout << texto("  hub lista o pós-jogo:", "  hub lists the post-game:");
        for (std::size_t i = 0; i < modos.size(); ++i) {
            std::cout << (i ? " · " : " ") << texto(modos[i].comandoPt, modos[i].comandoEn);
        }
        std::cout << '\n';
    }
    if (p.jornada.devoradorLiberado()) {
        std::cout << "  " << p.terminal.cor(texto("[★] Chefe secreto · devorador", "[★] Secret boss · devourer"), "1;95") << '\n';
    }
}

void hubPosJogo(const Partida& p) {
    const auto modos = modosAbertos(p.jornada);
    p.terminal.titulo(texto("Pós-jogo", "Post-game"));
    if (modos.empty()) {
        p.terminal.paragrafo(texto("Nada aberto ainda. Termine a Vigília ou restaure a Estação das Pontes.",
                                  "Nothing open yet. Finish the Vigil or restore Bridge Station."));
        return;
    }
    for (const auto& m : modos) {
        std::cout << "  " << texto(m.comandoPt, m.comandoEn) << ' ' << texto(m.descricaoPt, m.descricaoEn);
        if (m.vencidas >= 0) {
            std::cout << " (" << m.vencidas << '/' << m.total << ')';
        }
        std::cout << '\n';
    }
    const auto& j = p.jornada;
    if (j.devoradorLiberado()) {
        std::cout << "  " << p.terminal.cor(texto("[★] Chefe secreto · devorador enfrenta O Devorador de Milissegundos (",
                                                  "[★] Secret boss · devourer faces The Millisecond Devourer ("), "1;95")
                  << j.etapasDoDevoradorVencidas << '/' << etapasDoDevorador << ").\n";
    }
}

void atlas(const Partida& p) {
    p.terminal.titulo(texto("Atlas do Farol", "Lighthouse Atlas"));
    for (int i = 0; i < totalSalas; ++i) {
        if (i % salasPorDistrito == 0) {
            std::cout << "\n  " << distrito(i / salasPorDistrito).nome << '\n';
        }
        std::cout << "  " << static_cast<char>('A' + i) << " [";
        for (int g = 0; g < totalGraus; ++g) {
            const LicaoId id{i, static_cast<Grau>(g)};
            std::cout << (p.jornada.resolveu(id) ? '+' : p.jornada.liberada(id) ? '>' : '.');
        }
        const auto& missao = licao({i, Grau::vigilia});
        std::cout << "] " << missao.titulo;
        if (!p.semAjudas()) {
            std::cout << " · " << missao.tema;
        }
        std::cout << '\n';
        if ((i + 1) % salasPorDistrito == 0) {
            const int d = i / salasPorDistrito;
            const auto& j = p.jornada;
            std::cout << texto("    Chefe · ", "    Boss · ");
            if (j.chefeLiberado(d)) {
                std::cout << chefeDoDistrito(d).nome << " · " << j.etapasVencidas[d] << '/' << etapasPorChefe[d];
                if (j.loboBloqueiaChefe(d)) {
                    std::cout << texto(" · lobo solto", " · wolf on the loose");
                }
            } else {
                std::cout << texto("fechado", "locked");
            }
            std::cout << '\n';
        }
    }
    std::cout << texto("\n  [Vigília Eco Aurora]  + concluído   > aberto   . fechado\n", "\n  [Vigil Echo Dawn]  + complete   > open   . locked\n");
}

void desenharSala(const Partida& p, int sala) {
    const auto& j = p.jornada;
    const LicaoId id{sala, Grau::vigilia};
    const bool aqui = sala == j.selecao.sala;
    const char marca = aqui ? '@' : j.resolveu(id) ? '+' : j.liberada(id) ? '>' : '#';
    const std::string sinal{marca, static_cast<char>('A' + sala)};
    std::cout << p.terminal.cor("[" + sinal + "]", aqui ? "1;96" : j.resolveu(id) ? "92" : j.liberada(id) ? "1;93" : "2");
}

void desenharChefe(const Partida& p, int d) {
    const auto& j = p.jornada;
    if (j.venceuChefe(d)) {
        std::cout << p.terminal.cor(texto(" · chefe vencido", " · boss defeated"), "2");
    } else if (j.chefeLiberado(d)) {
        if (j.loboBloqueiaChefe(d)) {
            std::cout << p.terminal.cor(texto(" · chefe bloqueado pelo lobo", " · wolf blocks the boss"), "1;93");
        } else {
            std::cout << p.terminal.cor(mensagem(" · chefe ", " · boss ") + std::to_string(j.etapasVencidas[d])
                                        + '/' + std::to_string(etapasPorChefe[d]), "1;95");
        }
    }
}

void desenhar(const Partida& p) {
    const auto& j = p.jornada;
    const auto posicao = j.selecao.sala;
    p.terminal.titulo(texto("Mapa da vigília", "Vigil map"));
    if (j.dificil()) {
        std::cout << "  " << nomeDaDificuldade(j.dificuldade) << '\n';
    }
    for (int d = 0; d < totalDistritos; ++d) {
        std::cout << "  ";
        for (int c = 0; c < salasPorDistrito; ++c) {
            desenharSala(p, d * salasPorDistrito + c);
            if (c + 1 < salasPorDistrito) {
                std::cout << "--";
            }
        }
        if (p.terminal.colunas() >= 44) {
            std::cout << "   " << distrito(d).nome;
        }
        if (p.terminal.colunas() >= 66) {
            desenharChefe(p, d);
        }
        std::cout << '\n';
        if (d + 1 < totalDistritos) {
            std::cout << "   ||    ||    ||\n";
        }
    }
    std::cout << "  " << j.historia() << '/' << totalSalas << texto(" história · ", " story · ")
              << j.sinais() << '/' << totalSalas * totalGraus << texto(" desafios\n", " challenges\n")
              << "  " << static_cast<char>('A' + posicao) << " / " << nomeDoGrau(j.selecao.grau)
              << " · " << licao(j.selecao).titulo << '\n'
              << (j.concluiuVigilia()
                      ? texto("  ir A 2 escolhe sala e grau · w/a/s/d andar · e entrar · ajuda\n", "  go A 2 picks room and tier · w/a/s/d move · e enter · help\n")
                      : texto("  proxima segue a história · w/a/s/d andar · e entrar · 1/2/3 grau · ajuda\n", "  next follows the story · w/a/s/d move · e enter · 1/2/3 tier · help\n"));
    const int d = posicao / salasPorDistrito;
    if (j.chefeLiberado(d) && !j.venceuChefe(d)) {
        std::cout << "  " << chefeDoDistrito(d).nome << " · " << j.etapasVencidas[d] << '/' << etapasPorChefe[d]
                  << (j.loboBloqueiaChefe(d)
                      ? texto(" objetivos · cace o lobo antes do chefe\n", " objectives · hunt the wolf before the boss\n")
                      : texto(" objetivos · chefe para entrar\n", " objectives · type boss to enter\n"));
    }
    if (const auto lobo = j.loboSolto()) {
        std::cout << "  " << p.terminal.cor(texto("[!] Lobo infiltrado · digite lobo", "[!] Wolf in the flock · type wolf"), "1;93");
        if (const int etapas = j.etapasDosLobos[*lobo]; etapas > 0) {
            std::cout << " · " << etapas << '/' << etapasPorLobo[*lobo];
        }
        std::cout << '\n';
    }
    rodapePosJogo(p);
}

int passo(int pos, std::string_view cmd) {
    if (cmd == "a" && pos % salasPorDistrito > 0) {
        return pos - 1;
    }
    if (cmd == "d" && pos % salasPorDistrito < salasPorDistrito - 1) {
        return pos + 1;
    }
    if (cmd == "w" && pos >= salasPorDistrito) {
        return pos - salasPorDistrito;
    }
    if (cmd == "s" && pos + salasPorDistrito < totalSalas) {
        return pos + salasPorDistrito;
    }
    return pos;
}

bool selecionar(Jornada& j, LicaoId id) {
    if (!j.liberada(id)) {
        if (id.grau == Grau::vigilia) {
            if (const auto chefe = j.chefeQueBloqueia(); chefe && id.sala == (*chefe + 1) * salasPorDistrito) {
                std::cout << texto("  Vença o chefe do distrito anterior para abrir esta sala. Use proxima para voltar ao confronto.\n",
                                   "  Defeat the previous district's boss to open this room. Use next to return to the encounter.\n");
            } else {
                std::cout << texto("  Terminal apagado. Restaure a sala anterior da história.\n", "  This terminal is dark. Restore the previous story room first.\n");
            }
        } else {
            std::cout << texto("  Conclua o grau anterior desta sala para abrir ", "  Finish the previous tier in this room to unlock ") << nomeDoGrau(id.grau) << ".\n";
        }
        return false;
    }
    j.selecao = id;
    return true;
}

bool atalhoPara(Jornada& j, std::string_view cmd) {
    std::istringstream partes{std::string(cmd)};
    std::string ir, destino, nivel, sobra;
    partes >> ir >> destino;
    partes >> nivel;
    if (destino.size() != 1 || destino[0] < 'a' || destino[0] >= 'a' + totalSalas
        || (!nivel.empty() && (nivel.size() != 1 || nivel[0] < '1' || nivel[0] > '3')) || partes >> sobra) {
        std::cout << texto("  Use ir seguido de uma letra de A a R e, opcionalmente, de 1 a 3.\n", "  Use go with a letter from A to R and an optional tier from 1 to 3.\n");
        return false;
    }
    return selecionar(j, {destino[0] - 'a', nivel.empty() ? Grau::vigilia : static_cast<Grau>(nivel[0] - '1')});
}

void ajuda(bool dificil) {
    std::cout << texto("\n  w/a/s/d anda pelo mapa. e ou Enter abre a sala.\n"
                       "  1 Vigília · 2 Eco · 3 Aurora (opcionais — você pode revisitar depois).\n"
                       "  proxima segue a história: abre a próxima sala, o chefe ou o lobo da vez.\n"
                       "  chefe abre o confronto do distrito selecionado.\n"
                       "  pontes enfrenta a Hidra Cartesiana (desafio avançado de JOIN) depois da Estação.\n"
                       "  genesis abre a campanha de modelagem depois da Vigília. hub lista tudo o que o pós-jogo abriu.\n"
                       "  lobo caça o lobo disfarçado de ovelha, quando houver um solto.\n"
                       "  ir A 2 seleciona o Eco da sala A; e entra nele.\n"
                       "  m redesenha o mapa. limpar limpa a tela. cena repete a arte do distrito. atlas lista as salas.\n"
                       "  criativo abre o Pasto Livre (bancada livre e desafios customizados).\n"
                       "  memorias revê as cenas dos distritos. revisao abre as revisões. estatisticas abre os números.\n"
                       "  modo vi ou modo emacs ajusta a edição de linha. epilogo volta ao rádio.\n"
                       "  salvar grava a jornada. menu volta à estação. sair encerra o jogo.\n",
                       "\n  w/a/s/d moves on the map. e or Enter opens the room.\n"
                       "  1 Vigil · 2 Echo · 3 Dawn (optional — you can revisit them anytime).\n"
                       "  next follows the story: it opens the next room, boss or wolf.\n"
                       "  boss enters the selected district's encounter.\n"
                       "  bridges challenges the Cartesian Hydra (advanced JOIN challenge) after the Station boss.\n"
                       "  genesis opens the modeling campaign after the Vigil. hub lists everything the post-game opened.\n"
                       "  wolf hunts the wolf disguised as a sheep, when one is loose.\n"
                       "  go A 2 selects Echo in room A; e enters it.\n"
                       "  m redraws the map. clear clears the screen. scene replays district art. atlas lists rooms.\n"
                       "  creative opens Free Pasture (free SQL workbench and custom challenges).\n"
                       "  memories replays district scenes. review opens spaced reviews. stats shows your results.\n"
                       "  mode vi or mode emacs changes line editing. epilogue returns to the radio.\n"
                       "  save records your journey. menu goes to the station. quit exits.\n");
    std::cout << texto("  conversar ouve o personagem.", "  talk speaks to the character.");
    if (!dificil) {
        std::cout << texto(" guia abre o Caderno SQL.", " guide opens the SQL Notebook.");
    }
    std::cout << '\n';
}

bool mover(Partida& p, std::string_view cmd) {
    auto& j = p.jornada;
    if (cmd == "w" || cmd == "a" || cmd == "s" || cmd == "d") {
        const int destino = passo(j.selecao.sala, cmd);
        if (destino == j.selecao.sala) {
            std::cout << texto("  O mapa termina nessa direção.\n", "  The map ends in that direction.\n");
            return false;
        }
        j.selecao = {destino, Grau::vigilia};
        return true;
    }
    if (cmd.starts_with("pastor ") && atalhosDeTesteAtivos()) {
        return aplicarSegredo(p, cmd.substr(7));
    }
    if ((cmd.starts_with("ir ") || cmd.starts_with("go "))) {
        return atalhoPara(j, cmd);
    }
    if (cmd.starts_with("guia ") || cmd.starts_with("guide ")) {
        guiaSql(p, cmd.substr(cmd.find(' ') + 1));
        return false;
    }
    if (cmd.starts_with('/') || cmd.starts_with("select ") || cmd.starts_with("create ")
        || cmd.starts_with("insert ") || cmd.starts_with("update ") || cmd.starts_with("with ")) {
        std::cout << texto("  Você está no mapa. Pressione e (ou Enter) para entrar na sala antes de enviar SQL ou comandos com /.\n",
                           "  You are on the map. Press e (or Enter) to enter the room before running SQL or / commands.\n");
        return false;
    }
    if (cmd == "1" || cmd == "2" || cmd == "3") {
        return selecionar(j, {j.selecao.sala, static_cast<Grau>(cmd[0] - '1')});
    }
    std::cout << texto("  Use ajuda para ver os comandos do mapa.\n", "  Type help for map commands.\n");
    return false;
}

std::optional<Cena> entrar(Partida& p) {
    auto& j = p.jornada;
    if (const auto chefe = j.chefeQueBloqueia(); chefe
        && j.selecao == LicaoId{(*chefe + 1) * salasPorDistrito - 1, Grau::vigilia}) {
        return abrirChefe(p, *chefe) ? std::optional{Cena::chefe} : std::nullopt;
    }
    if (j.loboBloqueiaSala(j.selecao)) {
        std::cout << texto("  Um lobo está solto no rebanho. Digite lobo para caçá-lo antes da próxima sala.\n",
                           "  A wolf is loose in the flock. Type wolf to hunt it before the next room.\n");
        return std::nullopt;
    }
    if (selecionar(j, j.selecao)) {
        j.dentroDeSala = true;
        p.salvar();
        return Cena::sala;
    }
    return std::nullopt;
}

// Segue a história de onde ela parou: o lobo solto, o chefe pendente ou a próxima sala.
std::optional<Cena> proxima(Partida& p) {
    auto& j = p.jornada;
    if (j.concluiuVigilia()) {
        p.terminal.paragrafo(texto("A história da Vigília terminou. Daqui em diante você escolhe: Ecos e Auroras (ir A 2), queries, ctf ou coliseu.",
                                  "The Vigil story is over. From here on you choose: Echoes and Dawns (go A 2), queries, ctf or colosseum."));
        return std::nullopt;
    }
    if (j.loboSolto()) {
        return abrirLobo(p) ? std::optional{Cena::lobo} : std::nullopt;
    }
    j.irParaProxima();
    return entrar(p);
}

constexpr ComandoDeCena comandosDoMapa[] = {
    {"menu", [](Partida&) -> std::optional<Cena> { return Cena::menu; }},
    {"sair|quit|q", [](Partida&) -> std::optional<Cena> { return Cena::sair; }},
    {"queries", [](Partida& p) -> std::optional<Cena> {
        return abrirQueries(p) ? std::optional{Cena::mapa} : std::nullopt;
    }},
    {"ctf", [](Partida& p) -> std::optional<Cena> {
        return abrirCtf(p) ? std::optional{Cena::mapa} : std::nullopt;
    }},
    {"coliseu|colosseum|coliseum", [](Partida&) -> std::optional<Cena> { return Cena::coliseu; }},
    {"genesis|gênesis", abrirGenesis},
    {"cronos", abrirCronos},
    {"leviata|leviatã|leviathan", abrirLeviata},
    {"horizonte|horizon", abrirHorizonte},
    {"apoteose|apotheosis", abrirApoteose},
    {"devorador|devourer", abrirDevorador},
    {"criativo|livre|creative|sandbox", abrirPastoLivre},
    {"hub|pos-jogo|pós-jogo|postgame", [](Partida& p) -> std::optional<Cena> {
        hubPosJogo(p);
        return std::nullopt;
    }},
    {"limpar|/limpar|clear|/clear", [](Partida& p) -> std::optional<Cena> {
        p.terminal.limpar();
        desenhar(p);
        return std::nullopt;
    }},
    {"cena|/cena|scene|/scene", [](Partida& p) -> std::optional<Cena> {
        const int d = p.jornada.selecao.sala / salasPorDistrito;
        const auto& local = distrito(d);
        p.terminal.titulo(local.nome);
        p.terminal.animar(revelar(semMargens(local.arte)), 30, "36");
        return std::nullopt;
    }},
    {"pontes|bridges", [](Partida& p) -> std::optional<Cena> {
        if (!pontesLiberadas(p.jornada)) {
            p.terminal.paragrafo(texto("Restaure a Estação das Pontes e vença seu chefe para enfrentar a Hidra Cartesiana.",
                                      "Restore Bridge Station and defeat its boss to face the Cartesian Hydra."));
            return std::nullopt;
        }
        return enfrentarHidra(p);
    }},
    {"conquistas|achievements", [](Partida& p) -> std::optional<Cena> {
        listarConquistas(p);
        return std::nullopt;
    }},
    {"lobo|wolf", [](Partida& p) -> std::optional<Cena> {
        return abrirLobo(p) ? std::optional{Cena::lobo} : std::nullopt;
    }},
    {"chefe|boss", [](Partida& p) -> std::optional<Cena> {
        return abrirChefe(p, p.jornada.selecao.sala / salasPorDistrito) ? std::optional{Cena::chefe} : std::nullopt;
    }},
    {"e|enter|entrar|", entrar},
    {"proxima|próxima|next", proxima},
    {"memorias|memórias|memories", [](Partida& p) -> std::optional<Cena> {
        memorias(p);
        return std::nullopt;
    }},
    {"atlas", [](Partida& p) -> std::optional<Cena> {
        atlas(p);
        return std::nullopt;
    }},
    {"mapa|map|m", [](Partida& p) -> std::optional<Cena> {
        desenhar(p);
        return std::nullopt;
    }},
    {"conversar|talk", [](Partida& p) -> std::optional<Cena> {
        conversarComPersonagem(p);
        return std::nullopt;
    }},
    {"ajuda|help|?", [](Partida& p) -> std::optional<Cena> {
        ajuda(p.semAjudas());
        return std::nullopt;
    }},
    {"salvar|save", [](Partida& p) -> std::optional<Cena> {
        p.salvar(true);
        return std::nullopt;
    }},
    {"epilogo|epílogo|epilogue", [](Partida& p) -> std::optional<Cena> {
        epilogo(p);
        return std::nullopt;
    }},
};
}

Cena mapa(Partida& p) {
    if (fazParteDeExpansao(p.jornada.selecao.sala)) {
        return mapaExpansao(p);
    }
    desenhar(p);
    while (const auto linha = p.terminal.ler(texto("pasto> ", "pasture> "))) {
        const auto cmd = minusculas(aparar(*linha));
        if (const auto* comando = comandoDeCena(comandosDoMapa, cmd)) {
            if (const auto destino = comando->acao(p)) {
                return *destino;
            }
        } else if (mover(p, cmd)) {
            p.salvar();
            desenhar(p);
        }
    }
    return Cena::sair;
}
