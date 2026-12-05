#include "motor/arquivo.hpp"
#include "i18n/identificadores.hpp"
#include "i18n/idioma.hpp"

#include <string>

#include <iostream>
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

void migrarVersaoDois() {
    std::stringstream arquivo;
    arquivo << "ovelhas-2\n17 0 0 1 1\n";
    for (int i = 0; i < totalSalas; ++i) {
        for (int g = 0; g < totalGraus; ++g) {
            arquivo << "0 0 " << (g == 0 ? 1 : 0) << " 0 0 0\n\"\"\n\"\"\n0\n";
        }
    }
    const auto j = lerJornada(arquivo);
    conferir(j.historia() == totalSalas && j.final == Final::acordar, "O save v2 deve preservar história e final.");
    conferir(j.liberada({totalSalas, Grau::vigilia}) && j.consultasResolvidas() == 0,
             "Um save v2 com a história concluída pode iniciar QUERIES.");
}

void liberarERetomarQueries() {
    Jornada j;
    const LicaoId primeira{totalSalas, Grau::vigilia};
    const LicaoId segunda{totalSalas + 1, Grau::vigilia};
    for (int i = 0; i < totalSalas - 1; ++i) {
        j.stats({i, Grau::vigilia}).conferir(true);
    }
    conferir(!j.liberada(primeira), "QUERIES deve permanecer bloqueada após 17 salas.");
    j.stats({totalSalas - 1, Grau::vigilia}).conferir(true);
    conferir(j.liberada(primeira) && !j.liberada(segunda), "Só Q1 abre ao concluir a Vigília.");
    j.stats(primeira).conferir(true);
    j.selecao = segunda;
    j.dentroDeSala = true;
    j.bancada(segunda).texto = "WITH recados_do_turno AS (SELECT titulo FROM recados)";
    std::stringstream arquivo;
    escreverJornada(arquivo, j);
    const auto recuperada = lerJornada(arquivo);
    conferir(recuperada.consultasResolvidas() == 1 && recuperada.selecao == segunda && recuperada.dentroDeSala,
             "O save deve retomar o arquivo na consulta selecionada após uma vitória.");
    conferir(recuperada.bancada(segunda).texto == j.bancada(segunda).texto, "O rascunho de QUERIES deve ser preservado.");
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
                 == "SELECT 'sem setor', 'Log interno' AS \"Preserve os registros\" -- nome\n",
             "Valores da história, critérios e comentários não mudam.");
    conferir(sqlEmIngles("to_regclass('baias') AND x IN ('(capacidade > 0)')")
                 == "to_regclass('pens') AND x IN ('(capacity > 0)')", "Literais que são código mudam.");
    conferir(sqlEmIngles("AS $$ BEGIN RAISE NOTICE '%', NEW.circuito; END; $$ $1")
                 == "AS $$ BEGIN RAISE NOTICE '%', NEW.circuit; END; $$ $1", "Corpos $$ são código.");
    conferir(textoEmIngles("Show each sheep's nome. Use 'sem registro' when sonho is NULL.")
                 == "Show each sheep's name. Use 'sem registro' when dream is NULL.", "Traduzir o texto corrido.");

    // Cada tabela e coluna citada no modo inglês já deve estar traduzida: traduzir de novo não muda nada.
    mudarIdioma(Idioma::ingles);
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
        }
        if (sala < totalSalas) {
            exigirIngles("conversa " + rotuloDaSala(sala), conversa(sala), false);
        }
    }
    mudarIdioma(Idioma::portugues);
    conferir(problemas.empty(), ("Restam nomes em português no modo inglês:\n" + problemas).c_str());
}

int main() {
    try {
        esquemaEmIngles();
        migrarLegado();
        retomarJornada();
        migrarVersaoDois();
        liberarERetomarQueries();
    } catch (const std::exception& erro) {
        std::cerr << erro.what() << '\n';
        return 1;
    }
}
