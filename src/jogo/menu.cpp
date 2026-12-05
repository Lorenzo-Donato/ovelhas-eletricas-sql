#include "jogo/partida.hpp"

#include <iostream>

namespace {
void opcoes(Partida& p) {
    p.terminal.titulo("A estação de vigília");
    const auto& j = p.jornada;
    std::cout << "  [1] " << (j.viuPrefacio ? "Continuar" : "Começar a jornada");
    if (j.viuPrefacio) {
        std::cout << " · " << static_cast<char>('A' + j.selecao.sala) << " / "
                  << nomeDoGrau(j.selecao.grau) << " · " << j.sinais() << '/' << (totalSalas * totalGraus) << " sinais";
    }
    std::cout << "\n  [2] Estatísticas\n  [3] Prefácio\n  [4] Apagar save\n  [5] Sair\n";
}

void apagar(Partida& p) {
    if (!p.arquivo.existe()) {
        std::cout << "  Ainda não há um save para apagar.\n";
        return;
    }
    std::cout << "  Isso apaga o progresso, os rascunhos e as estatísticas desta jornada.\n";
    const auto resposta = p.terminal.ler("  Digite APAGAR para confirmar > ", Canal::campo);
    if (!resposta || aparar(*resposta) != "APAGAR") {
        std::cout << "  A jornada foi mantida.\n";
        return;
    }
    try {
        p.arquivo.apagar();
        p.jornada = {};
        p.terminal.esquecer();
        std::cout << "  Jornada apagada. O próximo turno começa do início.\n";
    } catch (const std::exception& erro) {
        std::cerr << "  Não foi possível apagar a jornada. " << limpo(erro.what()) << '\n';
    }
}

Cena continuar(Partida& p) {
    if (!p.jornada.viuPrefacio) {
        prefacio(p.terminal);
        p.jornada.viuPrefacio = true;
        p.salvar();
    }
    return p.jornada.dentroDeSala ? Cena::sala : Cena::mapa;
}
}

Cena menu(Partida& p) {
    opcoes(p);
    while (const auto linha = p.terminal.ler("estação> ")) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || cmd == "1" || cmd == "continuar" || cmd == "comecar" || cmd == "nova") {
            return continuar(p);
        }
        if (cmd == "5" || cmd == "sair" || cmd == "q") {
            return Cena::sair;
        }
        if (cmd == "2" || cmd == "estatisticas" || cmd == "stats") {
            estatisticas(p);
        } else if (cmd == "3" || cmd == "prefacio") {
            prefacio(p.terminal);
        } else if (cmd == "4" || cmd == "apagar") {
            apagar(p);
        } else if (cmd == "modo vi" || cmd == "modo emacs") {
            p.terminal.modoVi(cmd == "modo vi");
        } else {
            std::cout << "  Escolha uma opção de 1 a 5.\n";
            continue;
        }
        opcoes(p);
    }
    return Cena::sair;
}
