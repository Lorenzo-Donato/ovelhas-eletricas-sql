#include "jogo/partida.hpp"

#include <iostream>
#include <sstream>

namespace {
void atlas(const Partida& p) {
    p.terminal.titulo("Atlas do Farol");
    for (int i = 0; i < totalSalas; ++i) {
        if (i % salasPorDistrito == 0) {
            std::cout << "\n  " << distritos[i / salasPorDistrito].nome << '\n';
        }
        std::cout << "  " << static_cast<char>('A' + i) << " [";
        for (int g = 0; g < totalGraus; ++g) {
            const LicaoId id{i, static_cast<Grau>(g)};
            std::cout << (p.jornada.resolveu(id) ? '+' : p.jornada.liberada(id) ? '>' : '.');
        }
        std::cout << "] " << licao({i, Grau::vigilia}).titulo << " · " << licao({i, Grau::vigilia}).tema << '\n';
    }
    std::cout << "\n  [Vigília Eco Aurora]  + concluído   > aberto   . fechado\n";
}

void desenhar(const Partida& p) {
    const auto& j = p.jornada;
    const auto posicao = j.selecao.sala;
    p.terminal.titulo("Mapa da vigília");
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
            std::cout << "   " << distritos[d].nome;
        }
        std::cout << '\n';
        if (d + 1 < totalDistritos) {
            std::cout << "         ||\n";
        }
    }
    std::cout << "  " << j.historia() << '/' << totalSalas << " história · "
              << j.sinais() << '/' << totalSalas * totalGraus << " desafios\n"
              << "  " << static_cast<char>('A' + posicao) << " / " << nomeDoGrau(j.selecao.grau)
              << " · " << licao(j.selecao).titulo << '\n'
              << "  w/a/s/d andar · e entrar · 1/2/3 grau · atlas · ajuda\n";
}

int passo(int pos, std::string_view cmd) {
    if (cmd == "a" && pos % salasPorDistrito > 0) {
        return pos - 1;
    }
    if (cmd == "d" && pos % salasPorDistrito < salasPorDistrito - 1) {
        return pos + 1;
    }
    if (pos % salasPorDistrito == 1) {
        if (cmd == "w" && pos >= salasPorDistrito) {
            return pos - salasPorDistrito;
        }
        if (cmd == "s" && pos + salasPorDistrito < totalSalas) {
            return pos + salasPorDistrito;
        }
    }
    return pos;
}

bool selecionar(Jornada& j, LicaoId id) {
    if (!j.liberada(id)) {
        if (id.grau == Grau::vigilia) {
            std::cout << "  Terminal apagado. Restaure a sala anterior da história.\n";
        } else {
            std::cout << "  Conclua o grau anterior desta sala para abrir " << nomeDoGrau(id.grau) << ".\n";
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
        std::cout << "  Use ir seguido de uma letra de A a R e, opcionalmente, de 1 a 3.\n";
        return false;
    }
    return selecionar(j, {destino[0] - 'a', nivel.empty() ? Grau::vigilia : static_cast<Grau>(nivel[0] - '1')});
}

void ajuda() {
    std::cout << "\n  w/a/s/d anda pelo mapa, a coluna central liga os distritos. e ou Enter abre a sala.\n"
                 "  1 Vigília · 2 Eco · 3 Aurora. Cada acerto abre o grau seguinte da sala.\n"
                 "  proxima vai à próxima sala da história. ir A 2 vai direto ao Eco da sala A.\n"
                 "  conversar ouve o personagem. atlas abre o caderno de lições. estatisticas abre os números.\n"
                 "  modo vi e modo emacs ajustam a edição de linha. epilogo volta ao rádio.\n"
                 "  salvar grava a jornada. menu volta à estação. sair encerra o jogo.\n";
}

bool mover(Partida& p, std::string_view cmd) {
    auto& j = p.jornada;
    if (cmd == "w" || cmd == "a" || cmd == "s" || cmd == "d") {
        const int destino = passo(j.selecao.sala, cmd);
        if (destino == j.selecao.sala) {
            std::cout << "  Há uma cerca aqui. O corredor fica na coluna do meio.\n";
            return false;
        }
        j.selecao = {destino, Grau::vigilia};
        return true;
    }
    if (cmd == "proxima") {
        j.irParaProxima();
        return true;
    }
    if (cmd.starts_with("ir ")) {
        return atalhoPara(j, cmd);
    }
    if (cmd == "1" || cmd == "2" || cmd == "3") {
        return selecionar(j, {j.selecao.sala, static_cast<Grau>(cmd[0] - '1')});
    }
    std::cout << "  Use ajuda para ver os comandos do mapa.\n";
    return false;
}
}

Cena mapa(Partida& p) {
    auto& j = p.jornada;
    desenhar(p);
    while (const auto linha = p.terminal.ler("pasto> ")) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd == "menu") {
            return Cena::menu;
        }
        if (cmd == "sair" || cmd == "q") {
            return Cena::sair;
        }
        if (cmd == "e" || cmd.empty()) {
            if (selecionar(j, j.selecao)) {
                j.dentroDeSala = true;
                p.salvar();
                return Cena::sala;
            }
        } else if (cmd == "atlas") {
            atlas(p);
        } else if (cmd == "mapa") {
            desenhar(p);
        } else if (cmd == "estatisticas" || cmd == "stats") {
            estatisticas(p);
        } else if (cmd == "conversar") {
            p.terminal.paragrafo(conversa(j.selecao.sala));
        } else if (cmd == "ajuda" || cmd == "?") {
            ajuda();
        } else if (cmd == "modo vi" || cmd == "modo emacs") {
            p.terminal.modoVi(cmd == "modo vi");
        } else if (cmd == "salvar") {
            p.salvar(true);
        } else if (cmd == "epilogo") {
            epilogo(p);
        } else if (mover(p, cmd)) {
            p.salvar();
            desenhar(p);
        }
    }
    return Cena::sair;
}
