#include "jogo/comandos.hpp"

#include <algorithm>
#include <charconv>
#include <iostream>

// QUERIES tem duas trilhas sequenciais. O CTF usa um quadro aberto na mesma cena.
// As duas compartilham a mesma cena; uma Faixa descreve o que muda entre elas.
namespace {
struct Faixa {
    int inicio;
    int total;
    char letra;
    std::string_view titulo[2];
    std::string_view arquivo[2];
    // Índice (dentro da faixa) onde começa a segunda seção da lista, e o nome dela.
    int segundaSecao;
    std::string_view nomeDaSegunda[2];
    std::string_view abertura[2];
    std::string_view bloqueada[2];
    int (Jornada::*resolvidas)() const;

    std::string_view em(const std::string_view (&par)[2]) const { return texto(par[0], par[1]); }
    bool contem(int sala) const { return sala >= inicio && sala < inicio + total; }
    LicaoId id(int indice) const { return {inicio + indice, Grau::vigilia}; }
};

constexpr Faixa queries{
    totalSalas, totalQueries, 'q',
    {"Ovelhas Elétricas QUERIES", "Electric Sheep QUERIES"},
    {"Arquivo de Ecos", "Echo Archive"},
    totalQueriesOriginais, {"Bancada de Bolso · aquecimento livre, em qualquer ordem", "Pocket Workshop · free warm-up, any order"},
    {"Cobre entrega uma fita da última vigília. Ela reúne recados, amizades e cartões esquecidos. Oito acende a mesa do Arquivo de Ecos. "
     "Ao lado, Íris deixa uma gaveta aberta com sete recados curtos para aquecer antes da fita.",
     "Cobre hands you a tape from the last vigil. It holds messages, friendships and forgotten study cards. Oito switches on the Echo Archive desk. "
     "Beside it, Íris leaves a drawer open with seven short reports to warm up on before the tape."},
    {"Resolva a consulta anterior primeiro.", "Solve the previous query first."},
    &Jornada::consultasResolvidas,
};

constexpr Faixa ctf{
    inicioCtf, totalCtf, 'c',
    {"Ovelhas Elétricas CTF", "Electric Sheep CTF"},
    {"Quadro de Bandeiras", "Flag Board"},
    totalCtfBandeiras, {"Defesa do Rebanho", "Flock Defense"},
    {"Íris abre um quadro com nove bancadas descartáveis. Em seis delas um lobo deixou uma FLAG{...} escondida. Nas outras três, você fecha a porta por onde ele entrou.",
     "Íris opens a board with nine disposable workbenches. In six of them a wolf left a hidden FLAG{...}. In the other three, you close the door it came through."},
    {"Essa bandeira ainda não abriu.", "This flag is not open yet."},
    &Jornada::bandeirasResolvidas,
};

const Faixa& faixaDe(int sala) {
    return ctf.contem(sala) ? ctf : queries;
}

int resolvidas(const Partida& p, const Faixa& f) {
    return (p.jornada.*f.resolvidas)();
}

std::string intervalo(const Faixa& f) {
    const char maiuscula = static_cast<char>(f.letra - 'a' + 'A');
    return std::string{maiuscula} + "1–" + maiuscula + std::to_string(f.total);
}

void desenhar(const Partida& p, const Faixa& f) {
    p.terminal.titulo(f.em(f.titulo));
    std::cout << "  " << f.em(f.arquivo) << " · " << resolvidas(p, f) << '/' << f.total;
    if (p.semAjudas()) {
        std::cout << " · " << nomeDaDificuldade(p.jornada.dificuldade);
    }
    std::cout << '\n';
    for (int i = 0; i < f.total; ++i) {
        if (f.letra == 'q' && i == 0) {
            std::cout << "\n  " << texto("Casos do Farol · Q1–Q8", "Lighthouse cases · Q1–Q8") << '\n';
        }
        if (i == f.segundaSecao) {
            std::cout << "\n  " << f.em(f.nomeDaSegunda) << '\n';
        }
        const auto id = f.id(i);
        const auto estado = p.jornada.resolveu(id) ? '+' : p.jornada.liberada(id) ? '>' : '#';
        std::cout << "  " << (p.jornada.selecao == id ? '@' : ' ') << estado
                  << " " << rotuloDaSala(id.sala) << "  " << licao(id).titulo << '\n';
    }
    std::cout << "  " << intervalo(f) << texto(" escolhem · e entra · m lista · mapa volta à Vigília",
                                              " select · e enters · m list · map returns to the Vigil");
    if (!p.semAjudas()) {
        std::cout << texto(" · guia", " · guide");
    }
    std::cout << texto(" · ajuda\n", " · help\n");
}

std::optional<int> numeroNaFaixa(const Faixa& f, std::string_view cmd) {
    if (cmd.starts_with(f.letra)) {
        cmd.remove_prefix(1);
    }
    if (cmd.empty()) {
        return std::nullopt;
    }
    int n = 0;
    const auto fim = cmd.data() + cmd.size();
    const auto resultado = std::from_chars(cmd.data(), fim, n);
    if (resultado.ec == std::errc{} && resultado.ptr == fim && n >= 1 && n <= f.total) {
        return n - 1;
    }
    return std::nullopt;
}

bool selecionar(Partida& p, const Faixa& f, int indice) {
    const auto id = f.id(indice);
    if (!p.jornada.liberada(id)) {
        std::cout << "  " << f.em(f.bloqueada) << '\n';
        return false;
    }
    p.jornada.selecao = id;
    p.jornada.dentroDeChefe = -1;
    p.jornada.dentroDeLobo = -1;
    p.jornada.dentroDeSala = false;
    p.salvar();
    return true;
}

int primeiraPendente(const Partida& p, const Faixa& f, int inicio, int fim) {
    for (int i = inicio; i < fim; ++i) {
        if (!p.jornada.resolveu(f.id(i))) {
            return i;
        }
    }
    return fim - 1;
}

bool abrir(Partida& p, const Faixa& f) {
    if (!p.jornada.concluiuVigilia()) {
        if (const auto liberadora = p.saves.jornadaComVigiliaConcluida()) {
            p.trocarJornada(p.saves.abrir(*liberadora));
            p.terminal.esquecer();
            std::cout << texto("  Abrindo com a Jornada ", "  Opening with Journey ") << *liberadora
                      << texto(" (Vigília concluída).\n", " (Vigil completed).\n");
        }
    }
    if (!p.jornada.concluiuVigilia()) {
        const auto restantes = totalSalas - p.jornada.historia();
        if (restantes > 0) {
            std::cout << "  " << f.em(f.titulo) << texto(" abre ao concluir a Vigília. Salas restantes: ",
                                                       " opens after the Vigil. Rooms remaining: ")
                      << restantes << ".\n";
        } else {
            std::cout << texto("  Vença o chefe do Farol para abrir ", "  Defeat the Lighthouse boss to open ")
                      << f.em(f.titulo) << ".\n";
        }
        return false;
    }
    if (!f.contem(p.jornada.selecao.sala)) {
        p.terminal.paragrafo(f.em(f.abertura));
        selecionar(p, f, primeiraPendente(p, f, 0, f.total));
    } else {
        p.jornada.dentroDeSala = false;
        p.salvar();
    }
    return true;
}

void ajuda(const Partida& p) {
    const auto faixas = intervalo(faixaDe(p.jornada.selecao.sala));
    std::cout << "\n  " << faixas
              << texto(" escolhem um desafio liberado · e ou Enter entra · proxima vai ao primeiro pendente da trilha.\n"
                       "  m redesenha a lista · estatisticas abre os números · revisao abre as revisões.\n"
                       "  queries e ctf trocam de lista · salvar grava a jornada · mapa volta à Vigília · menu volta à estação · sair encerra o jogo.\n",
                       " select an unlocked challenge · e or Enter enters · next goes to the first open one in the current track.\n"
                       "  m redraws the list · stats shows your results · review opens spaced reviews.\n"
                       "  queries and ctf switch lists · save records the journey · map returns to the Vigil · menu goes to the station · quit exits the game.\n");
    if (!p.semAjudas()) {
        std::cout << texto("  guia abre o Caderno SQL.\n", "  guide opens the SQL Notebook.\n");
    }
}

std::optional<Cena> trocarPara(Partida& p, const Faixa& f) {
    if (abrir(p, f)) {
        desenhar(p, f);
    }
    return std::nullopt;
}

constexpr ComandoDeCena comandosDaExpansao[] = {
    {"mapa|map|voltar|back", [](Partida& p) -> std::optional<Cena> {
        p.jornada.irParaProxima();
        p.salvar();
        return Cena::mapa;
    }},
    {"menu", [](Partida&) -> std::optional<Cena> { return Cena::menu; }},
    {"sair|quit", [](Partida&) -> std::optional<Cena> { return Cena::sair; }},
    {"e|enter|entrar|", [](Partida& p) -> std::optional<Cena> {
        p.jornada.dentroDeSala = true;
        p.salvar();
        return Cena::sala;
    }},
    {"proxima|próxima|next", [](Partida& p) -> std::optional<Cena> {
        const auto& f = faixaDe(p.jornada.selecao.sala);
        const bool bolso = f.letra == 'q' && p.jornada.selecao.sala >= f.inicio + f.segundaSecao;
        const int inicio = bolso ? f.segundaSecao : 0;
        const int fim = f.letra == 'q' && !bolso ? f.segundaSecao : f.total;
        selecionar(p, f, primeiraPendente(p, f, inicio, fim));
        desenhar(p, f);
        return std::nullopt;
    }},
    {"queries", [](Partida& p) { return trocarPara(p, queries); }},
    {"ctf", [](Partida& p) { return trocarPara(p, ctf); }},
    {"salvar|save", [](Partida& p) -> std::optional<Cena> {
        p.salvar(true);
        return std::nullopt;
    }},
    {"m|lista|list", [](Partida& p) -> std::optional<Cena> {
        desenhar(p, faixaDe(p.jornada.selecao.sala));
        return std::nullopt;
    }},
    {"limpar|/limpar|clear|/clear", [](Partida& p) -> std::optional<Cena> {
        p.terminal.limpar();
        desenhar(p, faixaDe(p.jornada.selecao.sala));
        return std::nullopt;
    }},
    {"ajuda|help|?", [](Partida& p) -> std::optional<Cena> {
        ajuda(p);
        return std::nullopt;
    }},
    // "q" sozinho parece o começo de Q1–Q15; aqui ele não encerra o jogo.
    {"q", [](Partida&) -> std::optional<Cena> {
        std::cout << texto("  Digite Q1–Q15 para escolher uma consulta. Para encerrar o jogo, use sair.\n",
                           "  Type Q1–Q15 to pick a query. To exit the game, use quit.\n");
        return std::nullopt;
    }},
};
}

bool abrirQueries(Partida& p) {
    return abrir(p, queries);
}

bool abrirCtf(Partida& p) {
    return abrir(p, ctf);
}

Cena mapaExpansao(Partida& p) {
    desenhar(p, faixaDe(p.jornada.selecao.sala));
    while (const auto linha = p.terminal.ler(faixaDe(p.jornada.selecao.sala).letra == 'c' ? "ctf> " : "queries> ")) {
        const auto cmd = minusculas(aparar(*linha));
        const auto& f = faixaDe(p.jornada.selecao.sala);
        if (const auto indice = numeroNaFaixa(f, cmd)) {
            if (selecionar(p, f, *indice)) {
                desenhar(p, f);
            }
        } else if (const auto* comando = comandoDeCena(comandosDaExpansao, cmd)) {
            if (const auto destino = comando->acao(p)) {
                return *destino;
            }
        } else if (cmd.starts_with("pastor ") && atalhosDeTesteAtivos()) {
            if (aplicarSegredo(p, cmd.substr(7))) {
                return Cena::mapa;
            }
        } else if (cmd.starts_with("guia ") || cmd.starts_with("guide ")) {
            guiaSql(p, cmd.substr(cmd.find(' ') + 1));
        } else if (cmd.starts_with('/') || cmd.starts_with("select ") || cmd.starts_with("with ")) {
            std::cout << texto("  Pressione e (ou Enter) para abrir o desafio selecionado antes de enviar SQL ou comandos com /.\n",
                               "  Press e (or Enter) to open the selected challenge before running SQL or / commands.\n");
        } else {
            std::cout << texto("  Comando desconhecido. Use ", "  Unknown command. Use ") << intervalo(f)
                      << texto(", e, m, mapa ou ajuda.\n", ", e, m, map, or help.\n");
        }
    }
    return Cena::sair;
}
