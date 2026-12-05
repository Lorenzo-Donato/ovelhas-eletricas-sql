#include "jogo/partida.hpp"

#include <charconv>
#include <iostream>

namespace {
void opcoes(Partida& p) {
    p.terminal.titulo("A estação de vigília");
    if (p.saves.atual().existe()) {
        const auto& j = p.jornada;
        std::cout << "  [1] Continuar · Jornada " << p.saves.numero()
                  << " · " << static_cast<char>('A' + j.selecao.sala) << " / "
                  << nomeDoGrau(j.selecao.grau) << " · " << j.sinais() << '/' << (totalSalas * totalGraus) << " sinais\n";
    }
    std::cout << "  [2] Novo jogo\n  [3] Carregar jornada\n  [4] Estatísticas\n"
                 "  [5] Prefácio\n  [6] Apagar save\n  [7] Sair\n";
}

void apagar(Partida& p) {
    if (!p.saves.atual().existe()) {
        std::cout << "  Ainda não há um save ativo para apagar.\n";
        return;
    }
    std::cout << "  Isso apaga o progresso, os rascunhos e as estatísticas da jornada " << p.saves.numero() << ".\n";
    const auto resposta = p.terminal.ler("  Digite APAGAR para confirmar > ", Canal::campo);
    if (!resposta || aparar(*resposta) != "APAGAR") {
        std::cout << "  A jornada foi mantida.\n";
        return;
    }
    p.saves.atual().apagar();
    p.jornada = {};
    p.terminal.esquecer();
    std::cout << "  Jornada apagada.\n";
}

Cena continuar(Partida& p) {
    if (!p.jornada.viuPrefacio) {
        prefacio(p.terminal);
        p.jornada.viuPrefacio = true;
        p.salvar();
    }
    return p.jornada.dentroDeSala ? Cena::sala : Cena::mapa;
}

Cena novoJogo(Partida& p) {
    Jornada inicial;
    inicial.viuPrefacio = true;
    p.saves.criar(inicial);
    p.jornada = std::move(inicial);
    p.terminal.esquecer();
    std::cout << "  Jornada " << p.saves.numero() << " iniciada.\n";
    prefacio(p.terminal);
    return Cena::mapa;
}

Cena carregar(Partida& p) {
    const auto jornadas = p.saves.listar();
    if (jornadas.empty()) {
        std::cout << "  Ainda não há jornadas salvas.\n";
        return Cena::menu;
    }
    p.terminal.titulo("Jornadas salvas");
    for (const int numero : jornadas) {
        std::cout << "  [" << numero << "] Jornada " << numero;
        if (p.saves.numero() == numero) {
            std::cout << " · ativa";
        }
        std::cout << '\n';
    }
    const auto linha = p.terminal.ler("  Número da jornada ou Enter para voltar > ", Canal::campo);
    if (!linha || aparar(*linha).empty()) {
        return Cena::menu;
    }
    const auto escolha = aparar(*linha);
    int numero = 0;
    const auto fim = escolha.data() + escolha.size();
    const auto resultado = std::from_chars(escolha.data(), fim, numero);
    if (resultado.ec != std::errc{} || resultado.ptr != fim) {
        std::cout << "  Digite o número de uma jornada salva.\n";
        return Cena::menu;
    }
    p.jornada = p.saves.abrir(numero);
    p.terminal.esquecer();
    std::cout << "  Jornada " << numero << " carregada.\n";
    return continuar(p);
}

Cena acaoMenu(Partida& p, std::string_view cmd) {
    if (cmd.empty() || cmd == "1" || cmd == "continuar") {
        return p.saves.atual().existe() ? continuar(p) : novoJogo(p);
    }
    if (cmd == "2" || cmd == "novo jogo" || cmd == "novo" || cmd == "nova" || cmd == "comecar") {
        return novoJogo(p);
    }
    if (cmd == "3" || cmd == "carregar" || cmd == "jornadas") {
        return carregar(p);
    }
    if (cmd == "7" || cmd == "sair" || cmd == "q") {
        return Cena::sair;
    }
    if (cmd == "4" || cmd == "estatisticas" || cmd == "stats") {
        estatisticas(p);
    } else if (cmd == "5" || cmd == "prefacio") {
        prefacio(p.terminal);
    } else if (cmd == "6" || cmd == "apagar") {
        apagar(p);
    } else if (cmd == "modo vi" || cmd == "modo emacs") {
        p.terminal.modoVi(cmd == "modo vi");
    } else {
        std::cout << "  Escolha uma opção de 1 a 7.\n";
    }
    return Cena::menu;
}
}

Cena menu(Partida& p) {
    opcoes(p);
    while (const auto linha = p.terminal.ler("estação> ")) {
        try {
            const auto destino = acaoMenu(p, minusculas(aparar(*linha)));
            if (destino != Cena::menu) {
                return destino;
            }
        } catch (const std::exception& erro) {
            std::cerr << "  " << limpo(erro.what()) << '\n';
        }
        opcoes(p);
    }
    return Cena::sair;
}
