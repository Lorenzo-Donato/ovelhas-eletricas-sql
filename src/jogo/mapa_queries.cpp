#include "jogo/partida.hpp"

#include <algorithm>
#include <charconv>
#include <iostream>

namespace {
void desenharQueries(const Partida& p) {
    p.terminal.titulo(texto("Ovelhas Elétricas QUERIES", "Electric Sheep QUERIES"));
    std::cout << texto("  Arquivo de Ecos", "  Echo Archive")
              << " · " << p.jornada.consultasResolvidas() << '/' << totalQueries;
    if (p.jornada.dificil()) {
        std::cout << " · " << nomeDaDificuldade(p.jornada.dificuldade);
    }
    std::cout << '\n';
    for (int i = 0; i < totalQueries; ++i) {
        if (i == totalQueriesOriginais) {
            std::cout << texto("\n  Bancada de Bolso\n", "\n  Pocket Workshop\n");
        }
        const LicaoId id{totalSalas + i, Grau::vigilia};
        const auto estado = p.jornada.resolveu(id) ? '+' : p.jornada.liberada(id) ? '>' : '#';
        std::cout << "  " << (p.jornada.selecao == id ? '@' : ' ') << estado
                  << " " << rotuloDaSala(id.sala) << "  " << licao(id).titulo << '\n';
    }
    std::cout << texto("  Q1–Q15 escolhem · e entra · m lista · mapa volta à Vigília",
                       "  Q1–Q15 select · e enters · m list · map returns to the Vigil");
    if (!p.jornada.dificil()) {
        std::cout << texto(" · guia", " · guide");
    }
    std::cout << texto(" · ajuda\n", " · help\n");
}

std::optional<int> numeroDaQuery(std::string_view cmd) {
    if (cmd.starts_with('q')) {
        cmd.remove_prefix(1);
    }
    if (cmd.empty()) {
        return std::nullopt;
    }
    int n = 0;
    const auto fim = cmd.data() + cmd.size();
    const auto resultado = std::from_chars(cmd.data(), fim, n);
    if (resultado.ec == std::errc{} && resultado.ptr == fim && n >= 1 && n <= totalQueries) {
        return n - 1;
    }
    return std::nullopt;
}

bool selecionarQuery(Partida& p, int indice) {
    const LicaoId id{totalSalas + indice, Grau::vigilia};
    if (!p.jornada.liberada(id)) {
        std::cout << texto("  Resolva a consulta anterior primeiro.\n", "  Solve the previous query first.\n");
        return false;
    }
    p.jornada.selecao = id;
    p.jornada.dentroDeChefe = -1;
    p.jornada.dentroDeSala = false;
    p.salvar();
    return true;
}
}

bool abrirQueries(Partida& p) {
    if (!p.jornada.concluiuVigilia()) {
        const auto restantes = totalSalas - p.jornada.historia();
        if (restantes > 0) {
            std::cout << texto("  QUERIES abre ao concluir a Vigília. Salas restantes: ", "  QUERIES opens after the Vigil. Rooms remaining: ")
                      << restantes << ".\n";
        } else {
            std::cout << texto("  Vença o chefe do Farol para abrir QUERIES.\n", "  Defeat the Lighthouse boss to open QUERIES.\n");
        }
        return false;
    }
    if (!fazParteDeQueries(p.jornada.selecao.sala)) {
        p.terminal.paragrafo(texto("Cobre entrega uma fita da última vigília. Ela reúne recados, amizades e cartões esquecidos. Oito acende a mesa do Arquivo de Ecos.",
                                 "Cobre hands you a tape from the last vigil. It holds messages, friendships and forgotten study cards. Oito switches on the Echo Archive desk."));
        selecionarQuery(p, std::min(p.jornada.consultasResolvidas(), totalQueries - 1));
    } else {
        p.jornada.dentroDeSala = false;
        p.salvar();
    }
    return true;
}

Cena mapaQueries(Partida& p) {
    desenharQueries(p);
    while (const auto linha = p.terminal.ler("queries> ")) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd == "mapa" || cmd == "map" || cmd == "back" || cmd == "voltar") {
            p.jornada.irParaProxima();
            p.salvar();
            return Cena::mapa;
        }
        if (cmd == "menu") {
            return Cena::menu;
        }
        if (cmd == "sair" || cmd == "quit") {
            return Cena::sair;
        }
        if (cmd.empty() || cmd == "e" || cmd == "enter") {
            p.jornada.dentroDeSala = true;
            p.salvar();
            return Cena::sala;
        }
        if (const auto indice = numeroDaQuery(cmd)) {
            if (selecionarQuery(p, *indice)) {
                desenharQueries(p);
            }
        } else if (cmd == "proxima" || cmd == "next") {
            selecionarQuery(p, std::min(p.jornada.consultasResolvidas(), totalQueries - 1));
            desenharQueries(p);
        } else if (cmd == "stats" || cmd == "estatisticas") {
            estatisticas(p);
        } else if (cmd == "revisao" || cmd == "revisão" || cmd == "review") {
            if (abrirRevisao(p)) {
                return Cena::sala;
            }
        } else if (cmd == "guia" || cmd == "guide") {
            guiaSql(p);
        } else if (cmd == "salvar" || cmd == "save") {
            p.salvar(true);
        } else if (cmd == "m" || cmd == "lista" || cmd == "list") {
            desenharQueries(p);
        } else if (cmd == "ajuda" || cmd == "help" || cmd == "?") {
            std::cout << texto("\n  Q1–Q15 escolhem uma consulta liberada · e ou Enter entra · proxima vai à primeira pendente.\n"
                               "  m redesenha a lista · estatisticas abre os números · revisao abre as revisões.\n"
                               "  salvar grava a jornada · mapa volta à Vigília · menu volta à estação · sair encerra o jogo.\n",
                               "\n  Q1–Q15 select an unlocked query · e or Enter enters · next goes to the first open one.\n"
                               "  m redraws the list · stats shows your results · review opens spaced reviews.\n"
                               "  save records the journey · map returns to the Vigil · menu goes to the station · quit exits the game.\n");
            if (!p.jornada.dificil()) {
                std::cout << texto("  guia abre o Caderno SQL.\n", "  guide opens the SQL Notebook.\n");
            }
        } else if (cmd == "q") {
            std::cout << texto("  Digite Q1–Q15 para escolher uma consulta. Para encerrar o jogo, use sair.\n",
                               "  Type Q1–Q15 to pick a query. To exit the game, use quit.\n");
        } else {
            std::cout << texto("  Comando desconhecido. Use Q1–Q15, e, m, mapa ou ajuda.\n",
                               "  Unknown command. Use Q1–Q15, e, m, map, or help.\n");
        }
    }
    return Cena::sair;
}
