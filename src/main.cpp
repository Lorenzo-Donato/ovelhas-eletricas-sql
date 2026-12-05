#include "jogo/partida.hpp"
#include "i18n/idioma.hpp"
#include "sql/laboratorio.hpp"

#include <clocale>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
std::string ambiente(const char* nome, std::string_view padrao) {
    if (const auto* v = std::getenv(nome); v && *v) {
        return v;
    }
    return std::string(padrao);
}
}

int main(int argc, char* argv[]) {
    std::setlocale(LC_CTYPE, "");
    if (MB_CUR_MAX == 1) {
        std::setlocale(LC_CTYPE, "C.UTF-8");
    }
    const auto caminhoSave = ambiente("OVE_SAVE", ".ovelhas-save");
    const PreferenciaIdioma preferencia(caminhoSave);
    mudarIdioma(interpretarIdioma(ambiente("OVE_LANG", "")).value_or(preferencia.carregar()));
    bool animar = ambiente("OVE_ANIMACAO", "1") != "0";
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--help" || arg == "-h") {
            std::cout << mensagem("Ovelhas Elétricas Sonham com SQL?\n  --sem-animacao desliga as transições em ASCII.\n  OVE_DB configura o PostgreSQL; OVE_SAVE escolhe o arquivo de progresso.\n  OVE_MODO=vi inicia no modo vi. OVE_LANG=en inicia em inglês.\n", "Do Electric Sheep Dream in SQL?\n  --sem-animacao turns off ASCII transitions.\n  OVE_DB configures PostgreSQL. OVE_SAVE selects the save path.\n  OVE_MODO=vi enables vi line editing. OVE_LANG=en starts in English.\n");
            return 0;
        }
        if (arg == "--sem-animacao") {
            animar = false;
        } else {
            std::cerr << mensagem("Opção desconhecida. Use --help.\n", "Unknown option. Use --help.\n");
            return 2;
        }
    }

    const auto conexao = ambiente("OVE_DB", "dbname=sonhos_sql user=pastor");
    try {
        verificarConexao(conexao);
        Terminal terminal(animar);
        Jornadas saves(caminhoSave);
        Partida partida{conexao, terminal, saves, preferencia, saves.atual().carregar()};
        jogar(partida);
    } catch (const std::exception& erro) {
        std::cerr << mensagem("Não foi possível abrir a vigília. ", "Could not start the vigil. ") << limpo(erro.what()) << '\n';
        return 1;
    }
}
