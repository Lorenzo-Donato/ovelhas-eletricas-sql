#include "campanha/chefes.hpp"
#include "campanha/lobos.hpp"
#include "i18n/idioma.hpp"
#include "sql/laboratorio.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace {
void conferir(bool certo, std::string_view recado) {
    if (!certo) {
        throw std::runtime_error(std::string(recado));
    }
}

// Confere um objetivo de encontro: o estado inicial falha, a solução de referência passa
// nos conjuntos principal, alternativo e (nas consultas) procedural.
Tentativa validarObjetivo(std::string_view banco, const Missao& missao, const std::string& sonho, std::string_view modelo) {
    Laboratorio lab(banco, missao, true, missao.consulta ? sonho : std::string{});
    if (missao.consulta) {
        conferir(!lab.executar("SELECT NULL;").venceu, "Uma resposta sem os dados não deve passar.");
    } else {
        conferir(!lab.checar().venceu, "O estado inicial não deve passar no objetivo.");
    }
    auto t = lab.executar(modelo);
    for (const auto& r : t.resultados) {
        conferir(r.erro.empty(), r.erro);
    }
    if (!missao.consulta) {
        conferir(!t.venceu, "Uma alteração deve ser validada pelo /checar.");
        t = lab.checar();
    }
    for (const auto& pendencia : t.pendencias) {
        std::cerr << missao.titulo << " · " << pendencia << '\n';
    }
    conferir(t.venceu, missao.titulo);
    if (missao.consulta) {
        conferir(!t.resultados.front().linhas.empty(), "Cada objetivo precisa ter alvos no mapa.");
    }
    return t;
}

void validar(std::string_view banco, int indice, int etapa, Abrigo abrigo, std::uint32_t semente) {
    const auto missao = prepararEtapaChefe(indice, etapa, abrigo);
    const auto modelo = indice == totalDistritos - 1 && etapa == 0 && abrigo == Abrigo::tunel
        ? texto("UPDATE controle_abrigo SET rota='tunel' WHERE id=1; CREATE INDEX ON tendoes (peca) WHERE controlavel;",
                "UPDATE shelter_control SET plan='tunnel' WHERE id=1; CREATE INDEX ON tendons (part) WHERE controllable;") : missao.exemplo;
    validarObjetivo(banco, missao, dadosProceduraisChefe(indice, etapa, abrigo, semente), modelo);
}

// Cada lobo: as etapas passam com a solução de referência, e a acusação aponta
// exatamente o id que o tabuleiro desmascara no fim.
void validarLobos(std::string_view banco) {
    for (int lobo = 0; lobo < totalLobos; ++lobo) {
        conferir(loboDoRebanho(lobo).etapas.size() == static_cast<std::size_t>(etapasPorLobo[lobo]),
                 "O tamanho de cada lobo deve corresponder ao formato do save.");
        for (int etapa = 0; etapa < etapasPorLobo[lobo]; ++etapa) {
            for (const std::uint32_t semente : {3U, 41U, 2026U}) {
                const auto missao = prepararEtapaLobo(lobo, etapa);
                validarObjetivo(banco, missao, dadosProceduraisLobo(lobo, etapa, semente), missao.exemplo);
            }
        }
        // A última consulta grava o suspeito; o id dela é o que o tabuleiro revela.
        int ultimaConsulta = 0;
        for (int etapa = 0; etapa < etapasPorLobo[lobo]; ++etapa) {
            if (prepararEtapaLobo(lobo, etapa).consulta) {
                ultimaConsulta = etapa;
            }
        }
        const auto acusacao = prepararEtapaLobo(lobo, ultimaConsulta);
        Laboratorio lab(banco, acusacao);
        const auto resposta = lab.executar(acusacao.exemplo);
        const auto& linhas = resposta.resultados.front().linhas;
        conferir(std::ranges::any_of(linhas, [&](const Linha& l) {
            return std::ranges::find(l, Celula{std::to_string(idDoLobo(lobo))}) != l.end();
        }), "A acusação de cada lobo deve apontar o id revelado no tabuleiro.");
    }
}

void conferirConsequencias(std::string_view banco) {
    const auto pasto = prepararEtapaChefe(0, 1);
    Laboratorio guia(banco, pasto);
    conferir(guia.amostra("quarantine").linhas == std::vector<Linha>{{"2"}},
             "A lista de quarentena deve vir do primeiro objetivo.");
    const auto crachas = guia.amostra("badges");
    conferir(crachas.linhas.size() == 4 && std::ranges::none_of(crachas.linhas, [](const auto& linha) {
        return linha[0] == Celula{"2"};
    }), "Um crachá em quarentena não pode guiar o rebanho.");

    const auto ponte = prepararEtapaChefe(4, 3);
    Laboratorio fila(banco, ponte);
    conferir(fila.amostra("crossing_queue").linhas.size() == 3,
             "A última travessia precisa excluir a primeira turma.");

    const auto crista = prepararEtapaChefe(5, 4, Abrigo::crista);
    const auto tunel = prepararEtapaChefe(5, 4, Abrigo::tunel);
    Laboratorio ladoCrista(banco, crista);
    Laboratorio ladoTunel(banco, tunel);
    conferir(ladoCrista.amostra("signal_ports").linhas == std::vector<Linha>{{"arc-ridge"}}
             && ladoTunel.amostra("signal_ports").linhas == std::vector<Linha>{{"beam-1-tunnel"}},
             "A rota de abrigo deve mudar a porta que inicia a consulta final.");
    const auto retornoCrista = ladoCrista.executar(crista.exemplo);
    const auto retornoTunel = ladoTunel.executar(tunel.exemplo);
    conferir(std::ranges::find(retornoCrista.resultados.front().linhas, Linha{"ridge-beacon"})
                 != retornoCrista.resultados.front().linhas.end()
             && std::ranges::find(retornoTunel.resultados.front().linhas, Linha{"tunnel-beacon"})
                 != retornoTunel.resultados.front().linhas.end(),
             "O sinal deve alcançar o transmissor do abrigo escolhido.");
}

void conferirEsquemaEmPortugues(std::string_view banco) {
    mudarIdioma(Idioma::portugues);
    const auto pasto = prepararEtapaChefe(0, 0);
    Laboratorio lab(banco, pasto);
    const auto crachas = lab.amostra("crachas");
    conferir(crachas.colunas == std::vector<std::string>{"id", "etiqueta", "carga"}
             && !crachas.linhas.empty() && crachas.linhas.front()[1] == Celula{"cobre"},
             "O Pasto deve usar nomes e dados em português.");
    conferir(pasto.dados == "crachas(id, etiqueta, carga)"
             && lab.executar("SELECT id FROM crachas WHERE etiqueta IS NULL;").venceu,
             "O enunciado e a validação devem usar o mesmo esquema em português.");

    const auto m = prepararEtapaChefe(5, 4, Abrigo::tunel);
    Laboratorio farol(banco, m);
    conferir(farol.amostra("portas_sinal").linhas == std::vector<Linha>{{"feixe-1-tunel"}},
             "A rota persistida do Farol precisa reconstruir o mesmo percurso em português.");
}

void conferirTerceiroConjunto(std::string_view banco) {
    const auto m = prepararEtapaChefe(5, 4, Abrigo::crista);
    const auto sonho = dadosProceduraisChefe(5, 4, Abrigo::crista, 99);
    Laboratorio lab(banco, m, true, sonho);
    // A primeira e a segunda bancada só têm os relés 1 e 2. O sonho usa outro relé.
    std::string consulta(m.exemplo);
    consulta.insert(consulta.size() - 1, " WHERE point NOT LIKE 'relay-%' OR point IN ('relay-1','relay-2')");
    const auto parcial = lab.executar(consulta);
    conferir(!parcial.venceu && !parcial.pendencias.empty()
             && parcial.pendencias.front().find("procedural") != std::string::npos,
             "Uma solução que funciona só nos dois mapas fixos deve falhar no Pesadelo.");
}
}

int main() {
    const auto* banco = std::getenv("OVE_TEST_DB");
    if (!banco || !*banco) {
        std::cout << "OVE_TEST_DB deve apontar para um banco descartável preparado por bootstrap.sql.\n";
        return 77;
    }
    try {
        for (auto idioma : {Idioma::portugues, Idioma::ingles}) {
            mudarIdioma(idioma);
            for (int indice = 0; indice < totalDistritos; ++indice) {
                const auto& etapas = chefeDoDistrito(indice).etapas;
                conferir(etapas.size() == static_cast<std::size_t>(etapasPorChefe[indice]),
                         "O tamanho do confronto deve corresponder ao formato do save.");
                for (int etapa = 0; etapa < etapasPorChefe[indice]; ++etapa) {
                    validar(banco, indice, etapa, Abrigo::crista, 19);
                    if (indice == totalDistritos - 1) {
                        validar(banco, indice, etapa, Abrigo::tunel, 77);
                    }
                }
            }
        }
        for (auto idioma : {Idioma::portugues, Idioma::ingles}) {
            mudarIdioma(idioma);
            validarLobos(banco);
        }
        conferirConsequencias(banco);
        conferirTerceiroConjunto(banco);
        conferirEsquemaEmPortugues(banco);
        std::cout << "20 objetivos de chefe e 13 de lobo validados nos dois idiomas e nas duas rotas do Farol.\n";
    } catch (const std::exception& erro) {
        std::cerr << erro.what() << '\n';
        return 1;
    }
}
