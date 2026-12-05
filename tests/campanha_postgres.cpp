#include "campanha/guia.hpp"
#include "i18n/idioma.hpp"
#include "motor/bancada.hpp"

#include <cstdlib>
#include <iostream>

namespace {
bool conferirSolucao(const char* conexao, Jornada& jornada, LicaoId id) {
    try {
        BancadaSql bancada(conexao, jornada, id);
        const auto envio = bancada.enviar(std::string(bancada.missao().exemplo));
        const auto resultado = bancada.missao().consulta ? envio : bancada.checar();
        if (resultado.venceu) {
            return true;
        }
        std::cerr << rotuloDaSala(id.sala) << " · " << bancada.missao().titulo << '\n';
        for (const auto& falta : resultado.pendencias) {
            std::cerr << "  " << falta << '\n';
        }
        for (const auto& item : envio.resultados) {
            if (!item.erro.empty()) {
                std::cerr << "  " << item.erro << '\n';
            }
        }
    } catch (const std::exception& erro) {
        std::cerr << rotuloDaSala(id.sala) << ": " << erro.what() << '\n';
    }
    return false;
}

int conferirCampanha(const char* conexao, Idioma idioma) {
    mudarIdioma(idioma);
    Jornada jornada;
    int falhas = 0;
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (int grau = 0; grau < totalGraus; ++grau) {
            falhas += !conferirSolucao(conexao, jornada, {sala, static_cast<Grau>(grau)});
        }
    }
    for (int sala = totalSalas; sala < totalSalas + totalQueries; ++sala) {
        falhas += !conferirSolucao(conexao, jornada, {sala, Grau::vigilia});
    }
    std::cout << (idioma == Idioma::portugues ? "PT" : "EN") << ": "
              << totalDesafios - falhas << '/' << totalDesafios << " valid SQL solutions.\n";
    return falhas;
}

bool conferirCasosLimite(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    struct Caso {
        int query;
        std::size_t coluna;
        std::vector<Celula> esperado;
    };
    const Caso casos[] = {
        {2, 2, {"12", "1", "2", "4", "20"}},           // Cursor exclusivo, inclusive no mesmo instante.
        {5, 0, {"4", "5"}},                            // Exclui vínculos pendentes, recusados e equipe.
        {6, 0, {"13", "14", "20"}},                    // Empate na revisão, data limite e cartão novo.
        {7, 3, {"0", "2", "0", "2"}},                  // Cota por coleção e saldo nunca negativo.
        {8, 1, {"4", "3", "2", "0"}},                  // As interações não multiplicam os cartões.
        {9, 2, {"7", "120", "0"}},
        {10, 1, {"4.50", "2.33", std::nullopt, "0.00", "0.13"}},
        {11, 1, {"2", "0", "1"}},
        {12, 0, {"RX-02", "RX-05"}},
        {13, 2, {"9", "3", "12", "8", "2", "10", "1", "1", "23"}},
        {13, 3, {"0", "0", "1", "0", "0", "1", "0", "1", "3"}},
        {14, 1, {std::nullopt, "6", "4", "-16", std::nullopt, "-6"}},
        {14, 2, {"10.00", "13.00", "15.33", "13.33", "31.00", "28.00"}},
        {15, 0, {"1", "2", "3"}},
    };
    for (const auto& caso : casos) {
        const auto& missao = licao({totalSalas + caso.query - 1, Grau::vigilia});
        Laboratorio lab(conexao, missao);
        const auto tentativa = lab.executar(missao.exemplo);
        if (!tentativa.venceu || tentativa.resultados.empty()) {
            return false;
        }
        std::vector<Celula> valores;
        for (const auto& linha : tentativa.resultados.front().linhas) {
            valores.push_back(linha.at(caso.coluna));
        }
        if (valores != caso.esperado) {
            std::cerr << "Resultado inesperado no caso limite Q" << caso.query << '\n';
            return false;
        }
    }
    return true;
}

bool conferirGuia(const char* conexao) {
    const auto fichas = fichasSql();
    for (const auto& ficha : fichas) {
        try {
            Missao missao;
            missao.exemplo = ficha.exemplo;
            missao.consulta = true;
            Laboratorio lab(conexao, missao);
            const auto exemplo = lab.executar(ficha.exemplo);
            if (exemplo.venceu && !exemplo.resultados.empty() && !exemplo.resultados.front().linhas.empty()) {
                continue;
            }
        } catch (const std::exception& erro) {
            std::cerr << erro.what() << '\n';
        }
        std::cerr << "Exemplo inválido no Caderno SQL: " << ficha.titulo << '\n';
        return false;
    }
    std::cout << fichas.size() << " valid SQL notebook examples.\n";
    return true;
}

bool conferirMedidorEBancada(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    bool certo = true;
    const auto falhar = [&](const char* motivo) {
        std::cerr << motivo << '\n';
        certo = false;
    };

    // G: DDL sem passos nem termos. Bancada vazia não pode marcar progresso.
    {
        Laboratorio lab(conexao, licao({6, Grau::vigilia}));
        const auto vazio = lab.checar();
        if (vazio.venceu || !vazio.medidor || vazio.medidor->valor != 0) {
            falhar("Um /checar sem nada feito deve marcar 0%.");
        }
        const auto inicio = lab.executar("BEGIN;");
        if (inicio.medidor) {
            falhar("Só abrir uma transação não pode encher o medidor.");
        }
        lab.executar("ROLLBACK;");
        const auto aviso = lab.executar("DROP TABLE IF EXISTS tabela_que_nao_existe;");
        if (aviso.resultados.empty() || aviso.resultados.front().avisos.empty()) {
            falhar("NOTICEs do PostgreSQL devem chegar ao resultado, não ao stderr.");
        }
    }

    // A: consulta. Duas instruções recebem uma orientação clara, sem ir ao banco.
    {
        Laboratorio lab(conexao, licao({0, Grau::vigilia}));
        const auto duas = lab.executar("SELECT nome, carga FROM ovelhas; SELECT 2;");
        if (duas.venceu || !duas.resultados.empty() || duas.pendencias.empty()
            || duas.pendencias.front().find("uma consulta por vez") == std::string::npos) {
            falhar("Duas instruções numa missão de consulta devem pedir uma por vez.");
        }
        if (!lab.executar("SELECT nome, carga FROM ovelhas;").venceu) {
            falhar("Um ponto e vírgula final continua aceito.");
        }
    }

    // K: um SET ROLE vigia esquecido não deve atrapalhar o /checar.
    {
        const auto& missao = licao({10, Grau::vigilia});
        Laboratorio lab(conexao, missao);
        lab.executar(missao.exemplo);
        lab.executar("SET ROLE vigia; SET search_path TO pg_catalog;");
        if (!lab.checar().venceu) {
            falhar("O /checar deve ignorar SET ROLE e search_path deixados pelo jogador.");
        }
    }
    return certo;
}

bool conferirInglesDaOficina(const char* conexao) {
    mudarIdioma(Idioma::ingles);
    Jornada jornada;
    const LicaoId baia{6, Grau::vigilia};
    BancadaSql construcao(conexao, jornada, baia);
    const auto semTabela = construcao.checar();
    if (semTabela.pendencias.empty() || semTabela.pendencias.front() != "Create the pens table.") {
        std::cerr << "O avaliador da oficina precisa pedir a tabela pens em inglês.\n";
        return false;
    }
    construcao.enviar("CREATE TABLE pens (code text PRIMARY KEY, capacity integer NOT NULL CHECK (capacity > 0));");
    if (!construcao.checar().venceu) {
        return false;
    }

    const LicaoId reparos{8, Grau::vigilia};
    // Histórico de uma bancada v2 que já usava nomes em inglês, mas valores em português.
    jornada.bancada(reparos).comandos = {"INSERT INTO repairs VALUES ('reserva','fila');"};
    BancadaSql retomada(conexao, jornada, reparos);
    retomada.enviar("UPDATE repairs SET status = 'ready' WHERE item = 'bell'; DELETE FROM repairs WHERE item = 'simulation';");
    if (!retomada.checar().venceu) {
        std::cerr << "A bancada precisa reaplicar valores legados em inglês.\n";
        return false;
    }

    const auto& permissao = licao({10, Grau::vigilia});
    Laboratorio arquivo(conexao, permissao);
    arquivo.executar(permissao.exemplo);
    const auto leitura = arquivo.executar("SET ROLE guard; SELECT current_role, message FROM incidents;");
    return arquivo.checar().venceu && leitura.resultados.size() == 2
        && leitura.resultados.back().linhas == std::vector<Linha>{{"guard", "Oito authorized waking the flock on request."}};
}

}

int main() {
    const auto* conexao = std::getenv("OVE_TEST_DB");
    if (!conexao || !*conexao) {
        std::cout << "OVE_TEST_DB deve apontar para um banco descartável preparado por bootstrap.sql.\n";
        return 77;
    }
    const int falhasPt = conferirCampanha(conexao, Idioma::portugues);
    const int falhasEn = conferirCampanha(conexao, Idioma::ingles);
    const bool limites = conferirCasosLimite(conexao);
    const bool bancada = conferirMedidorEBancada(conexao);
    const bool oficinaEmIngles = conferirInglesDaOficina(conexao);
    const bool guia = conferirGuia(conexao);
    return falhasPt + falhasEn == 0 && limites && bancada && oficinaEmIngles && guia ? 0 : 1;
}
