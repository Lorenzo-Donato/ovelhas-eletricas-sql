#include "campanha/guia.hpp"
#include "i18n/idioma.hpp"
#include "motor/bancada.hpp"

#include <array>
#include <cstdlib>
#include <iostream>
#include <sstream>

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

int conferirCampanha(const char* conexao, Idioma idioma, bool pesadelo = false) {
    mudarIdioma(idioma);
    Jornada jornada;
    if (pesadelo) {
        jornada.dificuldade = Dificuldade::pesadelo;
        jornada.semente = 314159;
    }
    int falhas = 0;
    for (int sala = 0; sala < totalSalas; ++sala) {
        for (int grau = 0; grau < totalGraus; ++grau) {
            falhas += !conferirSolucao(conexao, jornada, {sala, static_cast<Grau>(grau)});
        }
    }
    for (int sala = totalSalas; sala < totalSalas + totalQueries; ++sala) {
        falhas += !conferirSolucao(conexao, jornada, {sala, Grau::vigilia});
    }
    std::cout << (idioma == Idioma::portugues ? "PT" : "EN") << (pesadelo ? " Nightmare" : "") << ": "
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
    const auto conferir = [&](const FichaSql& ficha, bool exercicio) {
        try {
            const auto missao = ficha.prepararMissao(exercicio);
            Laboratorio lab(conexao, missao);
            const auto exemplo = lab.executar(missao.exemplo);
            if (exemplo.venceu && !exemplo.resultados.empty() && !exemplo.resultados.front().linhas.empty()) {
                return true;
            }
        } catch (const std::exception& erro) {
            std::cerr << erro.what() << '\n';
        }
        std::cerr << "Atividade inválida no Caderno SQL: " << ficha.titulo << '\n';
        return false;
    };
    for (const auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        for (const auto& ficha : fichasSql()) {
            if (!conferir(ficha, false)) {
                return false;
            }
        }
        for (const auto& ficha : fichasDePraticaSql()) {
            if (!conferir(ficha, false) || !conferir(ficha, true)) {
                return false;
            }
        }
    }
    std::cout << fichasSql().size() + fichasDePraticaSql().size() << " valid SQL notebook examples and "
              << fichasDePraticaSql().size() << " valid exercises in each language.\n";
    return true;
}

bool conferirConjuntosDoGuia(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    constexpr auto uniao = "SELECT code FROM radio_a UNION SELECT code FROM radio_b ORDER BY code;";
    constexpr auto uniaoComCopias = "SELECT code FROM radio_a UNION ALL SELECT code FROM radio_b ORDER BY code;";
    constexpr std::array<std::string_view, 4> erros{
        uniaoComCopias,
        uniao,
        "SELECT code FROM radio_a INTERSECT ALL SELECT code FROM radio_b ORDER BY code;",
        "SELECT code FROM closed_signals EXCEPT SELECT code FROM radio_a ORDER BY code;",
    };
    const auto fichas = fichasDePraticaSql();
    for (std::size_t i = 0; i < erros.size(); ++i) {
        const auto missao = fichas[i].prepararMissao(true);
        Laboratorio lab(conexao, missao);
        const auto errado = lab.executar(erros[i]);
        if (errado.venceu || errado.resultados.empty() || !errado.resultados.front().erro.empty()
            || errado.pendencias.empty() || !lab.executar(missao.exemplo).venceu) {
            std::cerr << "A lição deve detectar a operação ou multiplicidade errada: " << fichas[i].titulo << '\n';
            return false;
        }
    }
    return true;
}

bool conferirResultadosCompletos(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    Missao missao;
    missao.consulta = true;
    missao.seed = "CREATE TABLE leituras AS SELECT id FROM generate_series(1, 50) AS s(id);";
    missao.seedAlternativo = "CREATE TABLE leituras AS SELECT id FROM generate_series(101, 150) AS s(id);";
    missao.exemplo = "SELECT id FROM leituras ORDER BY id;";

    for (const bool ordenado : {false, true}) {
        missao.ordemImporta = ordenado;
        Laboratorio lab(conexao, missao);
        const auto mapa = lab.executar("SELECT CASE WHEN id = 50 THEN 49 ELSE id END FROM leituras ORDER BY id;");
        const auto eco = lab.executar("SELECT CASE WHEN id = 150 THEN 149 ELSE id END FROM leituras ORDER BY id;");
        if (mapa.venceu || eco.venceu || mapa.pendencias.empty() || eco.pendencias.empty()) {
            std::cerr << "Linhas acima da 40ª devem ser conferidas no mapa e no eco.\n";
            return false;
        }
        const auto correto = lab.executar(missao.exemplo);
        if (!correto.venceu || correto.resultados.empty() || correto.resultados.front().linhas.size() != 50) {
            std::cerr << "Uma consulta correta deve conservar as 50 linhas e ser aprovada.\n";
            return false;
        }
        const auto reordenado = lab.executar(
            "SELECT id FROM leituras ORDER BY CASE id WHEN 49 THEN 50 WHEN 50 THEN 49 ELSE id END;");
        if (reordenado.venceu == ordenado) {
            std::cerr << "A troca da posição de linhas acima da 40ª só deve reprovar quando a ordem importa.\n";
            return false;
        }
    }
    return true;
}

bool conferirEquivalenciaNumerica(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    Missao missao;
    missao.consulta = true;
    missao.exemplo = "SELECT 1, 1.2, 3.14, -12345678901234567890.1234567890123456789, NULL::numeric;";
    Laboratorio lab(conexao, missao);
    const auto equivalente = lab.executar(
        "SELECT 1.00, 1.20, 3.14000, -12345678901234567890.123456789012345678900, NULL::numeric;");
    if (!equivalente.venceu) {
        std::cerr << "Zeros à direita da parte fracionária não devem alterar a comparação numérica.\n";
        return false;
    }
    const auto diferente = lab.executar(
        "SELECT 1.00, 1.20, 3.14000, -12345678901234567890.1234567890123456788, NULL::numeric;");
    if (diferente.venceu || diferente.pendencias.empty()) {
        std::cerr << "A comparação numérica deve distinguir valores de alta precisão.\n";
        return false;
    }
    return true;
}

bool conferirOrcamentoDeResultados(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    Missao missao;
    missao.consulta = true;
    missao.seed = "CREATE TABLE volume(n integer); INSERT INTO volume VALUES (1);";
    missao.seedAlternativo = "CREATE TABLE volume(n integer); INSERT INTO volume VALUES (1000000);";
    missao.exemplo = "SELECT 1;";
    Laboratorio lab(conexao, missao);
    const auto limitado = [](const Tentativa& tentativa, std::string_view unidade) {
        return !tentativa.venceu && tentativa.resultados.size() == 1
            && tentativa.resultados.front().excedeuLimite && tentativa.resultados.front().linhas.empty()
            && tentativa.resultados.front().erro.find(unidade) != std::string::npos;
    };
    if (!limitado(lab.executar("SELECT 1 FROM generate_series(1, 1000000);"), "25000 linhas")
        || !limitado(lab.executar("SELECT 1 FROM volume, generate_series(1, n);"), "25000 linhas")
        || !limitado(lab.executar("SELECT repeat('x', 65536) FROM generate_series(1, 100);"), "4 MiB")
        || !limitado(lab.executar("SELECT repeat('x', 5 * 1024 * 1024);"), "4 MiB")
        || !lab.executar(missao.exemplo).venceu) {
        std::cerr << "O laboratório deve rejeitar resultados excessivos no mapa e no eco e aceitar o envio seguinte.\n";
        return false;
    }
    const auto erroTardio = lab.executar("SELECT 100 / (n - 1000) FROM generate_series(1, 1000) AS s(n);");
    if (erroTardio.venceu || erroTardio.resultados.size() != 1
        || erroTardio.resultados.front().codigo != "22012" || !erroTardio.resultados.front().linhas.empty()) {
        std::cerr << "Um erro PostgreSQL após linhas parciais deve invalidar todo o resultado.\n";
        return false;
    }
    missao.consulta = false;
    Laboratorio roteiro(conexao, missao);
    const auto lote = roteiro.executar(
        "SELECT generate_series(1, 15000); SELECT generate_series(1, 15000); INSERT INTO volume VALUES (2);");
    if (lote.resultados.size() != 3 || lote.resultados[0].linhas.size() != 15000
        || !lote.resultados[1].excedeuLimite || !lote.resultados[1].linhas.empty()
        || lote.resultados[2].comando != "INSERT 0 1"
        || roteiro.amostra("volume").linhas.size() != 2) {
        std::cerr << "O teto de um roteiro vale para o envio inteiro e preserva a execução dos comandos.\n";
        return false;
    }
    return true;
}

bool conferirProtecoesDoBanco(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    const auto conn = pg::conectar(conexao);
    const auto protecoes = pg::exigir(conn.get(), R"SQL(
        SELECT current_setting('temp_file_limit') = '64MB'
            AND NOT has_parameter_privilege('temp_file_limit', 'SET')
            AND NOT has_schema_privilege('public', 'CREATE')
            AND NOT EXISTS (SELECT FROM pg_roles WHERE rolsuper AND pg_has_role(oid, 'SET'));
    )SQL");
    if (protecoes.linhas != std::vector<Linha>{{"t"}}) {
        std::cerr << "O papel de jogo deve obedecer à cota de arquivos temporários e às permissões do banco.\n";
        return false;
    }
    const auto duas = pg::consultar(conn.get(), "SELECT 1; SELECT 2;");
    if (duas.codigo != "42601" || !duas.linhas.empty()) {
        std::cerr << "A rotina de leitura da libpq deve aceitar apenas uma instrução (" << duas.codigo << ": " << duas.erro << ").\n";
        return false;
    }
    Missao missao;
    missao.consulta = true;
    missao.exemplo = "SELECT true;";
    Laboratorio lab(conexao, missao);
    if (!lab.executar("SELECT current_setting('transaction_read_only') = 'on';").venceu) {
        std::cerr << "O jogador deve consultar os dados dentro de uma transação de leitura.\n";
        return false;
    }
    return true;
}

bool conferirSonhoProcedural(const char* conexao) {
    mudarIdioma(Idioma::portugues);
    const LicaoId id{0, Grau::vigilia};
    const auto dados = dadosProcedurais(id, 314159);
    if (dados.empty() || dados != dadosProcedurais(id, 314159) || dados == dadosProcedurais(id, 314160)) {
        std::cerr << "O gerador deve reproduzir a mesma semente e variar com outra.\n";
        return false;
    }
    Missao missao;
    missao.consulta = true;
    missao.seed = "CREATE TABLE leituras (carga integer); INSERT INTO leituras VALUES (1);";
    missao.seedAlternativo = "CREATE TABLE leituras (carga integer); INSERT INTO leituras VALUES (2);";
    missao.exemplo = "SELECT carga FROM leituras;";
    Laboratorio fixo(conexao, missao);
    Laboratorio pesadelo(conexao, missao, false,
                         "CREATE TABLE leituras (carga integer); INSERT INTO leituras VALUES (3);");
    constexpr auto respostaIncompleta = "SELECT carga FROM leituras WHERE carga < 3;";
    return fixo.executar(respostaIncompleta).venceu && !pesadelo.executar(respostaIncompleta).venceu
        && pesadelo.executar(missao.exemplo).venceu;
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

    // I: derrubar uma tabela do início dispersa o rebanho, sem bloquear o experimento.
    {
        const auto& missao = licao({8, Grau::vigilia});
        Laboratorio lab(conexao, missao);
        const auto tabela = lab.tabelas().front();
        const auto queda = lab.executar("DROP TABLE " + tabela + " CASCADE;");
        if (queda.alertas.empty() || queda.alertas.front().find("O rebanho se dispersou: a tabela " + tabela) != 0
            || queda.alertas.front().find("/reiniciar") == std::string::npos) {
            falhar("Derrubar uma tabela do desafio deve avisar que o rebanho se dispersou.");
        }
        const auto procura = lab.executar("SELECT * FROM " + tabela + ";");
        if (procura.resultados.empty() || procura.resultados.front().sugestao.find("foi derrubada") == std::string::npos
            || !procura.alertas.empty()) {
            falhar("Consultar a tabela derrubada deve lembrar o /reiniciar, sem repetir o aviso do rebanho.");
        }
        const auto conferencia = lab.checar();
        if (conferencia.venceu || conferencia.alertas.empty()
            || conferencia.alertas.front().find("O rebanho se dispersou") != 0) {
            falhar("O /checar deve explicar que falta uma tabela do desafio.");
        }
        lab.executar("BEGIN;");
        lab.executar("CREATE TABLE " + tabela + " (item text, status text);");
        const auto emTransacao = lab.executar("DROP TABLE " + tabela + ";");
        if (emTransacao.alertas.empty() || emTransacao.alertas.front().find("ROLLBACK desfaz") == std::string::npos) {
            falhar("Com a transação aberta, o aviso do rebanho deve lembrar o ROLLBACK.");
        }
        lab.executar("ROLLBACK;");
    }

    // A: uma consulta só lê; um DROP não muda nada, e o jogo diz isso.
    {
        Laboratorio lab(conexao, licao({0, Grau::vigilia}));
        const auto queda = lab.executar("DROP TABLE ovelhas;");
        if (queda.alertas.empty() || queda.alertas.front().find("só de leitura") == std::string::npos) {
            falhar("Um DROP numa missão de consulta deve avisar que o pasto é só de leitura.");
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

bool conferirIsolamentoDeLAurora(const char* conexao) {
    for (const auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        const auto& missao = licao({11, Grau::aurora});
        Laboratorio lab(conexao, missao);
        const auto rodar = [](Laboratorio& laboratorio, std::string_view sql) {
            const auto t = laboratorio.executar(sql);
            for (const auto& r : t.resultados) {
                if (!r.erro.empty()) {
                    std::cerr << "L Aurora · " << sql << '\n' << r.erro << '\n';
                    return false;
                }
            }
            return !t.resultados.empty();
        };

        // O DDL antes do COMMIT não pode disparar a inspeção na transação que o segue.
        if (!rodar(lab, "BEGIN; CREATE TABLE isolamento_teste(id integer); DROP TABLE isolamento_teste; COMMIT; BEGIN;")
            || !rodar(lab, "SET TRANSACTION ISOLATION LEVEL SERIALIZABLE;") || !rodar(lab, "ROLLBACK;")) {
            return false;
        }

        Laboratorio bancada(conexao, missao);
        std::istringstream passos{std::string(missao.exemplo)};
        for (std::string comando; std::getline(passos, comando);) {
            if (!rodar(bancada, comando)) {
                return false;
            }
        }
        if (!bancada.checar().venceu) {
            std::cerr << "L Aurora deve aceitar o roteiro enviado comando a comando.\n";
            return false;
        }
    }
    return true;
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
    const int falhasPesadeloPt = conferirCampanha(conexao, Idioma::portugues, true);
    const int falhasPesadeloEn = conferirCampanha(conexao, Idioma::ingles, true);
    const bool limites = conferirCasosLimite(conexao);
    const bool resultadosCompletos = conferirResultadosCompletos(conexao);
    const bool equivalenciaNumerica = conferirEquivalenciaNumerica(conexao);
    const bool orcamentoDeResultados = conferirOrcamentoDeResultados(conexao);
    const bool protecoesDoBanco = conferirProtecoesDoBanco(conexao);
    const bool sonhoProcedural = conferirSonhoProcedural(conexao);
    const bool bancada = conferirMedidorEBancada(conexao);
    const bool isolamento = conferirIsolamentoDeLAurora(conexao);
    const bool oficinaEmIngles = conferirInglesDaOficina(conexao);
    const bool guia = conferirGuia(conexao);
    const bool conjuntos = conferirConjuntosDoGuia(conexao);
    return falhasPt + falhasEn + falhasPesadeloPt + falhasPesadeloEn == 0
        && limites && resultadosCompletos && equivalenciaNumerica && orcamentoDeResultados
        && protecoesDoBanco && sonhoProcedural && bancada && isolamento && oficinaEmIngles && guia && conjuntos ? 0 : 1;
}
