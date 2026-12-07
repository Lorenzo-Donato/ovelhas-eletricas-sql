#include "jogo/partida.hpp"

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

void resumo(const Partida& p) {
    const auto& j = p.jornada;
    p.terminal.titulo(texto("Caderno de estatísticas", "Stats logbook"));
    std::cout << "  " << nomeDaDificuldade(j.dificuldade);
    if (j.dificuldade == Dificuldade::pesadelo) {
        std::cout << texto(" · semente ", " · seed ") << j.semente;
    }
    std::cout << "\n  " << j.historia() << '/' << totalSalas << texto(" salas na história · ", " story rooms · ")
              << j.sinais() << '/' << totalSalas * totalGraus << texto(" desafios concluídos · ", " campaign challenges complete · ")
              << j.chefesVencidos() << '/' << totalDistritos << texto(" chefes vencidos", " bosses defeated");
    if (j.loboLiberado(0)) {
        std::cout << " · " << j.lobosPegos() << '/' << totalLobos << texto(" lobos desmascarados", " wolves unmasked");
    }
    std::cout << '\n'

              << texto("  Tentativas até o primeiro acerto\n  Sala  Vigília  Eco     Aurora\n",
                       "  Attempts to first clear\n  Room  Vigil   Echo    Dawn\n");
    for (int i = 0; i < totalSalas; ++i) {
        std::cout << "   " << rotuloDaSala(i) << "    ";
        for (int grau = 0; grau < totalGraus; ++grau) {
            std::cout << std::left << std::setw(8) << primeiro(j.stats({i, static_cast<Grau>(grau)}));
        }
        if (p.terminal.colunas() >= 58) {
            std::cout << licao({i, Grau::vigilia}).titulo;
        }
        std::cout << '\n';
    }
    resumoDasExpansoes(p);
    std::cout << texto("  Digite uma letra, Q1–Q15 ou C1–C9 para ver detalhes. Enter volta.\n",
                       "  Enter a room letter, Q1–Q15 or C1–C9 for details. Press Enter to go back.\n");
}

std::string contar(std::uint32_t n, std::string_view ptUm, std::string_view ptVarios,
                   std::string_view enUm, std::string_view enVarios) {
    return std::to_string(n) + ' ' + mensagem(n == 1 ? ptUm : ptVarios, n == 1 ? enUm : enVarios);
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
        for (int i = 0; i < totalGraus; ++i) {
            const auto grau = static_cast<Grau>(i);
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
        } else if (const auto sala = salaDaEstatistica(cmd)) {
            detalhar(p, *sala);
        } else {
            std::cout << texto("  Use A–R, Q1–Q15, C1–C9, resumo ou voltar.\n", "  Use A–R, Q1–Q15, C1–C9, summary, or back.\n");
        }
    }
}
