#include "jogo/sala_acoes.hpp"

#include <iostream>

namespace {
void restaurar(Partida& p, BancadaSql& b, int antes) {
    auto& j = p.jornada;
    const auto id = j.selecao;
    b.rascunho().comandos.clear();
    b.rascunho().texto.clear();
    j.dentroDeSala = false;
    p.salvar();
    p.terminal.pulso("Sinal restaurado");
    p.terminal.paragrafo(b.missao().recompensa);
    const auto proximo = static_cast<int>(id.grau) + 1;
    if (proximo < totalGraus) {
        std::cout << "  " << nomeDoGrau(static_cast<Grau>(proximo)) << " liberado nesta sala.\n";
    }
    if (j.historia() > antes && j.historia() % salasPorDistrito == 0) {
        if (j.historia() == totalSalas) {
            epilogo(p);
        } else {
            p.terminal.titulo("Entre distritos");
            p.terminal.paragrafo(distritos[(j.historia() - 1) / salasPorDistrito].interludio);
        }
    }
    if (j.sinais() == totalSalas * totalGraus) {
        p.terminal.pulso("O Farol já recebeu todos os 54 sinais.");
        p.terminal.paragrafo("Oito passa o caderno para Nuvem. «Na próxima vigília, é você quem vai ouvir a primeira resposta.»");
    }
}

Cena interagir(Partida& p, BancadaSql& b) {
    if (!b.rascunho().vazio()) {
        std::cout << "  Bancada retomada. As setas recuperam o último envio, e /rascunho mostra a edição guardada.\n";
        p.terminal.lembrar(Canal::sql, b.rascunho().ultimoEnvio);
    }
    const int historia = p.jornada.historia();
    while (const auto linha = p.terminal.ler(b.laboratorio().statusTransacao() + "sql> ", Canal::sql)) {
        FluxoSala fluxo = FluxoSala::seguir;
        try {
            fluxo = acaoSala(p, b, aparar(*linha));
        } catch (const std::exception& erro) {
            std::cerr << "  " << limpo(erro.what()) << '\n';
        }
        switch (fluxo) {
            case FluxoSala::seguir: break;
            case FluxoSala::mapa:
                p.jornada.dentroDeSala = false;
                p.salvar();
                return Cena::mapa;
            case FluxoSala::menu: p.salvar(); return Cena::menu;
            case FluxoSala::sair: p.salvar(); return Cena::sair;
            case FluxoSala::venceu:
                restaurar(p, b, historia);
                return Cena::mapa;
        }
    }
    p.salvar();
    return Cena::sair;
}
}

Cena sala(Partida& p) {
    try {
        BancadaSql bancada(p.conexao, p.jornada, p.jornada.selecao);
        const auto& distrito = distritos.at(p.jornada.selecao.sala / salasPorDistrito);
        if (p.terminal.colunas() >= 45) {
            std::cout << p.terminal.cor(distrito.arte, "36");
        }
        apresentarSala(p, bancada);
        return interagir(p, bancada);
    } catch (const std::exception& erro) {
        std::cerr << "  O laboratório perdeu o sinal. " << limpo(erro.what()) << '\n';
        p.jornada.dentroDeSala = false;
        p.salvar();
        return Cena::mapa;
    }
}
