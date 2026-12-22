#include "jogo/partida.hpp"
#include "i18n/idioma.hpp"
#include "motor/pasto_livre.hpp"
#include "sql/laboratorio.hpp"

#include <clocale>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string_view>
#include <utility>

#ifdef _WIN32
#include "servidor_embutido.hpp"

#include <windows.h>
#endif

#ifndef OVE_VERSAO
#define OVE_VERSAO "dev"
#endif

namespace {
std::string ambiente(const char* nome, std::string_view padrao) {
    if (const auto* v = std::getenv(nome); v && *v) {
        return v;
    }
    return std::string(padrao);
}

void configurarTerminal() {
#ifdef _WIN32
    // A UCRT recodifica std::cout no console usando LC_CTYPE como origem.
    // Os textos do jogo já estão em UTF-8, inclusive antes de criar o Terminal.
    std::setlocale(LC_CTYPE, ".UTF-8");
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#else
    std::setlocale(LC_CTYPE, "");
    if (MB_CUR_MAX == 1) {
        std::setlocale(LC_CTYPE, "C.UTF-8");
    }
#endif
}

#ifdef _WIN32
// Com dois cliques, a janela fecharia antes de o jogador ler o erro.
void esperarAntesDeFechar() {
    if (executavelEmPacote()) {
        std::cerr << texto("\n  Pressione Enter para fechar.", "\n  Press Enter to close.") << std::flush;
        std::string resposta;
        std::getline(std::cin, resposta);
    }
}
#else
void esperarAntesDeFechar() {}
#endif

int validarArquivoSaveCli(const std::filesystem::path& caminho) {
    try {
        if (!std::filesystem::is_regular_file(caminho)) {
            std::cerr << texto("Arquivo de save não encontrado.\n", "Save file not found.\n");
            return 1;
        }
        constexpr std::uintmax_t limiteArquivo = 64 * 1024 * 1024;
        if (std::filesystem::file_size(caminho) > limiteArquivo) {
            std::cerr << texto("O arquivo de save ultrapassa 64 MiB.\n", "Save file exceeds 64 MiB.\n");
            return 1;
        }
        std::ifstream entrada(caminho, std::ios::binary);
        if (!entrada) {
            std::cerr << texto("Não foi possível abrir o arquivo de save.\n", "Could not open save file.\n");
            return 1;
        }
        (void)lerJornada(entrada);
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << limpo(erro.what()) << '\n';
        return 1;
    }
}

int validarArquivoDesafioCli(const std::filesystem::path& caminho) {
    try {
        if (!std::filesystem::is_regular_file(caminho)) {
            std::cerr << texto("Arquivo de desafio não encontrado.\n", "Challenge file not found.\n");
            return 1;
        }
        if (std::filesystem::file_size(caminho) > limiteArquivoDesafioCustom) {
            std::cerr << texto("Desafio personalizado excede 128 KiB.\n", "Custom challenge exceeds 128 KiB.\n");
            return 1;
        }
        std::ifstream entrada(caminho, std::ios::binary);
        if (!entrada) {
            std::cerr << texto("Não foi possível abrir o arquivo de desafio.\n", "Could not open challenge file.\n");
            return 1;
        }
        std::ostringstream buffer;
        buffer << entrada.rdbuf();
        const auto desafio = desserializarDesafioCustom(buffer.str());
        if (desafio.titulo.empty() || desafio.objetivo.empty() || desafio.seed.empty() || desafio.solucao.empty()) {
            std::cerr << texto("Desafio personalizado incompleto.\n", "Incomplete custom challenge.\n");
            return 1;
        }
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << limpo(erro.what()) << '\n';
        return 1;
    }
}

int executarDiagnostico(const std::string& conexao, const std::string& caminhoSave) {
    std::cout << texto("Diagnóstico · Ovelhas Elétricas Sonham com SQL? ", "Diagnostics · Do Electric Sheep Dream in SQL? ")
              << OVE_VERSAO << '\n';
    std::cout << "  [ok] " << texto("Idioma: ", "Language: ")
              << (idiomaAtual() == Idioma::ingles ? "en" : "pt") << '\n';
    const auto pastaSave = std::filesystem::path(caminhoSave).parent_path();
    const auto dirAlvo = pastaSave.empty() ? std::filesystem::path(".") : pastaSave;
    std::error_code ec;
    const bool dirOk = std::filesystem::exists(dirAlvo, ec) || std::filesystem::create_directories(dirAlvo, ec);
    std::cout << (dirOk ? "  [ok] " : "  [ x] ") << texto("Save: ", "Save path: ") << caminhoSave << '\n';
    bool pgOk = true;
    try {
        verificarConexao(conexao);
        std::cout << "  [ok] " << texto("PostgreSQL conectado e validado (", "PostgreSQL connected and validated (")
                  << conexao << ")\n";
    } catch (const std::exception& erro) {
        pgOk = false;
        std::cout << "  [ x] PostgreSQL: " << limpo(erro.what()) << '\n';
    }
    return (dirOk && pgOk) ? 0 : 1;
}

std::optional<Jornada> carregarJornadaInicial(Terminal& terminal, Jornadas& saves) {
    try {
        return saves.atual().carregar();
    } catch (const std::exception& erro) {
        if (!terminal.interativo()) {
            throw;
        }
        std::cerr << limpo(erro.what()) << '\n';
        const auto resposta = terminal.ler(mensagem(
            "  Guardar o arquivo com outro nome e começar pelo menu? [s/N] > ",
            "  Keep the file under another name and start from the menu? [y/N] > "), Canal::campo);
        const auto escolha = resposta ? minusculas(aparar(*resposta)) : std::string{};
        if (escolha != "s" && escolha != "sim" && escolha != "y" && escolha != "yes") {
            return std::nullopt;
        }
        std::cout << texto("  O save foi guardado em ", "  The save was kept at ")
                  << limpo(saves.atual().isolar().string()) << ".\n";
        return Jornada{};
    }
}
}

// Lê as opções da linha de comando. Devolve um código de saída quando a opção encerra o
// programa (--help, --version, validações ou opção desconhecida); nullopt segue para o jogo.
static std::optional<int> lerOpcoes(int argc, char* argv[], bool& animar, bool& diagnostico) {
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--help" || arg == "-h") {
            std::cout << texto("Ovelhas Elétricas Sonham com SQL?\n  --sem-animacao desliga as transições em ASCII. --version mostra a versão.\n  --diagnostico verifica PostgreSQL, papéis e pasta de saves.\n  OVE_DB configura o PostgreSQL; OVE_SAVE escolhe o arquivo de progresso.\n  OVE_MODO=vi inicia no modo vi. OVE_LANG=en inicia em inglês.\n", "Do Electric Sheep Dream in SQL?\n  --sem-animacao turns off ASCII transitions. --version prints the version.\n  --doctor checks PostgreSQL, roles, and save directory.\n  OVE_DB configures PostgreSQL. OVE_SAVE selects the save path.\n  OVE_MODO=vi enables vi line editing. OVE_LANG=en starts in English.\n");
            return 0;
        }
        if (arg == "--version" || arg == "--versao" || arg == "-V") {
            std::cout << "ovelhas " << OVE_VERSAO << '\n';
            return 0;
        }
        if (arg == "--diagnostico" || arg == "--diagnóstico" || arg == "--doctor") {
            diagnostico = true;
        } else if (arg == "--sem-animacao") {
            animar = false;
        } else if (arg == "--validar-save" && i + 1 < argc) {
            return validarArquivoSaveCli(argv[++i]);
        } else if (arg == "--validar-desafio" && i + 1 < argc) {
            return validarArquivoDesafioCli(argv[++i]);
        } else {
            std::cerr << texto("Opção desconhecida. Use --help.\n", "Unknown option. Use --help.\n");
            return 2;
        }
    }
    return std::nullopt;
}

int main(int argc, char* argv[]) {
    configurarTerminal();
    std::string savePadrao = ".ovelhas-save";
#ifdef _WIN32
    // No pacote, o progresso fica na pasta do usuário e sobrevive à troca de versão.
    if (executavelEmPacote()) {
        std::error_code erro;
        std::filesystem::create_directories(pastaDoUsuario(), erro);
        savePadrao = (pastaDoUsuario() / ".ovelhas-save").string();
    }
#endif
    const auto caminhoSave = ambiente("OVE_SAVE", savePadrao);
    const PreferenciaIdioma preferencia(caminhoSave);
    mudarIdioma(interpretarIdioma(ambiente("OVE_LANG", "")).value_or(preferencia.carregar()));
    bool animar = ambiente("OVE_ANIMACAO", "1") != "0";
    bool diagnostico = false;
    if (const auto saida = lerOpcoes(argc, argv, animar, diagnostico)) {
        return *saida;
    }

    auto conexao = ambiente("OVE_DB", "");
#ifdef _WIN32
    std::unique_ptr<ServidorEmbutido> servidor;
#endif
    try {
#ifdef _WIN32
        if (conexao.empty() && (servidor = ServidorEmbutido::iniciarSePossivel())) {
            conexao = servidor->conexao();
        }
#endif
        if (conexao.empty()) {
            conexao = "dbname=sonhos_sql user=pastor";
        }
        if (diagnostico) {
            return executarDiagnostico(conexao, caminhoSave);
        }
        verificarConexao(conexao);
        Terminal terminal(animar);
        Jornadas saves(caminhoSave);
        if (!saves.avisoRecuperacao().empty()) {
            std::cerr << "  " << limpo(saves.avisoRecuperacao()) << '\n';
        }
        const auto inicial = carregarJornadaInicial(terminal, saves);
        if (!inicial) {
            esperarAntesDeFechar();
            return 1;
        }
        Partida partida{conexao, terminal, saves, preferencia, {}};
        partida.trocarJornada(*inicial);
        jogar(partida);
    } catch (const std::exception& erro) {
        std::cerr << texto("Não foi possível abrir a vigília. ", "Could not start the vigil. ") << limpo(erro.what()) << '\n';
        esperarAntesDeFechar();
        return 1;

    }
}
