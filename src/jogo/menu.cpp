#include "jogo/partida.hpp"
#include "i18n/idioma.hpp"

#include <charconv>
#include <iostream>

namespace {
void opcoes(Partida& p) {
    p.terminal.titulo(mensagem("A estação de vigília", "The Vigil Station"));
    if (p.saves.atual().existe()) {
        const auto& j = p.jornada;
        std::cout << mensagem("  [1] Continuar · Jornada ", "  [1] Continue · Journey ") << p.saves.numero()
                  << " · " << rotuloDaSala(j.selecao.sala) << " / "
                  << (fazParteDeQueries(j.selecao.sala) ? std::string_view("QUERIES") : nomeDoGrau(j.selecao.grau)) << " · " << j.sinais() << '/' << (totalSalas * totalGraus) << mensagem(" sinais\n", " signals\n");
    }
    std::cout << mensagem("  [2] Novo jogo\n  [3] Carregar jornada\n  [4] Estatísticas\n  [5] Prefácio\n  [6] Apagar save\n  [7] Sair\n", "  [2] New game\n  [3] Load journey\n  [4] Stats\n  [5] Prologue\n  [6] Delete save\n  [7] Quit\n");
    std::cout << "  [8] Idioma / Language · " << texto("Português", "English") << '\n'
              << "  [9] " << texto("Ovelhas Elétricas QUERIES", "Electric Sheep QUERIES");
    if (p.jornada.historia() < totalSalas) {
        std::cout << texto(" [fechado: conclua a Vigília]", " [locked: finish the Vigil]");
    }
    std::cout << '\n';
}

void apagar(Partida& p) {
    if (!p.saves.atual().existe()) {
        std::cout << mensagem("  Ainda não há um save ativo para apagar.\n", "  There is no active save to delete.\n");
        return;
    }
    std::cout << mensagem("  Isso apaga o progresso, os rascunhos e as estatísticas da jornada ", "  This deletes the progress, drafts and stats for journey ") << p.saves.numero() << ".\n";
    const auto resposta = p.terminal.ler(mensagem("  Digite APAGAR para confirmar > ", "  Type DELETE to confirm > "), Canal::campo);
    if (!resposta || aparar(*resposta) != texto("APAGAR", "DELETE")) {
        std::cout << mensagem("  A jornada foi mantida.\n", "  The journey was kept.\n");
        return;
    }
    p.saves.atual().apagar();
    p.jornada = {};
    p.terminal.esquecer();
    std::cout << mensagem("  Jornada apagada.\n", "  Journey deleted.\n");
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
    std::cout << mensagem("  Jornada ", "  Journey ") << p.saves.numero() << mensagem(" iniciada.\n", " started.\n");
    prefacio(p.terminal);
    return Cena::mapa;
}

Cena carregar(Partida& p) {
    const auto jornadas = p.saves.listar();
    if (jornadas.empty()) {
        std::cout << mensagem("  Ainda não há jornadas salvas.\n", "  There are no saved journeys yet.\n");
        return Cena::menu;
    }
    p.terminal.titulo(mensagem("Jornadas salvas", "Saved journeys"));
    for (const int numero : jornadas) {
        std::cout << "  [" << numero << mensagem("] Jornada ", "] Journey ") << numero;
        if (p.saves.numero() == numero) {
            std::cout << mensagem(" · ativa", " · active");
        }
        std::cout << '\n';
    }
    const auto linha = p.terminal.ler(mensagem("  Número da jornada ou Enter para voltar > ", "  Journey number, or Enter to go back > "), Canal::campo);
    if (!linha || aparar(*linha).empty()) {
        return Cena::menu;
    }
    const auto escolha = aparar(*linha);
    int numero = 0;
    const auto fim = escolha.data() + escolha.size();
    const auto resultado = std::from_chars(escolha.data(), fim, numero);
    if (resultado.ec != std::errc{} || resultado.ptr != fim) {
        std::cout << mensagem("  Digite o número de uma jornada salva.\n", "  Enter the number of a saved journey.\n");
        return Cena::menu;
    }
    p.jornada = p.saves.abrir(numero);
    p.terminal.esquecer();
    std::cout << mensagem("  Jornada ", "  Journey ") << numero << mensagem(" carregada.\n", " loaded.\n");
    return continuar(p);
}

void escolherIdioma(Partida& p) {
    p.terminal.titulo("Idioma / Language");
    std::cout << "  [1] Português   [2] English\n";
    const auto resposta = p.terminal.ler("  > ", Canal::campo);
    if (!resposta || aparar(*resposta).empty()) {
        return;
    }
    const auto escolha = minusculas(aparar(*resposta));
    const auto idioma = interpretarIdioma(escolha == "1" ? "pt" : escolha == "2" ? "en" : escolha);
    if (!idioma) {
        std::cout << texto("  Escolha 1 ou 2.\n", "  Choose 1 or 2.\n");
        return;
    }
    p.preferenciaIdioma.salvar(*idioma);
    mudarIdioma(*idioma);
    p.terminal.esquecer();
}

Cena acaoMenu(Partida& p, std::string_view cmd) {
    if (cmd == "8" || cmd == "idioma" || cmd == "language") {
        escolherIdioma(p);
        return Cena::menu;
    }
    if (cmd == "9" || cmd == "queries") {
        return abrirQueries(p) ? Cena::mapa : Cena::menu;
    }
    if (cmd.empty() || cmd == "1" || cmd == "continuar" || cmd == "continue") {
        return p.saves.atual().existe() ? continuar(p) : novoJogo(p);
    }
    if (cmd == "2" || cmd == "novo jogo" || cmd == "new game" || cmd == "new" || cmd == "novo" || cmd == "nova" || cmd == "comecar") {
        return novoJogo(p);
    }
    if (cmd == "3" || cmd == "carregar" || cmd == "jornadas" || cmd == "load") {
        return carregar(p);
    }
    if (cmd == "7" || cmd == "sair" || cmd == "quit" || cmd == "q") {
        return Cena::sair;
    }
    if (cmd == "4" || cmd == "estatisticas" || cmd == "stats") {
        estatisticas(p);
    } else if (cmd == "5" || cmd == "prefacio" || cmd == "prologue") {
        prefacio(p.terminal);
    } else if (cmd == "6" || cmd == "apagar" || cmd == "delete") {
        apagar(p);
    } else if (cmd == "modo vi" || cmd == "modo emacs" || cmd == "mode vi" || cmd == "mode emacs") {
        p.terminal.modoVi(cmd.ends_with(" vi"));
    } else {
        std::cout << mensagem("  Escolha uma opção de 1 a 9.\n", "  Choose a menu option from 1 to 9.\n");
    }
    return Cena::menu;
}
}

Cena menu(Partida& p) {
    opcoes(p);
    while (const auto linha = p.terminal.ler(mensagem("estação> ", "station> "))) {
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
