#include "jogo/sala_acoes.hpp"

#include "terminal/editor.hpp"
#include "terminal/resultado.hpp"

#include <iostream>
#include <utility>

namespace {
void ajuda(const Missao& missao, bool breve) {
    std::cout << '\n' << (missao.consulta ? "  Envie a consulta para verificar." : "  Envie SQL e use /checar para verificar o estado.")
              << "\n  ↑↓ histórico · Tab completa · /dados · /dica · /editar · /voltar";
    if (missao.preencher) {
        std::cout << " · /preencher";
    }
    if (missao.exemplo.starts_with("EXPLAIN ")) {
        std::cout << " · /plano";
    }
    std::cout << '\n';
    if (breve) {
        std::cout << "  /comandos abre a lista da sala.\n";
        return;
    }
    std::cout << "  /licao repete o objetivo; /conversar dá uma pista; /modelo mostra a solução.\n"
                 "  /editar [vim|nvim|vi|nano|pico] abre o editor externo.\n"
                 "  /editor edita em várias linhas; /rascunho mostra o texto; /rodar manda ao banco.\n"
                 "  /modo vi e /modo emacs mudam as teclas do prompt.\n"
                 "  /reiniciar restaura os dados; /salvar guarda a sessão; /menu volta à estação.\n";
}

FluxoSala mostrar(Partida& p, const Tentativa& t) {
    mostrarTentativa(p.terminal, t);
    if (t.venceu) {
        return FluxoSala::venceu;
    }
    p.salvar();
    return FluxoSala::seguir;
}

bool material(Partida& p, BancadaSql& b, std::string_view nome) {
    const auto& m = b.missao();
    if (nome == "/comandos" || nome == "/ajuda") {
        ajuda(m, false);
    } else if (nome == "/licao") {
        apresentarSala(p, b);
    } else if (nome == "/dica") {
        ++b.estatistica().dicas;
        p.terminal.paragrafo(m.dica);
        p.salvar();
    } else if (nome == "/conversar") {
        p.terminal.paragrafo(conversa(p.jornada.selecao.sala));
    } else if (nome == "/modelo") {
        std::cout << "\n" << m.exemplo << '\n';
    } else if (nome == "/dados") {
        std::cout << "\n" << m.dados << '\n';
        for (const auto& r : b.laboratorio().amostras()) {
            if (!r.comando.empty()) {
                std::cout << '\n' << r.comando << '\n';
            }
            tabela(p.terminal, r);
        }
    } else {
        return false;
    }
    return true;
}

FluxoSala alterarRascunho(Partida& p, BancadaSql& b, std::string_view nome, std::string_view argumento) {
    auto& r = b.rascunho();
    if (nome == "/rascunho") {
        std::cout << (r.texto.empty() ? "  O rascunho está vazio." : r.texto) << '\n';
    } else if (nome == "/rodar") {
        return mostrar(p, b.enviar(r.texto));
    } else if (nome == "/editor") {
        if (auto resultado = editarEmLinhas(p.terminal, r.texto)) {
            r.texto = std::move(resultado->texto);
            if (resultado->rodar) {
                return mostrar(p, b.enviar(r.texto));
            }
            p.salvar();
            std::cout << "  Rascunho salvo. Use /rodar para executar.\n";
        }
    } else if (nome == "/editar") {
        if (auto texto = editarEmPrograma(p.terminal, r.texto.empty() ? r.ultimoEnvio : r.texto, argumento)) {
            r.texto = std::move(*texto);
            p.salvar();
            std::cout << "  Rascunho salvo. Use /rodar para executar.\n";
        }
    }
    return FluxoSala::seguir;
}
}

void apresentarSala(const Partida& p, const BancadaSql& b) {
    auto& t = p.terminal;
    const auto id = p.jornada.selecao;
    const auto& m = b.missao();
    t.titulo(std::string(1, static_cast<char>('A' + id.sala)) + " / " + std::string(nomeDoGrau(id.grau))
             + " · " + std::string(m.titulo));
    std::cout << t.cor(m.personagem, "1;93") << '\n';
    t.paragrafo(m.fala);
    t.titulo(m.tema);
    t.paragrafo(m.licao);
    std::cout << '\n' << t.cor("Seu objetivo", "1;97") << '\n';
    t.paragrafo(m.objetivo);
    ajuda(m, true);
}

FluxoSala acaoSala(Partida& p, BancadaSql& b, std::string entrada) {
    if (entrada.empty()) {
        return FluxoSala::seguir;
    }
    if (!entrada.starts_with('/')) {
        return mostrar(p, b.enviar(std::move(entrada)));
    }
    const auto corte = entrada.find_first_of(" \t");
    const auto nome = minusculas(entrada.substr(0, corte));
    const auto argumento = corte == entrada.npos ? std::string{} : aparar(entrada.substr(corte + 1));
    if (nome == "/voltar" || nome == "/mapa") {
        return FluxoSala::mapa;
    }
    if (nome == "/menu") {
        return FluxoSala::menu;
    }
    if (nome == "/sair") {
        return FluxoSala::sair;
    }
    if (material(p, b, nome)) {
        return FluxoSala::seguir;
    }
    if (nome == "/editor" || nome == "/editar" || nome == "/rodar" || nome == "/rascunho") {
        return alterarRascunho(p, b, nome, argumento);
    }
    if (nome == "/checar") {
        return mostrar(p, b.checar());
    }
    if (nome == "/preencher" && b.missao().preencher) {
        if (auto sql = preencher(p.terminal, *b.missao().preencher)) {
            return mostrar(p, b.enviar(std::move(*sql)));
        }
    } else if (nome == "/reiniciar") {
        b.reiniciar();
        p.salvar();
        std::cout << "  Dados iniciais restaurados. O rascunho e as estatísticas foram mantidos.\n";
    } else if (nome == "/plano") {
        if (const auto plano = b.plano()) {
            p.terminal.titulo("Plano original");
            tabela(p.terminal, plano->first);
            p.terminal.titulo("Plano atual");
            mostrarTentativa(p.terminal, plano->second);
            p.salvar();
        } else {
            std::cout << "  /plano está disponível nas salas de índices.\n";
        }
    } else if (nome == "/modo" && (argumento == "vi" || argumento == "emacs")) {
        p.terminal.modoVi(argumento == "vi");
    } else if (nome == "/salvar") {
        p.salvar(true);
    } else {
        std::cout << "  Comando indisponível nesta sala. Use /comandos.\n";
    }
    return FluxoSala::seguir;
}
