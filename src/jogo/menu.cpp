#include "jogo/comandos.hpp"
#include "i18n/idioma.hpp"

#include <charconv>
#include <iostream>
#include <optional>
#include <random>
#include <utility>
#include <vector>

namespace {
struct Opcao {
    std::string_view comando;
    std::string titulo;
};

std::string tituloContinuar(const Partida& p) {
    const auto& j = p.jornada;
    const auto prefixo = mensagem("Continuar · Jornada ", "Continue · Journey ") + std::to_string(p.saves.numero());
    if (j.dentroDeChefe >= 0) {
        const int d = j.dentroDeChefe;
        return prefixo + " · " + std::string(chefeDoDistrito(d).nome) + " · "
            + std::to_string(j.etapasVencidas[d]) + '/' + std::to_string(etapasPorChefe[d]);
    }
    if (const int l = j.dentroDeLobo; l >= 0) {
        return prefixo + " · " + std::string(loboDoRebanho(l).nome) + " · "
            + std::to_string(j.etapasDosLobos[l]) + '/' + std::to_string(etapasPorLobo[l]);
    }
    const auto faixa = nomeDaFaixa(j.selecao);
    return prefixo
        + " · " + rotuloDaSala(j.selecao.sala) + " / " + std::string(faixa) + " · "
        + std::to_string(j.sinais()) + '/' + std::to_string(totalSalas * totalGraus) + mensagem(" sinais", " signals")
        + " · " + std::string(nomeDaDificuldade(j.dificuldade));
}

std::vector<Opcao> opcoes(const Partida& p) {
    const bool ativa = p.saves.atual().existe();
    const bool temJornadas = ativa || !p.saves.listar().empty();
    const bool vigiliaAtiva = p.jornada.concluiuVigilia();
    const auto jornadaLiberadora = vigiliaAtiva ? std::nullopt : p.saves.jornadaComVigiliaConcluida();
    std::vector<Opcao> lista;
    if (ativa) {
        lista.push_back({"continuar", tituloContinuar(p)});
    }
    lista.push_back({"novo jogo", mensagem("Novo jogo · criar outra jornada", "New game · create a separate journey")});
    if (temJornadas) {
        lista.push_back({"carregar", mensagem("Carregar jornada · escolher um save", "Load journey · choose a save")});
    }
    if (ativa) {
        lista.push_back({"estatisticas", mensagem("Estatísticas", "Stats")});
    }
    lista.push_back({"criativo", mensagem("Pasto Livre · Modo Criativo", "Free Pasture · Creative Mode")});
    // QUERIES e CTF aparecem sempre de forma transparente e obedecem à mesma regra (inclusive entre jornadas salvas).
    const auto estadoExpansao = vigiliaAtiva ? std::string{}
        : jornadaLiberadora
            ? mensagem(" [aberto via Jornada ", " [unlocked via Journey ") + std::to_string(*jornadaLiberadora) + "]"
            : mensagem(" [fechado: ", " [locked: ") + std::to_string(totalSalas)
                + mensagem(" salas da Vigília + chefe do Farol]", " Vigil rooms + Lighthouse boss]");
    auto tituloQueries = mensagem("Ovelhas Elétricas QUERIES", "Electric Sheep QUERIES");
    tituloQueries += estadoExpansao;
    lista.push_back({"queries", std::move(tituloQueries)});
    auto ctf = mensagem("Ovelhas Elétricas Security / CTF", "Electric Sheep Security / CTF");
    ctf += estadoExpansao;
    lista.push_back({"ctf", std::move(ctf)});
    lista.push_back({"prefacio", mensagem("Prefácio", "Prologue")});
    lista.push_back({"passos", mensagem("Antes do Primeiro Sonho · tutorial", "Before the First Dream · tutorial")});
    if (ativa) {
        lista.push_back({"apagar", mensagem("Apagar save · Jornada ", "Delete save · Journey ") + std::to_string(p.saves.numero())});
    }
    lista.push_back({"idioma", "Idioma / Language · " + mensagem("Português", "English")});
    lista.push_back({"sair", mensagem("Sair", "Quit")});
    return lista;
}

std::string_view comandoSelecionado(std::string_view entrada, const std::vector<Opcao>& lista) {
    if (entrada.empty()) {
        return lista.front().comando;
    }
    std::size_t numero = 0;
    const auto fim = entrada.data() + entrada.size();
    const auto resultado = std::from_chars(entrada.data(), fim, numero);
    if (resultado.ec == std::errc{} && resultado.ptr == fim && numero > 0 && numero <= lista.size()) {
        return lista[numero - 1].comando;
    }
    return entrada;
}

void apagar(Partida& p) {
    if (!p.saves.atual().existe()) {
        std::cout << texto("  Ainda não há um save ativo para apagar.\n", "  There is no active save to delete.\n");
        return;
    }
    const auto& j = p.jornada;
    std::cout << texto("  Atenção: isso apaga permanentemente a Jornada ", "  Warning: this permanently deletes Journey ")
              << p.saves.numero() << " (" << nomeDaDificuldade(j.dificuldade) << " · "
              << j.historia() << '/' << totalSalas << texto(" história · ", " story · ")
              << j.sinais() << '/' << totalSalas * totalGraus << texto(" sinais).\n", " signals).\n")
              << texto("  Outras jornadas salvas não serão afetadas.\n", "  Other saved journeys will not be affected.\n");
    const auto resposta = p.terminal.ler(mensagem("  Digite APAGAR para confirmar > ", "  Type DELETE to confirm > "), Canal::campo);
    if (!resposta || aparar(*resposta) != texto("APAGAR", "DELETE")) {
        std::cout << texto("  A jornada foi mantida.\n", "  The journey was kept.\n");
        return;
    }
    p.saves.atual().apagar();
    p.trocarJornada({});
    p.terminal.esquecer();
    std::cout << texto("  Jornada apagada.\n", "  Journey deleted.\n");
}

Cena continuar(Partida& p) {
    if (!p.jornada.viuPrefacio) {
        prefacio(p.terminal);
        p.jornada.viuPrefacio = true;
        p.salvar();
    }
    if (p.jornada.dentroDeChefe >= 0) {
        return Cena::chefe;
    }
    if (p.jornada.dentroDeLobo >= 0) {
        return Cena::lobo;
    }
    return p.jornada.dentroDeSala ? Cena::sala : Cena::mapa;
}

std::optional<Dificuldade> escolherDificuldade(Terminal& terminal) {
    terminal.titulo(texto("Dificuldade da jornada", "Journey difficulty"));
    std::cout << "  [1] " << nomeDaDificuldade(Dificuldade::normal)
              << texto(" · ajudas completas, dicas progressivas, /dados e Caderno SQL\n", " · full help, progressive hints, /data and SQL Notebook\n")
              << "  [2] " << nomeDaDificuldade(Dificuldade::dificil)
              << texto(" · /dados, /esquema e Caderno SQL · 1 dica conceitual · sem modelo\n", " · /data, /schema and SQL Notebook · 1 conceptual hint · no reference query\n")
              << "  [3] " << nomeDaDificuldade(Dificuldade::pesadelo)
              << texto(" · /dados e Caderno SQL · sem dicas e dados procedurais\n",
                       " · /data and SQL Notebook · no hints and procedural query datasets\n");
    while (const auto linha = terminal.ler(texto("  Enter para Normal ou voltar > ", "  Enter for Normal, or back > "), Canal::campo)) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || cmd == "1" || cmd == "normal") {
            return Dificuldade::normal;
        }
        if (cmd == "2" || cmd == "dificil" || cmd == "difícil" || cmd == "hard") {
            return Dificuldade::dificil;
        }
        if (cmd == "3" || cmd == "pesadelo" || cmd == "nightmare") {
            return Dificuldade::pesadelo;
        }
        if (cmd == "voltar" || cmd == "back") {
            break;
        }
        std::cout << texto("  Escolha 1, 2 ou 3. Digite voltar para cancelar.\n",
                           "  Choose 1, 2 or 3. Type back to cancel.\n");
    }
    return std::nullopt;
}

Cena novoJogo(Partida& p) {
    if (p.saves.atual().existe()) {
        std::cout << texto("  Seus saves anteriores continuam intactos; esta opção cria uma nova jornada separada.\n",
                           "  Your previous saves stay intact; this option creates a new separate journey.\n");
    }
    const auto dificuldade = escolherDificuldade(p.terminal);
    if (!dificuldade) {
        return Cena::menu;
    }
    Jornada inicial;
    inicial.selecao.grau = p.jornada.perfilInicial == 3 ? Grau::vigilia : Grau::faisca;
    inicial.perfilInicial = p.jornada.perfilInicial;
    inicial.concluiuPrologo = p.jornada.concluiuPrologo;
    inicial.dificuldade = *dificuldade;
    if (*dificuldade == Dificuldade::pesadelo) {
        inicial.semente = std::random_device{}();
    }
    inicial.viuPrefacio = true;
    p.saves.criar(inicial);
    p.trocarJornada(std::move(inicial));
    p.terminal.esquecer();
    std::cout << texto("  Jornada ", "  Journey ") << p.saves.numero() << texto(" iniciada.\n", " started.\n");
    prefacio(p.terminal);
    return Cena::mapa;
}

void imprimirResumoSave(const Terminal& t, const ResumoJornada& item) {
    std::cout << "  [" << item.numero << texto("] Jornada ", "] Journey ") << item.numero;
    if (item.ativa) {
        std::cout << t.cor(texto(" (ativa)", " (active)"), "1;92");
    }
    if (item.valida) {
        std::cout << " · " << nomeDaDificuldade(item.dificuldade)
                  << " · " << rotuloDaSala(item.selecao.sala) << " / " << nomeDaFaixa(item.selecao)
                  << " · " << item.historia << '/' << totalSalas << texto(" história · ", " story · ")
                  << item.sinais << '/' << totalSalas * totalGraus << texto(" sinais", " signals");
    } else {
        std::cout << texto(" · arquivo inválido", " · invalid file");
    }
    if (!item.ultimaSessao.empty()) {
        std::cout << t.cor(" · " + item.ultimaSessao, "2");
    }
    std::cout << '\n';
}

Cena carregar(Partida& p) {
    const auto lista = p.saves.resumos();
    if (lista.empty()) {
        std::cout << texto("  Ainda não há jornadas salvas.\n", "  There are no saved journeys yet.\n");
        return Cena::menu;
    }
    p.terminal.titulo(texto("Jornadas salvas · escolha qual retomar", "Saved journeys · choose one to resume"));
    for (const auto& item : lista) {
        imprimirResumoSave(p.terminal, item);
    }
    std::cout << p.terminal.cor(texto("  Carregar apenas troca a jornada ativa; nenhum save é apagado.\n",
                                      "  Loading only switches the active journey; no save is erased.\n"), "2");
    const auto linha = p.terminal.ler(mensagem("  Número da jornada ou Enter para voltar > ", "  Journey number, or Enter to go back > "), Canal::campo);
    if (!linha || aparar(*linha).empty()) {
        return Cena::menu;
    }
    const auto escolha = aparar(*linha);
    int numero = 0;
    const auto fim = escolha.data() + escolha.size();
    const auto resultado = std::from_chars(escolha.data(), fim, numero);
    if (resultado.ec != std::errc{} || resultado.ptr != fim) {
        std::cout << texto("  Digite o número de uma jornada salva.\n", "  Enter the number of a saved journey.\n");
        return Cena::menu;
    }
    p.trocarJornada(p.saves.abrir(numero));
    p.terminal.esquecer();
    std::cout << texto("  Jornada ", "  Journey ") << numero << texto(" carregada.\n", " loaded.\n");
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
    const bool mudou = *idioma != idiomaAtual();
    p.preferenciaIdioma.salvar(*idioma);
    mudarIdioma(*idioma);
    p.terminal.esquecer();
    if (mudou) {
        std::cout << texto("  As tabelas e colunas agora usam nomes em português. Rascunhos antigos podem usar os nomes em inglês; /reiniciar recomeça a bancada.\n",
                           "  Tables and columns now use English names. Older drafts may use the Portuguese names; /reset restarts a console.\n");
    }
}

std::optional<Cena> naoSai(void (*acao)(Partida&), Partida& p) {
    acao(p);
    return std::nullopt;
}

constexpr ComandoDeCena comandosDoMenu[] = {
    {"idioma|language", [](Partida& p) { return naoSai(escolherIdioma, p); }},
    {"criativo|pasto livre|livre|creative|sandbox", [](Partida& p) -> std::optional<Cena> {
        return abrirPastoLivre(p).value_or(Cena::menu);
    }},
    {"queries", [](Partida& p) -> std::optional<Cena> { return abrirQueries(p) ? Cena::mapa : Cena::menu; }},
    {"ctf", [](Partida& p) -> std::optional<Cena> { return abrirCtf(p) ? Cena::mapa : Cena::menu; }},
    {"limpar|/limpar|clear|/clear", [](Partida& p) -> std::optional<Cena> {
        p.terminal.limpar();
        return std::nullopt;
    }},
    {"continuar|continue", [](Partida& p) -> std::optional<Cena> {
        return p.saves.atual().existe() ? continuar(p) : novoJogo(p);
    }},
    {"novo jogo|new game|new|novo|nova|comecar|começar", [](Partida& p) -> std::optional<Cena> { return novoJogo(p); }},
    {"carregar|jornadas|load", [](Partida& p) -> std::optional<Cena> { return carregar(p); }},
    {"sair|quit|q", [](Partida&) -> std::optional<Cena> { return Cena::sair; }},
    {"prefacio|prefácio|prologue", [](Partida& p) -> std::optional<Cena> {
        prefacio(p.terminal);
        return std::nullopt;
    }},
    {"passos|primeiros passos|antes|tutorial|steps|first steps", [](Partida& p) -> std::optional<Cena> {
        primeirosPassos(p, 0);
        return std::nullopt;
    }},
    {"apagar|delete", [](Partida& p) { return naoSai(apagar, p); }},
};

Cena acaoMenu(Partida& p, std::string_view cmd) {
    if (cmd.starts_with("pastor ") && atalhosDeTesteAtivos()) {
        aplicarSegredo(p, cmd.substr(7));
        return Cena::menu;
    }
    if (cmd.starts_with("guia ") || cmd.starts_with("guide ")) {
        guiaSql(p, cmd.substr(cmd.find(' ') + 1));
        return Cena::menu;
    }
    if (const auto* comando = comandoDeCena(comandosDoMenu, cmd)) {
        return comando->acao(p).value_or(Cena::menu);
    }
    std::cout << texto("  Escolha uma das opções do menu.\n", "  Choose one of the displayed menu options.\n");
    return Cena::menu;
}
}

Cena menu(Partida& p) {
    if (p.terminal.interativo() && !p.ofereceuBoasVindas && !p.saves.atual().existe() && p.saves.listar().empty()) {
        oferecerBoasVindasIniciais(p);
    }
    while (true) {
        const auto lista = opcoes(p);
        p.terminal.titulo(texto("A estação de vigília", "The Vigil Station"));
        for (std::size_t i = 0; i < lista.size(); ++i) {
            const auto linhaOpcao = "  [" + std::to_string(i + 1) + "] " + lista[i].titulo;
            const bool destaque = i == 0 && p.saves.atual().existe();
            std::cout << (destaque ? p.terminal.cor(linhaOpcao, "1;92") : linhaOpcao) << '\n';
        }
        if (p.saves.atual().existe()) {
            std::cout << p.terminal.cor(texto("  Enter continua a jornada ativa.\n", "  Press Enter to continue the active journey.\n"), "2");
        } else {
            std::cout << p.terminal.cor(texto("  Primeira vez com terminal ou SQL? Digite passos para o tutorial Antes do Primeiro Sonho.\n",
                                              "  New to terminals or SQL? Type steps for the Before the First Dream tutorial.\n"), "96");
        }
        std::cout << texto("  guia abre o Caderno SQL.\n", "  guide opens the SQL Notebook.\n");
        if (p.saves.atual().existe()) {
            std::cout << texto("  revisao abre a revisão espaçada.\n", "  review opens spaced review.\n");
        }
        const auto linha = p.terminal.ler(texto("estação> ", "station> "));
        if (!linha) {
            return Cena::sair;
        }
        try {
            const auto entrada = minusculas(aparar(*linha));
            const auto destino = acaoMenu(p, comandoSelecionado(entrada, lista));
            if (destino != Cena::menu) {
                return destino;
            }
        } catch (const std::exception& erro) {
            std::cerr << "  " << limpo(erro.what()) << '\n';
        }
    }
}
