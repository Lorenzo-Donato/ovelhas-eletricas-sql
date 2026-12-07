#include "jogo/sala_console.hpp"
#include "jogo/comandos.hpp"
#include "i18n/idioma.hpp"

#include "sql/tokenizacao.hpp"
#include "terminal/editor.hpp"
#include "terminal/resultado.hpp"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <utility>

namespace {
// Nomes seguidos de '(' na descrição da missão, como "ovelhas(id, nome)".
std::vector<std::string> tabelasCitadas(std::string_view dados) {
    std::vector<std::string> nomes;
    for (std::size_t i = 0; i < dados.size(); ++i) {
        if (dados[i] != '(') {
            continue;
        }
        auto inicio = i;
        while (inicio > 0 && (std::isalnum(static_cast<unsigned char>(dados[inicio - 1])) || dados[inicio - 1] == '_')) {
            --inicio;
        }
        if (inicio < i) {
            nomes.emplace_back(dados.substr(inicio, i - inicio));
        }
    }
    return nomes;
}

void mostrarDados(Partida& p, BancadaSql& b, std::string_view argumento) {
    const auto& m = b.missao();
    std::cout << "\n" << m.dados << '\n';
    const auto citadas = tabelasCitadas(m.dados);
    const bool tudo = argumento == "tudo" || argumento == "all";
    std::vector<std::string> exibir, outras;
    for (auto& nome : b.laboratorio().tabelas()) {
        const bool citada = std::ranges::find(citadas, nome) != citadas.end();
        (tudo || citadas.empty() || citada ? exibir : outras).push_back(std::move(nome));
    }
    if (exibir.empty()) {
        exibir.swap(outras);
    }
    for (const auto& nome : exibir) {
        const auto r = b.laboratorio().amostra(nome);
        if (!r.comando.empty()) {
            std::cout << '\n' << r.comando << '\n';
        }
        tabela(p.terminal, r);
    }
    if (!outras.empty()) {
        std::string nomes;
        for (const auto& nome : outras) {
            nomes += (nomes.empty() ? "" : ", ") + nome;
        }
        std::cout << '\n';
        p.terminal.paragrafo(mensagem("Outras tabelas: ", "Other tables: ") + nomes
                             + mensagem(". /dados tudo mostra todas.", ". /data all shows every table."), 2);
    }
    if (!exibir.empty()) {
        std::cout << '\n';
        p.terminal.paragrafo(mensagem("Você também pode olhar qualquer tabela direto no SQL, como em SELECT * FROM ",
                                      "You can also look at any table straight from SQL, as in SELECT * FROM ")
                             + exibir.front() + ';', 2);
    }
}

using ComandoDaSala = Comando<FluxoSala, Partida&, BancadaSql&, std::string_view, std::string_view>;

FluxoSala seguir() {
    return FluxoSala::seguir;
}

FluxoSala dica(Partida& p, BancadaSql& b, std::string_view, std::string_view) {
    const auto& m = b.missao();
    ++b.estatistica().dicas;
    const int nivel = b.proximaDica();
    if (nivel == 2) {
        std::cout << '\n' << p.terminal.cor(texto("Formato da solução", "Shape of the solution"), "1;97") << '\n'
                  << esqueleto(m.exemplo) << "\n\n";
        std::cout << p.terminal.cor(texto("  Troque cada ___ por um nome ou valor. /modelo mostra a solução inteira.",
                                          "  Replace each ___ with a name or value. /solution shows the full answer."), "2") << '\n';
    } else {
        p.terminal.paragrafo(m.dica);
        std::cout << p.terminal.cor(nivel == 1
            ? texto("  Ainda travado? /dica de novo mostra o formato da solução.", "  Still stuck? /hint again shows the shape of the solution.")
            : texto("  /modelo mostra a solução inteira, se você quiser comparar.", "  /solution shows the full answer if you want to compare."), "2") << '\n';
    }
    p.salvar();
    return seguir();
}

FluxoSala editorInterno(Partida& p, BancadaSql& b, std::string_view, std::string_view) {
    auto& r = b.rascunho();
    if (auto resultado = editarEmLinhas(p.terminal, r.texto)) {
        r.texto = std::move(resultado->texto);
        if (resultado->rodar) {
            return mostrarEnvio(p, b.missao(), b.enviar(r.texto));
        }
        p.salvar();
        std::cout << texto("  Rascunho salvo. Use /rodar para executar.\n", "  Draft saved. Use /run to execute it.\n");
    }
    return seguir();
}

FluxoSala editorExterno(Partida& p, BancadaSql& b, std::string_view argumento, std::string_view) {
    auto& r = b.rascunho();
    if (auto novo = editarEmPrograma(p.terminal, r.texto.empty() ? r.ultimoEnvio : r.texto, argumento)) {
        r.texto = std::move(*novo);
        p.salvar();
        std::cout << texto("  Rascunho salvo. Use /rodar para executar.\n", "  Draft saved. Use /run to execute it.\n");
    }
    return seguir();
}

FluxoSala reiniciar(Partida& p, BancadaSql& b, std::string_view, std::string_view) {
    b.reiniciar();
    p.salvar();
    std::cout << (p.jornada.dificil() ? texto("  Dados iniciais restaurados.\n", "  Initial data restored.\n")
        : texto("  Dados iniciais restaurados. O rascunho e as estatísticas foram mantidos.\n",
                "  Initial data restored. Draft and stats retained.\n"));
    return seguir();
}

FluxoSala plano(Partida& p, BancadaSql& b, std::string_view, std::string_view) {
    if (const auto plano = b.plano()) {
        p.terminal.titulo(texto("Plano original", "Original plan"));
        tabela(p.terminal, plano->first);
        p.terminal.titulo(texto("Plano atual", "Current plan"));
        mostrarTentativa(p.terminal, plano->second);
        p.salvar();
    } else {
        std::cout << texto("  /plano está disponível nas salas de índices.\n", "  /plan is available in the index rooms.\n");
    }
    return seguir();
}

FluxoSala modo(Partida& p, BancadaSql&, std::string_view argumento, std::string_view) {
    const auto nome = minusculas(std::string(argumento));
    if (nome == "vi" || nome == "emacs") {
        p.terminal.modoVi(nome == "vi");
        std::cout << texto("  Edição de linha no modo ", "  Line editing set to ") << nome << ".\n";
    } else {
        std::cout << texto("  Use /modo vi ou /modo emacs.\n", "  Use /mode vi or /mode emacs.\n");
    }
    return seguir();
}

// Os nomes canônicos (o primeiro de cada entrada) também aparecem nas mensagens de ajuda.
// noDificil = false marca as ajudas que o Difícil e o Pesadelo desligam.
constexpr ComandoDaSala comandosDaSala[] = {
    {"/voltar|/mapa|/back|/map", [](Partida&, BancadaSql&, std::string_view, std::string_view) { return FluxoSala::mapa; }},
    {"/menu", [](Partida&, BancadaSql&, std::string_view, std::string_view) { return FluxoSala::menu; }},
    {"/sair|/quit", [](Partida&, BancadaSql&, std::string_view, std::string_view) { return FluxoSala::sair; }},
    {"/comandos|/ajuda|/help", [](Partida& p, BancadaSql& b, std::string_view, std::string_view) {
        ajudaDaSala(p, b.missao(), false);
        return seguir();
    }},
    {"/licao|/lição|/lesson", [](Partida& p, BancadaSql& b, std::string_view, std::string_view titulo) {
        apresentarSala(p, b, titulo);
        return seguir();
    }},
    {"/conversar|/talk", [](Partida& p, BancadaSql& b, std::string_view, std::string_view titulo) {
        if (titulo.empty()) {
            conversarComPersonagem(p);
        } else {
            p.terminal.paragrafo(b.missao().fala);
        }
        return seguir();
    }},
    {"/checar|/check", [](Partida& p, BancadaSql& b, std::string_view, std::string_view) {
        return mostrarChecagem(p, b.missao(), b.checar());
    }},
    {"/reiniciar|/reset", reiniciar},
    {"/modo|/mode", modo},
    {"/salvar|/save", [](Partida& p, BancadaSql&, std::string_view, std::string_view) {
        p.salvar(true);
        return seguir();
    }},
    {"/guia|/guide", [](Partida& p, BancadaSql&, std::string_view, std::string_view) {
        guiaSql(p);
        return seguir();
    }, false},
    {"/dica|/hint", dica, false},
    {"/modelo|/solution", [](Partida&, BancadaSql& b, std::string_view, std::string_view) {
        std::cout << "\n" << b.missao().exemplo << '\n';
        return seguir();
    }, false},
    {"/dados|/data", [](Partida& p, BancadaSql& b, std::string_view argumento, std::string_view) {
        mostrarDados(p, b, minusculas(std::string(argumento)));
        return seguir();
    }, false},
    {"/rascunho|/draft", [](Partida&, BancadaSql& b, std::string_view, std::string_view) {
        const auto& r = b.rascunho();
        std::cout << (r.texto.empty() ? texto("  O rascunho está vazio.", "  The draft is empty.") : std::string_view(r.texto)) << '\n';
        return seguir();
    }, false},
    {"/rodar|/run", [](Partida& p, BancadaSql& b, std::string_view, std::string_view) {
        return mostrarEnvio(p, b.missao(), b.enviar(b.rascunho().texto));
    }, false},
    {"/editor", editorInterno, false},
    {"/editar|/edit", editorExterno, false},
    {"/preencher|/fill", [](Partida& p, BancadaSql& b, std::string_view, std::string_view) {
        if (!b.missao().preencher) {
            std::cout << texto("  /preencher está disponível nas primeiras lições.\n", "  /fill is available in the first lessons.\n");
        } else if (auto sql = preencher(p.terminal, *b.missao().preencher)) {
            return mostrarEnvio(p, b.missao(), b.enviar(std::move(*sql)));
        }
        return seguir();
    }, false},
    {"/plano|/plan", plano, false},
};

// Quem vem do mapa costuma digitar "ajuda" ou "voltar" sem a barra. Em vez de mandar
// isso ao PostgreSQL, lembramos que os comandos da sala começam com '/'.
bool pareceComandoSemBarra(std::string_view entrada) {
    if (entrada.find_first_of(" \t;") != entrada.npos) {
        return false;
    }
    std::string nome = "/";
    nome += minusculas(std::string(entrada));
    return procurar(comandosDaSala, nome) != nullptr
        || nome == "/e" || nome == "/q" || nome == "/?" || nome == "/m";
}
}

FluxoSala acaoSala(Partida& p, BancadaSql& b, std::string entrada, std::string_view titulo) {
    if (entrada.empty()) {
        return FluxoSala::seguir;
    }
    if (!entrada.starts_with('/')) {
        if (pareceComandoSemBarra(entrada)) {
            std::cout << (p.jornada.dificil()
                ? texto("  Na sala, os comandos começam com /. Exemplos: /comandos, /voltar.\n",
                        "  Room commands start with /. For example: /help, /back.\n")
                : texto("  Na sala, os comandos começam com /. Exemplos: /comandos, /dica, /voltar.\n",
                        "  Room commands start with /. For example: /help, /hint, /back.\n"));
            return FluxoSala::seguir;
        }
        return mostrarEnvio(p, b.missao(), b.enviar(std::move(entrada)));
    }
    const auto corte = entrada.find_first_of(" \t");
    const auto digitado = minusculas(entrada.substr(0, corte));
    const auto argumento = corte == entrada.npos ? std::string{} : aparar(entrada.substr(corte + 1));
    const auto* comando = procurar(comandosDaSala, digitado);
    if (comando && p.jornada.dificil() && !comando->noDificil) {
        avisarSemAjuda(p.jornada.dificuldade);
        return FluxoSala::seguir;
    }
    if (!comando) {
        std::cout << texto("  Comando indisponível nesta sala. Use /comandos.\n", "  That command is unavailable here. Use /help.\n");
        return FluxoSala::seguir;
    }
    return comando->acao(p, b, argumento, titulo);
}
