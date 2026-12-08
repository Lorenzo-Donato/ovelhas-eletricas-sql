#include "terminal/editor.hpp"
#include "i18n/idioma.hpp"
#include "nucleo/limites.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

#if !defined(_WIN32) && !defined(__ANDROID__)
#include <histedit.h>

#include <cerrno>
#include <spawn.h>
#include <sys/wait.h>

extern char** environ;

namespace {
std::vector<std::string> argumentos(std::string_view programa) {
    std::unique_ptr<Tokenizer, decltype(&tok_end)> tokenizador(tok_init(nullptr), tok_end);
    const auto fonte = std::string(programa);
    int argc = 0;
    const char** argv = nullptr;
    if (!tokenizador || tok_str(tokenizador.get(), fonte.c_str(), &argc, &argv) != 0 || argc == 0) {
        return {};
    }
    return {argv, argv + argc};
}

class ArquivoTemporario {
public:
    ArquivoTemporario() {
        auto prefixo = (std::filesystem::temp_directory_path() / "ovelhas-editor.XXXXXX").string();
        if (!mkdtemp(prefixo.data())) {
            throw std::runtime_error(mensagem("Não foi possível criar o rascunho temporário.", "Could not create a temporary draft."));
        }
        pasta_ = prefixo;
    }
    ~ArquivoTemporario() {
        std::error_code erro;
        std::filesystem::remove_all(pasta_, erro);
    }
    std::filesystem::path sql() const { return pasta_ / "rascunho.sql"; }
private:
    std::filesystem::path pasta_;
};

std::optional<bool> abrirEditor(std::string_view programa, const std::filesystem::path& caminho) {
    auto args = argumentos(programa);
    if (args.empty()) {
        return std::nullopt;
    }
    args.push_back(caminho.string());
    std::vector<char*> argv;
    for (auto& arg : args) {
        argv.push_back(arg.data());
    }
    argv.push_back(nullptr);
    pid_t pid = 0;
    std::cout.flush();
    if (posix_spawnp(&pid, argv.front(), nullptr, nullptr, argv.data(), environ) != 0) {
        return std::nullopt;
    }
    int status = 0;
    pid_t terminou;
    do {
        terminou = waitpid(pid, &status, 0);
    } while (terminou == -1 && errno == EINTR);
    return terminou == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}
}
#endif

std::optional<std::string> editarEmPrograma(Terminal& terminal, std::string_view inicial, std::string_view programa) {
    if (!terminal.interativo()) {
        std::cout << texto("  O editor externo precisa de um terminal interativo. Use /editor aqui.\n", "  The external editor needs an interactive terminal. Use /editor here.\n");
        return std::nullopt;
    }
#if !defined(_WIN32) && !defined(__ANDROID__)
    ArquivoTemporario temporario;
    const auto caminho = temporario.sql();
    {
        std::ofstream fonte(caminho);
        fonte << inicial;
        fonte.close();
        if (!fonte) {
            throw std::runtime_error(mensagem("Não foi possível escrever o rascunho temporário.", "Could not write the temporary draft."));
        }
    }
    std::vector<std::string_view> opcoes;
    if (!programa.empty()) {
        opcoes.push_back(programa);
    } else {
        for (const auto* nome : {"VISUAL", "EDITOR"}) {
            if (const auto* opcao = std::getenv(nome); opcao && *opcao) {
                opcoes.emplace_back(opcao);
            }
        }
        opcoes.insert(opcoes.end(), {"nvim", "vim", "vi", "nano", "pico"});
    }
    for (const auto opcao : opcoes) {
        const auto estado = abrirEditor(opcao, caminho);
        if (!estado) {
            continue;
        }
        if (!*estado) {
            std::cout << texto("  O editor encerrou com erro. O rascunho anterior foi mantido.\n", "  The editor exited with an error. Your previous draft was kept.\n");
            return std::nullopt;
        }
        std::ifstream fonte(caminho, std::ios::binary);
        std::string conteudo(limiteSql + 1, '\0');
        fonte.read(conteudo.data(), static_cast<std::streamsize>(conteudo.size()));
        conteudo.resize(static_cast<std::size_t>(fonte.gcount()));
        if (!fonte.is_open() || fonte.bad() || conteudo.size() > limiteSql || conteudo.find('\0') != conteudo.npos) {
            std::cout << texto("  O rascunho deve ser texto de até 64 KiB. O anterior foi mantido.\n", "  Drafts must be text up to 64 KiB. Your previous draft was kept.\n");
            return std::nullopt;
        }
        return conteudo;
    }
    std::cout << texto("  Editor não encontrado. Use /editar com outro programa ou abra /editor.\n", "  Editor not found. Use /edit with another program or open /editor.\n");
#else
    static_cast<void>(inicial);
    static_cast<void>(programa);
    std::cout << texto("  Use /editor para editar várias linhas neste terminal.\n", "  Use /editor to edit multiple lines in this terminal.\n");
#endif
    return std::nullopt;
}
