#include "campanha/arte.hpp"

#include <array>

namespace {
// Monta um quadro a partir de camadas: cada camada é um desenho colado na posição
// (linha, coluna); os espaços do desenho deixam ver o que está embaixo.
class Tela {
public:
    Tela(std::size_t largura, std::size_t altura) : linhas_(altura, std::string(largura, ' ')) {}

    Tela& colar(std::size_t linha, std::size_t coluna, std::string_view desenho) {
        for (std::size_t l = linha; !desenho.empty() && l < linhas_.size(); ++l) {
            const auto fim = desenho.find('\n');
            const auto trecho = desenho.substr(0, fim);
            for (std::size_t i = 0; i < trecho.size() && coluna + i < linhas_[l].size(); ++i) {
                if (trecho[i] != ' ') {
                    linhas_[l][coluna + i] = trecho[i];
                }
            }
            desenho = fim == desenho.npos ? std::string_view{} : desenho.substr(fim + 1);
        }
        return *this;
    }

    std::string texto() const {
        std::string saida;
        for (const auto& linha : linhas_) {
            saida += linha.substr(0, linha.find_last_not_of(' ') + 1);
            saida += '\n';
        }
        saida.pop_back();
        return saida;
    }

private:
    std::vector<std::string> linhas_;
};

constexpr std::string_view ovelha = "  _  _\n_( \\/ )_\n(      o>\n \'-m-m-\'";
constexpr std::string_view ovelhaNoAr = "  _  _\n_( \\/ )_\n(      o>\n \'-mm-\'";

constexpr std::array<std::string_view, 6> retratos{{
    R"ART(
        _  _       |  |  |       _  _
      _( \/ )_     |--|--|     _( \/ )_
     (  o    o>    |  |  |    <o    o  )
      '-m-m-m'     |--|--|     'm-m-m-'
   ~~~~~~~~~~~~~~~~|~~|~~|~~~~~~~~~~~~~~~~
)ART",
    R"ART(
          (o_o)   (O_O)   (-_-)
             \      |      /
              \_____|_____/
               |   ===   |
               |  _____  |
               |_|     |_|
)ART",
    R"ART(
         _                     _
        ( )___________________( )
         \  \               /  /
          \  \    ( o )    /  /
           \__\___________/__/
               //       \\
              (_)       (_)
)ART",
    R"ART(
       .-------------------.
       | [__]  [__]  [__]  |    ___
       | [__]  [__]  [__]  |   |OK!|
       | [__]  [__]  [__]  |   |___|
       |___________________|    /_\
)ART",
    R"ART(
            ____________
           /    XII     \
          | IX   \   III |
          |       o      |
           \     VI     /
            '----------'
              ||      ||
)ART",
    R"ART(
               .-"""""-.
              /  _____  \
             |  |_____|  |
        --===|___________|===--
               |   | |   |
              _|___| |___|_
)ART",
}};
}

std::vector<std::string> saltoDaOvelha() {
    struct Passo {
        std::size_t coluna;
        std::size_t altura;
    };
    constexpr Passo passos[] = {{2, 0}, {7, 0}, {12, 1}, {17, 2}, {26, 1}, {31, 0}};
    std::vector<std::string> quadros;
    for (const auto [coluna, altura] : passos) {
        Tela tela(46, 7);
        tela.colar(0, 3, ".").colar(1, 14, ".").colar(0, 27, ".")
            .colar(0, 40, "   _\n.-\' )\n\'--\'")
            .colar(4, 21, "_|_|_\n | |")
            .colar(2 - altura, coluna, altura > 0 ? ovelhaNoAr : ovelha)
            .colar(6, 0, std::string(46, '~'));
        quadros.push_back(tela.texto());
    }
    return quadros;
}

std::string_view arteDoChefe(int distrito) {
    return retratos.at(static_cast<std::size_t>(distrito));
}

std::string_view spriteDoChefe(int distrito) {
    static constexpr std::array<std::string_view, 6> sprites{
        "anomalous-sheep", "three-headed-shepherd", "the-iris-shears",
        "the-archivist", "the-clockmaker", "the-astronaut-god",
    };
    return sprites.at(static_cast<std::size_t>(distrito));
}

std::string_view arteDoLobo() {
    return R"ART(
        /\___/\
       ( >   < )
     .-(  \_/  )-.
    (@@@@@@@@@@@@@)
   (@@@@@@@@@@@@@@@)
    '--||-----||--'
       ^^     ^^
)ART";
}

std::vector<std::string> desmascarar(int idDoLobo) {
    constexpr int porBaia = 6;
    constexpr std::string_view disfarces[] = {"", "[..]", "[::]", "{%%}", "/\\/\\"};
    std::vector<std::string> quadros;
    for (const auto disfarce : disfarces) {
        std::string quadro;
        for (int baia = 0; baia < 4; ++baia) {
            quadro += std::string{static_cast<char>('A' + baia)} + " |";
            for (int c = 1; c <= porBaia; ++c) {
                const int id = baia * porBaia + c;
                std::string ficha = (id < 10 ? "[0" : "[") + std::to_string(id) + ']';
                if (id == idDoLobo && !disfarce.empty()) {
                    ficha = disfarce;
                    if (const auto pos = ficha.find("%%"); pos != ficha.npos) {
                        ficha.replace(pos, 2, ficha.size() == 4 && id < 10 ? "0" + std::to_string(id) : std::to_string(id));
                    }
                }
                quadro += ' ' + ficha;
            }
            quadro += '\n';
        }
        quadro.pop_back();
        quadros.push_back(std::move(quadro));
    }
    return quadros;
}

std::string_view arteDoDevorador() {
    static constexpr std::string_view arte = R"ART(
        .======[ ms ]======.
        \   \  \||||/  /   /
         \   \ (o)(o) /   /
          \   \/VVVV\/   /
           )---[::::]---(
          /   /\^^^^/\   \
         /   /  'ms'  \   \
        '=================='
)ART";
    return semMargens(arte);
}

std::vector<std::string> varreduraDoFarol() {
    constexpr std::string_view torre = "\n                /\\\n               /[]\\\n               |::::|\n               | [] |\n       ________|____|________";
    constexpr std::string_view fachos[] = {
        "  <=========== ",
        "       <====== ",
        "                    ======>",
        "                    ==========>",
        "         <---- ",
    };
    std::vector<std::string> quadros;
    for (const auto facho : fachos) {
        Tela tela(44, 6);
        tela.colar(0, 0, torre).colar(2, 0, facho);
        quadros.push_back(tela.texto());
    }
    Tela final(44, 6);
    final.colar(0, 0, torre).colar(2, 0, "         <---- ").colar(2, 20, "---->").colar(0, 12, ".").colar(0, 25, ".");
    quadros.push_back(final.texto());
    return quadros;
}

namespace {
std::vector<std::string> separarLinhas(std::string_view arte) {
    std::vector<std::string> linhas;
    while (!arte.empty()) {
        const auto fim = arte.find('\n');
        linhas.emplace_back(arte.substr(0, fim));
        arte = fim == arte.npos ? std::string_view{} : arte.substr(fim + 1);
    }
    return linhas;
}
}

std::vector<std::string> revelar(std::string_view arte) {
    const auto linhas = separarLinhas(arte);
    std::vector<std::string> quadros;
    for (std::size_t visiveis = 1; visiveis <= linhas.size(); ++visiveis) {
        std::string quadro;
        for (std::size_t l = 0; l < linhas.size(); ++l) {
            quadro += (l < visiveis ? linhas[l] : std::string{}) + '\n';
        }
        quadro.pop_back();
        quadros.push_back(std::move(quadro));
    }
    return quadros;
}

std::vector<std::string> dissolver(std::string_view arte) {
    const auto linhas = separarLinhas(arte);
    constexpr std::string_view estatica = ".:'.,:'";
    std::vector<std::string> quadros;
    // Duas passadas: primeiro o traço vira estática, depois some.
    for (std::size_t passo = 0; passo <= linhas.size() + 1; ++passo) {
        std::string quadro;
        for (std::size_t l = 0; l < linhas.size(); ++l) {
            std::string linha = linhas[l];
            for (std::size_t i = 0; i < linha.size(); ++i) {
                if (linha[i] == ' ') {
                    continue;
                }
                if (l + 2 <= passo) {
                    linha[i] = ' ';
                } else if (l < passo) {
                    linha[i] = estatica[(i + l) % estatica.size()];
                }
            }
            quadro += linha.substr(0, linha.find_last_not_of(' ') + 1) + '\n';
        }
        quadro.pop_back();
        quadros.push_back(std::move(quadro));
    }
    return quadros;
}

std::vector<std::string> ovelhaComemorando() {
    return {
        "         .   *   .\n"
        "           _  _         [ ]\n"
        "         _( \\/ )_        |\n"
        "        (      o>        |\n"
        "         '-m-m-'        _|_\n"
        "    ~~~~~~~~~~~~~~~~~~~~~~~~~~",
        "       *   \\ | /   *\n"
        "           _  _        (*)\n"
        "         _( \\/ )_       |\n"
        "        (      ^>       |\n"
        "          'm--m'       _|_\n"
        "    ~~~~~~~~~~~~~~~~~~~~~~~~~~",
        "         . * . * .\n"
        "           _  _        (*)\n"
        "         _( \\/ )_       |\n"
        "        (      o>       |\n"
        "         '-m-m-'       _|_\n"
        "    ~~~~~~~~~~~~~~~~~~~~~~~~~~",
    };
}

std::string_view semMargens(std::string_view arte) {
    const auto inicio = arte.find_first_not_of('\n');
    if (inicio == arte.npos) {
        return {};
    }
    return arte.substr(inicio, arte.find_last_not_of('\n') - inicio + 1);
}
