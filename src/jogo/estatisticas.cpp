#include "jogo/partida.hpp"
#include "motor/conquistas.hpp"

#include <algorithm>
#include <charconv>
#include <iomanip>
#include <iostream>
#include <tuple>

namespace {
std::string primeiro(const Estatistica& s) {
    if (s.primeiroAcerto) {
        return std::to_string(s.primeiroAcerto);
    }
    return s.acertos ? mensagem("legado", "legacy") : "-";
}

void resumoDaExpansao(const Partida& p, int inicio, int total, int resolvidas) {
    std::cout << "\n  " << nomeDaFaixa({inicio, Grau::vigilia}) << " · " << resolvidas << '/' << total << '\n';
    for (int i = inicio; i < inicio + total; ++i) {
        const LicaoId id{i, Grau::vigilia};
        std::cout << "  " << rotuloDaSala(i) << "  " << primeiro(p.jornada.stats(id)) << "  " << licao(id).titulo << '\n';
    }
}

void resumoDasExpansoes(const Partida& p) {
    if (!p.jornada.concluiuVigilia()) {
        return;
    }
    resumoDaExpansao(p, totalSalas, totalQueries, p.jornada.consultasResolvidas());
    resumoDaExpansao(p, inicioCtf, totalCtf, p.jornada.bandeirasResolvidas());
}

struct Totais {
    std::uint32_t envios = 0, resolvidos = 0, dePrimeira = 0, errosSql = 0, dicas = 0;
};

Totais somar(const Jornada& j) {
    Totais t;
    for (int sala = 0; sala < inicioCtf + totalCtf; ++sala) {
        const int graus = fazParteDeExpansao(sala) ? 1 : totalGraus;
        for (int grau = 0; grau < graus; ++grau) {
            const auto& s = j.stats({sala, static_cast<Grau>(grau)});
            t.envios += s.envios;
            t.resolvidos += s.acertos > 0;
            t.dePrimeira += s.primeiroAcerto == 1;
            t.errosSql += s.errosSql;
            t.dicas += s.dicas;
        }
    }
    return t;
}

std::string contar(std::uint32_t n, std::string_view ptUm, std::string_view ptVarios,
                   std::string_view enUm, std::string_view enVarios) {
    return std::to_string(n) + ' ' + mensagem(n == 1 ? ptUm : ptVarios, n == 1 ? enUm : enVarios);
}

std::string coluna(std::string_view entrada, std::size_t alvo) {
    std::string texto(entrada);
    const auto visiveis = largura(texto);
    texto.append(visiveis < alvo ? alvo - visiveis : 1, ' ');
    return texto;
}

void distritos(const Partida& p) {
    const auto& j = p.jornada;
    const bool coliseu = j.coliseuAberto();
    std::cout << '\n' << "  " << coluna(texto("Distrito", "District"), 22) << coluna(texto("Faísca", "Spark"), 8)
              << coluna(texto("Pulso", "Pulse"), 8) << coluna(texto("Vigília", "Vigil"), 9)
              << coluna(texto("Eco", "Echo"), 6) << coluna(texto("Aurora", "Dawn"), 8) << coluna(texto("Chefe", "Boss"), 7)
              << (coliseu ? texto("Coliseu", "Colosseum") : "") << '\n';
    for (int d = 0; d < totalDistritos; ++d) {
        const auto fracao = [&](Grau g) { return std::to_string(j.resolvidosNoDistrito(d, g)) + "/3"; };
        std::cout << "  " << coluna(std::string(distrito(d).nome), 22) << coluna(fracao(Grau::faisca), 8)
                  << coluna(fracao(Grau::pulso), 8) << coluna(fracao(Grau::vigilia), 9)
                  << coluna(fracao(Grau::eco), 6) << coluna(fracao(Grau::aurora), 8)
                  << coluna(j.venceuChefe(d) ? "ok" : std::to_string(j.etapasVencidas[d]) + '/' + std::to_string(etapasPorChefe[d]), 7)
                  << (coliseu ? estrelasDoColiseu(j.coliseu[d]) : "") << '\n';
    }
}

void salas(const Partida& p) {
    const auto& j = p.jornada;
    std::cout << texto("\n  Tentativas até o primeiro acerto\n  Sala  Faísca  Pulso   Vigília  Eco     Aurora\n",
                       "\n  Attempts to first clear\n  Room  Spark   Pulse   Vigil   Echo    Dawn\n");
    for (int i = 0; i < totalSalas; ++i) {
        std::cout << "   " << rotuloDaSala(i) << "    ";
        for (auto grau : ordemDosGraus) {
            std::cout << std::left << std::setw(8) << primeiro(j.stats({i, grau}));
        }
        if (p.terminal.colunas() >= 58) {
            std::cout << licao({i, Grau::vigilia}).titulo;
        }
        std::cout << '\n';
    }
    resumoDasExpansoes(p);
}

void resumo(const Partida& p) {
    const auto& j = p.jornada;
    p.terminal.titulo(texto("Caderno de estatísticas", "Stats logbook"));
    std::cout << "  " << nomeDaDificuldade(j.dificuldade);
    if (j.dificuldade == Dificuldade::pesadelo) {
        std::cout << texto(" · semente ", " · seed ") << j.semente;
    }
    std::cout << " · " << j.historia() << '/' << totalSalas << texto(" história · ", " story · ")
              << j.sinais() << '/' << totalSalas * totalGraus << texto(" desafios · ", " challenges · ")
              << j.chefesVencidos() << '/' << totalDistritos << texto(" chefes · ", " bosses · ")
              << j.segredosDescobertos() << '/' << totalDistritos << texto(" segredos", " secrets");
    if (j.loboLiberado(0)) {
        std::cout << " · " << j.lobosPegos() << '/' << totalLobos << texto(" lobos", " wolves");
    }
    const auto t = somar(j);
    std::cout << "\n  " << contar(t.envios, "envio", "envios", "submission", "submissions") << " · "
              << contar(t.resolvidos, "resolvido", "resolvidos", "cleared", "cleared") << " · "
              << t.dePrimeira << texto(" de primeira", " on the first try");
    if (t.resolvidos > 0) {
        std::cout << " (" << t.dePrimeira * 100 / t.resolvidos << "%)";
    }
    std::cout << " · " << contar(t.errosSql, "erro SQL", "erros SQL", "SQL error", "SQL errors") << " · "
              << contar(t.dicas, "dica", "dicas", "hint", "hints") << '\n';
    distritos(p);
    const auto lista = conquistas(j);
    const auto obtidas = std::ranges::count_if(lista, &Conquista::obtida);
    std::cout << "\n  " << p.terminal.cor(std::string(tituloDoPastor(obtidas)), "1;93") << " · "
              << p.terminal.cor(mensagem("Conquistas ", "Achievements ") + std::to_string(obtidas) + '/'
                                + std::to_string(lista.size()), "1;93")
              << texto(" · conquistas lista todas\n", " · achievements lists them all\n")
              << texto("  Digite uma letra, Q1–Q15 ou C1–C9 para detalhes, salas para as tentativas por sala, ou Enter para voltar.\n",
                       "  Enter a room letter, Q1–Q15 or C1–C9 for details, rooms for attempts per room, or press Enter to go back.\n");
}

void detalharGrau(const Partida& p, LicaoId id, std::string_view faixa) {
    const auto& s = p.jornada.stats(id);
    std::cout << "  " << faixa << " · " << licao(id).titulo
              << (p.jornada.liberada(id) ? "\n" : texto(" [fechado]\n", " [locked]\n"))
              << "    " << contar(s.tentativas, "tentativa", "tentativas", "attempt", "attempts") << " · "
              << contar(s.acertos, "acerto", "acertos", "clear", "clears") << " · "
              << contar(s.envios, "envio SQL", "envios SQL", "SQL submission", "SQL submissions") << " · "
              << contar(s.errosSql, "erro SQL", "erros SQL", "SQL error", "SQL errors") << " · "
              << contar(s.dicas, "dica", "dicas", "hint", "hints") << '\n'
              << texto("    Até o primeiro acerto: ", "    Attempts to first clear: ") << primeiro(s) << '\n';
}

void detalhar(const Partida& p, int n) {
    p.terminal.titulo(licao({n, Grau::vigilia}).titulo);
    if (fazParteDeExpansao(n)) {
        detalharGrau(p, {n, Grau::vigilia}, nomeDaFaixa({n, Grau::vigilia}));
    } else {
        for (auto grau : ordemDosGraus) {
            detalharGrau(p, {n, grau}, nomeDoGrau(grau));
        }
    }
    std::cout << texto("  Consultas contam no envio. Mudanças no banco contam no /checar.\n"
                       "  Legado indica uma vitória anterior à contagem de tentativas.\n",
                       "  Queries count on submission. Database changes count on /check.\n"
                       "  Legacy clears predate attempt tracking.\n");
}

std::optional<int> salaDaEstatistica(std::string_view cmd) {
    if (cmd.size() == 1 && cmd[0] >= 'a' && cmd[0] < 'a' + totalSalas) {
        return cmd[0] - 'a';
    }
    for (const auto& [letra, inicio, total] : {std::tuple{'q', totalSalas, totalQueries}, std::tuple{'c', inicioCtf, totalCtf}}) {
        if (cmd.starts_with(letra) && cmd.size() > 1) {
            int n = 0;
            const auto fim = cmd.data() + cmd.size();
            const auto r = std::from_chars(cmd.data() + 1, fim, n);
            if (r.ec == std::errc{} && r.ptr == fim && n >= 1 && n <= total) {
                return inicio + n - 1;
            }
        }
    }
    return std::nullopt;
}
}

void estatisticas(Partida& p) {
    resumo(p);
    while (const auto linha = p.terminal.ler(texto("caderno> ", "logbook> "))) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || cmd == "voltar" || cmd == "back" || cmd == "q") {
            return;
        }
        if (cmd == "resumo" || cmd == "summary") {
            resumo(p);
        } else if (cmd == "salas" || cmd == "rooms") {
            salas(p);
        } else if (cmd == "conquistas" || cmd == "achievements") {
            listarConquistas(p);
        } else if (const auto sala = salaDaEstatistica(cmd)) {
            detalhar(p, *sala);
        } else {
            std::cout << texto("  Use A–R, Q1–Q15, C1–C9, salas, conquistas, resumo ou voltar.\n",
                               "  Use A–R, Q1–Q15, C1–C9, rooms, achievements, summary, or back.\n");
        }
    }
}

void listarConquistas(const Partida& p) {
    const auto lista = conquistas(p.jornada);
    const auto obtidas = std::ranges::count_if(lista, &Conquista::obtida);
    p.terminal.titulo(mensagem("Conquistas · ", "Achievements · ") + std::to_string(obtidas) + '/' + std::to_string(lista.size()));
    std::cout << "  " << p.terminal.cor(std::string(tituloDoPastor(obtidas)), "1;93")
              << texto(" · o título cresce com as conquistas\n", " · your title grows with your achievements\n");
    for (const auto& c : lista) {
        if (c.obtida()) {
            std::cout << "  " << p.terminal.cor("[x] " + std::string(c.nome), "1;92") << " · " << c.descricao << '\n';
        } else {
            std::cout << "  [ ] " << c.nome << " · " << c.descricao
                      << p.terminal.cor(' ' + std::to_string(c.progresso) + '/' + std::to_string(c.meta), "2") << '\n';
        }
    }
}
