#include "jogo/sala_console.hpp"
#include "campanha/arte.hpp"
#include "i18n/idioma.hpp"

#include "sql/tokenizacao.hpp"
#include "terminal/completar.hpp"

#include <iostream>
#include <string>

namespace {
// O cursor avança para o próximo desafio; Enter no mapa não reabre a sala já concluída.
void avancarCursor(Jornada& j, LicaoId id) {
    const auto proximoGrau = static_cast<int>(id.grau) + 1;
    if (fazParteDeExpansao(id.sala)) {
        const int proxima = id.sala + 1;
        if (fazParteDeExpansao(proxima) && fazParteDoCtf(proxima) == fazParteDoCtf(id.sala)
            && proxima != totalSalas + totalQueriesOriginais) {
            j.selecao = {id.sala + 1, Grau::vigilia};
        }
    } else if (id.grau != Grau::vigilia && proximoGrau < totalGraus) {
        j.selecao = {id.sala, static_cast<Grau>(proximoGrau)};
    } else if (id.grau == Grau::vigilia && j.historia() < totalSalas) {
        j.irParaProxima();
    }
}

// Comparar com outra solução certa é parte do aprendizado: mostramos a referência
// quando ela difere da do jogador (ignorando maiúsculas, espaços e o ';' final).
void outraForma(const Partida& p, const Missao& m, const Rascunho& r) {
    if (p.semAjudas() || !m.consulta || palavras(r.ultimoEnvio) == palavras(m.exemplo)
        || palavras(r.ultimoEnvio + ";") == palavras(m.exemplo)) {
        return;
    }
    std::cout << '\n' << p.terminal.cor(texto("Outra forma de chegar lá", "Another way to get there"), "1;97") << '\n'
              << p.terminal.cor(texto("  Não existe uma única consulta certa — sua solução passou por outro caminho igualmente válido:\n",
                                      "  There is no single right query — your solution passed via another equally valid path:\n"), "2")
              << p.terminal.cor(m.exemplo, "2") << '\n';
}

// O Bolso é aquecimento livre: a cena vem quando a última consulta dele cai, em qualquer ordem.
bool bolsoCompleto(const Jornada& jornada) {
    for (int sala = totalSalas + totalQueriesOriginais; sala < totalSalas + totalQueries; ++sala) {
        if (!jornada.resolveu({sala, Grau::vigilia})) {
            return false;
        }
    }
    return true;
}

// Cenas curtas na primeira vez que o jogador fecha um marco do Arquivo de Ecos.
void marcosDeQueries(const Partida& p, LicaoId id) {
    if (p.jornada.stats(id).acertos != 1) {
        return;
    }
    if (id.sala == totalSalas + totalQueriesOriginais - 1) {
        p.terminal.pulso(texto("A fita do Farol foi decifrada", "The Lighthouse tape is decoded"));
        p.terminal.paragrafo(texto("Cobre rebobina a fita até o fim. «O painel inteiro numa consulta só.» Se ainda houver recados na gaveta de Íris, eles continuam esperando.",
                                 "Cobre rewinds the tape to the end. “The whole panel in a single query.” If any reports are left in Íris's drawer, they're still waiting."));
    }
    if (id.sala >= totalSalas + totalQueriesOriginais && bolsoCompleto(p.jornada)) {
        p.terminal.pulso(texto("Bancada de Bolso concluída", "Pocket Workshop complete"));
    }
    if (p.jornada.consultasResolvidas() == totalQueries) {
        p.terminal.pulso(texto("Todas as consultas do Farol foram validadas.", "All Lighthouse queries have been validated."));
        p.terminal.paragrafo(texto("Nuvem fecha o arquivo. «Se outra voz se perder na estática, agora a gente sabe onde procurar.»",
                                 "Nuvem closes the archive. “If another voice gets lost in the static, we'll know where to look.”"));
    }
}

// O CTF tem dois marcos: a última bandeira capturada e a última porta fechada.
void marcosDoCtf(const Partida& p, LicaoId id) {
    const auto& j = p.jornada;
    if (j.stats(id).acertos != 1) {
        return;
    }
    const auto capturou = [&](int de, int ate) {
        for (int i = de; i < ate; ++i) {
            if (!j.resolveu({inicioCtf + i, Grau::vigilia})) {
                return false;
            }
        }
        return true;
    };
    const int indice = id.sala - inicioCtf;
    if (indice < totalCtfBandeiras && capturou(0, totalCtfBandeiras)) {
        p.terminal.pulso(texto("Todas as bandeiras capturadas", "Every flag captured"));
        p.terminal.paragrafo(texto("Íris prende a última FLAG no quadro. «Agora a gente sabe por onde ele entrou. Falta fechar as portas: Defesa do Rebanho.»",
                                 "Íris pins the last FLAG to the board. “Now we know how it got in. The doors still need closing: Flock Defense.”"));
    }
    if (capturou(0, totalCtf)) {
        p.terminal.pulso(texto("Rebanho protegido", "Flock secured"));
        p.terminal.paragrafo(texto("Nuvem apaga o quadro. «Nenhum banco descartável sobrou aberto. Se outro lobo vier, vai bater numa porta trancada.»",
                                 "Nuvem wipes the board. “No disposable database was left open. If another wolf comes, it will hit a locked door.”"));
    }
}

void marcosDaCampanha(const Partida& p, LicaoId id) {
    const auto& j = p.jornada;
    if (!j.dificil() && id == LicaoId{salasPorDistrito, Grau::vigilia} && j.stats(id).acertos == 1) {
        p.terminal.paragrafo(texto("Abra guia no mapa para treinar UNION, INTERSECT e EXCEPT nas lições com prática do Caderno SQL.",
                                  "Open guide on the map to practice UNION, INTERSECT and EXCEPT in the SQL Notebook exercises."));
    }
    if (const auto proximoGrau = static_cast<int>(id.grau) + 1; proximoGrau < totalGraus) {
        std::cout << texto("  Grau ", "  ") << nomeDoGrau(static_cast<Grau>(proximoGrau)) << texto(" liberado nesta sala", " unlocked in this room")
                  << " · " << texto("ir ", "go ") << rotuloDaSala(id.sala) << ' ' << proximoGrau + 1 << ".\n";
    }
    // Fechar os Ecos ou as Auroras de um distrito abre um grau novo do chefe dele no coliseu.
    const int d = id.sala / salasPorDistrito;
    const int grauNovo = id.grau == Grau::eco ? 2 : 3;
    if (id.grau != Grau::vigilia && j.stats(id).acertos == 1 && j.resolvidosNoDistrito(d, id.grau) == salasPorDistrito
        && j.grauDoColiseuLiberado(d, grauNovo)) {
        p.terminal.pulso(mensagem("Coliseu: grau ", "Colosseum: rank ") + (grauNovo == 2 ? "II" : "III")
                         + mensagem(" liberado contra ", " unlocked against ") + std::string(chefeDoDistrito(d).nome));
    }
    if (j.sinais() == totalSalas * totalGraus) {
        p.terminal.pulso(texto("O Farol já recebeu todos os 54 sinais.", "The Lighthouse has received all 54 campaign signals."));
        p.terminal.paragrafo(texto("Oito passa o caderno para Nuvem. «Na próxima vigília, é você quem vai ouvir a primeira resposta.»", "Oito hands the logbook to Nuvem. “Next vigil, you'll hear the first answer.”"));
    }
}

void restaurar(Partida& p, BancadaSql& b) {
    auto& j = p.jornada;
    const auto id = j.selecao;
    b.rascunho().comandos.clear();
    b.rascunho().texto.clear();
    j.dentroDeSala = false;
    avancarCursor(j, id);
    p.salvar();
    p.terminal.pulso(texto("Sinal restaurado", "Signal restored"));
    p.terminal.paragrafo(b.missao().recompensa);
    outraForma(p, b.missao(), b.rascunho());
    if (!p.semAjudas()) {
        p.terminal.paragrafo(texto("Ao revisitar a sala, use /explicacao para comparar outras formas de resolver e seus trade-offs no PostgreSQL.",
                                  "When you revisit the room, use /explanation to compare alternative ways to solve it and their PostgreSQL trade-offs."), 2);
    }
    if (fazParteDoCtf(id.sala)) {
        marcosDoCtf(p, id);
    } else if (fazParteDeQueries(id.sala)) {
        marcosDeQueries(p, id);
    } else {
        marcosDaCampanha(p, id);
        // A vitória que completa 8, 10, 12... salas da história solta um lobo novo.
        const auto lobo = j.loboSolto();
        if (id.grau == Grau::vigilia && j.stats(id).acertos == 1 && lobo
            && salasParaLobo(*lobo) == j.historia() && j.etapasDosLobos[*lobo] == 0) {
            anunciarLobo(p);
        }
    }
}

Cena interagir(Partida& p, BancadaSql& b) {
    EscopoCatalogo escopoCatalogo(
        p.terminal, p.semAjudas() ? ProvedorCatalogo{} : ProvedorCatalogo{[&] { return b.laboratorio().catalogo(); }},
        [&] { return b.laboratorio().stringsConformes(); });
    if (!b.rascunho().vazio()) {
        std::cout << (p.semAjudas() ? texto("  Bancada retomada.\n", "  Console resumed.\n")
            : texto("  Bancada retomada. As setas recuperam o último envio, e /rascunho mostra a edição guardada.\n",
                    "  Console resumed. The arrow keys recall your last submission, and /draft shows your saved edit.\n"));
        const auto& resumo = b.resumoRetomada();
        if (resumo.comEfeitoParcial > 0 || resumo.comErro > 0) {
            p.terminal.paragrafo(mensagem(
                "Retomada reaplicou " + std::to_string(resumo.reaplicados) + " envio(s), sendo "
                    + std::to_string(resumo.comErro) + " com erro ou efeito parcial. Confira o estado atual ou use /reiniciar.",
                "Resume replayed " + std::to_string(resumo.reaplicados) + " submission(s), including "
                    + std::to_string(resumo.comErro) + " with errors or partial effects. Inspect the current state or use /reset."), 2);
        }
        if (resumo.comVolateis > 0) {
            p.terminal.paragrafo(texto(
                "Atenção: o histórico reaplicado contém funções que variam entre execuções (como random() ou relógio); valores gerados podem diferir da sessão anterior.",
                "Notice: the replayed history contains functions that vary across runs (such as random() or clock values); generated values may differ from the previous session."), 2);
        }
        if (resumo.idiomaDiferente) {
            p.terminal.paragrafo(texto(
                "Atenção: este histórico foi gravado em outro idioma e foi reaplicado sem tradução automática para preservar seu SQL original. Use /reiniciar se quiser recomeçar no idioma atual.",
                "Notice: this history was recorded in another language and was replayed verbatim without automatic translation to preserve your original SQL. Use /reset if you want to restart in the current language."), 2);
        }
        p.terminal.lembrar(Canal::sql, b.rascunho().ultimoEnvio);
    }
    const int historia = p.jornada.historia();
    while (const auto linha = lerInstrucaoSql(p.terminal, p.envioSql, !p.semAjudas(),
                                              b.laboratorio().statusTransacao(),
                                              b.laboratorio().stringsConformes())) {
        FluxoSala fluxo = FluxoSala::seguir;
        try {
            fluxo = acaoSala(p, b, aparar(*linha));
        } catch (const pg::EnvioInterrompido&) {
            throw;
        } catch (const std::exception& erro) {
            if (!b.laboratorio().conectado()) {
                throw;
            }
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
                restaurar(p, b);
                // Com um lobo solto, o aviso da infiltração já explica a espera; o chefe abre depois da caçada.
                if (const auto chefe = p.jornada.chefeQueBloqueia(); chefe && p.jornada.historia() > historia
                    && !p.jornada.loboBloqueiaChefe(*chefe) && abrirChefe(p, *chefe)) {
                    return Cena::chefe;
                }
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
        const int n = p.jornada.selecao.sala;
        const auto& local = distrito(fazParteDeExpansao(n) ? totalDistritos - 1 : n / salasPorDistrito);
        if (p.terminal.colunas() >= 45) {
            std::cout << '\n';
            p.terminal.animar(revelar(semMargens(local.arte)), 30, "36");
        }
        apresentarSala(p, bancada);
        return interagir(p, bancada);
    } catch (const std::exception& erro) {
        std::cerr << "  " << limpo(erro.what()) << '\n';
        p.jornada.dentroDeSala = false;
        p.salvar();
        return Cena::mapa;
    }
}
