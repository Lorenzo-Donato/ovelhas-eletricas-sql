#include "jogo/partida.hpp"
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
    bool animar = ambiente("OVE_ANIMACAO", "1") != "0";
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--help" || arg == "-h") {
            std::cout << "Ovelhas Elétricas Sonham com SQL?\n"
                         "  --sem-animacao desliga as transições em ASCII.\n"
                         "  OVE_DB configura o PostgreSQL; OVE_SAVE escolhe o arquivo de progresso.\n"
                         "  OVE_MODO=vi inicia a edição de linha no modo vi.\n";
            return 0;
        }
        if (arg == "--sem-animacao") {
            animar = false;
        } else {
            std::cerr << "Opção desconhecida. Use --help.\n";
            return 2;
        }
    }

    const auto conexao = ambiente("OVE_DB", "dbname=sonhos_sql user=pastor");
    try {
        verificarConexao(conexao);
        Terminal terminal(animar);
        const ArquivoDeJornada arquivo(ambiente("OVE_SAVE", ".ovelhas-save"));
        Partida partida{conexao, terminal, arquivo, arquivo.carregar()};
        jogar(partida);
    } catch (const std::exception& erro) {
        std::cerr << "Não foi possível abrir a vigília. " << limpo(erro.what()) << '\n';
        return 1;
    }
}
