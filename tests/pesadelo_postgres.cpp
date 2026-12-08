#include "campanha/conteudo.hpp"
#include "campanha/guia.hpp"
#include "i18n/identificadores.hpp"
#include "i18n/idioma.hpp"
#include "motor/bancada.hpp"
#include "sql/linhas.hpp"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>
#include <utility>

namespace {
struct Sonda {
    LicaoId id;
    std::string_view nome;
    std::string_view consulta;
};

constexpr Sonda sondas[] = {
    {{1, Grau::vigilia}, "sem_desempate",
     "SELECT nome, carga FROM ovelhas WHERE carga >= 80 ORDER BY carga DESC LIMIT 2;"},
    {{1, Grau::aurora}, "sem_empates",
     "SELECT nome, carga FROM ovelhas ORDER BY carga DESC, nome LIMIT 2;"},
    {{2, Grau::aurora}, "sem_limpeza",
     "SELECT nome, COALESCE(sonho, 'sem registro') FROM ovelhas;"},
    {{3, Grau::vigilia}, "colunas_invertidas",
     "SELECT s.nome, o.nome FROM ovelhas o JOIN setores s ON s.id = o.setor_id;"},
    {{4, Grau::vigilia}, "so_com_setor",
     "SELECT o.nome, s.nome FROM ovelhas o JOIN setores s ON s.id = o.setor_id;"},
    {{totalSalas + 10, Grau::vigilia}, "sem_horas_vazias",
     "SELECT DATE_TRUNC('hour', l.emitido_em), COUNT(*) FROM leituras l CROSS JOIN plantao p "
     "WHERE l.emitido_em >= DATE_TRUNC('hour', p.agora) - INTERVAL '3 hours' "
     "AND l.emitido_em < DATE_TRUNC('hour', p.agora) GROUP BY 1 ORDER BY 1;"},
};

struct Medida {
    std::size_t menor = std::numeric_limits<std::size_t>::max();
    std::size_t maior = 0;
    std::size_t vazias = 0;
    std::size_t casos = 0;
    std::size_t detectados = 0;
    std::set<std::vector<Linha>> saidas;

    void registrar(const Resultado& resultado) {
        const auto linhas = resultado.linhas.size();
        menor = std::min(menor, linhas);
        maior = std::max(maior, linhas);
        vazias += linhas == 0;
        ++casos;
        auto normalizadas = resultado.linhas;
        std::ranges::sort(normalizadas);
        saidas.insert(std::move(normalizadas));
    }
};

std::string rotulo(LicaoId id) {
    auto nome = rotuloDaSala(id.sala);
    if (!fazParteDeQueries(id.sala)) {
        nome += '-';
        nome += std::to_string(static_cast<int>(id.grau) + 1);
    }
    return nome;
}

void exigir(bool certo, std::string_view erro, LicaoId id, std::uint32_t semente) {
    if (!certo) {
        throw std::runtime_error(rotulo(id) + " seed=" + std::to_string(semente) + ": " + std::string(erro));
    }
}

void testarInvestigacoes(std::string_view conexao) {
    constexpr std::uint32_t semente = 73;
    constexpr std::array salas{'E', 'F', 'N', 'O'};
    const std::array<std::vector<Linha>, salas.size()> linhasEsperadas{{
        {{"OC-102", "CR-103"}, {"OC-104", "CR-103"}},
        {{"Antena", "4"}},
        {{"OC-101", "Oito"}, {"OC-102", "Pixel"}, {"OC-104", "Pixel"}},
        {{"OC-101", "Oito", "Antena"}, {"OC-102", "Pixel", "Antena"}, {"OC-104", "Oito", "Antena"}}
    }};
    for (const auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        for (std::size_t i = 0; i < salas.size(); ++i) {
            const LicaoId id{salas[i] - 'A', Grau::aurora};
            const auto& missao = licao(id);
            exigir(!missao.licao.empty() && !missao.dica.empty() && !missao.dados.empty(),
                   "a investigação precisa oferecer explicação, dica e prévia dos dados no Normal", id, semente);
            for (const auto dificuldade : {Dificuldade::normal, Dificuldade::dificil, Dificuldade::pesadelo}) {
                Jornada j;
                j.dificuldade = dificuldade;
                j.semente = semente;
                BancadaSql bancada(conexao, j, id);
                if (salas[i] == 'E') {
                    const auto semProcedural = "SELECT * FROM (" + std::string(missao.exemplo.substr(0, missao.exemplo.rfind(';')))
                        + ") AS r(caso) WHERE caso IN ('OC-101','OC-102','OC-104','OC-201','OC-202','OC-204');";
                    exigir(bancada.enviar(semProcedural).venceu == (dificuldade != Dificuldade::pesadelo),
                           "o conjunto procedural deve rejeitar uma lista fixa dos incidentes dos dois dossiês", id, semente);
                }
                if (salas[i] == 'O') {
                    std::string fusoErrado(missao.exemplo);
                    constexpr std::string_view zona = "'America/Sao_Paulo'";
                    for (auto pos = fusoErrado.find(zona); pos != std::string::npos; pos = fusoErrado.find(zona, pos)) {
                        fusoErrado.replace(pos, zona.size(), "'UTC'");
                    }
                    exigir(!bancada.enviar(fusoErrado).venceu,
                           "o relógio local do incidente não pode ser interpretado como UTC", id, semente);
                }
                auto tentativa = bancada.enviar(std::string(missao.exemplo));
                exigir(tentativa.venceu && j.resolveu(id), "a consulta de referência deve passar em todos os conjuntos", id, semente);
                auto& linhas = tentativa.resultados.front().linhas;
                exigir(linhas.size() == linhasEsperadas[i].size(), "a resposta deve ter a quantidade correta de pistas", id, semente);
                if (idioma == Idioma::portugues) {
                    std::ranges::sort(linhas);
                    exigir(linhas == linhasEsperadas[i], "o dossiê principal deve distinguir pistas válidas das falsas", id, semente);
                }
            }
        }
    }
    mudarIdioma(Idioma::portugues);
}

void testarRelogios(std::string_view conexao) {
    constexpr std::uint32_t semente = 73;
    constexpr LicaoId agenda{2, Grau::eco};
    constexpr LicaoId patrulha{3, Grau::eco};
    for (const auto idioma : {Idioma::portugues, Idioma::ingles}) {
        mudarIdioma(idioma);
        for (const auto dificuldade : {Dificuldade::normal, Dificuldade::dificil, Dificuldade::pesadelo}) {
            Jornada j;
            j.dificuldade = dificuldade;
            j.semente = semente;
            BancadaSql calendario(conexao, j, agenda);
            exigir(calendario.enviar(std::string(calendario.missao().exemplo)).venceu,
                   "a soma com DATE deve funcionar em todos os conjuntos", agenda, semente);

            BancadaSql prazos(conexao, j, patrulha);
            std::string semLimite(prazos.missao().exemplo);
            semLimite.replace(semLimite.find("<="), 2, "<");
            exigir(!prazos.enviar(semLimite).venceu, "o prazo que vence em NOW() deve entrar", patrulha, semente);
            exigir(prazos.enviar(std::string(prazos.missao().exemplo)).venceu,
                   "o relógio das janelas deve continuar na mesma referência nos três conjuntos", patrulha, semente);
        }

        const auto fichas = fichasDePraticaSql();
        const auto ficha = std::ranges::find_if(fichas, [](const auto& f) { return f.pratica->tecnica == "AT TIME ZONE"; });
        exigir(ficha != fichas.end(), "a ficha de instantes deve estar disponível", patrulha, semente);
        const auto missao = ficha->prepararMissao(true);
        Laboratorio laboratorio(conexao, missao);
        const auto tentativa = laboratorio.executar(missao.exemplo);
        const std::vector<Linha> esperadas{{"R-1", "2142-05-18"}, {"R-3", "2142-05-19"}};
        exigir(tentativa.venceu && tentativa.resultados.front().linhas == esperadas,
               "a ficha deve comparar instantes iguais sem perder os dias locais", patrulha, semente);
    }
    mudarIdioma(Idioma::portugues);
}

std::uint32_t argumento(std::string_view texto) {
    std::uint32_t valor = 0;
    const auto fim = texto.data() + texto.size();
    const auto leitura = std::from_chars(texto.data(), fim, valor);
    if (leitura.ec != std::errc{} || leitura.ptr != fim) {
        throw std::runtime_error("Use teste_pesadelo [jornadas] [índice inicial] [gerador] [--sondas].");
    }
    return valor;
}

bool recriaEsquema(LicaoId id) {
    const bool usaIdentidade = id.sala >= totalSalas && id.sala < totalSalas + totalQueriesOriginais;
    return usaIdentidade || licao(id).dadosProprios != nullptr;
}

auto prepararEsquemas(pg::Conexao& conexao, const std::string& prefixo, const std::vector<LicaoId>& consultas) {
    std::array<std::vector<std::string>, 2> esquemas;
    pg::exigir(conexao, "BEGIN;");
    for (std::size_t lang = 0; lang < esquemas.size(); ++lang) {
        mudarIdioma(lang == 0 ? Idioma::portugues : Idioma::ingles);
        for (std::size_t j = 0; j < consultas.size(); ++j) {
            auto esquema = prefixo;
            esquema += '_';
            esquema += std::to_string(lang * consultas.size() + j);
            if (!recriaEsquema(consultas[j])) {
                pg::exigir(conexao, "CREATE SCHEMA " + esquema + "; SET LOCAL search_path TO "
                           + esquema + ", pg_catalog;" + licao(consultas[j]).seed);
            }
            esquemas[lang].push_back(std::move(esquema));
        }
    }
    return esquemas;
}

void medir(pg::Conexao& conexao, const std::string& esquema, LicaoId id, std::uint32_t semente,
           VersaoProcedural versao, Medida& medida) {
    const auto& missao = licao(id);
    const auto dados = dadosProcedurais(id, semente, versao);
    const auto caminho = "SET LOCAL search_path TO " + esquema + ", pg_catalog;";
    // Sequências avançam mesmo após rollback, e dossiês procedurais substituem o esquema completo.
    const auto seed = recriaEsquema(id) ? "CREATE SCHEMA " + esquema + ";" + caminho + dados
                                       : caminho + dados.substr(missao.seed.size());
    pg::exigir(conexao, "SAVEPOINT sonho;" + seed);
    const auto esperado = pg::consultar(conexao, missao.exemplo);
    exigir(esperado.erro.empty(), esperado.erro, id, semente);
    medida.registrar(esperado);
    if (versao == VersaoProcedural::ajustada) {
        // O Eco A tira repetições: devolve setores, não ovelhas.
        if (id.sala == 0 && id.grau != Grau::eco) {
            exigir(esperado.linhas.size() >= 8 && esperado.linhas.size() <= 18,
                   "as lições de projeção precisam de um rebanho de 8 a 18 ovelhas", id, semente);
        }
        if (id == LicaoId{2, Grau::eco}) {
            const auto semData = std::ranges::count_if(esperado.linhas, [](const Linha& l) { return !l[1]; });
            exigir(semData > 0 && semData < static_cast<long>(esperado.linhas.size()),
                   "a agenda deve misturar revisões marcadas e linhas sem data", id, semente);
        }
        if (id == LicaoId{1, Grau::vigilia}) {
            exigir(esperado.linhas.size() == 2 && esperado.linhas[1][1] == Celula{"94"},
                   "o top 2 deve cortar um empate com carga 94", id, semente);
        }
        if (id == LicaoId{1, Grau::aurora}) {
            exigir(esperado.linhas.size() == 3 && esperado.linhas[1][1] == esperado.linhas[2][1],
                   "a última posição deve deixar duas ovelhas empatadas", id, semente);
        }
        if (id == LicaoId{totalSalas + 10, Grau::vigilia}) {
            exigir(esperado.linhas.size() == 3, "a consulta deve retornar as três horas completas", id, semente);
        }
    }
    const auto sonda = std::ranges::find(sondas, id, &Sonda::id);
    if (sonda != std::end(sondas)) {
        const auto sql = idiomaAtual() == Idioma::ingles ? sqlEmIngles(sonda->consulta) : std::string(sonda->consulta);
        const auto tentativa = pg::consultar(conexao, sql);
        exigir(tentativa.erro.empty(), tentativa.erro, id, semente);
        medida.detectados += !comparar(tentativa, esperado, missao.ordemImporta).empty();
    }
    pg::exigir(conexao, "ROLLBACK TO SAVEPOINT sonho; RELEASE SAVEPOINT sonho;");
}
}

int main(int argc, char** argv) {
    const auto* conexao = std::getenv("OVE_TEST_DB");
    if (!conexao || !*conexao) {
        return 77;
    }
    try {
        const auto quantidade = argc > 1 ? argumento(argv[1]) : 8u;
        const auto inicio = argc > 2 ? argumento(argv[2]) : 0u;
        const auto gerador = argc > 3 ? argumento(argv[3]) : static_cast<unsigned>(VersaoProcedural::ajustada);
        const bool somenteSondas = argc == 5 && std::string_view(argv[4]) == "--sondas";
        if (argc > 5 || (argc == 5 && !somenteSondas) || quantidade == 0
            || quantidade > std::numeric_limits<std::uint32_t>::max() - inicio
            || (gerador != static_cast<unsigned>(VersaoProcedural::inicial)
                && gerador != static_cast<unsigned>(VersaoProcedural::ajustada))) {
            throw std::runtime_error("Intervalo de jornadas inválido.");
        }
        const auto versao = static_cast<VersaoProcedural>(gerador);
        testarInvestigacoes(conexao);
        testarRelogios(conexao);
        std::vector<LicaoId> consultas;
        for (int sala = 0; sala < totalSalas + totalQueries; ++sala) {
            const int graus = fazParteDeQueries(sala) ? 1 : totalGraus;
            for (int grau = 0; grau < graus; ++grau) {
                const LicaoId id{sala, static_cast<Grau>(grau)};
                const bool avaliaBalanceamento = id == LicaoId{0, Grau::vigilia}
                    || (id.sala == totalSalas - 1 && id.grau != Grau::vigilia)
                    || std::ranges::find(sondas, id, &Sonda::id) != std::end(sondas);
                if (licao(id).consulta && (!somenteSondas || avaliaBalanceamento)) {
                    consultas.push_back(id);
                }
            }
        }
        std::vector<Medida> medidas(consultas.size());
        auto auditoria = pg::conectar(conexao);
        // O relógio de jogo continua valendo na BancadaSql, mesmo durante uma auditoria extensa.
        pg::exigir(auditoria, "SET statement_timeout = '15s';");
        const auto prefixo = "auditoria_" + std::to_string(PQbackendPID(auditoria.get()));
        std::array<std::vector<std::string>, 2> esquemas;
        constexpr std::uint32_t tamanhoLote = 16;
        for (std::uint32_t i = inicio; i < inicio + quantidade; ++i) {
            const auto rodada = i - inicio;
            if (rodada % tamanhoLote == 0) {
                // Fechar os lotes permite que o PostgreSQL limpe as alterações no catálogo.
                esquemas = prepararEsquemas(auditoria, prefixo, consultas);
            }
            mudarIdioma(i % 2 == 0 ? Idioma::portugues : Idioma::ingles);
            const std::uint32_t semente = i == 1 ? std::numeric_limits<std::uint32_t>::max() : i * 2654435761u;
            for (std::size_t j = 0; j < consultas.size(); ++j) {
                medir(auditoria, esquemas[i % 2][j], consultas[j], semente, versao, medidas[j]);
            }
            if (!somenteSondas || rodada % 4 == 0) {
                // Confirma o percurso normal do jogo com a semente gravada na jornada.
                Jornada jornada;
                jornada.dificuldade = Dificuldade::pesadelo;
                jornada.semente = semente;
                jornada.versaoProcedural = versao;
                const auto indice = somenteSondas ? i / 4 : i;
                const auto id = consultas[indice % consultas.size()];
                BancadaSql bancada(conexao, jornada, id);
                exigir(bancada.enviar(std::string(bancada.missao().exemplo)).venceu && jornada.resolveu(id),
                       "a bancada regular não registrou a vitória", id, semente);
            }
            if ((rodada + 1) % tamanhoLote == 0 || rodada + 1 == quantidade) {
                pg::exigir(auditoria, "ROLLBACK;");
            }
            if (quantidade >= 64 && (rodada + 1) % 64 == 0) {
                std::cerr << rodada + 1 << '/' << quantidade << " jornadas concluídas (gerador " << gerador << ").\n";
            }
        }
        std::cout << "jornadas=" << quantidade << " consultas_por_jornada=" << consultas.size()
                  << " gerador=" << gerador << '\n'
                  << "licao,casos,minimo,maximo,vazias,saidas_distintas,sonda,detectados\n";
        for (std::size_t i = 0; i < consultas.size(); ++i) {
            const auto& m = medidas[i];
            const auto sonda = std::ranges::find(sondas, consultas[i], &Sonda::id);
            std::cout << rotulo(consultas[i]) << ',' << m.casos << ',' << m.menor << ',' << m.maior << ','
                      << m.vazias << ',' << m.saidas.size() << ','
                      << (sonda == std::end(sondas) ? "-" : sonda->nome) << ',' << m.detectados << '\n';
        }
    } catch (const std::exception& erro) {
        std::cerr << erro.what() << '\n';
        return 1;
    }
}
