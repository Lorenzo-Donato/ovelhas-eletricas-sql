#include "jogo/sala_console.hpp"
#include "i18n/idioma.hpp"

#include "sql/tokenizacao.hpp"

#include <iostream>
#include <string>

namespace {
void restaurar(Partida& p, BancadaSql& b, int antes) {
    auto& j = p.jornada;
    const auto id = j.selecao;
    b.rascunho().comandos.clear();
    b.rascunho().texto.clear();
    j.dentroDeSala = false;
    // O cursor avança para o próximo desafio; Enter no mapa não reabre a sala já concluída.
    const auto proximoGrau = static_cast<int>(id.grau) + 1;
    if (fazParteDeQueries(id.sala)) {
        if (fazParteDeQueries(id.sala + 1)) {
            j.selecao = {id.sala + 1, Grau::vigilia};
        }
    } else if (id.grau != Grau::vigilia && proximoGrau < totalGraus) {
        j.selecao = {id.sala, static_cast<Grau>(proximoGrau)};
    } else if (id.grau == Grau::vigilia && j.historia() < totalSalas) {
        j.irParaProxima();
    }
    p.salvar();
    p.terminal.pulso(mensagem("Sinal restaurado", "Signal restored"));
    p.terminal.paragrafo(b.missao().recompensa);
    if (!j.dificil() && id == LicaoId{salasPorDistrito, Grau::vigilia} && j.stats(id).acertos == 1) {
        p.terminal.paragrafo(texto("Abra guia no mapa para treinar UNION, INTERSECT e EXCEPT nas lições com prática do Caderno SQL.",
                                  "Open guide on the map to practice UNION, INTERSECT and EXCEPT in the SQL Notebook exercises."));
    }
    // Comparar com outra solução certa é parte do aprendizado: mostramos a referência
    // quando ela difere da do jogador (ignorando maiúsculas, espaços e o ';' final).
    if (!j.dificil() && b.missao().consulta && palavras(b.rascunho().ultimoEnvio) != palavras(b.missao().exemplo)
        && palavras(b.rascunho().ultimoEnvio + ";") != palavras(b.missao().exemplo)) {
        std::cout << '\n' << p.terminal.cor(mensagem("Outra forma de chegar lá", "Another way to get there"), "1;97") << '\n'
                  << p.terminal.cor(b.missao().exemplo, "2") << '\n';
    }
    if (fazParteDeQueries(id.sala)) {
        if (id.sala == totalSalas + totalQueriesOriginais - 1 && j.stats(id).acertos == 1) {
            p.terminal.pulso(texto("Bancada de Bolso liberada", "Pocket Workshop unlocked"));
            p.terminal.paragrafo(texto("Íris puxa uma gaveta sob a mesa. «Chegaram sete recados que o Farol não soube ler. O primeiro está na Q9.»",
                                     "Íris pulls out a drawer beneath the desk. “Seven reports came in that the Lighthouse couldn't read. The first is in Q9.”"));
        }
        if (id.sala == totalSalas + totalQueries - 1 && j.stats(id).acertos == 1) {
            p.terminal.pulso(texto("Todas as consultas do Farol foram validadas.",
                                  "All Lighthouse queries have been validated."));
            p.terminal.paragrafo(texto("Nuvem fecha o arquivo. «Se outra voz se perder na estática, agora a gente sabe onde procurar.»",
                                     "Nuvem closes the archive. “If another voice gets lost in the static, we'll know where to look.”"));
        }
        return;
    }
    if (proximoGrau < totalGraus) {
        std::cout << "  " << nomeDoGrau(static_cast<Grau>(proximoGrau)) << mensagem(" liberado nesta sala", " unlocked in this room")
                  << " · " << mensagem("ir ", "go ") << rotuloDaSala(id.sala) << ' ' << proximoGrau + 1 << ".\n";
    }
    if (j.historia() > antes && j.historia() % salasPorDistrito == 0) {
        if (j.historia() == totalSalas) {
            epilogo(p);
            p.terminal.pulso(texto("Ovelhas Elétricas QUERIES liberado", "Electric Sheep QUERIES unlocked"));
            p.terminal.paragrafo(texto("Cobre encontra uma segunda fita do Farol. Digite queries no mapa para abrir o Arquivo de Ecos.",
                                     "Cobre finds a second Lighthouse tape. Type queries on the map to open the Echo Archive."));
        } else {
            p.terminal.titulo(mensagem("Entre distritos", "Between districts"));
            p.terminal.paragrafo(distrito((j.historia() - 1) / salasPorDistrito).interludio);
        }
    }
    if (j.sinais() == totalSalas * totalGraus) {
        p.terminal.pulso(mensagem("O Farol já recebeu todos os 54 sinais.", "The Lighthouse has received all 54 campaign signals."));
        p.terminal.paragrafo(mensagem("Oito passa o caderno para Nuvem. «Na próxima vigília, é você quem vai ouvir a primeira resposta.»", "Oito hands the logbook to Nuvem. “Next vigil, you'll hear the first answer.”"));
    }
}

Cena interagir(Partida& p, BancadaSql& b) {
    if (!b.rascunho().vazio()) {
        std::cout << (p.jornada.dificil() ? texto("  Bancada retomada.\n", "  Console resumed.\n")
            : texto("  Bancada retomada. As setas recuperam o último envio, e /rascunho mostra a edição guardada.\n",
                    "  Console resumed. The arrow keys recall your last submission, and /draft shows your saved edit.\n"));
        p.terminal.lembrar(Canal::sql, b.rascunho().ultimoEnvio);
    }
    const int historia = p.jornada.historia();
    while (const auto linha = lerInstrucaoSql(p.terminal, EnvioSql::automatico, !p.jornada.dificil(),
                                              b.laboratorio().statusTransacao())) {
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
        const int n = p.jornada.selecao.sala;
        const auto& local = distrito(fazParteDeQueries(n) ? totalDistritos - 1 : n / salasPorDistrito);
        if (p.terminal.colunas() >= 45) {
            std::cout << p.terminal.cor(local.arte, "36");
        }
        apresentarSala(p, bancada);
        return interagir(p, bancada);
    } catch (const std::exception& erro) {
        std::cerr << mensagem("  O laboratório perdeu o sinal. ", "  The lab lost its signal. ") << limpo(erro.what()) << '\n';
        p.jornada.dentroDeSala = false;
        p.salvar();
        return Cena::mapa;
    }
}
