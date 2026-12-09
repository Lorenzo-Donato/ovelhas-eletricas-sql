#include "jogo/comandos.hpp"
#include "jogo/encontro.hpp"
#include "campanha/arte.hpp"

#include <charconv>
#include <iostream>
#include <random>

// Depois da Vigília, o coliseu repete os chefes com dados novos a cada luta e sem
// checkpoint. O grau II tira as ajudas e o III dá só três vidas. Vencer o grau II pede os
// Ecos do distrito e o III, as Auroras: é a recompensa de concluir os graus extras.
namespace {
std::string_view nomeDoGrauColiseu(int grau) {
    switch (grau) {
        case 1: return texto("Revanche", "Rematch");
        case 2: return texto("Sem rede", "No safety net");
        default: return texto("Três vidas", "Three lives");
    }
}
}

std::string estrelasDoColiseu(int vencido) {
    std::string estrelas;
    for (int grau = 1; grau <= grausDoColiseu; ++grau) {
        estrelas += grau <= vencido ? "★" : "☆";
    }
    return estrelas;
}

namespace {
std::string romano(int grau) {
    static constexpr std::string_view numeros[] = {"-", "I", "II", "III"};
    return std::string(numeros[grau]);
}

// O que ainda falta para abrir o grau: a vitória no grau anterior e os desafios do distrito.
std::string requisito(const Jornada& j, int d, int grau) {
    const auto extra = grau == 2 ? Grau::eco : Grau::aurora;
    const int feitos = j.resolvidosNoDistrito(d, extra);
    std::string falta;
    if (j.coliseu[d] < grau - 1) {
        falta = mensagem("vença o grau ", "beat grade ") + romano(grau - 1);
    }
    if (feitos < salasPorDistrito) {
        falta += falta.empty() ? "" : mensagem(" e ", " and ");
        falta += (grau == 2 ? mensagem("conclua os Ecos do distrito (", "clear the district's Echoes (")
                            : mensagem("conclua as Auroras do distrito (", "clear the district's Dawns ("))
            + std::to_string(feitos) + "/3)";
    }
    return falta;
}

void painel(const Partida& p) {
    const auto& j = p.jornada;
    p.terminal.titulo(texto("Coliseu dos sonhos", "Dream colosseum"));
    p.terminal.paragrafo(texto("Os chefes voltam com dados novos a cada luta e sem checkpoint. Grau I · Revanche, com as ajudas da jornada. "
                              "Grau II · Sem rede, sem dicas, modelos nem prévias. Grau III · Três vidas: cada tentativa recusada gasta uma.",
                              "The bosses return with fresh data every fight and no checkpoints. Grade I · Rematch, with your journey's help. "
                              "Grade II · No safety net: no hints, solutions or previews. Grade III · Three lives: every rejected attempt costs one."));
    for (int d = 0; d < totalDistritos; ++d) {
        std::cout << "  [" << d + 1 << "] " << chefeDoDistrito(d).nome << " · " << distrito(d).nome
                  << " · " << estrelasDoColiseu(j.coliseu[d]) << '\n';
        const int proximo = j.coliseu[d] + 1;
        if (proximo <= grausDoColiseu) {
            std::cout << "      " << (j.grauDoColiseuLiberado(d, proximo)
                ? p.terminal.cor(mensagem("grau ", "grade ") + romano(proximo) + mensagem(" liberado", " unlocked"), "1;92")
                : p.terminal.cor(mensagem("grau ", "grade ") + romano(proximo) + ": " + requisito(j, d, proximo), "2")) << '\n';
        }
    }
    std::cout << texto("  Digite o número do chefe e o grau, como 3 2. Enter ou voltar retorna ao mapa.\n",
                       "  Type the boss number and the grade, like 3 2. Press Enter or type back to return to the map.\n");
}

struct Escolha {
    int distrito = -1;
    int grau = 0;
};

std::optional<Escolha> interpretar(const Jornada& j, std::string_view cmd) {
    Escolha e;
    const auto fim = cmd.data() + cmd.size();
    auto r = std::from_chars(cmd.data(), fim, e.distrito);
    if (r.ec != std::errc{} || e.distrito < 1 || e.distrito > totalDistritos) {
        return std::nullopt;
    }
    --e.distrito;
    while (r.ptr < fim && *r.ptr == ' ') {
        ++r.ptr;
    }
    if (r.ptr == fim) {
        // Sem grau, o próximo a vencer, se estiver liberado; senão o maior já vencido.
        e.grau = std::min(j.coliseu[e.distrito] + 1, grausDoColiseu);
        if (!j.grauDoColiseuLiberado(e.distrito, e.grau)) {
            e.grau = std::max(1, j.coliseu[e.distrito]);
        }
        return e;
    }
    const auto g = std::from_chars(r.ptr, fim, e.grau);
    if (g.ec != std::errc{} || g.ptr != fim) {
        return std::nullopt;
    }
    return e;
}

Dificuldade dificuldadeDoGrau(Dificuldade daJornada, int grau) {
    if (grau == 1) {
        return daJornada;
    }
    return grau == 2 && daJornada != Dificuldade::pesadelo ? Dificuldade::dificil : Dificuldade::pesadelo;
}

// Joga uma luta inteira. nullopt quando o chefe cai; senão, a cena a seguir.
std::optional<Cena> lutar(Partida& p, int d, int grau) {
    const auto& chefe = chefeDoDistrito(d);
    p.terminal.evento("retrato", spriteDoChefe(d));
    if (p.terminal.colunas() >= 45) {
        std::cout << '\n';
        p.terminal.animar(revelar(semMargens(arteDoChefe(d))), 45, "1;35");
    }
    p.terminal.titulo(chefe.nome);
    std::cout << "  " << p.terminal.cor(mensagem("Coliseu · grau ", "Colosseum · grade ") + romano(grau) + " · "
                                            + std::string(nomeDoGrauColiseu(grau)), "1;95") << '\n';
    p.terminal.paragrafo(chefe.entrada);
    p.terminal.paragrafo(grau == grausDoColiseu
        ? texto("Sem checkpoint e com três vidas. Sair encerra a luta.", "No checkpoints and three lives. Leaving ends the fight.")
        : texto("Sem checkpoint: sair encerra a luta.", "No checkpoints: leaving ends the fight."));

    int etapa = 0;
    int dentro = d;
    int vidas = vidasNoColiseu;
    Abrigo abrigo = Abrigo::nenhum;
    const auto semente = std::random_device{}();
    p.dificuldadeDoDesafio = dificuldadeDoGrau(p.jornada.dificuldade, grau);
    const Encontro encontro{
        etapa, etapasPorChefe.at(d), dentro,
        [&](int e) { return prepararEtapaChefe(d, e, abrigo); },
        [&](int e) { return dadosProceduraisChefe(d, e, abrigo, semente); },
        [&](int e, BancadaSql& b) {
            if (d == totalDistritos - 1 && e == 0) {
                abrigo = abrigoEscolhido(b.laboratorio());
            }
        },
        true, grau == grausDoColiseu ? &vidas : nullptr,
    };
    const auto saida = percorrerEncontro(p, encontro);
    p.dificuldadeDoDesafio.reset();
    return saida;
}

void vencer(Partida& p, int d, int grau) {
    auto& melhor = p.jornada.coliseu.at(d);
    const bool novo = grau > melhor;
    melhor = std::max(melhor, grau);
    p.terminal.pulso(mensagem("Vitória no coliseu · grau ", "Colosseum victory · grade ") + romano(grau));
    p.terminal.paragrafo(chefeDoDistrito(d).vitoria);
    if (novo && grau < grausDoColiseu) {
        std::cout << "  " << (p.jornada.grauDoColiseuLiberado(d, grau + 1)
            ? mensagem("Grau ", "Grade ") + romano(grau + 1) + mensagem(" liberado contra este chefe.", " unlocked against this boss.")
            : mensagem("Para o grau ", "For grade ") + romano(grau + 1) + ", " + requisito(p.jornada, d, grau + 1) + '.') << '\n';
    }
    p.salvar();
}
}

Cena coliseu(Partida& p) {
    if (!p.jornada.coliseuAberto()) {
        p.terminal.paragrafo(texto("O coliseu abre depois da Vigília, quando o Farol volta a sonhar.",
                                  "The colosseum opens after the Vigil, once the Lighthouse dreams again."));
        return Cena::mapa;
    }
    painel(p);
    while (const auto linha = p.terminal.ler(texto("coliseu> ", "colosseum> "))) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || cmd == "voltar" || cmd == "back" || cmd == "mapa" || cmd == "map") {
            return Cena::mapa;
        }
        if (cmd == "sair" || cmd == "quit") {
            return Cena::sair;
        }
        if (cmd == "ajuda" || cmd == "help" || cmd == "?" || cmd == "m") {
            painel(p);
            continue;
        }
        const auto escolha = interpretar(p.jornada, cmd);
        if (!escolha) {
            std::cout << texto("  Use 1–6 e, se quiser, o grau: 2 3 enfrenta o segundo chefe no grau III.\n",
                               "  Use 1–6 and, optionally, the grade: 2 3 fights the second boss at grade III.\n");
            continue;
        }
        if (!p.jornada.grauDoColiseuLiberado(escolha->distrito, escolha->grau)) {
            std::cout << "  " << (escolha->grau < 1 || escolha->grau > grausDoColiseu
                ? mensagem("O coliseu tem os graus I, II e III.", "The colosseum has grades I, II and III.")
                : mensagem("Para o grau ", "For grade ") + romano(escolha->grau) + ", "
                    + requisito(p.jornada, escolha->distrito, escolha->grau) + '.') << '\n';
            continue;
        }
        if (const auto saida = lutar(p, escolha->distrito, escolha->grau)) {
            if (*saida != Cena::mapa) {
                return *saida;
            }
        } else {
            vencer(p, escolha->distrito, escolha->grau);
        }
        painel(p);
    }
    return Cena::sair;
}
