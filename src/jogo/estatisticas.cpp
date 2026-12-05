#include "jogo/partida.hpp"

#include <iomanip>
#include <iostream>

namespace {
std::string primeiro(const Estatistica& s) {
    if (s.primeiroAcerto) {
        return std::to_string(s.primeiroAcerto);
    }
    return s.acertos ? "legado" : "-";
}

void resumo(const Partida& p) {
    const auto& j = p.jornada;
    p.terminal.titulo("Caderno de estatísticas");
    std::cout << "  " << j.historia() << '/' << totalSalas << " salas na história · "
              << j.sinais() << '/' << totalSalas * totalGraus << " desafios concluídos\n"
                 "  Tentativas até o primeiro acerto\n"
                 "  Sala  Vigília  Eco     Aurora\n";
    for (int i = 0; i < totalSalas; ++i) {
        std::cout << "   " << static_cast<char>('A' + i) << "    ";
        for (int grau = 0; grau < totalGraus; ++grau) {
            std::cout << std::left << std::setw(8) << primeiro(j.stats({i, static_cast<Grau>(grau)}));
        }
        if (p.terminal.colunas() >= 58) {
            std::cout << licao({i, Grau::vigilia}).titulo;
        }
        std::cout << '\n';
    }
    std::cout << "  Digite uma letra para os detalhes. Enter ou voltar retorna.\n";
}

void detalhar(const Partida& p, int n) {
    p.terminal.titulo(licao({n, Grau::vigilia}).titulo);
    for (int i = 0; i < totalGraus; ++i) {
        const auto grau = static_cast<Grau>(i);
        const LicaoId id{n, grau};
        const auto& s = p.jornada.stats(id);
        std::cout << "  " << nomeDoGrau(grau) << " · " << licao(id).titulo
                  << (p.jornada.liberada(id) ? "\n" : " [fechado]\n")
                  << "    " << s.tentativas << " tentativas · " << s.acertos << " acertos · "
                  << s.envios << " envios SQL · " << s.errosSql << " erros SQL · " << s.dicas << " dicas\n"
                  << "    Até o primeiro acerto: " << primeiro(s) << '\n';
    }
    std::cout << "  Consultas contam no envio. Mudanças no banco contam no /checar.\n"
                 "  Legado indica uma vitória da versão anterior, que ainda não contava tentativas.\n";
}
}

void estatisticas(Partida& p) {
    resumo(p);
    while (const auto linha = p.terminal.ler("caderno> ")) {
        const auto cmd = minusculas(aparar(*linha));
        if (cmd.empty() || cmd == "voltar" || cmd == "q") {
            return;
        }
        if (cmd == "resumo") {
            resumo(p);
        } else if (cmd.size() == 1 && cmd[0] >= 'a' && cmd[0] < 'a' + totalSalas) {
            detalhar(p, cmd[0] - 'a');
        } else {
            std::cout << "  Use uma letra de A a R, resumo ou voltar.\n";
        }
    }
}
