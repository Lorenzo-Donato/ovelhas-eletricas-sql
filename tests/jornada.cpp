#include "motor/arquivo.hpp"
#include "motor/conquistas.hpp"
#include "motor/horizonte.hpp"
#include "motor/jornadas.hpp"
#include "motor/pasto_livre.hpp"
#include "campanha/apoteose.hpp"
#include "campanha/catalogo.hpp"
#include "campanha/arte.hpp"
#include "campanha/guia.hpp"
#include "i18n/identificadores.hpp"
#include "i18n/idioma.hpp"
#include "sql/desempenho.hpp"
#include "sql/estrategias.hpp"
#include "sql/etapas.hpp"
#include "sql/linhas.hpp"
#include "nucleo/limites.hpp"
#include "sql/sugestao.hpp"
#include "sql/tokenizacao.hpp"
#include "terminal/completar.hpp"
#include "terminal/resultado.hpp"
#include "terminal/terminal.hpp"

#include <algorithm>
#include <fstream>
#include <string>
#include <vector>

#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>

namespace {
void conferir(bool certo, const char* mensagem) {
    if (!certo) {
        throw std::runtime_error(mensagem);
    }
}

void migrarLegado() {
    std::istringstream legado("ovelhas-1\n4\n-\n");
    const auto j = lerJornada(legado);
    conferir(j.historia() == 4 && j.sinais() == 4, "A migração deve preservar as quatro vitórias.");
    conferir(j.selecao == LicaoId{4, Grau::vigilia}, "O legado deve retomar na primeira sala incompleta.");
    conferir(j.stats({0, Grau::vigilia}).primeiroAcerto == 0, "O legado não tem estatísticas de tentativa.");
    conferir(j.liberada({3, Grau::eco}) && !j.liberada({3, Grau::aurora}), "Os graus devem abrir um de cada vez.");
}

void recusarSaveCorrompido() {
    const auto recusado = [](const std::string& conteudo) {
        std::istringstream entrada(conteudo);
        try {
            lerJornada(entrada);
        } catch (const std::exception&) {
            return true;
        }
        return false;
    };
    conferir(recusado("ovelhas-1\n4\n-\nsobra\n"), "O legado deve rejeitar dados após o fim do save.");
    Jornada j;
    j.bancada({0, Grau::vigilia}).texto = std::string("SELECT 1;\0SELECT 2;", 19);
    std::stringstream arquivo;
    escreverJornada(arquivo, j);
    conferir(recusado(arquivo.str()), "O save deve recusar byte nulo no rascunho SQL.");
    conferir(recusado(arquivo.str().substr(0, 90)), "O save deve recusar uma gravação truncada.");

    auto& rascunho = j.bancada({0, Grau::vigilia});
    rascunho.texto = "SELECT '\"\\\n';";
    rascunho.texto.resize(limiteSql, ' ');
    std::stringstream noLimite;
    escreverJornada(noLimite, j);
    const auto carregado = lerJornada(noLimite);
    conferir(carregado.bancada({0, Grau::vigilia}).texto == rascunho.texto,
             "A leitura limitada deve preservar SQL com aspas, barras e quebras de linha.");
    rascunho.texto += ' ';
    std::stringstream acimaDoLimite;
    escreverJornada(acimaDoLimite, j);
    conferir(recusado(acimaDoLimite.str()), "O campo SQL acima do limite deve ser recusado na leitura.");

    std::istringstream legado("ovelhas-1\n9\n-\n");
    auto concluida = lerJornada(legado);
    const LicaoId reparos{'I' - 'A', Grau::vigilia};
    auto& roteiro = concluida.bancada(reparos).solucaoAprovada;
    roteiro.assign(limiteHistorico, 'x');
    roteiro.append(limiteComandos - 1, '\n');
    std::stringstream maximo;
    escreverJornada(maximo, concluida);
    conferir(lerJornada(maximo).bancada(reparos).solucaoAprovada == roteiro,
             "A solução deve comportar o histórico e todos os separadores.");
    roteiro += 'x';
    std::stringstream excessivo;
    escreverJornada(excessivo, concluida);
    conferir(recusado(excessivo.str()), "O save deve recusar uma solução maior que o roteiro máximo.");
}

void migrarVersaoDois() {
    std::stringstream arquivo;
    arquivo << "ovelhas-2\n17 0 0 1 1\n";
    for (int i = 0; i < totalSalas; ++i) {
        for (int g = 0; g < grausOriginais; ++g) {
            arquivo << "0 0 " << (g == 0 ? 1 : 0) << " 0 0 0\n\"\"\n\"\"\n0\n";
        }
    }
    const auto j = lerJornada(arquivo);
    conferir(j.historia() == totalSalas && j.final == Final::acordar, "O save v2 deve preservar história e final.");
    conferir(j.liberada({totalSalas, Grau::vigilia}) && j.consultasResolvidas() == 0,
             "Um save v2 com a história concluída pode iniciar QUERIES.");
    conferir(j.chefesVencidos() == 0 && j.chefeLiberado(5),
             "O legado deve manter o final e permitir enfrentar os chefes.");
}

void migrarVersaoTres() {
    const LicaoId ultimaAntiga{totalSalas + 7, Grau::vigilia};
    const LicaoId primeiraNova{totalSalas + 8, Grau::vigilia};
    std::stringstream arquivo;
    arquivo << "ovelhas-3\n25 0 0 1 2\n";
    for (int i = 0; i < totalSalas; ++i) {
        for (int g = 0; g < grausOriginais; ++g) {
            arquivo << "0 0 " << (g == 0 ? 1 : 0) << " 0 0 0\n\"\"\n\"\"\n0\n";
        }
    }
    for (int i = 0; i < 8; ++i) {
        arquivo << "3 3 1 3 0 1\n\"\"\n\"SELECT 1;\"\n0\n";
    }
    auto j = lerJornada(arquivo);
    conferir(j.selecao == ultimaAntiga && j.final == Final::escutar && j.consultasResolvidas() == 8,
             "O save v3 deve manter final, seleção e vitórias de QUERIES.");
    conferir(j.stats(ultimaAntiga).primeiroAcerto == 3 && j.bancada(ultimaAntiga).ultimoEnvio == "SELECT 1;",
             "O save v3 deve manter estatísticas e o último SQL enviado.");
    conferir(j.liberada(primeiraNova) && !j.liberada({primeiraNova.sala + 1, Grau::vigilia}),
             "Após Q8, apenas Q9 deve abrir no save migrado.");
    j.stats(primeiraNova).conferir(true);
    j.selecao = primeiraNova;
    std::stringstream regravado;
    escreverJornada(regravado, j);
    const auto reaberto = lerJornada(regravado);
    conferir(regravado.str().starts_with("ovelhas-17\n") && reaberto.selecao == primeiraNova
                 && reaberto.consultasResolvidas() == 9,
             "O save atualizado deve manter sessões da Bancada de Bolso.");
}

void gravarDificuldade() {
    Jornada inicial;
    inicial.dificuldade = Dificuldade::dificil;
    inicial.stats({0, Grau::vigilia}).conferir(true);
    inicial.selecao = {1, Grau::vigilia};
    std::stringstream atual;
    escreverJornada(atual, inicial);
    const auto recuperada = lerJornada(atual);
    conferir(recuperada.dificil() && recuperada.historia() == 1 && recuperada.selecao == inicial.selecao,
             "Retomar uma jornada deve manter seu modo difícil e seu progresso.");

    std::string estatisticas = "2 2 1 2 0 0\n\"\"\n\"\"\n0\n";
    for (int i = 1; i < totalSalas * grausOriginais + totalQueries; ++i) {
        estatisticas += "0 0 0 0 0 0\n\"\"\n\"\"\n0\n";
    }
    std::istringstream legado("ovelhas-4\n1 0 0 0 0\n" + estatisticas);
    const auto migrada = lerJornada(legado);
    conferir(!migrada.dificil() && migrada.historia() == 1 && migrada.selecao == inicial.selecao,
             "Uma jornada v4 deve manter o progresso e migrar para Normal.");
    conferir(migrada.stats({0, Grau::vigilia}).revisarEm == diaAtual(), "A migração deve aproveitar as tentativas erradas.");

    std::istringstream invalido("ovelhas-5\n1 0 0 0 0 2\n" + estatisticas);
    try {
        lerJornada(invalido);
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error("Um modo desconhecido deve invalidar o save.");
}

void gravarPesadeloERevisao() {
    Jornada jornada;
    jornada.dificuldade = Dificuldade::pesadelo;
    jornada.semente = 314159;
    constexpr DiaDeRevisao hoje = 20500;
    const LicaoId primeira{0, Grau::vigilia};
    const LicaoId segunda{1, Grau::vigilia};
    auto& stats = jornada.stats(primeira);
    stats.conferir(false, hoje);
    stats.conferir(true, hoje);
    conferir(stats.revisarEm == hoje + 1, "Um acerto antecipado deve guardar a data da primeira revisão.");
    stats.conferir(true, hoje + 1);
    jornada.stats(segunda).conferir(false, hoje + 1);
    conferir(jornada.revisoes() == std::vector<LicaoId>{segunda, primeira}, "A revisão deve listar os vencimentos em ordem.");

    std::stringstream arquivo;
    escreverJornada(arquivo, jornada);
    auto reaberta = lerJornada(arquivo);
    conferir(reaberta.dificuldade == Dificuldade::pesadelo && reaberta.semente == jornada.semente
             && reaberta.versaoProcedural == VersaoProcedural::ajustada
             && reaberta.revisoes() == jornada.revisoes(), "O save deve preservar a semente e a fila de revisão.");
    const auto atual = arquivo.str().substr(0, arquivo.str().rfind("praticas\n"));
    // O formato atual tem linhas de lobos, coliseu e Jardim antes das estatísticas.
    auto fimCabecalho = atual.find('\n');
    for (int linha = 0; linha < 4; ++linha) {
        fimCabecalho = atual.find('\n', fimCabecalho + 1);
    }
    auto fimCampanha = atual.size();
    for (int linha = 0; linha <= 4 * totalCtf + 1; ++linha) {
        fimCampanha = atual.rfind('\n', fimCampanha - 1);
    }
    const auto dados = atual.substr(fimCabecalho, fimCampanha - fimCabecalho + 1);
    const std::string cabecalhoAntigo = "0 0 0 0 0 2 314159";
    std::istringstream anterior("ovelhas-6\n" + cabecalhoAntigo + dados);
    const auto migrada = lerJornada(anterior);
    conferir(migrada.semente == jornada.semente && migrada.versaoProcedural == VersaoProcedural::inicial,
             "Uma jornada anterior ao ajuste deve abrir com o gerador original.");
    std::istringstream v7("ovelhas-7\n" + cabecalhoAntigo + " 2" + dados);
    conferir(lerJornada(v7).versaoProcedural == VersaoProcedural::ajustada,
             "Uma jornada v7 precisa manter a versão do gerador.");
    auto& retomada = reaberta.stats(primeira);
    conferir(retomada.revisarEm == hoje + 4 && retomada.etapaRevisao == 1, "A primeira revisão deve adiar por três dias.");
    for (const int intervalo : {7, 14, 30}) {
        const auto revisadaEm = retomada.revisarEm;
        retomada.conferir(true, revisadaEm);
        conferir(retomada.revisarEm == revisadaEm + intervalo, "Acertos vencidos devem aumentar o intervalo.");
    }
    retomada.conferir(true, retomada.revisarEm);
    conferir(retomada.revisarEm == 0, "O último acerto deve concluir o ciclo de revisão.");
    retomada.conferir(false, hoje + 60);
    conferir(retomada.revisarEm == hoje + 61 && retomada.etapaRevisao == 0, "Um novo erro deve reiniciar o ciclo.");
}

void liberarERetomarQueries() {
    Jornada j;
    const LicaoId primeira{totalSalas, Grau::vigilia};
    const LicaoId segunda{totalSalas + 1, Grau::vigilia};
    const LicaoId primeiraDeBolso{totalSalas + 8, Grau::vigilia};
    const LicaoId segundaDeBolso{totalSalas + 9, Grau::vigilia};
    for (int i = 0; i < totalSalas - 1; ++i) {
        conferir(j.liberada({i, Grau::vigilia}), "O chefe anterior deve liberar a próxima sala.");
        j.stats({i, Grau::vigilia}).conferir(true);
        if (auto chefe = j.chefeQueBloqueia()) {
            conferir(!j.liberada({i + 1, Grau::vigilia}), "O chefe deve bloquear a entrada no distrito seguinte.");
            j.etapasVencidas[*chefe] = etapasPorChefe[*chefe];
        }
    }
    conferir(!j.liberada(primeira), "QUERIES deve permanecer bloqueada após 17 salas.");
    j.stats({totalSalas - 1, Grau::vigilia}).conferir(true);
    conferir(!j.liberada(primeira) && !j.concluiuVigilia(), "R sozinha não libera QUERIES.");
    j.etapasVencidas.back() = etapasPorChefe.back();
    j.abrigoDoFarol = Abrigo::tunel;
    conferir(j.liberada(primeira) && !j.liberada(segunda)
             && j.liberada(primeiraDeBolso) && !j.liberada(segundaDeBolso),
             "Q1 e Q9 devem abrir em paralelo ao concluir a Vigília.");
    j.stats(primeiraDeBolso).conferir(true);
    conferir(j.liberada(segundaDeBolso) && !j.liberada(segunda), "Cada trilha deve abrir seus próprios desafios.");
    j.stats(primeira).conferir(true);
    j.selecao = segunda;
    j.dentroDeSala = true;
    j.bancada(segunda).texto = "WITH recados_do_turno AS (SELECT titulo FROM recados)";
    std::stringstream arquivo;
    escreverJornada(arquivo, j);
    const auto recuperada = lerJornada(arquivo);
    conferir(recuperada.consultasResolvidas() == 2 && recuperada.selecao == segunda && recuperada.dentroDeSala,
             "O save deve retomar o arquivo na consulta selecionada após uma vitória.");
    conferir(recuperada.bancada(segunda).texto == j.bancada(segunda).texto, "O rascunho de QUERIES deve ser preservado.");
}

void retomarChefe() {
    Jornada j;
    for (int sala = 0; sala < salasPorDistrito; ++sala) {
        j.stats({sala, Grau::vigilia}).conferir(true);
    }
    j.irParaProxima();
    j.dentroDeChefe = 0;
    j.etapasVencidas.front() = 1;
    std::stringstream arquivo;
    escreverJornada(arquivo, j);
    const auto recuperada = lerJornada(arquivo);
    conferir(recuperada.dentroDeChefe == 0 && recuperada.etapasVencidas.front() == 1,
             "O checkpoint deve retomar o segundo objetivo do Pasto.");
    conferir(recuperada.selecao == LicaoId{2, Grau::vigilia} && !recuperada.liberada({3, Grau::vigilia}),
             "O checkpoint parcial não deve abrir o próximo distrito.");

    j.etapasVencidas.front() = etapasPorChefe.front() + 1;
    std::stringstream invalido;
    escreverJornada(invalido, j);
    try {
        lerJornada(invalido);
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error("Uma etapa fora da faixa deve invalidar o save.");
}

void retomarJornada() {
    Jornada j;
    const LicaoId primeira{0, Grau::vigilia};
    const LicaoId segunda{0, Grau::eco};
    conferir(!j.liberada(segunda), "Eco começa bloqueado.");
    j.stats(primeira).conferir(false);
    j.stats(primeira).conferir(true);
    j.stats(primeira).conferir(true);
    conferir(j.liberada(segunda) && j.stats(primeira).primeiroAcerto == 2,
             "Rejogar não pode apagar o primeiro acerto.");
    j.selecao = segunda;
    j.dentroDeSala = true;
    j.viuPrefacio = true;
    j.bancada(segunda).texto = "SELECT 'uma frase\ncom aspas \"internas\"';";
    j.bancada(segunda).comandos = {"BEGIN;", "UPDATE reparos SET status='fila';"};
    std::stringstream arquivo;
    escreverJornada(arquivo, j);
    const auto recuperada = lerJornada(arquivo);
    conferir(recuperada.dentroDeSala && recuperada.selecao == segunda, "Restaurar sala e grau.");
    conferir(recuperada.bancada(segunda).texto == j.bancada(segunda).texto, "Restaurar o SQL de várias linhas.");
    conferir(recuperada.bancada(segunda).comandos == j.bancada(segunda).comandos, "Restaurar o roteiro da bancada.");
    conferir(recuperada.stats(primeira).primeiroAcerto == 2, "Restaurar as estatísticas.");
}
}

void esquemaEmIngles() {
    conferir(sqlEmIngles("SELECT nome, carga FROM ovelhas WHERE sonho IS NULL;")
                 == "SELECT name, charge FROM sheep WHERE dream IS NULL;", "Traduzir tabelas e colunas.");
    conferir(sqlEmIngles("SELECT 'sem setor', 'Log interno' AS \"Preserve os registros\" -- nome\n")
                 == "SELECT 'no sector', 'Internal log' AS \"Preserve os registros\" -- nome\n",
             "Traduzir valores da história e preservar critérios e comentários.");
    conferir(sqlEmIngles("to_regclass('baias') AND x IN ('(capacidade > 0)')")
                 == "to_regclass('pens') AND x IN ('(capacity > 0)')", "Literais que são código mudam.");
    conferir(sqlEmIngles("AS $$ BEGIN RAISE NOTICE '%', NEW.circuito; END; $$ $1")
                 == "AS $$ BEGIN RAISE NOTICE '%', NEW.circuit; END; $$ $1", "Corpos $$ são código.");
    conferir(textoEmIngles("Show each sheep's nome. Use 'sem registro' when sonho is NULL.")
                 == "Show each sheep's name. Use 'no record' when dream is NULL.", "Traduzir o texto corrido.");

    conferir(sqlEmIngles("SELECT '(estado = ''pendente''::text)', 'O sinal das sete', 'farol/lacrado', 'Cobre', 'arbitrary text';")
                 == "SELECT '(state = ''pending''::text)', 'The seven o''clock signal', 'lighthouse/sealed', 'Cobre', 'arbitrary text';",
             "Localizar valores compostos e o texto de predicados, escapando apóstrofos.");
    conferir(passoEmIngles("sino=99") == "bell=99" && passoEmIngles("BEGIN") == "BEGIN",
             "Localizar rótulos do painel sem alterar comandos.");
    conferir(textoEmIngles("Create baias with codigo text and capacidade integer.")
                 == "Create pens with code text and capacity integer.", "Localizar o enunciado das baias.");

    // Cada tabela e coluna citada no modo inglês já deve estar traduzida: traduzir de novo não muda nada.
    mudarIdioma(Idioma::ingles);
    const auto& primeiraJuncao = licao({3, Grau::vigilia});
    for (const auto trecho : {"sheep AS sh", "sectors AS sec", "sh.name", "sec.name"}) {
        conferir(primeiraJuncao.dica.find(trecho) != std::string_view::npos
                 && primeiraJuncao.exemplo.find(trecho) != std::string_view::npos
                 && conversa(3).find(trecho) != std::string_view::npos,
                 "A primeira dica de JOIN, o modelo e a conversa devem apresentar os mesmos aliases em inglês.");
    }
    const auto& janela = licao({14, Grau::vigilia});
    conferir(janela.dica.find("PARTITION BY sec.id ORDER BY sh.charge DESC, sh.name") != std::string_view::npos
             && janela.exemplo.find("PARTITION BY sec.id ORDER BY sh.charge DESC, sh.name") != std::string_view::npos,
             "A dica de janela deve manter os aliases introduzidos na Estação.");
    conferir(sqlEmIngles("SELECT o.nome FROM ovelhas AS o;") == "SELECT o.name FROM sheep AS o;",
             "A tradução comum deve manter os aliases de comandos e rascunhos existentes.");

    std::string problemas;
    const auto exigirIngles = [&](const std::string& onde, std::string_view texto, bool sql) {
        if ((sql ? sqlEmIngles(texto) : textoEmIngles(texto)) != texto) {
            problemas += onde + ": " + std::string(texto.substr(0, 90)) + '\n';
        }
    };
    for (int sala = 0; sala < totalSalas + totalQueries; ++sala) {
        for (int grau = 0; grau < (fazParteDeQueries(sala) ? 1 : totalGraus); ++grau) {
            const auto& m = licao({sala, static_cast<Grau>(grau)});
            const auto onde = rotuloDaSala(sala) + std::to_string(grau + 1);
            for (const auto texto : {m.fala, m.licao, m.objetivo, m.dados, m.dica, m.recompensa}) {
                exigirIngles(onde, texto, false);
            }
            for (const auto texto : {std::string_view(m.seed), std::string_view(m.seedAlternativo), m.exemplo, m.verificacao}) {
                exigirIngles(onde, texto, true);
            }
            for (const auto termo : m.termos) {
                exigirIngles(onde, termo, true);
            }
            for (const auto passo : m.passos) {
                conferir(passoEmIngles(passo) == passo, "Localizar passos de cada missão.");
            }
        }
        if (sala < totalSalas) {
            exigirIngles("conversa " + rotuloDaSala(sala), conversa(sala), false);
        }
    }
    mudarIdioma(Idioma::portugues);
    conferir(licao({3, Grau::vigilia}).exemplo.find("ovelhas AS o") != std::string_view::npos,
             "Os aliases localizados do modelo não alteram a campanha em português.");
    conferir(problemas.empty(), ("Restam nomes em português no modo inglês:\n" + problemas).c_str());
}

void ajudasDeAprendizado() {
    conferir(sqlIncompleto("SELECT nome,") && sqlIncompleto("SELECT nome FROM") && sqlIncompleto("SELECT (1")
             && sqlIncompleto("SELECT 'a") && sqlIncompleto("CREATE FUNCTION f() AS $$ BEGIN")
             && sqlIncompleto("SELECT 1 /* nota"), "Instruções em aberto pedem outra linha.");
    conferir(!sqlIncompleto("SELECT nome FROM ovelhas") && !sqlIncompleto("SELECT nome FROM;")
             && !sqlIncompleto("SELECT 'FROM'") && !sqlIncompleto("SELECT 1 -- WHERE") && !sqlIncompleto("BEGIN"),
             "Instruções completas seguem direto.");
    conferir(esqueleto("SELECT o.nome, COUNT(*) FROM ovelhas AS o WHERE o.sonho = 'chuva' GROUP BY o.nome LIMIT 3;")
                 == "SELECT ___.___, COUNT(*) FROM ___ AS ___ WHERE ___.___ = '___' GROUP BY ___.___ LIMIT 3;",
             "O esqueleto esconde nomes e textos e mantém o formato.");

    const std::vector<std::string> tabelas{"ovelhas", "setores"}, colunas{"nome", "carga", "sonho"};
    conferir(sugerirNome("ERROR:  relation \"ovelha\" does not exist", "42P01", tabelas, colunas) == "Você quis dizer ovelhas?",
             "Sugerir a tabela mais parecida.");
    conferir(sugerirNome("ERROR:  column \"cargo\" does not exist", "42703", tabelas, colunas) == "Você quis dizer carga?",
             "Sugerir a coluna mais parecida.");
    conferir(sugerirNome("ERROR:  column o.nomee does not exist", "42703", tabelas, colunas) == "Você quis dizer nome?",
             "Sugerir a coluna mesmo com apelido.");
    conferir(sugerirNome("ERROR:  column \"setores_id\" does not exist\nHINT:  Perhaps you meant to reference the column \"o.setor_id\".",
                         "42703", tabelas, {"setor_id", "nome"}) == "Você quis dizer setor_id?",
             "Em português, sugerir a coluna mesmo quando o PostgreSQL emite HINT em inglês.");
    const auto etapas = analisarEtapasSql("SELECT setor_id, COUNT(*) FROM ovelhas WHERE acordada GROUP BY setor_id HAVING COUNT(*) >= 2 ORDER BY setor_id LIMIT 5;");
    conferir(etapas.valida() && etapas.fromTrecho == "ovelhas" && etapas.whereTrecho == "acordada"
                 && etapas.groupByTrecho == "setor_id" && etapas.havingTrecho == "COUNT(*) >= 2"
                 && etapas.sqlPreAgrupamento() == "SELECT * FROM ovelhas WHERE acordada LIMIT 6;",
             "analisarEtapasSql deve extrair cláusulas principais e gerar prévia pré-agrupamento.");
    conferir(sugerirNome("ERROR:  relation \"sheep\" does not exist", "42P01", tabelas, colunas)
                 == "No modo português, sheep se chama ovelhas.", "Avisar do nome no outro idioma.");
    conferir(sugerirNome("ERROR:  relation \"zebra\" does not exist", "42P01", tabelas, colunas).empty(),
             "Sem palpite quando nada é parecido.");
    mudarIdioma(Idioma::ingles);
    conferir(sugerirNome("ERROR:  relation \"ovelhas\" does not exist", "42P01", {"sheep"}, {}) == "In English mode, ovelhas is called sheep.",
             "Avisar do nome português no modo inglês.");
    mudarIdioma(Idioma::portugues);

    const auto resultado = [](std::vector<std::string> valores) {
        Resultado r;
        r.colunas = {"nome"};
        r.tipos = {25};
        for (auto& v : valores) {
            r.linhas.push_back({std::move(v)});
        }
        r.total = static_cast<int>(r.linhas.size());
        return r;
    };
    const auto falta = comparar(resultado({"Lã"}), resultado({"Lã", "Neve"}), false);
    conferir(falta.find("Faltam linhas como:") != falta.npos && falta.find("(Neve)") != falta.npos, "Mostrar a linha que falta.");
    const auto sobra = comparar(resultado({"Lã", "Lua"}), resultado({"Lã", "Neve"}), false);
    conferir(sobra.find("(Lua)") != sobra.npos && sobra.find("(Neve)") != sobra.npos, "Mostrar a linha trocada.");
    const auto ordem = comparar(resultado({"Neve", "Lã"}), resultado({"Lã", "Neve"}), true);
    conferir(ordem.find("Na posição 1 veio (Neve); o esperado era (Lã).") != ordem.npos, "Mostrar onde a ordem diverge.");
}

void exercitarTokenizador() {
    conferir(sqlIncompleto("SELECT 1 /* fora /* dentro */")
             && !sqlIncompleto("SELECT 1 /* fora /* dentro */ fim */;"),
             "O prompt deve respeitar comentários de bloco aninhados.");
    conferir(palavras("SELECT 1 /* fora /* dentro */ ; fim */;") == palavras("SELECT 1;")
             && esqueleto("SELECT /* fora /* dentro */ fim */1;") == esqueleto("SELECT 1;"),
             "O tokenizador deve ignorar todo o conteúdo dos comentários aninhados.");
    // standard_conforming_strings = on (padrão) vs off: barra invertida só escapa em '...' quando off (ou em E'...').
    conferir(estadoSql("SELECT 'a\\'b';", true) == EstadoSql::textoAberto
             && !sqlIncompleto("SELECT 'a\\'b';", false)
             && !sqlIncompleto("SELECT E'a\\'b';", true),
             "standard_conforming_strings = off deve permitir escape com barra em literais simples.");
    conferir(palavras("SELECT 'a\\'b' FROM ovelhas;", false) == std::vector<std::string>{"SELECT", "'", "FROM", "OVELHAS", ";"}
             && esqueleto("SELECT 'a\\'b' FROM ovelhas;", false) == "SELECT '___' FROM ___;",
             "Tokenizador e esqueleto devem respeitar standard_conforming_strings = off.");
    const std::vector<TabelaCatalogo> catalogoEscape{{"ovelhas", {"id", "nome"}}};
    conferir(complemento("SELECT 'a\\'b' FROM ovel", Canal::sql, catalogoEscape, false) == "has "
             && complemento("SELECT 'a\\'b' FROM ovel", Canal::sql, catalogoEscape, true).empty(),
             "Autocompletar deve acompanhar standard_conforming_strings ao decidir se o literal fechou.");
    constexpr std::array<std::string_view, 16> trechos{
        "SELECT ", "FROM ", "/*", "*/", "--", "\n", "'", "''", "\"",
        "E'", "\\", "$sinal$", "$$", "(", ";", "Íris 🐑"
    };
    std::mt19937 sorteio(1700);
    for (int caso = 0; caso < 2000; ++caso) {
        std::string entrada;
        const auto quantidade = 1 + sorteio() % 64;
        for (std::size_t i = 0; i < quantidade; ++i) {
            entrada += trechos[sorteio() % trechos.size()];
        }
        conferir(palavras(entrada).size() <= entrada.size() && esqueleto(entrada).size() <= 5 * entrada.size(),
                 "O tokenizador deve lidar com combinações de comentários, aspas e Unicode.");
        (void)sqlIncompleto(entrada);
    }
}

void desenharArte() {
    conferir(rotuloDoTermo("LEFT") == "LEFT JOIN" && rotuloDoTermo("COALESCE") == "COALESCE",
             "Termos conferidos por uma palavra devem aparecer por inteiro.");
    conferir(semMargens("\n  ab\n cd\n\n") == "  ab\n cd" && semMargens("\n\n").empty(),
             "semMargens deve tirar só as quebras de linha das pontas.");
    const auto salto = saltoDaOvelha();
    conferir(salto.size() > 1, "A abertura deve ter mais de um quadro.");
    for (const auto& quadro : salto) {
        conferir(std::ranges::count(quadro, '\n') == std::ranges::count(salto.back(), '\n'),
                 "Todos os quadros de uma animação devem ter a mesma altura.");
    }
    for (int d = 0; d < totalDistritos; ++d) {
        const auto retrato = semMargens(arteDoChefe(d));
        const auto quadros = dissolver(retrato);
        conferir(!retrato.empty() && quadros.front() == std::string(retrato),
                 "O primeiro quadro da dissolução deve ser o retrato inteiro.");
        conferir(quadros.back().find_first_not_of(" \n") == std::string::npos,
                 "O último quadro da dissolução deve estar vazio.");
        conferir(revelar(retrato).back() == std::string(retrato), "A revelação deve terminar no retrato inteiro.");
    }
    conferir(varreduraDoFarol().size() > 1, "O facho do Farol deve ter mais de um quadro.");
}

void fechosProprios() {
    for (const auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        std::vector<std::string_view> vistos;
        for (int sala = 0; sala < inicioCtf + totalCtf; ++sala) {
            for (int grau = 0; grau < (fazParteDeExpansao(sala) ? 1 : totalGraus); ++grau) {
                const auto& r = licao({sala, static_cast<Grau>(grau)}).recompensa;
                conferir(!r.empty(), "Todo desafio precisa de um fecho.");
                conferir(std::ranges::find(vistos, r) == vistos.end(), "Cada desafio deve ter um fecho próprio.");
                vistos.push_back(r);
            }
        }
    }
    mudarIdioma(Idioma::portugues);
}

// Eco e Aurora cobram outra técnica: o cabeçalho não pode repetir o tema da Vigília.
void temasProprios() {
    for (const auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        for (int sala = 0; sala < totalSalas; ++sala) {
            const auto vigilia = licao({sala, Grau::vigilia}).tema;
            std::vector<std::string_view> vistos{vigilia};
            for (int grau = 1; grau < totalGraus; ++grau) {
                const auto tema = licao({sala, static_cast<Grau>(grau)}).tema;
                conferir(!tema.empty() && std::ranges::find(vistos, tema) == vistos.end(),
                         "Cada Eco e Aurora precisa de um tema próprio, diferente da Vigília da sala.");
                vistos.push_back(tema);
            }
        }
    }
    mudarIdioma(Idioma::portugues);
}

void bloquearChefeComLoboSolto() {
    Jornada j;
    j.distritosLegados = 3;
    j.lobosLegados = 2;
    for (int sala = 0; sala < salasParaLobo(2); ++sala) {
        j.stats({sala, Grau::vigilia}).conferir(true);
    }
    conferir(j.chefeLiberado(2) && !j.venceuChefe(2) && !j.loboBloqueiaChefe(2),
             "Um lobo novo não deve bloquear um chefe opcional de um distrito anterior.");
    conferir(j.chefeQueBloqueia() == 3 && j.loboBloqueiaChefe(3),
             "Quando o lobo e o chefe aparecem juntos, a caçada vem primeiro.");
    j.etapasDosLobos[2] = 1;
    conferir(j.loboBloqueiaChefe(3), "Identificar o lobo ainda não libera o chefe.");
    j.etapasDosLobos[2] = etapasPorLobo[2];
    conferir(!j.loboBloqueiaChefe(3), "Prender o lobo libera o confronto.");
}

void cacarLobosEAbrirCtf() {
    Jornada j;
    conferir(!j.loboSolto(), "Nenhum lobo aparece antes da sexta sala.");
    for (int i = 0; i < totalSalas; ++i) {
        j.stats({i, Grau::vigilia}).conferir(true);
        if (auto chefe = j.chefeQueBloqueia()) {
            j.etapasVencidas[*chefe] = etapasPorChefe[*chefe];
        }
        if (i + 1 == salasParaLobo(0) - 1) {
            conferir(!j.loboSolto(), "O primeiro lobo só aparece depois de duas salas além da sexta.");
        }
        if (i + 1 == salasParaLobo(0)) {
            conferir(j.loboSolto() == 0, "Duas salas depois da sexta, o primeiro lobo se infiltra.");
        }
    }
    j.abrigoDoFarol = Abrigo::tunel;
    const LicaoId primeiraCtf{inicioCtf, Grau::vigilia};
    conferir(j.concluiuVigilia() && j.liberada(primeiraCtf), "O CTF abre ao concluir a Vigília.");
    j.stats(primeiraCtf).conferir(true);
    j.etapasDosLobos[0] = etapasPorLobo[0];
    j.dentroDeLobo = 1;
    j.etapasDosLobos[1] = 1;
    std::stringstream arquivo;
    escreverJornada(arquivo, j);
    const auto recuperada = lerJornada(arquivo);
    conferir(recuperada.dentroDeLobo == 1 && recuperada.etapasDosLobos[1] == 1 && recuperada.pegouLobo(0)
                 && recuperada.lobosPegos() == 1 && recuperada.bandeirasResolvidas() == 1,
             "O save deve retomar o lobo em andamento, os lobos pegos e as bandeiras do CTF.");

    std::istringstream legado("ovelhas-1\n11\n-\n");
    const auto antiga = lerJornada(legado);
    conferir(antiga.lobosLegados == 2 && !antiga.loboSolto(),
             "Um save anterior aos lobos não deve ser barrado por lobos que já estariam soltos.");

    Jornada cedo;
    cedo.etapasDosLobos[0] = 1;
    std::stringstream invalido;
    escreverJornada(invalido, cedo);
    try {
        lerJornada(invalido);
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error("Um lobo ainda não liberado deve invalidar o save.");
}

Jornada vigiliaConcluida() {
    Jornada j;
    for (int sala = 0; sala < totalSalas; ++sala) {
        j.stats({sala, Grau::vigilia}).conferir(true);
    }
    j.etapasVencidas = etapasPorChefe;
    j.abrigoDoFarol = Abrigo::crista;
    j.lobosLegados = totalLobos;
    return j;
}

void abrirColiseuEConquistas() {
    Jornada inicio;
    conferir(!inicio.coliseuAberto() && !inicio.grauDoColiseuLiberado(0, 1), "O coliseu só abre depois da Vigília.");
    conferir(conquistasObtidas(inicio) == 0, "Uma jornada nova não tem conquistas.");

    auto j = vigiliaConcluida();
    conferir(j.coliseuAberto() && j.grauDoColiseuLiberado(0, 1) && !j.grauDoColiseuLiberado(0, 2),
             "Depois da Vigília, todo chefe abre no grau I, e o grau II espera a primeira vitória.");
    j.coliseu[0] = 1;
    conferir(!j.grauDoColiseuLiberado(0, 2), "O grau II pede os Ecos do distrito.");
    for (int sala = 0; sala < salasPorDistrito; ++sala) {
        j.stats({sala, Grau::eco}).conferir(true);
    }
    conferir(j.grauDoColiseuLiberado(0, 2) && !j.grauDoColiseuLiberado(1, 2), "Os Ecos do Pasto liberam só o grau II do Pasto.");
    j.coliseu[0] = 2;
    conferir(!j.grauDoColiseuLiberado(0, 3), "O grau III pede as Auroras do distrito.");
    for (int sala = 0; sala < salasPorDistrito; ++sala) {
        j.stats({sala, Grau::aurora}).conferir(true);
    }
    conferir(j.grauDoColiseuLiberado(0, 3) && !j.grauDoColiseuLiberado(0, 4), "As Auroras liberam o grau III, o último.");
    j.coliseu[0] = 3;
    for (int sala = 0; sala < salasPorDistrito; ++sala) {
        j.stats({sala, Grau::faisca}).conferir(true);
        j.stats({sala, Grau::pulso}).conferir(true);
    }

    const auto nome = [](const Jornada& jornada, std::string_view procurado) {
        const auto lista = conquistas(jornada);
        const auto achou = std::ranges::find(lista, procurado, &Conquista::nome);
        conferir(achou != lista.end(), "A conquista deve estar no catálogo.");
        return achou->obtida();
    };
    conferir(nome(j, "Vigília inteira") && nome(j, "Seis chefes") && nome(j, "Distrito luminoso") && nome(j, "Gladiador")
                 && !nome(j, "Campeão do coliseu") && !nome(j, "Ressonância"),
             "As conquistas devem refletir o progresso da jornada.");
    conferir(!nome(j, "Sonho lúcido") && !nome(j, "Sem rede no coliseu"),
             "Uma vitória no coliseu e a Vigília no Normal ainda deixam as novas conquistas fechadas.");
    auto pesadelo = j;
    pesadelo.dificuldade = Dificuldade::pesadelo;
    --pesadelo.etapasVencidas.back();
    conferir(!nome(pesadelo, "Sonho lúcido") && !nome(pesadelo, "Sem rede"),
             "Resolver as 18 salas ainda deixa pendente o chefe do Farol nas duas conquistas.");
    ++pesadelo.etapasVencidas.back();
    conferir(nome(pesadelo, "Sonho lúcido"), "Concluir a Vigília no Pesadelo vale o Sonho lúcido.");
    pesadelo.dificuldade = Dificuldade::dificil;
    conferir(!nome(pesadelo, "Sonho lúcido") && nome(pesadelo, "Sem rede"),
             "Concluir no Difícil vale Sem rede mas reserva Sonho lúcido para o Pesadelo.");
    --pesadelo.etapasVencidas.back();
    conferir(!nome(pesadelo, "Sem rede"), "Sem rede também espera o Farol no Difícil.");
    std::istringstream saveAntigo("ovelhas-1\n18\nescutar\n");
    auto legado = lerJornada(saveAntigo);
    legado.dificuldade = Dificuldade::dificil;
    conferir(nome(legado, "Sem rede") && legado.final == Final::escutar,
             "A conclusão reconhecida num save legado continua valendo.");
    pesadelo.coliseu.fill(2);
    pesadelo.coliseu.front() = 3;
    conferir(nome(pesadelo, "Sem rede no coliseu") && !nome(pesadelo, "Campeão do coliseu"),
             "Vitórias nos graus II e III contam para Sem rede no coliseu.");
    conferir(tituloDoPastor(0) == "Aprendiz" && tituloDoPastor(2) == "Aprendiz"
                 && tituloDoPastor(3) == "Vigia" && tituloDoPastor(6) == "Guia do rebanho"
                 && tituloDoPastor(10) == "Sentinela dos Sonhos" && tituloDoPastor(15) == "Luz do Farol",
             "O título deve acompanhar os cinco patamares de conquistas.");

    std::stringstream arquivo;
    escreverJornada(arquivo, j);
    const auto recuperada = lerJornada(arquivo);
    conferir(recuperada.coliseu == j.coliseu && conquistasObtidas(recuperada) == conquistasObtidas(j),
             "O save deve manter os graus do coliseu, e as conquistas voltam com eles.");

    Jornada cedo;
    cedo.coliseu[2] = 1;
    std::stringstream invalido;
    escreverJornada(invalido, cedo);
    try {
        lerJornada(invalido);
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error("Uma vitória no coliseu antes da Vigília deve invalidar o save.");
}

void conferirTerminalEAutocompletar() {
    mudarIdioma(Idioma::portugues);
    // Largura visual em colunas de terminal (emojis largos = 2, controles/tags = sanitizados).
    conferir(largura("🐑") == 2 && largura("Íris 🐑") == 7,
             "Emojis largos devem ocupar duas colunas no cálculo de alinhamento.");
    conferir(cortar("🐑🐑🐑", 5) == "🐑...",
             "O corte de células largas deve respeitar o orçamento visual de colunas.");
    conferir(limpo("a\x1b\xF3\xA0\x80\x81z") == "a??z",
             "Controles ANSI e caracteres Unicode Tag devem ser neutralizados na saída.");
    conferir(limpo("x\xED\xA0\x80y\xC0\xAFz\x80w")
                 == "x\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBDy\xEF\xBF\xBD\xEF\xBF\xBDz\xEF\xBF\xBDw"
             && limpo("a\rb\tc\nd") == "a\\rb\\tc\\nd"
             && limpo("a\rb\tc\nd", true) == "a\\rb\tc\nd",
             "UTF-8 inválido/surrogates devem virar substituição e controles devem ser escapados conforme multilinha.");
    conferir(cortar("abcdef", 0).empty() && cortar("abcdef", 2) == ".."
             && cortar("abcdef", 3) == "..." && cortar("abcdef", 4) == "a...",
             "cortar deve respeitar limites mínimos sem estourar a largura pedida.");

    // Continuação léxica de expressões binárias e casts incompletos.
    conferir(sqlIncompleto("SELECT 2 *") && sqlIncompleto("SELECT '42':") && sqlIncompleto("SELECT '42'::"),
             "Operadores binários e casts no fim da linha devem manter a instrução aberta.");
    conferir(!sqlIncompleto("SELECT *") && !sqlIncompleto("SELECT o.* FROM ovelhas o"),
             "SELECT * e apelido.* continuam sendo expressões completas.");

    // Autocompletar contextual: preserva o contrato "SEL" -> "ECT " e adiciona catálogo, apelidos e CTEs.
    const std::vector<TabelaCatalogo> catalogo{
        {"ovelhas", {"id", "nome", "carga", "sonho"}},
        {"setores", {"id", "nome", "turno"}},
    };
    conferir(complemento("SEL") == "ECT " && complemento("SEL", Canal::sql, catalogo) == "ECT ",
             "SEL deve completar unicamente para SELECT com espaço final.");
    conferir(complemento("sel", Canal::sql, catalogo) == "ect ",
             "Palavras-chave digitadas em minúsculas devem completar em minúsculas.");
    conferir(complemento("SELECT * FROM ovel", Canal::sql, catalogo) == "has ",
             "Nomes de tabelas da bancada atual devem completar pelo catálogo.");
    conferir(complemento("SELECT nom", Canal::sql, catalogo) == "e ",
             "Colunas repetidas em mais de uma tabela devem contar como um único candidato lógico.");
    conferir(complemento("SELECT * FROM ovelhas AS o WHERE o.so", Canal::sql, catalogo) == "nho ",
             "Apelido explícito com AS deve completar colunas da tabela correspondente.");
    conferir(complemento("SELECT * FROM ovelhas o JOIN setores s ON s.id = o.id WHERE s.tu", Canal::sql, catalogo) == "rno ",
             "Apelidos implícitos em FROM e JOIN devem resolver cada tabela separadamente.");
    conferir(complemento("WITH fortes AS (SELECT id, carga AS potencia FROM ovelhas) SELECT * FROM fortes f WHERE f.pot",
                         Canal::sql, catalogo) == "encia ",
             "CTEs com WITH devem expor seu nome e suas colunas projetadas ao autocompletar.");
    conferir(complemento("SELECT 'SEL", Canal::sql, catalogo).empty()
                 && complemento("SELECT 1 -- SEL", Canal::sql, catalogo).empty(),
             "Não deve completar palavras-chave dentro de literais abertos ou comentários.");
    conferir(complemento("/expa") == "ndir " && complemento("/expl") == "icacao "
                 && complemento("/ma") == "is "
                 && complemento("/gu", Canal::editor) == "ardar "
                 && complemento("/modo v") == "i " && complemento("/entrada ps") == "ql ",
             "Atalhos da sala, do editor e argumentos de modo/entrada devem completar em português.");
    mudarIdioma(Idioma::ingles);
    conferir(complemento("/expa") == "nd " && complemento("/expl") == "anation "
                 && complemento("/mor") == "e "
                 && complemento("/ke", Canal::editor) == "ep " && complemento("/data a") == "ll ",
             "Atalhos da sala e do editor devem completar em inglês.");
    mudarIdioma(Idioma::portugues);

    // Exibição de resultados: distinção entre "" e <NULL>, modo expandido, paginação e cursor de erro ^.
    Terminal terminal(false);
    const auto capturar = [&](auto&& fn) {
        std::ostringstream buffer;
        auto* anterior = std::cout.rdbuf(buffer.rdbuf());
        try {
            fn();
        } catch (...) {
            std::cout.rdbuf(anterior);
            throw;
        }
        std::cout.rdbuf(anterior);
        return buffer.str();
    };

    Resultado grade;
    grade.colunas = {"rotulo", "detalhe"};
    grade.tipos = {25, 25};
    for (int i = 0; i < 15; ++i) {
        grade.linhas.push_back({i == 0 ? Celula{""} : Celula{"item"}, i == 1 ? Celula{std::nullopt} : Celula{"ok"}});
    }
    grade.total = 15;
    grade.duracaoMs = 2.4;

    OpcoesGrade opcoesGrade;
    opcoesGrade.sugerirMais = true;
    const auto saidaGrade = capturar([&] { tabela(terminal, grade, opcoesGrade); });
    conferir(saidaGrade.find("| \"\"") != std::string::npos && saidaGrade.find("| <NULL>") != std::string::npos
                 && saidaGrade.find("15 linhas (prévia · /mais)") != std::string::npos
                 && saidaGrade.find("ms") != std::string::npos,
             "A grade deve distinguir string vazia de NULL, sugerir /mais e exibir a duração.");

    opcoesGrade.deslocamento = 12;
    opcoesGrade.limiteLinhas = 5;
    const auto saidaPagina = capturar([&] { tabela(terminal, grade, opcoesGrade); });
    conferir(saidaPagina.find("15 linhas (13-15)") != std::string::npos,
             "A paginação deve exibir a faixa de linhas atual.");

    OpcoesGrade opcoesVerticais;
    opcoesVerticais.expandido = true;
    opcoesVerticais.limiteLinhas = 2;
    const auto saidaVertical = capturar([&] { tabela(terminal, grade, opcoesVerticais); });
    conferir(saidaVertical.find("-[ Registro 1 ]") != std::string::npos
                 && saidaVertical.find("rotulo  | \"\"") != std::string::npos
                 && saidaVertical.find("detalhe | <NULL>") != std::string::npos,
             "O modo expandido deve alinhar rótulos verticais e preservar \"\" vs <NULL>.");

    Resultado erro;
    erro.erro = "ERROR:  column \"craga\" does not exist";
    erro.codigo = "42703";
    erro.posicaoErro = 8;
    erro.sqlOriginal = "SELECT craga FROM ovelhas;";
    erro.sugestao = "Você quis dizer carga?";
    const auto saidaErroNormal = capturar([&] { tabela(terminal, erro, true); });
    conferir(saidaErroNormal.find("  SELECT craga FROM ovelhas;\n         ^\n") != std::string::npos
                 && saidaErroNormal.find("Você quis dizer carga?") != std::string::npos,
             "No modo Normal, erros com posição devem apontar o token exato com ^.");
    const auto saidaErroDificil = capturar([&] { tabela(terminal, erro, false); });
    conferir(saidaErroDificil.find('^') == std::string::npos
                 && saidaErroDificil.find("Você quis dizer") == std::string::npos,
             "Nos modos Difícil e Pesadelo, o console não deve exibir ajudas extras no erro.");

    Resultado erroEscape;
    erroEscape.erro = "ERROR:  unsafe use of \\' in a string literal";
    erroEscape.codigo = "22P06";
    const auto saidaEscape = capturar([&] { tabela(terminal, erroEscape, true); });
    conferir(saidaEscape.find("standard_conforming_strings") != std::string::npos,
             "SQLSTATE 22P06 deve explicar escape de barra invertida e standard_conforming_strings.");

    Resultado erroTimeout;
    erroTimeout.erro = "ERROR:  canceling statement due to statement timeout";
    erroTimeout.codigo = "57014";
    const auto saidaTimeout = capturar([&] { tabela(terminal, erroTimeout, true); });
    conferir(saidaTimeout.find("statement_timeout") != std::string::npos,
             "SQLSTATE 57014 por tempo limite deve indicar statement_timeout.");

    Resultado erroCancel;
    erroCancel.erro = "ERROR:  canceling statement due to user request";
    erroCancel.codigo = "57014";
    const auto saidaCancel = capturar([&] { tabela(terminal, erroCancel, true); });
    conferir(saidaCancel.find("cancelada pelo usuário") != std::string::npos,
             "SQLSTATE 57014 por cancelamento deve indicar cancelamento pelo usuário.");
}

void matrizDependenciasPedagogicas() {
    enum class TipoDependencia { obrigatoria, descoberta };
    struct Prerequisito {
        std::string_view termo;
        int salaIntroducao;
        TipoDependencia tipo;
    };
    // Técnicas obrigatórias só podem ser exigidas na Vigília a partir da sala que as introduz;
    // técnicas de descoberta/aprofundamento entram em Eco, Aurora ou QUERIES após a base estar firmada.
    constexpr Prerequisito matriz[] = {
        {"WHERE", 1, TipoDependencia::obrigatoria},          // B · Vigília
        {"IS NULL", 2, TipoDependencia::obrigatoria},        // C · Vigília
        {"JOIN", 3, TipoDependencia::obrigatoria},           // D · Vigília
        {"LEFT JOIN", 4, TipoDependencia::obrigatoria},      // E · Vigília
        {"GROUP BY", 5, TipoDependencia::obrigatoria},       // F · Vigília
        {"CREATE TABLE", 6, TipoDependencia::obrigatoria},   // G · Vigília
        {"FOREIGN KEY", 7, TipoDependencia::obrigatoria},    // H · Vigília
        {"INSERT", 8, TipoDependencia::obrigatoria},         // I · Vigília
        {"ON CONFLICT", 9, TipoDependencia::obrigatoria},    // J · Vigília
        {"GRANT", 10, TipoDependencia::obrigatoria},         // K · Vigília
        {"BEGIN", 11, TipoDependencia::obrigatoria},         // L · Vigília
        {"SAVEPOINT", 12, TipoDependencia::obrigatoria},     // M · Vigília
        {"WITH", 13, TipoDependencia::obrigatoria},          // N · Vigília
        {"OVER", 14, TipoDependencia::obrigatoria},          // O · Vigília
        {"CREATE INDEX", 15, TipoDependencia::obrigatoria},  // P · Vigília
        {"WITH RECURSIVE", 17, TipoDependencia::obrigatoria},// R · Vigília
        {"HAVING", 5, TipoDependencia::descoberta},          // F · Eco/Aurora
        {"EXISTS", 4, TipoDependencia::descoberta},          // E · aprofundamento
        {"DISTINCT", 1, TipoDependencia::descoberta},        // B · aprofundamento
    };

    for (const auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        for (int s = 0; s < totalSalas; ++s) {
            for (const auto grau : ordemDosGraus) {
                const auto& m = licao({s, grau});
                conferir(!m.titulo.empty() && !m.licao.empty() && !m.objetivo.empty()
                             && !m.dados.empty() && !m.dica.empty() && !m.exemplo.empty(),
                         "Toda missão da campanha deve trazer título, lição, objetivo, dados, dica e exemplo.");
            }
            const auto& vigilia = licao({s, Grau::vigilia});
            for (const auto& req : matriz) {
                if (req.tipo == TipoDependencia::obrigatoria && s < req.salaIntroducao) {
                    const auto contem = [&](const auto& lista) {
                        return std::ranges::any_of(lista, [&](std::string_view o) { return o == req.termo; });
                    };
                    conferir(!contem(vigilia.termos) && !contem(vigilia.passos),
                             "Uma técnica obrigatória da matriz pedagógica foi exigida antes da sala que a ensina.");
                }
                if (req.tipo == TipoDependencia::descoberta && s < req.salaIntroducao) {
                    const auto contem = [&](const auto& lista) {
                        return std::ranges::any_of(lista, [&](std::string_view o) { return o == req.termo; });
                    };
                    conferir(!contem(vigilia.termos),
                             "Uma técnica de aprofundamento foi cobrada na Vigília antes da sala de fundação.");
                }
            }
        }
        for (int i = totalSalas; i < inicioCtf + totalCtf; ++i) {
            const auto& m = licao({i, Grau::vigilia});
            conferir(!m.titulo.empty() && !m.licao.empty() && !m.objetivo.empty()
                         && !m.dados.empty() && !m.dica.empty() && !m.exemplo.empty(),
                     "Toda missão de QUERIES e CTF deve trazer campos pedagógicos preenchidos.");
        }

        const auto& auroraB = licao({1, Grau::aurora});
        conferir(!auroraB.exemploDidatico.empty() && !auroraB.explicacaoDoModelo.empty()
                     && auroraB.exemploDidatico.find("FETCH FIRST") != std::string::npos,
                 "Aurora B deve possuir exemplo independente de tabela derivada e explicação do modelo.");

        const auto fichas = fichasSql();
        const auto praticas = fichasDePraticaSql();
        conferir(fichas.size() == 9 && praticas.size() == 17 && fichas.size() + praticas.size() == 26,
                 "O Caderno SQL deve oferecer 26 fichas (9 de referência + 17 práticas) nos dois idiomas.");
        const auto conferirFicha = [](const FichaSql& f) {
            conferir(!f.titulo.empty() && !f.ideia.empty() && !f.exemplo.empty(),
                     "Toda ficha do Caderno SQL deve ter título, conceito e exemplo.");
            conferir(f.ideia.find("tabela temporária") == std::string_view::npos
                         && f.ideia.find("temporary table") == std::string_view::npos
                         && f.ideia.find("erro de sintaxe") == std::string_view::npos,
                     "As fichas do Caderno SQL não devem confundir CTE com tabela temporária nem WHERE COUNT(*) com erro de sintaxe.");
        };
        for (const auto& f : fichas) {
            conferirFicha(f);
        }
        for (const auto& pr : praticas) {
            conferirFicha(pr);
            const auto missaoPratica = pr.prepararMissao(true);
            conferir(!pr.objetivo.empty() && !pr.dica.empty()
                         && !missaoPratica.exemplo.empty() && !missaoPratica.seed.empty()
                         && !missaoPratica.seedAlternativo.empty(),
                     "Toda prática do Caderno SQL deve ter objetivo, dica, exemplo e dois conjuntos de dados.");
        }
    }
    mudarIdioma(Idioma::portugues);
}

void desbloquearDevoradorESave() {
    Jornada j;
    for (int s = 0; s < totalSalas; ++s) {
        j.stats({s, Grau::vigilia}).conferir(true);
    }
    for (int d = 0; d < totalDistritos; ++d) {
        j.etapasVencidas[d] = etapasPorChefe[d];
    }
    j.abrigoDoFarol = Abrigo::crista;
    conferir(!j.devoradorLiberado(), "Apenas a Vigília do Farol não deve abrir O Devorador de Milissegundos.");

    for (int s = (totalDistritos - 1) * salasPorDistrito; s < totalSalas; ++s) {
        j.stats({s, Grau::eco}).conferir(true);
        j.stats({s, Grau::aurora}).conferir(true);
    }
    conferir(j.devoradorLiberado(), "Concluir os 3 graus de P, Q e R mais o Deus Astronauta deve abrir o Devorador.");
    j.etapasDoDevoradorVencidas = etapasDoDevorador;
    j.devoradorSemForcaBruta = true;

    std::stringstream salvo;
    escreverJornada(salvo, j);
    auto reaberto = lerJornada(salvo);
    conferir(reaberto.etapasDoDevoradorVencidas == etapasDoDevorador && reaberto.devoradorSemForcaBruta,
             "O save v13 deve preservar o progresso e a vitória limpa contra O Devorador de Milissegundos.");

    const auto lista = conquistas(reaberto);
    const auto achou = [&](std::string_view nome) {
        return std::ranges::any_of(lista, [&](const Conquista& c) { return c.nome == nome && c.obtida(); });
    };
    conferir(achou("Caçador de Milissegundos") && achou("Otimização sem força bruta"),
             "Vencer o Devorador sem força bruta deve conceder ambas as conquistas.");

    // Pastor da Eternidade só deve fechar quando a defesa final de Apoteose também é concluída (3/3).
    reaberto.etapasDeHorizonteVencidas = etapasFundamentaisHorizonte;
    reaberto.etapasDaApoteoseVencidas = etapasSqlApoteose;
    const auto listaParcial = conquistas(reaberto);
    const auto obteveApoteose = [](const std::vector<Conquista>& l) {
        return std::ranges::any_of(l, [](const Conquista& c) {
            return c.nome == "Pastor da Eternidade" && c.obtida();
        });
    };
    conferir(!obteveApoteose(listaParcial),
             "Pastor da Eternidade não deve ser concedida antes da defesa final de Apoteose.");
    reaberto.etapasDaApoteoseVencidas = etapasDaApoteose;
    conferir(obteveApoteose(conquistas(reaberto)),
             "Concluir as 3 etapas de Apoteose (incluindo a defesa) deve conceder Pastor da Eternidade.");

    // As conquistas das trilhas entram no fim: as posições antigas (e os bits salvos) não mudam.
    const auto nomes = conquistas(reaberto);
    conferir(nomes.size() == 25 && nomes[20].nome == "Otimização sem força bruta" && nomes[24].nome == "Além do horizonte",
             "As conquistas novas devem ser acrescentadas depois das 21 antigas.");
    conferir(nomes[24].obtida(), "Concluir as etapas fundamentais do Horizonte deve conceder Além do horizonte.");
}

void conferirPastoLivreEComandos() {
    mudarIdioma(Idioma::portugues);
    conferir(complemento("/lim") == "par " && complemento("/ce") == "na ",
             "Autocompletar deve oferecer /limpar e /cena em português.");
    mudarIdioma(Idioma::ingles);
    conferir(complemento("/cle") == "ar " && complemento("/sce") == "ne ",
             "Autocompletar deve oferecer /clear e /scene em inglês.");
    mudarIdioma(Idioma::portugues);

    conferir(slugDesafioCustom("Ovelhas do Setor 7!") == "ovelhas-do-setor-7",
             "Slug de desafio customizado deve normalizar caracteres e espaços.");
    DesafioCustom d;
    d.titulo = "Rebanho de Teste";
    d.objetivo = "Liste as ovelhas com carga > 10.";
    d.seed = "CREATE TABLE o(id int, carga int);\nINSERT INTO o VALUES (1, 5), (2, 20);";
    d.solucao = "SELECT id\nFROM o\nWHERE carga > 10;";
    d.dica = "Use WHERE.";
    d.ordemImporta = true;

    const auto tmp = std::filesystem::temp_directory_path() / "ovelhas-custom-test-jornada";
    std::error_code ec;
    std::filesystem::remove_all(tmp, ec);
    const auto salvo = salvarDesafioCustom(tmp, d);
    conferir(std::filesystem::exists(salvo), "salvarDesafioCustom deve gravar o arquivo .ovdesafio.");
    const auto lista = carregarDesafiosCustom(tmp);
    conferir(lista.size() == 1 && lista[0].titulo == d.titulo && lista[0].seed == d.seed
                 && lista[0].solucao == d.solucao && lista[0].ordemImporta,
             "carregarDesafiosCustom deve preservar integralmente SQL multilinha e metadados.");
    conferir(removerDesafioCustom(tmp, lista[0].id) && carregarDesafiosCustom(tmp).empty(),
             "removerDesafioCustom deve excluir o arquivo .ovdesafio com segurança.");
    std::filesystem::remove_all(tmp, ec);

    // Diagnósticos de proximidade (colunas trocadas, duplicatas e filtro restritivo/amplo) mantendo correção rígida.
    Resultado esp;
    esp.colunas = {"nome", "carga"};
    esp.tipos = {25, 23};
    esp.linhas = {{"Oito", "90"}, {"Nuvem", "60"}};
    esp.total = 2;

    Resultado trocado;
    trocado.colunas = {"carga", "nome"};
    trocado.tipos = {23, 25};
    trocado.linhas = {{"90", "Oito"}, {"60", "Nuvem"}};
    trocado.total = 2;
    const auto msgTrocado = comparar(trocado, esp, false);
    conferir(msgTrocado.find("ordem das colunas") != std::string::npos,
             "comparar deve detectar colunas com dados certos em ordem trocada.");

    Resultado duplicado = esp;
    duplicado.linhas.push_back({"Oito", "90"});
    duplicado.total = 3;
    const auto msgDup = comparar(duplicado, esp, false);
    conferir(msgDup.find("duplicadas") != std::string::npos && msgDup.find("DISTINCT") != std::string::npos,
             "comparar deve diagnosticar linhas duplicadas mantendo a reprovação rígida.");

    Resultado restritivo = esp;
    restritivo.linhas.pop_back();
    restritivo.total = 1;
    const auto msgRest = comparar(restritivo, esp, false);
    conferir(msgRest.find("restritivo demais") != std::string::npos,
             "comparar deve apontar quando o filtro está restritivo demais.");

    // Analisador de alternativas e trade-offs em PT e EN.
    const auto altAnti = analisarAlternativasSql(
        "SELECT o.nome FROM ovelhas o WHERE NOT EXISTS (SELECT 1 FROM crachas c WHERE c.ovelha_id = o.id);",
        "SELECT o.nome FROM ovelhas o LEFT JOIN crachas c ON c.ovelha_id = o.id WHERE c.ovelha_id IS NULL;",
        true);
    conferir(!altAnti.empty() && altAnti.front().tradeOff.find("NOT IN") != std::string::npos,
             "analisarAlternativasSql deve detalhar o trade-off de anti-junção (NOT EXISTS vs LEFT JOIN vs NOT IN).");
    const auto altBasica = analisarAlternativasSql("SELECT nome FROM ovelhas;", "SELECT nome FROM ovelhas;", true);
    conferir(altBasica.empty(), "analisarAlternativasSql não deve atribuir estratégia artificial quando nenhum padrão conhecido aparece.");
    mudarIdioma(Idioma::ingles);
    const auto altEn = analisarAlternativasSql(
        "WITH cte AS (SELECT id FROM o) SELECT id FROM cte UNION SELECT id FROM p;",
        "SELECT id FROM o UNION ALL SELECT id FROM p;", true);
    conferir(altEn.size() >= 2 && altEn.front().tradeOff.find("Trade-off:") != std::string::npos,
             "analisarAlternativasSql deve gerar alternativas e trade-offs em inglês.");
    mudarIdioma(Idioma::portugues);
}

void conferirCodeFreeze() {
    mudarIdioma(Idioma::portugues);

    // 1. Limite unificado de leitura/escrita (128 KiB) para desafios customizados do Pasto Livre.
    {
        DesafioCustom gigante;
        gigante.titulo = "Grande Demais";
        gigante.objetivo = std::string(limiteArquivoDesafioCustom + 256, 'x');
        gigante.seed = "CREATE TABLE t(id int);";
        gigante.solucao = "SELECT id FROM t;";
        const auto tmp = std::filesystem::temp_directory_path() / "ovelhas-freeze-limit-test";
        std::error_code ec;
        std::filesystem::remove_all(tmp, ec);
        bool rejeitouGravacao = false;
        try {
            (void)salvarDesafioCustom(tmp, gigante);
        } catch (const std::runtime_error&) {
            rejeitouGravacao = true;
        }
        conferir(rejeitouGravacao, "salvarDesafioCustom deve recusar arquivo acima do limite unificado de 128 KiB.");
        std::string brutoGigante = serializarDesafioCustom(gigante);
        bool rejeitouLeitura = false;
        try {
            (void)desserializarDesafioCustom(brutoGigante);
        } catch (const std::runtime_error&) {
            rejeitouLeitura = true;
        }
        conferir(rejeitouLeitura,
                 "desserializarDesafioCustom deve recusar conteúdo acima do limite unificado de 128 KiB.");
        std::filesystem::remove_all(tmp, ec);
    }

    // 2. Recuperação automática de índice corrompido (.ovelhas-save.jornadas/atual).
    {
        const auto tmp = std::filesystem::temp_directory_path() / "ovelhas-freeze-jornadas-test";
        std::error_code ec;
        std::filesystem::remove_all(tmp, ec);
        std::filesystem::create_directories(tmp);
        const auto caminhoBase = tmp / ".ovelhas-save";
        {
            Jornadas init(caminhoBase);
            Jornada j1;
            j1.viuPrefacio = true;
            init.atual().salvar(j1);
            Jornada j2;
            j2.viuPrefacio = true;
            j2.dificuldade = Dificuldade::dificil;
            init.criar(j2);
        }
        const auto pastaJornadas = tmp / ".ovelhas-save.jornadas";
        {
            std::ofstream corrompido(pastaJornadas / "atual", std::ios::trunc);
            corrompido << "lixo-corrompido\n";
        }
        {
            Jornadas recuperada(caminhoBase);
            conferir(recuperada.numero() == 2 && !recuperada.avisoRecuperacao().empty()
                         && std::filesystem::exists(pastaJornadas / "atual.corrompido"),
                     "Jornadas deve recuperar automaticamente um índice atual corrompido sem falhar.");
        }

        // Também recupera quando atual aponta para uma jornada inexistente.
        {
            std::ofstream inexistente(pastaJornadas / "atual", std::ios::trunc);
            inexistente << "999\n";
        }
        {
            Jornadas recuperadaFaltante(caminhoBase);
            conferir(recuperadaFaltante.numero() == 2 && !recuperadaFaltante.avisoRecuperacao().empty(),
                     "Jornadas deve recuperar quando o índice aponta para uma jornada ausente.");
        }

        // Coexistência de jornadas válidas (1, 2) e corrompida mais recente (3.save):
        // deve pular a 3.save corrompida, preservá-la em disco e escolher a 2.save válida.
        {
            std::ofstream corrompida3(pastaJornadas / "3.save", std::ios::trunc);
            corrompida3 << "ovelhas-14\nDADOS TRUNCADOS\n";
            std::ofstream atualRuim(pastaJornadas / "atual", std::ios::trunc);
            atualRuim << "nao-eh-numero\n";
        }
        {
            Jornadas recuperadaMista(caminhoBase);
            conferir(recuperadaMista.numero() == 2 && !recuperadaMista.avisoRecuperacao().empty()
                         && std::filesystem::exists(pastaJornadas / "3.save")
                         && std::filesystem::exists(pastaJornadas / "atual.corrompido-2"),
                     "Recuperação deve ignorar jornada candidata corrompida, preservá-la e selecionar a válida mais recente.");
        }
        std::filesystem::remove_all(tmp, ec);
    }

    // 3. Persistência do idioma de cada bancada em ovelhas-14 e compatibilidade com ovelhas-13.
    {
        Jornada j;
        const LicaoId reparos{8, Grau::vigilia};
        const LicaoId painel{11, Grau::vigilia};
        j.bancada(reparos).idioma = IdiomaBancada::ingles;
        j.bancada(reparos).comandos = {"INSERT INTO repairs VALUES ('extra', 'pasto');"};
        j.bancada(painel).idioma = IdiomaBancada::portugues;
        j.bancada(painel).comandos = {"UPDATE painel SET carga = 12 WHERE circuito = 'sino';"};

        std::stringstream ss;
        escreverJornada(ss, j);
        conferir(ss.str().starts_with("ovelhas-17\n"), "O formato atual de save deve ser ovelhas-17.");
        const auto reaberta = lerJornada(ss);
        conferir(reaberta.bancada(reparos).idioma == IdiomaBancada::ingles
                     && reaberta.bancada(painel).idioma == IdiomaBancada::portugues
                     && reaberta.bancada({0, Grau::vigilia}).idioma == IdiomaBancada::legado,
                 "ovelhas-17 deve preservar o idioma de cada bancada individualmente.");

        auto v16 = ss.str().substr(0, ss.str().rfind("solucoes "));
        v16.replace(0, std::string_view("ovelhas-17").size(), "ovelhas-16");
        std::istringstream entradaV16(v16);
        const auto migradaV16 = lerJornada(entradaV16);
        conferir(migradaV16.bancada(reparos).idioma == IdiomaBancada::ingles
                     && migradaV16.bancada({0, Grau::vigilia}).solucaoAprovada.empty(),
                 "Saves ovelhas-16 devem abrir normalmente com solucaoAprovada vazia.");

        auto v15 = v16.substr(0, v16.rfind("exploracao "));
        v15.replace(0, std::string_view("ovelhas-16").size(), "ovelhas-15");
        std::istringstream entradaV15(v15);
        const auto migradaV15 = lerJornada(entradaV15);
        conferir(migradaV15.bancada(reparos).idioma == IdiomaBancada::ingles
                     && migradaV15.segredosDescobertos() == 0 && migradaV15.perfilInicial == 0,
                 "Saves ovelhas-15 devem abrir normalmente com exploração zerada.");

        auto antigo = v15.substr(0, v15.rfind("praticas\n"));
        antigo.replace(0, std::string_view("ovelhas-15").size(), "ovelhas-14");
        std::istringstream entradaV14(antigo);
        const auto migradaV14 = lerJornada(entradaV14);
        conferir(migradaV14.bancada(reparos).idioma == IdiomaBancada::ingles
                     && migradaV14.bancada(reparos).comandos == j.bancada(reparos).comandos
                     && migradaV14.bancada({8, Grau::pulso}).vazio(),
                 "O save v14 conserva os rascunhos e deixa os novos graus vazios.");

        // Remove a linha final `idiomas ...` e rebaixa o cabeçalho para ovelhas-13.
        std::string v13 = antigo;
        v13.replace(0, std::string_view("ovelhas-14").size(), "ovelhas-13");
        const auto posIdiomas = v13.rfind("idiomas ");
        conferir(posIdiomas != std::string::npos, "ovelhas-14 deve gravar a linha final de idiomas.");
        v13.erase(posIdiomas);
        std::istringstream entradaV13(v13);
        const auto migradaV13 = lerJornada(entradaV13);
        conferir(migradaV13.bancada(reparos).idioma == IdiomaBancada::legado
                     && migradaV13.bancada(reparos).comandos == j.bancada(reparos).comandos,
                 "Saves ovelhas-13 devem abrir normalmente com idiomaBancada=legado.");
    }
}

void conferirResumosDeSaves() {
    const auto base = std::filesystem::temp_directory_path() / "ovelhas-teste-resumos-v4";
    std::error_code ec;
    std::filesystem::remove_all(base, ec);
    std::filesystem::create_directories(base);
    {
        Jornadas saves(base / "jornada");
        Jornada primeira;
        primeira.stats({0, Grau::faisca}).conferir(true);
        saves.criar(primeira);
        Jornada segunda;
        segunda.dificuldade = Dificuldade::dificil;
        saves.criar(segunda);
        const auto lista = saves.resumos();
        conferir(lista.size() == 2 && lista[0].numero == 1 && lista[0].valida && !lista[0].ativa
                     && lista[0].sinais == 1 && !lista[0].ultimaSessao.empty()
                     && lista[1].numero == 2 && lista[1].valida && lista[1].ativa
                     && lista[1].dificuldade == Dificuldade::dificil && !lista[1].ultimaSessao.empty(),
                 "Jornadas::resumos() deve retornar progresso, dificuldade, status ativo e última sessão.");
    }
    std::filesystem::remove_all(base, ec);
}

void conferirAnalisadorEtapas() {
    mudarIdioma(Idioma::portugues);
    // 1. IS DISTINCT FROM e IS NOT DISTINCT FROM não podem quebrar a cláusula FROM.
    {
        const auto e = analisarEtapasSql(
            "SELECT nome, sonho IS DISTINCT FROM 'chuva' FROM ovelhas WHERE setor_id IS NOT DISTINCT FROM 1;");
        conferir(e.valida() && e.podePrever() && e.fromTrecho == "ovelhas"
                     && e.whereTrecho == "setor_id IS NOT DISTINCT FROM 1",
                 "/etapas deve diferenciar IS [NOT] DISTINCT FROM da cláusula FROM.");
    }
    // 2. UNION / UNION ALL / INTERSECT / EXCEPT devem ser detectados sem corromper o ramo 1 nem prever errado.
    {
        const auto e = analisarEtapasSql(
            "SELECT nome FROM ovelhas WHERE carga > 80 UNION ALL SELECT nome FROM ovelhas WHERE acordada ORDER BY nome LIMIT 3;");
        conferir(e.valida() && !e.podePrever() && e.operacaoConjunto == "UNION ALL" && e.ramosConjunto == 2
                     && e.fromTrecho == "ovelhas" && e.whereTrecho == "carga > 80"
                     && e.orderByTrecho == "nome" && e.limitTrecho == "3",
                 "/etapas deve separar corretamente consultas com UNION ALL e preservar ORDER BY/LIMIT finais.");
    }
    {
        const auto e = analisarEtapasSql("SELECT id FROM a EXCEPT SELECT id FROM b INTERSECT SELECT id FROM c;");
        conferir(e.valida() && !e.podePrever() && e.ramosConjunto == 3
                     && e.operacaoConjunto.find("EXCEPT") != std::string::npos
                     && e.operacaoConjunto.find("INTERSECT") != std::string::npos,
                 "/etapas deve reconhecer EXCEPT e INTERSECT.");
    }
    // 3. WITH RECURSIVE, DISTINCT ON, OVER, CASE, OFFSET, FETCH, comentários e dollar-quoted strings.
    {
        const auto e = analisarEtapasSql(
            "WITH RECURSIVE r(n) AS (VALUES (1) UNION ALL SELECT n+1 FROM r WHERE n<3) "
            "SELECT DISTINCT ON (n) n, CASE WHEN n IS DISTINCT FROM 2 THEN $$FROM WHERE$$ ELSE $tag$SELECT$tag$ END, "
            "ROW_NUMBER() OVER (ORDER BY n) /* comentario /* aninhado */ FROM fake */ "
            "FROM r WHERE n > 0 ORDER BY n OFFSET 1 FETCH FIRST 2 ROWS WITH TIES;");
        conferir(e.valida() && e.cteRecursiva && !e.withPrefixo.empty() && e.temDistinct
                     && e.distinctOnTrecho == "n" && e.temJanela && e.fromTrecho == "r"
                     && e.whereTrecho == "n > 0" && e.offsetTrecho == "1"
                     && e.limitTrecho.find("WITH TIES") != std::string::npos,
                 "/etapas deve lidar com WITH RECURSIVE, DISTINCT ON, CASE, OVER, dollar-quotes, comentários e OFFSET/FETCH.");
    }
    // 4. SUBSTRING(... FROM ...) e identificadores delimitados "from" não quebram a análise.
    {
        const auto e = analisarEtapasSql(
            "SELECT SUBSTRING(codigo FROM 1 FOR 2), \"from\" FROM pecas WHERE codigo <> 'FROM WHERE';");
        conferir(e.valida() && e.fromTrecho == "pecas" && e.whereTrecho == "codigo <> 'FROM WHERE'",
                 "/etapas deve ignorar FROM dentro de parênteses, literais e identificadores delimitados.");
    }
    // 5. Limitações honestas para não-SELECT, múltiplos comandos e parênteses abertos.
    conferir(!analisarEtapasSql("UPDATE ovelhas SET carga = 10;").valida()
                 && !analisarEtapasSql("UPDATE ovelhas SET carga = 10;").limitacao.empty(),
             "/etapas deve informar limitação para instruções DML.");
    conferir(!analisarEtapasSql("SELECT 1; SELECT 2;").valida(),
             "/etapas deve recusar múltiplas instruções.");
    conferir(!analisarEtapasSql("SELECT (1 + 2 FROM ovelhas").valida(),
             "/etapas deve recusar parênteses desbalanceados.");
}

void conferirExplicacaoPersonalizada() {
    mudarIdioma(Idioma::portugues);
    const auto alt = explicarSolucaoJogador(
        "SELECT id FROM ovelhas WHERE carga >= 40 AND carga <= 80;",
        "SELECT id FROM ovelhas WHERE carga BETWEEN 40 AND 80;", true, true);
    conferir(alt.resumo.find("alternativa") != std::string::npos && !alt.operacoes.empty() && !alt.destaques.empty(),
             "Explicação pós-vitória deve valorizar estratégias alternativas equivalentes.");
    const auto sub = explicarSolucaoJogador(
        "SELECT codigo FROM pecas WHERE fornecedor_id IN (SELECT id FROM fornecedores WHERE nome = 'Lume');",
        "SELECT p.codigo FROM pecas p JOIN fornecedores f ON f.id=p.fornecedor_id WHERE f.nome='Lume';", true, true);
    conferir(!sub.destaques.empty(), "Explicação deve reconhecer alternativa IN/EXISTS no lugar de JOIN.");
    mudarIdioma(Idioma::ingles);
    const auto en = explicarSolucaoJogador(
        "SELECT name FROM sheep WHERE dream IS NULL;",
        "SELECT name FROM sheep WHERE dream IS NULL;", true, true);
    conferir(!en.resumo.empty() && !en.destaques.empty(), "Post-victory explanation must work in English too.");
    mudarIdioma(Idioma::portugues);
}

void conferirSaveV16EExploracao() {
    Jornada j;
    j.perfilInicial = 2;
    j.concluiuPrologo = true;
    conferir(j.registrarContrato(0) && !j.registrarContrato(0),
             "Repetir um contrato já concluído não deve duplicar recompensa.");
    conferir(j.registrarContrato(3) && j.segredosDescobertos() == 2 && j.concluiuContrato(0) && j.concluiuContrato(3),
             "Jornada deve registrar contratos individualmente e contar segredos.");
    j.stats({0, Grau::vigilia}).conferir(true);
    j.bancada({0, Grau::vigilia}).ultimoEnvio = "SELECT nome FROM ovelhas;";
    j.bancada({0, Grau::vigilia}).solucaoAprovada = "SELECT o.nome, o.carga FROM ovelhas o;";
    std::stringstream ss;
    escreverJornada(ss, j);
    const auto reaberta = lerJornada(ss);
    conferir(reaberta.perfilInicial == 2 && reaberta.concluiuPrologo
                 && reaberta.segredosDescobertos() == 2
                 && reaberta.concluiuContrato(0) && reaberta.concluiuContrato(3) && !reaberta.concluiuContrato(1)
                 && reaberta.bancada({0, Grau::vigilia}).ultimoEnvio == "SELECT nome FROM ovelhas;"
                 && reaberta.bancada({0, Grau::vigilia}).solucaoAprovada == "SELECT o.nome, o.carga FROM ovelhas o;",
             "Save ovelhas-17 deve persistir exploração e manter solucaoAprovada separada de ultimoEnvio.");
    // Corrupção no bloco exploracao deve ser rejeitada.
    auto corrompido = ss.str();
    const auto pos = corrompido.rfind("exploracao ");
    conferir(pos != std::string::npos, "ovelhas-17 deve gravar o bloco exploracao.");
    corrompido.replace(pos, std::string::npos, "exploracao 9 1 0 0 0 0 0 0\nsolucoes 0\n");
    std::istringstream ruim(corrompido);
    bool falhou = false;
    try {
        (void)lerJornada(ruim);
    } catch (const std::runtime_error&) {
        falhou = true;
    }
    conferir(falhou, "Save ovelhas-17 com perfilInicial fora de 0..3 deve ser rejeitado.");
    // Corrupção no bloco solucoes (solucaoAprovada em sala não resolvida) deve ser rejeitada.
    auto solCorrompida = ss.str();
    const auto posSol = solCorrompida.rfind("solucoes ");
    conferir(posSol != std::string::npos, "ovelhas-17 deve gravar o bloco solucoes.");
    solCorrompida.replace(posSol, std::string::npos, "solucoes 1\n1 0 \"SELECT 1;\"\n");
    std::istringstream ruimSol(solCorrompida);
    bool falhouSol = false;
    try {
        (void)lerJornada(ruimSol);
    } catch (const std::runtime_error&) {
        falhouSol = true;
    }
    conferir(falhouSol, "Save ovelhas-17 não pode aceitar solucaoAprovada para missão ainda não vencida.");
}

int main() {
    try {
        fechosProprios();
        desenharArte();
        ajudasDeAprendizado();
        matrizDependenciasPedagogicas();
        desbloquearDevoradorESave();
        conferirPastoLivreEComandos();
        conferirCodeFreeze();
        conferirResumosDeSaves();
        conferirAnalisadorEtapas();
        conferirExplicacaoPersonalizada();
        conferirSaveV16EExploracao();
        exercitarTokenizador();
        esquemaEmIngles();
        migrarLegado();
        recusarSaveCorrompido();
        retomarJornada();
        migrarVersaoDois();
        migrarVersaoTres();
        gravarDificuldade();
        gravarPesadeloERevisao();
        retomarChefe();
        liberarERetomarQueries();
        bloquearChefeComLoboSolto();
        cacarLobosEAbrirCtf();
        temasProprios();
        abrirColiseuEConquistas();
        conferirTerminalEAutocompletar();
    } catch (const std::exception& erro) {
        std::cerr << erro.what() << '\n';
        return 1;
    }
}
