#include "jogo/partida.hpp"
#include "i18n/idioma.hpp"

#include <iostream>
#include <sstream>

namespace {
void atlas(const Partida& p) {
    p.terminal.titulo(mensagem("Atlas do Farol", "Lighthouse Atlas"));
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
        if (!p.jornada.dificil()) {
            std::cout << " · " << missao.tema;
        }
        std::cout << '\n';
        if ((i + 1) % salasPorDistrito == 0) {
            const int d = i / salasPorDistrito;
            const auto& j = p.jornada;
            std::cout << texto("    Chefe · ", "    Boss · ");
            if (j.chefeLiberado(d)) {
                std::cout << chefeDoDistrito(d).nome << " · " << j.etapasVencidas[d] << '/' << etapasPorChefe[d];
            } else {
                std::cout << texto("fechado", "locked");
            }
            std::cout << '\n';
        }
    }
    std::cout << mensagem("\n  [Vigília Eco Aurora]  + concluído   > aberto   . fechado\n", "\n  [Vigil Echo Dawn]  + complete   > open   . locked\n");
}

void desenhar(const Partida& p) {
    const auto& j = p.jornada;
    const auto posicao = j.selecao.sala;
    p.terminal.titulo(mensagem("Mapa da vigília", "Vigil map"));
    if (j.dificil()) {
        std::cout << "  " << nomeDaDificuldade(j.dificuldade) << '\n';
    }
    for (int d = 0; d < totalDistritos; ++d) {
        std::cout << "  ";
        for (int c = 0; c < salasPorDistrito; ++c) {
            const int sala = d * salasPorDistrito + c;
            const LicaoId id{sala, Grau::vigilia};
            const char marca = sala == posicao ? '@' : j.resolveu(id) ? '+' : j.liberada(id) ? '>' : '#';
            const std::string sinal{marca, static_cast<char>('A' + sala)};
            std::cout << p.terminal.cor("[" + sinal + "]",
                         sala == posicao ? "1;96" : j.resolveu(id) ? "92" : j.liberada(id) ? "1;93" : "2");
            if (c + 1 < salasPorDistrito) {
                std::cout << "--";
            }
        }
        if (p.terminal.colunas() >= 44) {
            std::cout << "   " << distrito(d).nome;
        }
        std::cout << '\n';
        if (d + 1 < totalDistritos) {
            std::cout << "   ||    ||    ||\n";
        }
    }
    std::cout << "  " << j.historia() << '/' << totalSalas << mensagem(" história · ", " story · ")
              << j.sinais() << '/' << totalSalas * totalGraus << mensagem(" desafios\n", " challenges\n")
              << "  " << static_cast<char>('A' + posicao) << " / " << nomeDoGrau(j.selecao.grau)
              << " · " << licao(j.selecao).titulo << '\n'
              << mensagem("  w/a/s/d andar · e entrar · 1/2/3 grau · m mapa · atlas · ajuda\n", "  w/a/s/d move · e enter · 1/2/3 tier · m map · atlas · help\n");
    const int d = posicao / salasPorDistrito;
    if (j.chefeLiberado(d) && !j.venceuChefe(d)) {
        std::cout << "  " << chefeDoDistrito(d).nome << " · " << j.etapasVencidas[d] << '/' << etapasPorChefe[d]
                  << texto(" objetivos · chefe para entrar\n", " objectives · type boss to enter\n");
    }
    if (j.concluiuVigilia()) {
        std::cout << texto("  queries abre o Arquivo de Ecos.\n", "  queries opens the Echo Archive.\n");
    }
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
                std::cout << mensagem("  Terminal apagado. Restaure a sala anterior da história.\n", "  This terminal is dark. Restore the previous story room first.\n");
            }
        } else {
            std::cout << mensagem("  Conclua o grau anterior desta sala para abrir ", "  Finish the previous tier in this room to unlock ") << nomeDoGrau(id.grau) << ".\n";
        }
        return false;
    }
    j.selecao = id;
    return true;
}

bool atalhoPara(Jornada& j, std::string_view cmd) {
    std::istringstream texto{std::string(cmd)};
    std::string ir, destino, nivel, sobra;
    texto >> ir >> destino;
    texto >> nivel;
    if (destino.size() != 1 || destino[0] < 'a' || destino[0] >= 'a' + totalSalas
        || (!nivel.empty() && (nivel.size() != 1 || nivel[0] < '1' || nivel[0] > '3')) || texto >> sobra) {
        std::cout << mensagem("  Use ir seguido de uma letra de A a R e, opcionalmente, de 1 a 3.\n", "  Use go with a letter from A to R and an optional tier from 1 to 3.\n");
        return false;
    }
    return selecionar(j, {destino[0] - 'a', nivel.empty() ? Grau::vigilia : static_cast<Grau>(nivel[0] - '1')});
}

void ajuda(bool dificil) {
    std::cout << texto("\n  w/a/s/d anda pelo mapa. e ou Enter abre a sala.\n"
                       "  1 Vigília · 2 Eco · 3 Aurora. Cada acerto abre o grau seguinte.\n"
                       "  proxima segue a história. chefe abre o confronto do distrito selecionado.\n"
                       "  ir A 2 vai ao Eco da sala A.\n"
                       "  m redesenha o mapa. atlas lista as salas. revisao abre as revisões.\n"
                       "  estatisticas abre os números.\n"
                       "  modo vi ou modo emacs ajusta a edição de linha. epilogo volta ao rádio.\n"
                       "  salvar grava a jornada. menu volta à estação. sair encerra o jogo.\n",
                       "\n  w/a/s/d moves on the map. e or Enter opens the room.\n"
                       "  1 Vigil · 2 Echo · 3 Dawn. A clear unlocks the next tier.\n"
                       "  next follows the story. boss enters the selected district's encounter.\n"
                       "  go A 2 opens Echo in room A.\n"
                       "  m redraws the map. atlas lists rooms. review opens spaced reviews.\n"
                       "  stats shows your results.\n"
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
            std::cout << mensagem("  O mapa termina nessa direção.\n", "  The map ends in that direction.\n");
            return false;
        }
        j.selecao = {destino, Grau::vigilia};
        return true;
    }
    if (cmd == "proxima" || cmd == "next") {
        j.irParaProxima();
        return true;
    }
    if ((cmd.starts_with("ir ") || cmd.starts_with("go "))) {
        return atalhoPara(j, cmd);
    }
    if (cmd == "1" || cmd == "2" || cmd == "3") {
        return selecionar(j, {j.selecao.sala, static_cast<Grau>(cmd[0] - '1')});
    }
    std::cout << mensagem("  Use ajuda para ver os comandos do mapa.\n", "  Type help for map commands.\n");
    return false;
}
}

Cena mapa(Partida& p) {
    auto& j = p.jornada;
    if (fazParteDeQueries(j.selecao.sala)) {
        return mapaQueries(p);
    }
    desenhar(p);
    while (const auto linha = p.terminal.ler(mensagem("pasto> ", "pasture> "))) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd == "menu") {
            return Cena::menu;
        }
        if (cmd == "sair" || cmd == "quit" || cmd == "q") {
            return Cena::sair;
        }
        if (cmd == "queries") {
            if (abrirQueries(p)) {
                return Cena::mapa;
            }
        } else if (cmd == "chefe" || cmd == "boss") {
            if (abrirChefe(p, j.selecao.sala / salasPorDistrito)) {
                return Cena::chefe;
            }
        } else if (cmd == "e" || cmd == "enter" || cmd.empty()) {
            if (const auto chefe = j.chefeQueBloqueia(); chefe
                && j.selecao == LicaoId{(*chefe + 1) * salasPorDistrito - 1, Grau::vigilia}
                && abrirChefe(p, *chefe)) {
                return Cena::chefe;
            }
            if (selecionar(j, j.selecao)) {
                j.dentroDeSala = true;
                p.salvar();
                return Cena::sala;
            }
        } else if (cmd == "atlas") {
            atlas(p);
        } else if (cmd == "mapa" || cmd == "map" || cmd == "m") {
            desenhar(p);
        } else if (cmd == "estatisticas" || cmd == "stats") {
            estatisticas(p);
        } else if (cmd == "revisao" || cmd == "revisão" || cmd == "review") {
            if (abrirRevisao(p)) {
                return Cena::sala;
            }
        } else if (cmd == "guia" || cmd == "guide") {
            guiaSql(p);
        } else if (cmd == "conversar" || cmd == "talk") {
            conversarComPersonagem(p);
        } else if (cmd == "ajuda" || cmd == "help" || cmd == "?") {
            ajuda(j.dificil());
        } else if (cmd == "modo vi" || cmd == "modo emacs" || cmd == "mode vi" || cmd == "mode emacs") {
            p.terminal.modoVi(cmd.ends_with(" vi"));
        } else if (cmd == "salvar" || cmd == "save") {
            p.salvar(true);
        } else if (cmd == "epilogo" || cmd == "epilogue") {
            epilogo(p);
        } else if (mover(p, cmd)) {
            p.salvar();
            desenhar(p);
        }
    }
    return Cena::sair;
}
